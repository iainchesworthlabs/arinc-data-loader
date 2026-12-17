// SPDX-License-Identifier: GPL-3.0-or-later
// A program that stands in for a Pro tool in the runner's tests on the real host
// (tests/companion/runner_real_test.cpp). It is copied into a companion folder under the name of a tool, and it does
// what the file `script.txt` beside it says for the first argument it was started with (`--version`, `keep`, `audit`,
// `check` or `run`). It is a test tool only: it has no install rule.
//
// script.txt is a list of sections. A section starts with a line `[word]`, and the lines after it are its steps. A
// step is a word and, after a tab, its arguments (a tab separates every argument):
//
//   out TEXT          write TEXT and a new line to standard output
//   err TEXT          the same to standard error
//   report            write the event {"event":"report", ...}: the arguments it was started with, its working
//                     directory, the value of ADL_SETTINGS_DIR, what standard input held, and its own path
//   sleep MS          do nothing for MS milliseconds
//   wait              do nothing until it is asked to stop or ended
//   on-stop TEXT N    when asked to stop (SIGTERM; Ctrl-Break on Windows), write TEXT and a new line to standard
//                     output and end with the exit code N. Until the step runs the program does not handle it.
//   ignore-stop       ignore the request to stop
//   flood err N       write N bytes of letters, with a new line after every 100, to standard error
//   exit N            end with the exit code N (a script that ends without it ends with 0)

#include "adl/licence_platform/environment.hpp"
#include "adl/platform/arguments.hpp"
#include "adl/platform/paths.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace
{

using namespace std::chrono_literals;

// Ctrl-Break reaches the C run-time of Windows as signal 21; no other system numbers it so, and a program with no
// terminal never gets it there.
constexpr int break_signal_of_windows_runtime = 21;

std::atomic<int> stop_received{0};
bool stop_is_handled = false;
std::string stop_text;
int stop_code = 0;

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

void finish_if_stopped()
{
    if (stop_is_handled && stop_received.load() != 0)
    {
        write_to(stdout, stop_text + "\n");
        std::exit(stop_code);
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

std::string quote(const std::string& text)
{
    std::string out = "\"";
    for (const char c : text)
    {
        switch (c)
        {
        case '"':
            out += "\\\"";
            break;
        case '\\':
            out += "\\\\";
            break;
        case '\n':
            out += "\\n";
            break;
        case '\r':
            out += "\\r";
            break;
        case '\t':
            out += "\\t";
            break;
        default:
            out += c;
        }
    }
    return out + "\"";
}

struct Step
{
    std::string word;
    std::vector<std::string> arguments;
};

std::vector<std::string> split_tabs(const std::string& text)
{
    std::vector<std::string> parts;
    std::size_t at = 0;
    while (true)
    {
        const std::size_t tab = text.find('\t', at);
        parts.push_back(text.substr(at, tab == std::string::npos ? std::string::npos : tab - at));
        if (tab == std::string::npos)
        {
            return parts;
        }
        at = tab + 1;
    }
}

std::vector<Step> section_of(const std::filesystem::path& script, const std::string& name)
{
    std::ifstream in(script, std::ios::binary);
    std::vector<Step> steps;
    bool inside = false;
    std::string text;
    while (std::getline(in, text))
    {
        if (!text.empty() && text.back() == '\r')
        {
            text.pop_back();
        }
        if (!text.empty() && text.front() == '[')
        {
            inside = text == "[" + name + "]";
            continue;
        }
        if (!inside || text.empty())
        {
            continue;
        }
        std::vector<std::string> parts = split_tabs(text);
        Step step;
        step.word = parts.front();
        step.arguments.assign(parts.begin() + 1, parts.end());
        steps.push_back(std::move(step));
    }
    return steps;
}

std::string report(const std::vector<std::string>& arguments, const std::filesystem::path& self)
{
    std::string text = R"({"event":"report","args":[)";
    for (std::size_t i = 0; i < arguments.size(); ++i)
    {
        text += (i == 0 ? "" : ",") + quote(arguments[i]);
    }
    text += R"(],"cwd":)" + quote(adl::platform::to_platform_path(std::filesystem::current_path()));
    text += R"(,"settings_dir":)" +
            quote(adl::licence_platform::environment_variable("ADL_SETTINGS_DIR").value_or("<unset>"));
    // Standard input is closed: a read finds the end at once.
    const int first = std::getchar();
    text += std::string(R"(,"stdin":)") + (first == EOF ? "\"eof\"" : "\"data\"");
    text += R"(,"self":)" + quote(adl::platform::to_platform_path(self)) + "}";
    return text;
}

} // namespace

int main(int argc, char** argv)
{
    const std::vector<std::string> all = adl::platform::arguments(argc, argv);
    const std::vector<std::string> given(all.begin() + (all.empty() ? 0 : 1), all.end());
    const std::filesystem::path self = adl::platform::executable_path();
    const std::filesystem::path script = self.parent_path() / "script.txt";
    if (given.empty())
    {
        write_to(stderr, "fake_companion: no argument\n");
        return 64;
    }
    for (const Step& step : section_of(script, given.front()))
    {
        const auto argument = [&](std::size_t index)
        { return index < step.arguments.size() ? step.arguments[index] : ""; };
        if (step.word == "out")
        {
            write_to(stdout, argument(0) + "\n");
        }
        else if (step.word == "err")
        {
            write_to(stderr, argument(0) + "\n");
        }
        else if (step.word == "report")
        {
            write_to(stdout, report(given, self) + "\n");
        }
        else if (step.word == "sleep")
        {
            pause_for(std::chrono::milliseconds(std::atol(argument(0).c_str())));
        }
        else if (step.word == "wait")
        {
            for (;;)
            {
                pause_for(1s);
            }
        }
        else if (step.word == "on-stop")
        {
            stop_is_handled = true;
            stop_text = argument(0);
            stop_code = std::atoi(argument(1).c_str());
            install_stop_handler(&on_stop_signal);
        }
        else if (step.word == "ignore-stop")
        {
            install_stop_handler(SIG_IGN);
        }
        else if (step.word == "flood")
        {
            const long count = std::atol(argument(1).c_str());
            std::string chunk;
            for (long done = 0; done < count; ++done)
            {
                chunk += 'e';
                if (chunk.size() == 100 || done + 1 == count)
                {
                    chunk += '\n';
                    write_to(stderr, chunk);
                    chunk.clear();
                }
            }
        }
        else if (step.word == "exit")
        {
            return std::atoi(argument(0).c_str());
        }
    }
    return 0;
}
