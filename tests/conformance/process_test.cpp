// SPDX-License-Identifier: GPL-3.0-or-later
// Conformance: starting programs (interfaces/adl/platform/process.hpp). Every check runs against the fake's scripted
// child and against the real host, which starts adl_process_child (tests/process_child) with the same script as its
// arguments (tests/support/child_script.hpp), so that the fake is held to what a real system does.
//
// A platform with no processes says `unsupported` from Processes::start. Every check here that runs on the real host
// then warns and returns (the fake half still runs; a SKIP would end the whole test case): those are the tests that a
// port to such a platform may pass without running, and they are all the tests tagged [process].

#include "adl/platform/paths.hpp"
#include "adl/platform/threads.hpp"
#include "child_script.hpp"
#include "host_under_test.hpp"
#include "process_child.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

using namespace adl::platform;
using namespace adl::test;
using namespace std::chrono_literals;
namespace fake = adl::fake;

namespace
{

// The status of a program that did not handle Ctrl-Break, as the int that the interface reports it as (Windows).
constexpr int unhandled_break_status = -1073741510; // 0xC000013A

// The generous time that a check waits for a real program. The fake does not wait in real time.
constexpr Duration patience = 30s;

[[nodiscard]] std::string without_returns(std::string text)
{
    std::erase(text, '\r'); // the child's run-time may turn a new line into two characters; the tests do not look
    return text;
}

// The fake's program: the child's script, run on the fake clock. The steps a real program does with its system (the
// environment, the files, other programs) are done here by the test process itself, which is what a scripted program
// that runs in the test process can do.
[[nodiscard]] fake::ChildScript script_of(const fake::FakeStart& start)
{
    using namespace adl::test::child;
    fake::ChildScript script;
    const auto steps = parse(start.arguments);
    if (!steps)
    {
        script.actions.push_back(fake::ChildAction::exit_with(64));
        return script;
    }
    for (const Step& step : *steps)
    {
        switch (step.op)
        {
        case Op::out:
            script.actions.push_back(fake::ChildAction::write_out(step.text + "\n"));
            break;
        case Op::err:
            script.actions.push_back(fake::ChildAction::write_err(step.text + "\n"));
            break;
        case Op::args:
            for (const std::string& argument : step.rest)
            {
                script.actions.push_back(fake::ChildAction::write_out(render_argument(argument)));
            }
            break;
        case Op::cwd:
            script.actions.push_back(fake::ChildAction::write_out("cwd:" + start.working_directory + "\n"));
            break;
        case Op::env:
        {
            script.actions.push_back(fake::ChildAction::write_out(environment_text(step.text) + "\n"));
            break;
        }
        case Op::flood:
            script.actions.push_back(
                step.to_error ? fake::ChildAction::write_err(std::string(static_cast<std::size_t>(step.number), 'a'))
                              : fake::ChildAction::write_out(std::string(static_cast<std::size_t>(step.number), 'a')));
            break;
        case Op::sleep:
            script.actions.push_back(fake::ChildAction::pause_for(std::chrono::milliseconds(step.number)));
            break;
        case Op::wait:
            script.actions.push_back(fake::ChildAction::pause_forever());
            break;
        case Op::exit:
            script.actions.push_back(fake::ChildAction::exit_with(static_cast<int>(step.number)));
            break;
        case Op::on_stop:
            script.on_stop = fake::StopBehaviour::handled;
            script.stop_output = step.text + "\n";
            script.stop_code = static_cast<int>(step.number);
            break;
        case Op::ignore_stop:
            script.on_stop = fake::StopBehaviour::ignored;
            break;
        case Op::heartbeat:
            script.actions.push_back(fake::ChildAction::pause_forever()); // no file to write: the fake counts
            break;
        case Op::supervise:
            break; // a caller, not a callee
        }
    }
    return script;
}

constexpr const char* fake_program = "/fake/adl_process_child";

class Fixture
{
public:
    explicit Fixture(HostKind kind) : under_(kind)
    {
        if (under_.is_fake())
        {
            program_ = fake_program;
            under_.fake_system().host().fake_processes().add_program(
                program_, [](const fake::FakeStart& start) -> Result<fake::ChildScript> { return script_of(start); });
            return;
        }
        program_ = child_program();
        // A platform with no processes says so for any program, so that is what the probe asks.
        ProcessSpec probe;
        const std::string path = under_.in_scratch("no-such-program");
        probe.program = path;
        const auto started = under_.host().processes().start(probe);
        if (!started && started.error().code == ErrorCode::unsupported)
        {
            usable_ = false;
            WARN("this platform has no processes (Processes::start says unsupported): nothing to check on the real "
                 "host");
            return;
        }
        REQUIRE(!program_.empty());
    }

