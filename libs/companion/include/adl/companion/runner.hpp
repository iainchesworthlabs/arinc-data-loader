// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Starting a companion's program and reading what it does (docs/plan/companion-seam.md, sections 5.3 and 6).
//
// `Runner::run` is one call of a role, from the check to the end of the program, on the thread that calls it. The
// window calls it from a worker thread and never waits for a companion on the thread that draws. What happens, in
// order:
//
//   1. Steps 1 to 6 of the check run again over the companion's folder, so that an earlier answer is no reason
//      to start. The tool must still fill the role.
//   2. The first time a tool is asked for, `<tool> --version` runs, and its line `<name> <version> events <n>`
//      is compared with the manifest's name and with the events number this window knows. The answer is kept
//      until the runner is gone.
//   3. The program's own file is hashed once more, just before each start.
//   4. The program starts with a fixed list of arguments (commands.hpp), its path the manifest's `file` joined to
//      the companion's folder (never found on the PATH), the window's environment unchanged, standard input
//      closed, and a working directory that is a fresh folder made for the call and removed afterwards.
//   5. Standard output and standard error are read as they come. With `--json` every standard output line must be
//      an event; the contract of events.hpp is checked, and the exit code is compared with `finished`.
//
// One call at a time: a call made while another runs is refused with `CallResult::busy`. `stop` may be called from
// any thread: the first call asks the program to stop (as Ctrl-C does at a terminal) and the second ends it.
//
// The runner decides nothing about a licence. A tool that finds none ends with exit code 5 and one sentence, which
// is in the report as the tool wrote it.

#include "adl/companion/commands.hpp"
#include "adl/companion/events.hpp"
#include "adl/companion/lines.hpp"
#include "adl/companion/roles.hpp"
#include "adl/companion/search.hpp"
#include "adl/platform/files.hpp"
#include "adl/platform/process.hpp"
#include "adl/platform/time.hpp"

#include <atomic>
#include <chrono>
#include <cstddef>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace adl::companion
{

// What the user asked of a role.
using Call = std::variant<KeepRecord, AuditRecord, RunPlan>;

[[nodiscard]] constexpr Role role_of(const Call& call) noexcept
{
    switch (call.index())
    {
    case 0:
        return Role::keep_record;
    case 1:
        return Role::audit_record;
    default:
        return Role::run_plan;
    }
}

struct Settings
{
    // The keys this window trusts (`signed_file::product_trust_list()` in a customer's window).
    std::vector<licence::signed_file::TrustedKey> keys;
    // `windows-x64`, `linux-x64` or `macos-arm64` (system.hpp).
    std::string system;
    // A folder that exists, in which each call makes a working folder of its own.
    std::string work_root;
    // How long `<tool> --version` may take.
    std::chrono::milliseconds version_timeout{15'000};
    // How long a program may stay alive after it has closed its output, before it is ended.
    std::chrono::milliseconds exit_timeout{30'000};
};

enum class Phase
{
    checking_files,
    asking_version,
    checking_plan,
    running,
};

enum class CallResult
{
    ran,             // the program ran to its end: see `exit` and `meaning`
    busy,            // another call is running
    refused,         // the request could not be made into a command line: a fault of the caller (`detail`)
    check_failed,    // a check of 5.3 failed, or the events number is newer: `failure`
    start_failed,    // the program could not be started, or the working folder could not be made: `start_error`
    contract_broken, // the tool did not do what its contract says (`detail`)
    stopped,         // the user asked it to stop and it did not end with the answer its contract gives
};

// What a caller may watch while a call runs. The functions are called on the thread of `run`.
class Observer
{
public:
    virtual ~Observer() = default;
    virtual void phase(Phase) {}
    // A line of standard output that is an event.
    virtual void event(const Event&) {}
    // A line of text: any line of standard error, and a line of standard output that is not an event.
    virtual void text(platform::ProcessStream, std::string_view) {}
};

struct Report
{
    CallResult outcome = CallResult::ran;
    Role role = Role::keep_record;
    // The last phase that began.
    Phase phase = Phase::checking_files;
    std::optional<Failure> failure;
    std::optional<platform::Error> start_error;
    // A sentence in English for a person who looks into it: the contract that was broken, the working folder that
    // could not be made, the request that was refused. Never shown as the window's own words.
    std::string detail;

    // How the program that was last started ended.
    std::optional<platform::ProcessExit> exit;
    ExitMeaning meaning = ExitMeaning::good;
    bool stop_requested = false;
    bool killed = false;

    // `started` and `finished` of the last program, and its last events (at most `max_kept_lines`).
    std::optional<Event> started;
    std::optional<Event> finished;
    std::vector<Event> events;
    std::size_t events_dropped = 0;
    // The lines of standard output that are not events (a program that is not run with --json), the last ones.
    std::vector<std::string> text_lines;
    std::size_t text_lines_dropped = 0;
    // The first `max_kept_error_bytes` of standard error.
    std::string standard_error;
    bool standard_error_cut = false;

    // For `run_plan`: what `adl_rig check` said (both streams, in order) and how it ended. It is set once the
    // check has run, whether the plan was valid or not.
    std::optional<platform::ProcessExit> plan_check_exit;
    std::vector<std::string> plan_check_lines;

    // The first line of standard error, which for exit codes 2 to 6 is the tool's own sentence. Empty if none.
    [[nodiscard]] std::string first_error_line() const;
    // The last `count` lines of standard error.
    [[nodiscard]] std::vector<std::string> last_error_lines(std::size_t count) const;
};

class Runner
{
public:
    Runner(platform::FileSystem& files, platform::Processes& processes, platform::Clock& clock, Settings settings);

    Runner(const Runner&) = delete;
    Runner& operator=(const Runner&) = delete;

    // One call. Blocks the calling thread until the program has ended. `observer` may be null.
    [[nodiscard]] Report run(const Target& target, const Call& call, Observer* observer = nullptr);

    // From any thread: the first call during a run asks the program to stop, the second ends it. A call while
    // nothing runs does nothing.
    void stop() noexcept;

    [[nodiscard]] bool busy() const noexcept
    {
        return busy_.load();
    }

private:
    [[nodiscard]] Report run_checked(const Target& target, const Call& call, Observer* observer);
    // Step 7: `<tool> --version`, once for each tool. True when the answer is right; otherwise `report` says why.
    [[nodiscard]] bool ask_version(const Target& target, const licence::companion::Tool& tool,
                                   const licence::companion::FileEntry& file, const std::string& work_folder,
                                   Report& report, Observer* observer);

    platform::FileSystem& files_;
    platform::Processes& processes_;
    platform::Clock& clock_;
    Settings settings_;
    std::atomic<bool> busy_{false};
    std::atomic<int> stop_presses_{0};
    std::atomic<std::size_t> sequence_{0};
    // The answers of `--version` that held, by companion folder, tool and the file's SHA-512.
    std::mutex versions_mutex_;
    std::map<std::string, bool> versions_;
};

} // namespace adl::companion
