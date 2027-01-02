// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The fake platform's programs. A test registers a program under a path, as a function from the arguments it was
// started with to a script: what the program writes, when, how it ends and what it does when asked to stop. The
// script runs on the fake clock (fake_world.hpp), so a child that "works for ten seconds" costs no real time and
// every run is the same. The Processes it makes follow the same contract as the real hosts' (interfaces/adl/
// platform/process.hpp, held to it by tests/conformance/process_test.cpp):
//   - a program that was never registered is `not_found`
//   - the streams end when the program ends, and what it wrote is read after wait() has returned
//   - a request to stop and a kill are `closed` once the program has ended
//   - destroying a Process whose program runs ends it (as kill() does)
//
//     FakeProcesses processes(world, files);
//     processes.add_program("/fake/tool", [](const FakeStart&) {
//         ChildScript script;
//         script.actions = {ChildAction::write_out("ready\n"), ChildAction::pause_forever()};
//         script.on_stop = StopBehaviour::handled;
//         script.stop_output = "bye\n";
//         return script;
//     });

#include "adl/platform/files.hpp"
#include "adl/platform/process.hpp"
#include "fake_world.hpp"

#include <cstddef>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace adl::fake
{

// One thing a scripted program does, in order.
struct ChildAction
{
    enum class Kind
    {
        write, // `text` to `stream`
        pause, // nothing for `length` of fake time, or for ever (platform::forever)
        exit,  // ends with `end`
    };

    Kind kind = Kind::exit;
    platform::ProcessStream stream = platform::ProcessStream::standard_output;
    std::string text;
    platform::Duration length{};
    platform::ProcessExit end{};

    [[nodiscard]] static ChildAction write_out(std::string text)
    {
        return {Kind::write, platform::ProcessStream::standard_output, std::move(text), {}, {}};
    }
    [[nodiscard]] static ChildAction write_err(std::string text)
    {
        return {Kind::write, platform::ProcessStream::standard_error, std::move(text), {}, {}};
    }
    [[nodiscard]] static ChildAction pause_for(platform::Duration length)
    {
        return {Kind::pause, platform::ProcessStream::standard_output, {}, length, {}};
    }
    [[nodiscard]] static ChildAction pause_forever()
    {
        return pause_for(platform::forever);
    }
    [[nodiscard]] static ChildAction exit_with(int code)
    {
        return {Kind::exit, platform::ProcessStream::standard_output, {}, {}, platform::ProcessExit{false, code}};
    }
};

// What a request to stop does to the program.
enum class StopBehaviour
{
    default_signal, // the system ends it at once: signalled, process_stop_signal
    handled,        // it writes `stop_output` to standard output and ends with `stop_code`
    ignored,        // nothing happens
};

struct ChildScript
{
    std::vector<ChildAction> actions; // a script that runs out of them ends with 0
    StopBehaviour on_stop = StopBehaviour::default_signal;
    std::string stop_output;
    int stop_code = 0;
};

// What the program was started with: the arguments after its name, and the directory it starts in (empty: the
// caller's own, which the fake does not have a name for).
struct FakeStart
{
    std::vector<std::string> arguments;
    std::string working_directory;
};

// A program, as the script it runs for a start. An error is the system's reason for not starting it.
using FakeProgram = std::function<platform::Result<ChildScript>(const FakeStart&)>;

class FakeProcesses final : public platform::Processes
{
public:
    // `files` is asked whether a working directory is there.
    FakeProcesses(FakeWorld& world, platform::FileSystem& files) noexcept : world_(world), files_(files) {}

    void add_program(std::string path, FakeProgram program)
    {
        programs_[std::move(path)] = std::move(program);
    }

    [[nodiscard]] platform::Result<platform::Owned<platform::Process>>
    start(const platform::ProcessSpec& spec) noexcept override;

    // For the assertions of a test.
    [[nodiscard]] std::size_t started() const noexcept
    {
        return started_;
    }
    // Processes that exist now (not yet destroyed).
    [[nodiscard]] std::size_t alive() const noexcept
    {
        return alive_;
    }
    // Processes that were destroyed while their program ran, so that the destroy ended them.
    [[nodiscard]] std::size_t ended_by_destruction() const noexcept
    {
        return ended_by_destruction_;
    }

private:
    friend class FakeProcess;

    FakeWorld& world_;
    platform::FileSystem& files_;
    std::map<std::string, FakeProgram> programs_;
    std::size_t started_ = 0;
    std::size_t alive_ = 0;
    std::size_t ended_by_destruction_ = 0;
};

} // namespace adl::fake