    // False on a real host whose platform has no processes: a test returns, and does not skip, so that the fake half of
    // it is not lost (a skip ends the whole test case).
    [[nodiscard]] bool usable() const noexcept
    {
        return usable_;
    }
    [[nodiscard]] HostUnderTest& under() noexcept
    {
        return under_;
    }
    [[nodiscard]] Processes& processes() noexcept
    {
        return under_.host().processes();
    }
    [[nodiscard]] const std::string& program() const noexcept
    {
        return program_;
    }
    [[nodiscard]] Clock& clock() noexcept
    {
        return under_.host().clock();
    }

    // Starts the child with `script` as its arguments.
    [[nodiscard]] Result<Owned<Process>> start(const std::vector<std::string>& script, std::string_view directory = {})
    {
        const std::vector<std::string_view> views(script.begin(), script.end());
        ProcessSpec spec;
        spec.program = program_;
        spec.arguments = views;
        spec.working_directory = directory;
        return processes().start(spec);
    }

    [[nodiscard]] Owned<Process> must_start(const std::vector<std::string>& script, std::string_view directory = {})
    {
        auto process = start(script, directory);
        REQUIRE(process.has_value());
        return std::move(*process);
    }

private:
    HostUnderTest under_;
    std::string program_;
    bool usable_ = true;
};

// What a program wrote, collected from both streams.
struct Collected
{
    std::string out;
    std::string err;
    bool closed = false;
};

// Reads until `done(collected)` or the streams end; false if nothing came within `patience` first.
template <class Done>
bool read_until(Process& process, Collected& collected, Done&& done, std::size_t chunk = 256)
{
    std::vector<std::byte> buffer(chunk);
    while (!done(collected))
    {
        if (collected.closed)
        {
            return false;
        }
        const auto got = process.read(buffer, patience);
        if (!got)
        {
            if (got.error().code == ErrorCode::closed)
            {
                collected.closed = true;
                continue;
            }
            return false;
        }
        REQUIRE(got->size > 0);
        REQUIRE(got->size <= buffer.size());
        std::string& into = got->stream == ProcessStream::standard_output ? collected.out : collected.err;
        into.append(reinterpret_cast<const char*>(buffer.data()), got->size);
    }
    return true;
}

[[nodiscard]] Collected read_all(Process& process, std::size_t chunk = 256)
{
    Collected collected;
    CHECK(read_until(process, collected, [](const Collected&) { return false; }, chunk) == false);
    CHECK(collected.closed);
    collected.out = without_returns(std::move(collected.out));
    collected.err = without_returns(std::move(collected.err));
    return collected;
}

[[nodiscard]] bool said(Process& process, Collected& collected, std::string_view word)
{
    return read_until(process, collected, [word](const Collected& so_far)
                      { return without_returns(so_far.out).find(word) != std::string::npos; });
}

} // namespace

TEST_CASE("a program is started with its arguments whole", "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }

    // Spaces, quotes, backslashes before a quote and at the end, an empty argument, characters that a shell or a
    // command line gives a meaning to, and text in no Western code page. The characters are escapes, so this file is
    // ASCII.
    const std::vector<std::string> given = {
        "plain",
        "two words",
        "",
        "say \"hi\"",
        "back\\slash",
        "ends with a backslash\\",
        "\\\\two\\\\",
        "\\\"quote after a backslash",
        "tab\there",
        "a*b?c",
        "%PATH% $HOME `ls` ; | & > <",
        "--flag=with value",
        to_utf8(u8"caf\u00e9 \u65e5\u672c\u8a9e \U0001F600"),
    };
    std::vector<std::string> script = {"args"};
    script.insert(script.end(), given.begin(), given.end());
    auto process = fixture.must_start(script);

    const Collected output = read_all(*process);
    std::string expected;
    for (const std::string& argument : given)
    {
        expected += child::render_argument(argument);
    }
    CHECK(output.out == expected);
    CHECK(output.err.empty());
    const auto ended = process->wait(patience);
    REQUIRE(ended.has_value());
    CHECK(*ended == ProcessExit{false, 0});
}

