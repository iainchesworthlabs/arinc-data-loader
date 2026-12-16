// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The language of the test child program (tests/process_child). The conformance tests of the platform's
// processes (tests/conformance/process_test.cpp) start the child with a script as its arguments, and run the same
// script on the fake platform's scripted child, so that the real host and the fake are held to one description.
// The steps run in order, each is a word and the arguments it takes:
//
//   out TEXT           write TEXT and a new line to standard output
//   err TEXT           the same to standard error
//   args ARG...        write each of the arguments that follow, one a line, as "<bytes>:<text>" (it ends the script)
//   cwd                write "cwd:" and the current directory as UTF-8 text
//   env NAME           write the value of the environment variable NAME, or "<unset>"
//   flood out|err N    write N bytes, in letters and no new line, to standard output or standard error
//   sleep MS           do nothing for MS milliseconds
//   wait               do nothing until the program is stopped or ended
//   exit N             end the program with the exit code N
//   on-stop TEXT N     when asked to stop (SIGTERM; Ctrl-Break on Windows), write TEXT and a new line to standard
//                      output and end with the exit code N. Until the step runs the program does not handle it.
//   ignore-stop        ignore the request to stop
//   heartbeat PATH     for ever, every 50 ms, write a counter to the file PATH (so a test can tell a program that runs
//                      from one that has gone)
//   supervise PROG ARG...  start PROG with the arguments that follow (it ends the script), wait for its first line
//                      of standard output, ask it to stop, wait for it, and write what happened (the launcher the
//                      no-console test runs without a console)
//
// A script that ends without `exit` ends with 0. The parse reads no system state.

#include <cstddef>
#include <cstdlib>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace adl::test::child
{

enum class Op
{
    out,
    err,
    args,
    cwd,
    env,
    flood,
    sleep,
    wait,
    exit,
    on_stop,
    ignore_stop,
    heartbeat,
    supervise,
};

struct Step
{
    Op op = Op::exit;
    std::string text;              // the text, the variable, or the program
    bool to_error = false;         // flood: standard error
    long number = 0;               // milliseconds, bytes or the exit code
    std::vector<std::string> rest; // args and supervise: what follows
};

[[nodiscard]] inline std::optional<long> parse_number(const std::string& text)
{
    if (text.empty() || text.size() > 12)
    {
        return std::nullopt;
    }
    char* end = nullptr;
    const long value = std::strtol(text.c_str(), &end, 10);
    if (end != text.c_str() + text.size())
    {
        return std::nullopt;
    }
    return value;
}

// The steps of a script, or nothing when the script is not one. `arguments` are the child's arguments after
// its own name.
[[nodiscard]] inline std::optional<std::vector<Step>> parse(std::span<const std::string> arguments)
{
    std::vector<Step> steps;
    std::size_t i = 0;
    const auto take = [&]() -> const std::string* { return i < arguments.size() ? &arguments[i++] : nullptr; };
    while (i < arguments.size())
    {
        const std::string& word = arguments[i++];
        Step step;
        if (word == "out" || word == "err")
        {
            const std::string* text = take();
            if (text == nullptr)
            {
                return std::nullopt;
            }
            step.op = word == "out" ? Op::out : Op::err;
            step.text = *text;
        }
        else if (word == "args" || word == "supervise")
        {
            step.op = word == "args" ? Op::args : Op::supervise;
            if (step.op == Op::supervise)
            {
                const std::string* program = take();
                if (program == nullptr)
                {
                    return std::nullopt;
                }
                step.text = *program;
            }
            step.rest.assign(arguments.begin() + static_cast<std::ptrdiff_t>(i), arguments.end());
            i = arguments.size();
        }
        else if (word == "cwd")
        {
            step.op = Op::cwd;
        }
        else if (word == "env")
        {
            const std::string* name = take();
            if (name == nullptr)
            {
                return std::nullopt;
            }
            step.op = Op::env;
            step.text = *name;
        }
        else if (word == "flood")
        {
            const std::string* stream = take();
            const std::string* count = take();
            if (stream == nullptr || count == nullptr || (*stream != "out" && *stream != "err"))
            {
                return std::nullopt;
            }
            const auto number = parse_number(*count);
            if (!number || *number < 0)
            {
                return std::nullopt;
            }
            step.op = Op::flood;
            step.to_error = *stream == "err";
            step.number = *number;
        }
        else if (word == "sleep" || word == "exit")
        {
            const std::string* count = take();
            const auto number = count == nullptr ? std::nullopt : parse_number(*count);
            if (!number)
            {
                return std::nullopt;
            }
            step.op = word == "sleep" ? Op::sleep : Op::exit;
            step.number = *number;
        }
        else if (word == "wait")
        {
            step.op = Op::wait;
        }
        else if (word == "on-stop")
        {
            const std::string* text = take();
            const std::string* code = take();
            const auto number = code == nullptr ? std::nullopt : parse_number(*code);
            if (text == nullptr || !number)
            {
                return std::nullopt;
            }
            step.op = Op::on_stop;
            step.text = *text;
            step.number = *number;
        }
        else if (word == "ignore-stop")
        {
            step.op = Op::ignore_stop;
        }
        else if (word == "heartbeat")
        {
            const std::string* path = take();
            if (path == nullptr)
            {
                return std::nullopt;
            }
            step.op = Op::heartbeat;
            step.text = *path;
        }
        else
        {
            return std::nullopt;
        }
        steps.push_back(std::move(step));
    }
    return steps;
}

// What `args` writes for one argument, which the fake's script writes the same way.
[[nodiscard]] inline std::string render_argument(const std::string& argument)
{
    return std::to_string(argument.size()) + ":" + argument + "\n";
}

} // namespace adl::test::child
