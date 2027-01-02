// SPDX-License-Identifier: GPL-3.0-or-later
// The fake's scripted programs (tests/fake/fake_processes.hpp): what a script can say and what the fake does with it,
// which the engine's and the window's tests rest on. That it behaves as a real system does is shown by the
// conformance tests (tests/conformance/process_test.cpp), which run the same checks on both.
#include "fake_host.hpp"

#include <catch2/catch_test_macros.hpp>

#include <string>
#include <vector>

using namespace adl::fake;
using namespace adl::platform;
using namespace std::chrono_literals;

namespace
{

[[nodiscard]] Owned<Process> start(FakeSystem& system, std::string_view program = "/fake/tool")
{
    ProcessSpec spec;
    spec.program = program;
    auto started = system.host().processes().start(spec);
    REQUIRE(started.has_value());
    return std::move(*started);
}

[[nodiscard]] std::string read_some(Process& process, Duration timeout = 1s)
{
    std::vector<std::byte> buffer(256);
    const auto got = process.read(buffer, timeout);
    REQUIRE(got.has_value());
    return std::string(reinterpret_cast<const char*>(buffer.data()), got->size);
}

} // namespace

TEST_CASE("a scripted program writes at the times its script says, on the fake clock", "[platform][fake][process]")
{
    FakeSystem system;
    system.host().fake_processes().add_program("/fake/tool",
                                               [](const FakeStart&) -> Result<ChildScript>
                                               {
                                                   ChildScript script;
                                                   script.actions = {
                                                       ChildAction::write_out("now\n"), ChildAction::pause_for(2s),
                                                       ChildAction::write_out("later\n"), ChildAction::exit_with(9)};
                                                   return script;
                                               });
    auto process = start(system);
    const Instant begun = system.world().now();

    CHECK(read_some(*process) == "now\n");
    // Nothing more comes in the second that is waited for; the second line comes at two seconds.
    std::vector<std::byte> buffer(16);
    const auto none = process->read(buffer, 1s);
    REQUIRE_FALSE(none.has_value());
    CHECK(none.error().code == ErrorCode::timeout);
    CHECK(system.world().now() - begun == 1s);
    CHECK(read_some(*process, 5s) == "later\n");
    CHECK(system.world().now() - begun == 2s);

    const auto ended = process->wait(Duration::zero());
    REQUIRE(ended.has_value());
    CHECK(*ended == ProcessExit{false, 9});
}

TEST_CASE("a script that runs out ends with 0", "[platform][fake][process]")
{
    FakeSystem system;
    system.host().fake_processes().add_program("/fake/tool",
                                               [](const FakeStart&) -> Result<ChildScript> { return ChildScript{}; });
    auto process = start(system);
    CHECK(*process->wait(Duration::zero()) == ProcessExit{false, 0});
}

TEST_CASE("a request to stop is what the script says it is", "[platform][fake][process]")
{
    FakeSystem system;
    const auto add = [&](const char* path, StopBehaviour behaviour)
    {
        system.host().fake_processes().add_program(path,
                                                   [behaviour](const FakeStart&) -> Result<ChildScript>
                                                   {
                                                       ChildScript script;
                                                       script.actions = {ChildAction::pause_for(10s),
                                                                         ChildAction::write_out("not reached\n")};
                                                       script.on_stop = behaviour;
                                                       script.stop_output = "bye\n";
                                                       script.stop_code = 3;
                                                       return script;
                                                   });
    };
    add("/fake/default", StopBehaviour::default_signal);
    add("/fake/handled", StopBehaviour::handled);
    add("/fake/ignored", StopBehaviour::ignored);

    SECTION("the system ends a program that does not handle it")
    {
        auto process = start(system, "/fake/default");
        REQUIRE(process->request_stop().has_value());
        CHECK(*process->wait(Duration::zero()) == ProcessExit{true, process_stop_signal});
    }
    SECTION("a program that handles it says so and ends, and its pause does not resume")
    {
        auto process = start(system, "/fake/handled");
        REQUIRE(process->request_stop().has_value());
        CHECK(*process->wait(Duration::zero()) == ProcessExit{false, 3});
        CHECK(read_some(*process) == "bye\n");
        system.world().advance_by(20s);
        std::vector<std::byte> buffer(16);
        const auto after = process->read(buffer, Duration::zero());
        REQUIRE_FALSE(after.has_value());
        CHECK(after.error().code == ErrorCode::closed); // not "not reached"
    }
    SECTION("a program that ignores it goes on")
    {
        auto process = start(system, "/fake/ignored");
        REQUIRE(process->request_stop().has_value());
        const auto still = process->wait(1s);
        REQUIRE_FALSE(still.has_value());
        CHECK(still.error().code == ErrorCode::timeout);
        CHECK(*process->wait(30s) == ProcessExit{false, 0}); // it ran to the end of its script
    }
}