TEST_CASE("each stream is captured on its own", "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }
    auto process = fixture.must_start({"out", "to the output", "err", "to the error", "out", "more output"});

    const Collected output = read_all(*process);
    CHECK(output.out == "to the output\nmore output\n");
    CHECK(output.err == "to the error\n");
    CHECK(process->id() != 0);
}

TEST_CASE("what a program wrote is there to be read after it has ended", "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }
    auto process = fixture.must_start({"out", "before the end", "err", "also", "exit", "3"});

    const auto ended = process->wait(patience);
    REQUIRE(ended.has_value());
    CHECK(*ended == ProcessExit{false, 3});
    // The answer does not change.
    CHECK(*process->wait(Duration::zero()) == ProcessExit{false, 3});

    const Collected output = read_all(*process);
    CHECK(output.out == "before the end\n");
    CHECK(output.err == "also\n");
}

TEST_CASE("the exit code of a program is returned whole", "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }
    for (const int code : {0, 1, 2, 6, 7, 127, 255})
    {
        CAPTURE(code);
        auto process = fixture.must_start({"exit", std::to_string(code)});
        const auto ended = process->wait(patience);
        REQUIRE(ended.has_value());
        CHECK(*ended == ProcessExit{false, code});
    }
}

TEST_CASE("a read returns what is there, up to the size of the buffer", "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }
    auto process = fixture.must_start({"out", "0123456789", "exit", "0"});

    std::vector<std::byte> buffer(4);
    std::string text;
    std::size_t reads = 0;
    for (;;)
    {
        const auto got = process->read(buffer, patience);
        if (!got)
        {
            CHECK(got.error().code == ErrorCode::closed);
            break;
        }
        CHECK(got->stream == ProcessStream::standard_output);
        CHECK(got->size > 0);
        CHECK(got->size <= 4);
        text.append(reinterpret_cast<const char*>(buffer.data()), got->size);
        ++reads;
    }
    CHECK(without_returns(text) == "0123456789\n");
    CHECK(reads >= 3); // eleven bytes in four-byte reads
}

TEST_CASE("a read with no buffer is refused", "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }
    auto process = fixture.must_start({"wait"});

    const auto got = process->read(std::span<std::byte>{}, Duration::zero());
    REQUIRE_FALSE(got.has_value());
    CHECK(got.error().code == ErrorCode::invalid_argument);
}

TEST_CASE("a read gives up when its time is up and a poll does not wait", "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }
    auto process = fixture.must_start({"wait"}); // a program that writes nothing and does not end
    std::vector<std::byte> buffer(64);

    const Instant before = fixture.clock().now();
    const auto polled = process->read(buffer, Duration::zero());
    REQUIRE_FALSE(polled.has_value());
    CHECK(polled.error().code == ErrorCode::timeout);
    CHECK(fixture.clock().now() - before < 1s);

    const Instant start = fixture.clock().now();
    const auto waited = process->read(buffer, 150ms);
    REQUIRE_FALSE(waited.has_value());
    CHECK(waited.error().code == ErrorCode::timeout);
    const Duration took = fixture.clock().now() - start;
    CHECK(took >= 150ms);
    CHECK(took < 10s);
}

TEST_CASE("a wait gives up when its time is up and does not end the program", "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }
    auto process = fixture.must_start({"wait"});

    const auto polled = process->wait(Duration::zero());
    REQUIRE_FALSE(polled.has_value());
    CHECK(polled.error().code == ErrorCode::timeout);

    const Instant start = fixture.clock().now();
    const auto waited = process->wait(200ms);
    REQUIRE_FALSE(waited.has_value());
    CHECK(waited.error().code == ErrorCode::timeout);
    const Duration took = fixture.clock().now() - start;
    CHECK(took >= 200ms);
    CHECK(took < 10s);

    // It is still there: it can be ended now.
    REQUIRE(process->kill().has_value());
    CHECK(process->wait(patience).has_value());
}

