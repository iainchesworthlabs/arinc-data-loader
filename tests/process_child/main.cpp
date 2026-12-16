// SPDX-License-Identifier: GPL-3.0-or-later
// The program that the platform's process tests start (tests/conformance/process_test.cpp). It does what its
// arguments say, in the language of tests/support/child_script.hpp: it writes to both streams, reports what it was
// given, ends with a chosen code, waits until it is asked to stop, and handles or ignores the request. It is a test
// tool only; it is never installed.
//
// It is also the caller that has no console, when the no-console test starts it detached (test_no_console.py): its
// `supervise` step starts another copy through the platform's Processes, asks it to stop, and reports.

#include "adl/licence_platform/environment.hpp"
#include "adl/platform/arguments.hpp"
#include "adl/platform/host.hpp"
#include "adl/platform/paths.hpp"
#include "child_script.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <span>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace
{

using namespace adl::test::child;
using namespace std::chrono_literals;

// What the request to stop is, on the systems where there is one signal for it: SIGTERM. Windows delivers Ctrl-Break to
// the C run-time as signal 21 (SIGBREAK, which only that run-time names). Every other system numbers 21 as a
// job-control signal that a program with no terminal never gets, so the handler is installed under both numbers.
constexpr int break_signal_of_windows_runtime = 21;

std::atomic<int> stop_received{0};
bool stop_is_handled = false;
std::string stop_text;
long stop_code = 0;

void on_stop_signal(int number)
{
    stop_received.store(number);
}

void install_stop_handler(void (*handler)(int))
{
    std::signal(SIGTERM, handler);
    std::signal(SIGINT, handler);
    std::signal(break_signal_of_windows_runtime, handler);
}

void write_to(std::FILE* stream, const std::string& text)
{
    std::fwrite(text.data(), 1, text.size(), stream);
    std::fflush(stream);
}

// Ends the program the way a handled request to stop does, if one has come. Never returns when it has.
void finish_if_stopped()
{
    if (stop_is_handled && stop_received.load() != 0)
    {
        write_to(stdout, stop_text + "\n");
        std::exit(static_cast<int>(stop_code));
    }
}

void pause_for(std::chrono::milliseconds length)
{
    const auto end = std::chrono::steady_clock::now() + length;
    while (std::chrono::steady_clock::now() < end)
    {
        finish_if_stopped();
        std::this_thread::sleep_for(10ms);
    }
    finish_if_stopped();
}

// Starts `program` and asks it to stop once it has said its first line; reports how it ended. The caller that has
// no console is this program.
int supervise(const std::string& program, const std::vector<std::string>& arguments)
{
    using namespace adl::platform;
    auto host = make_host();
    if (!host)
    {
        write_to(stdout, "supervise: no host\n");
        return 90;
    }
    std::vector<std::string_view> views(arguments.begin(), arguments.end());
    ProcessSpec spec;
    spec.program = program;
    spec.arguments = views;
    auto started = (*host)->processes().start(spec);
    if (!started)
    {
        write_to(stdout, std::string("supervise: start failed: ") + to_string(started.error().code) + "\n");
        return 91;
    }
    Process& process = **started;

    std::string said;
    std::array<std::byte, 512> buffer{};
    while (said.find('\n') == std::string::npos)
    {
        auto got = process.read(buffer, std::chrono::seconds(20));
        if (!got)
        {
            write_to(stdout, std::string("supervise: read failed: ") + to_string(got.error().code) + "\n");
            return 92;
        }
        said.append(reinterpret_cast<const char*>(buffer.data()), got->size);
    }
    auto stopped = process.request_stop();
    write_to(stdout, std::string("request_stop: ") + (stopped ? "ok" : to_string(stopped.error().code)) + "\n");
    auto ended = process.wait(std::chrono::seconds(20));
    if (!ended)
    {
        write_to(stdout, std::string("wait: ") + to_string(ended.error().code) + "\n");
        return 93;
    }
    std::string rest;
    for (;;)
    {
        auto got = process.read(buffer, std::chrono::seconds(2));
        if (!got)
        {
            break;
        }
        rest.append(reinterpret_cast<const char*>(buffer.data()), got->size);
    }
    write_to(stdout, std::string("exit: signalled=") + (ended->signalled ? "1" : "0") +
                         " code=" + std::to_string(ended->code) + "\n");
    // The other program's run-time may have written a carriage return; this one's adds its own.
    std::string output = said + rest;
    std::erase(output, '\r');
    write_to(stdout, "output: " + output);
    return 0;
}

} // namespace

int main(int argc, char** argv)
{
    const std::vector<std::string> all = adl::platform::arguments(argc, argv);
    const std::span<const std::string> given = std::span<const std::string>(all).subspan(all.empty() ? 0 : 1);
    const auto steps = parse(given);
    if (!steps)
    {
        write_to(stderr, "adl_process_child: not a script\n");
        return 64;
    }

    for (const Step& step : *steps)
    {
        switch (step.op)
        {
        case Op::out:
            write_to(stdout, step.text + "\n");
            break;
        case Op::err:
            write_to(stderr, step.text + "\n");
            break;
        case Op::args:
            for (const std::string& argument : step.rest)
            {
                write_to(stdout, render_argument(argument));
            }
            break;
        case Op::cwd:
            write_to(stdout, "cwd:" + adl::platform::to_platform_path(std::filesystem::current_path()) + "\n");
            break;
        case Op::env:
        {
            write_to(stdout, adl::licence_platform::environment_variable(step.text).value_or("<unset>") + "\n");
            break;
        }
        case Op::flood:
        {
            std::string chunk(4096, 'a');
            for (long left = step.number; left > 0;)
            {
                const auto count = static_cast<std::size_t>(std::min<long>(left, static_cast<long>(chunk.size())));
                std::fwrite(chunk.data(), 1, count, step.to_error ? stderr : stdout);
                left -= static_cast<long>(count);
            }
            std::fflush(step.to_error ? stderr : stdout);
            break;
        }
        case Op::sleep:
            pause_for(std::chrono::milliseconds(step.number));
            break;
        case Op::wait:
            for (;;)
            {
                pause_for(1s);
            }
        case Op::exit:
            return static_cast<int>(step.number);
        case Op::on_stop:
            stop_is_handled = true;
            stop_text = step.text;
            stop_code = step.number;
            install_stop_handler(&on_stop_signal);
            break;
        case Op::ignore_stop:
            install_stop_handler(SIG_IGN);
            break;
        case Op::heartbeat:
            for (unsigned long beat = 1;; ++beat)
            {
                {
                    std::ofstream file(adl::platform::path_from_utf8(step.text), std::ios::binary | std::ios::trunc);
                    file << beat << "\n";
                }
                pause_for(50ms);
            }
        case Op::supervise:
            return supervise(step.text, step.rest);
        }
    }
    return 0;
}