TEST_CASE("the fake's programs have to be added, and have to start", "[platform][fake][process]")
{
    FakeSystem system;
    FakeProcesses& processes = system.host().fake_processes();
    processes.add_program("/fake/broken",
                          [](const FakeStart&) -> Result<ChildScript> { return fail(ErrorCode::permission_denied); });

    ProcessSpec spec;
    spec.program = "/fake/missing";
    CHECK(processes.start(spec).error().code == ErrorCode::not_found);
    spec.program = "/fake/broken";
    CHECK(processes.start(spec).error().code == ErrorCode::permission_denied);
    CHECK(processes.started() == 0);
}

TEST_CASE("a working directory has to be a directory the fake file system has", "[platform][fake][process]")
{
    FakeSystem system;
    FakeProcesses& processes = system.host().fake_processes();
    processes.add_program("/fake/tool", [](const FakeStart&) -> Result<ChildScript> { return ChildScript{}; });
    REQUIRE(system.host().files().make_directory("/work").has_value());
    auto file = system.host().files().create("/work/file", CreateMode::exclusive);
    REQUIRE(file.has_value());

    ProcessSpec spec;
    spec.program = "/fake/tool";
    spec.working_directory = "/work";
    CHECK(processes.start(spec).has_value());
    spec.working_directory = "/nowhere";
    CHECK(processes.start(spec).error().code == ErrorCode::not_found);
    spec.working_directory = "/work/file";
    CHECK(processes.start(spec).error().code == ErrorCode::not_a_directory);
}

TEST_CASE("the fake counts the programs and the ones that were ended by dropping them", "[platform][fake][process]")
{
    FakeSystem system;
    FakeProcesses& processes = system.host().fake_processes();
    processes.add_program("/fake/runs",
                          [](const FakeStart&) -> Result<ChildScript>
                          {
                              ChildScript script;
                              script.actions = {ChildAction::pause_forever()};
                              return script;
                          });
    processes.add_program("/fake/ends", [](const FakeStart&) -> Result<ChildScript> { return ChildScript{}; });
    {
        auto runs = start(system, "/fake/runs");
        auto ends = start(system, "/fake/ends");
        CHECK(processes.alive() == 2);
        CHECK(processes.started() == 2);
        CHECK(runs->id() != ends->id());
    }
    CHECK(processes.alive() == 0);
    CHECK(processes.ended_by_destruction() == 1);
}

TEST_CASE("a wait for a program that will never end gives up and does not hang", "[platform][fake][process]")
{
    FakeSystem system;
    system.host().fake_processes().add_program("/fake/tool",
                                               [](const FakeStart&) -> Result<ChildScript>
                                               {
                                                   ChildScript script;
                                                   script.actions = {ChildAction::pause_forever()};
                                                   return script;
                                               });
    auto process = start(system);
    // A real program would hang; the fake says it will not end.
    const auto waited = process->wait(forever);
    REQUIRE_FALSE(waited.has_value());
    CHECK(waited.error().code == ErrorCode::timeout);
}