TEST_CASE("a wait that is long enough sees the program end by itself", "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }
    auto process = fixture.must_start({"sleep", "300", "out", "late", "exit", "4"});

    const auto early = process->wait(Duration::zero());
    REQUIRE_FALSE(early.has_value());
    CHECK(early.error().code == ErrorCode::timeout);
    const auto ended = process->wait(patience);
    REQUIRE(ended.has_value());
    CHECK(*ended == ProcessExit{false, 4});
    CHECK(read_all(*process).out == "late\n");
}

TEST_CASE("a large output is read in full and never stops the program", "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }
    // More than any pipe holds, on both streams, from a program that does not wait for anyone to read it.
    constexpr std::size_t each = 1'000'000;
    auto process =
        fixture.must_start({"flood", "out", std::to_string(each), "flood", "err", std::to_string(each), "out", "end"});

    const Collected output = read_all(*process, 4096);
    CHECK(output.out.size() == each + 4);
    CHECK(output.err.size() == each);
    CHECK(output.out.ends_with("end\n"));
    CHECK(*process->wait(patience) == ProcessExit{false, 0});
}

TEST_CASE("a request to stop is handled by a program that handles it", "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }
    const int code = GENERATE(0, 1);
    CAPTURE(code);
    auto process = fixture.must_start({"on-stop", "stopping", std::to_string(code), "out", "ready", "wait"});

    Collected output;
    REQUIRE(said(*process, output, "ready"));
    REQUIRE(process->request_stop().has_value());
    const auto ended = process->wait(patience);
    REQUIRE(ended.has_value());
    CHECK(*ended == ProcessExit{false, code});
    // What it wrote when it was asked is read, and then the streams end.
    REQUIRE(said(*process, output, "stopping"));
    CHECK(without_returns(output.out) == "ready\nstopping\n");
}

TEST_CASE("a request to stop ends a program that does not handle it, and says so", "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }
    auto process = fixture.must_start({"out", "ready", "wait"});

    Collected output;
    REQUIRE(said(*process, output, "ready"));
    REQUIRE(process->request_stop().has_value());
    const auto ended = process->wait(patience);
    REQUIRE(ended.has_value());
    CHECK(ended->signalled);
    // SIGTERM on POSIX; on Windows the status of a program that was ended by Ctrl-Break it did not handle.
    CHECK((ended->code == process_stop_signal || ended->code == unhandled_break_status));
}

TEST_CASE("a program that ignores a request to stop goes on until it is ended", "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }
    auto process = fixture.must_start({"ignore-stop", "out", "ready", "wait"});

    Collected output;
    REQUIRE(said(*process, output, "ready"));
    REQUIRE(process->request_stop().has_value());
    const auto still = process->wait(500ms);
    REQUIRE_FALSE(still.has_value());
    CHECK(still.error().code == ErrorCode::timeout);

    REQUIRE(process->kill().has_value());
    const auto ended = process->wait(patience);
    REQUIRE(ended.has_value());
    CHECK(*ended == ProcessExit{true, process_kill_signal});
}

TEST_CASE("kill ends a program at once", "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }
    auto process = fixture.must_start({"on-stop", "never said", "0", "out", "ready", "wait"});

    Collected output;
    REQUIRE(said(*process, output, "ready"));
    REQUIRE(process->kill().has_value());
    const auto ended = process->wait(patience);
    REQUIRE(ended.has_value());
    // Not handled, not asked: ended.
    CHECK(*ended == ProcessExit{true, process_kill_signal});
    CHECK_FALSE(said(*process, output, "never said"));
}

TEST_CASE("a request to stop or a kill after the program has ended says closed", "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }
    auto process = fixture.must_start({"exit", "0"});
    REQUIRE(process->wait(patience).has_value());

    const auto asked = process->request_stop();
    REQUIRE_FALSE(asked.has_value());
    CHECK(asked.error().code == ErrorCode::closed);
    const auto killed = process->kill();
    REQUIRE_FALSE(killed.has_value());
    CHECK(killed.error().code == ErrorCode::closed);
}

TEST_CASE("a program that is not there is an error and not a crash", "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }

    ProcessSpec spec;
    const std::string missing = fixture.under().in_scratch("no-such-program");
    spec.program = missing;
    const auto started = fixture.processes().start(spec);
    REQUIRE_FALSE(started.has_value());
    CHECK(started.error().code == ErrorCode::not_found);
}

TEST_CASE("a program or an argument that breaks the rules is refused", "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }

    const auto refused =
        [&](std::string_view program, std::vector<std::string_view> arguments = {}, std::string_view directory = {})
    {
        ProcessSpec spec;
        spec.program = program;
        spec.arguments = arguments;
        spec.working_directory = directory;
        const auto started = fixture.processes().start(spec);
        REQUIRE_FALSE(started.has_value());
        CHECK(started.error().code == ErrorCode::invalid_argument);
    };

    const std::string program = fixture.program();
    SECTION("no program")
    {
        refused("");
    }
    SECTION("a program that is not an absolute path")
    {
        refused("adl_process_child");
        refused("./adl_process_child");
        refused("tests/adl_process_child");
    }
    SECTION("a backslash in a path")
    {
        refused("C:\\adl_process_child.exe");
        refused(program, {}, "dir\\sub");
    }
    SECTION("a NUL in a path or an argument")
    {
        refused(std::string_view("/with\0nul", 9));
        refused(program, {std::string_view("a\0b", 3)});
    }
    SECTION("an argument that is not UTF-8")
    {
        refused(program, {"\xff\xfe"});
        refused(program, {"\xC0\x80"}); // an overlong NUL
        refused(program, {"\xED\xA0\x80"});
        refused(program, {"\xF0\x9F\x98`"}); // a four-byte start cut after three bytes // a surrogate
        refused(program, {"cut short \xE6\x97"});
    }
    SECTION("a working directory that is not a path")
    {
        refused(program, {}, "a\\b");
    }
}

TEST_CASE("arguments that are too long together are refused", "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }

    // Twenty megabytes: more than any system lets one program be given.
    const std::string big(100'000, 'x');
    const std::vector<std::string_view> arguments(200, big);
    ProcessSpec spec;
    spec.program = fixture.program();
    spec.arguments = arguments;
    const auto started = fixture.processes().start(spec);
    REQUIRE_FALSE(started.has_value());
    CHECK(started.error().code == ErrorCode::name_too_long);
}

TEST_CASE("the working directory is the one that was given", "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }
    const std::string directory = fixture.under().scratch();

    auto process = fixture.must_start({"cwd"}, directory);
    const Collected output = read_all(*process);
    REQUIRE(output.out.starts_with("cwd:"));
    const std::string printed = output.out.substr(4, output.out.size() - 5);
    CAPTURE(printed, directory);
    if (fixture.under().is_fake())
    {
        CHECK(printed == directory);
    }
    else
    {
        CHECK(same_directory(printed, directory));
    }
}

TEST_CASE("a working directory that is not there is an error", "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }

    const auto started = fixture.start({"exit", "0"}, fixture.under().in_scratch("no-such-directory"));
    REQUIRE_FALSE(started.has_value());
    CHECK(started.error().code == ErrorCode::not_found);
}

TEST_CASE("with no working directory the program starts where the caller is", "[platform][conformance][process]")
{
    Fixture fixture(HostKind::real); // the fake has no current directory of its own
    if (!fixture.usable())
    {
        return;
    }

    auto process = fixture.must_start({"cwd"});
    const Collected output = read_all(*process);
    REQUIRE(output.out.starts_with("cwd:"));
    CHECK(same_directory(output.out.substr(4, output.out.size() - 5), current_directory()));
}

TEST_CASE("the environment is the caller's own", "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }

    // A variable that every system sets, one that a test run may set (CMake gives this one to the tests), and one that
    // nobody sets: the program sees what this process sees.
    for (const char* name : {"PATH", "ADL_PROCESS_TEST_VALUE", "ADL_PROCESS_TEST_NOBODY_SETS_THIS"})
    {
        CAPTURE(name);
        auto process = fixture.must_start({"env", name});
        const Collected output = read_all(*process);
        CHECK(output.out == environment_text(name) + "\n");
    }
}

TEST_CASE("two programs run at once and are read apart", "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }
    auto first = fixture.must_start({"sleep", "200", "out", "first", "err", "first error"});
    auto second = fixture.must_start({"out", "second", "exit", "5"});

    const Collected from_second = read_all(*second);
    CHECK(from_second.out == "second\n");
    CHECK(from_second.err.empty());
    CHECK(*second->wait(patience) == ProcessExit{false, 5});
    const Collected from_first = read_all(*first);
    CHECK(from_first.out == "first\n");
    CHECK(from_first.err == "first error\n");
    CHECK(*first->wait(patience) == ProcessExit{false, 0});
    CHECK(first->id() != second->id());
}

TEST_CASE("destroying a Process ends a program that is running", "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }
    const std::string beat = fixture.under().in_scratch("heartbeat");

    {
        auto process = fixture.must_start({"heartbeat", beat});
        if (fixture.under().is_fake())
        {
            CHECK(fixture.under().fake_system().host().fake_processes().alive() == 1);
        }
        else
        {
            // Until the program has written its first beat it has not got far enough to be told from a dead one.
            const Instant give_up = fixture.clock().now() + patience;
            for (;;)
            {
                const auto info = fixture.under().host().files().stat(beat);
                if (info && info->size > 0)
                {
                    break;
                }
                REQUIRE(fixture.clock().now() < give_up);
                fixture.clock().sleep_for(20ms);
            }
        }
    } // the Process goes: the program goes with it

    if (fixture.under().is_fake())
    {
        auto& processes = fixture.under().fake_system().host().fake_processes();
        CHECK(processes.alive() == 0);
        CHECK(processes.ended_by_destruction() == 1);
        return;
    }
    // A program that is still running rewrites the file every 50 ms. Look twice, a good while apart.
    const auto beats = [&]
    {
        const auto info = fixture.under().host().files().stat(beat);
        REQUIRE(info.has_value());
        auto file = fixture.under().host().files().open_read(beat);
        REQUIRE(file.has_value());
        std::vector<std::byte> text(32);
        const auto got = (*file)->read_at(0, text);
        REQUIRE(got.has_value());
        return std::string(reinterpret_cast<const char*>(text.data()), *got);
    };
    fixture.clock().sleep_for(300ms);
    const std::string first = beats();
    fixture.clock().sleep_for(500ms);
    CHECK(beats() == first);
}

TEST_CASE("many programs can be started and dropped without running out of anything",
          "[platform][conformance][process]")
{
    const auto kind = GENERATE(HostKind::fake, HostKind::real);
    CAPTURE(kind);
    Fixture fixture(kind);
    if (!fixture.usable())
    {
        return;
    }

    // Each start makes three pipes: a leak of even a few descriptors a time stops this long before the end on a system
    // that allows 1024.
    for (int i = 0; i < 260; ++i)
    {
        auto process = fixture.start({"out", "x", "exit", std::to_string(i % 7)});
        REQUIRE(process.has_value());
        if (i % 4 == 0)
        {
            // Dropped while it may still be running, or after it has ended: both give the system back what it gave.
            continue;
        }
        const auto ended = (*process)->wait(patience);
        REQUIRE(ended.has_value());
        CHECK(*ended == ProcessExit{false, i % 7});
    }
}

namespace
{

// A request to stop that comes from another thread while this one waits in read(), which is a Stop button.
struct StopLater
{
    Process* process = nullptr;
    Clock* clock = nullptr;
    std::atomic<bool> sent{false};
    std::atomic<bool> ok{false};

    void run() noexcept
    {
        clock->sleep_for(200ms);
        ok.store(process->request_stop().has_value());
        sent.store(true);
    }
};

} // namespace

TEST_CASE("a request to stop from another thread reaches a program while this one reads",
          "[platform][conformance][process]")
{
    Fixture fixture(HostKind::real); // the fake runs a thread when it is joined, so it cannot show two at once
    if (!fixture.usable())
    {
        return;
    }
    auto process = fixture.must_start({"on-stop", "stopped", "1", "out", "ready", "wait"});

    Collected output;
    REQUIRE(said(*process, output, "ready"));
    StopLater later;
    later.process = process.get();
    later.clock = &fixture.clock();
    auto thread = spawn_member(fixture.under().host().threads(), ThreadSpec{"stop later"}, later);
    REQUIRE(thread.has_value());

    // This thread sits in a read with nothing to read until the other one asks.
    REQUIRE(said(*process, output, "stopped"));
    REQUIRE((*thread)->join().has_value());
    CHECK(later.sent.load());
    CHECK(later.ok.load());
    const auto ended = process->wait(patience);
    REQUIRE(ended.has_value());
    CHECK(*ended == ProcessExit{false, 1});
}
