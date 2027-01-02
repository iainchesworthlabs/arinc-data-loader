// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Starting another program, reading what it writes, asking it to stop and ending it. It is what a window
// needs to run a companion program (docs/platform-abstraction.md, "Area 5: processes"): the program and a
// fixed list of arguments, the caller's own environment, a working directory, no input, and the two output
// streams on pipes that the caller reads with a time-out, so that it never waits for ever for a program
// that does not write.
//
// The program runs in a process group of its own. That is what makes "stop" possible without touching the
// caller: a group can be sent a request or ended as one, and what the program starts is in the group.
//   POSIX     setpgid(0, 0) in the child. A request to stop is SIGTERM to the group, ending it is SIGKILL.
//   Windows   CREATE_NEW_PROCESS_GROUP, inside a job object. A request to stop is Ctrl-Break to the group;
//             ending it terminates the job, and so every program in it.
// The program has to handle SIGTERM (POSIX) or Ctrl-Break (Windows) to stop by itself; a program that does not
// is ended by the request all the same, and its end says so (ProcessExit::signalled). Ctrl-C is not used: it
// is switched off for a group that was made with CREATE_NEW_PROCESS_GROUP.
//
// What is the same on every platform:
//   - `program` is an absolute path, UTF-8, with '/' as the separator (the rules of files.hpp). It is never
//     looked for on the search path. A program that is not there, or that cannot be run, is an error of
//     start(), not a crash and not an exit code.
//   - Each argument is passed whole, as UTF-8 text with nothing taken for a quote, a space or a wildcard: no
//     shell is involved. The program sees them in the order given, after its own name.
//   - The environment is the caller's own at the moment of the call, unchanged: nothing is added or removed.
//   - Standard input is at its end at once (the null device). A program that reads it gets no bytes.
//   - Standard output and standard error are pipes. The caller reads them with read().
//
// One thread at a time calls read(), and one at a time calls wait(). request_stop() and kill() may be called
// from any thread while another is in read() or wait(): a Stop button does exactly that. Destroying the
// Process must not be concurrent with any of them.
//
// Destroying a Process whose program is still running ENDS it, and everything in its group: the same as
// kill(), then the wait that reaps it. So no program is left running that nobody holds, and no zombie
// and no handle is left behind. Callers that mean to let a program go on cannot, by design.
//
// A platform that has no processes (an RTOS; INTEGRITY-178B) returns `unsupported` from start(). See
// unsupported_processes.hpp. Nothing here allocates on the caller's behalf except the Owned<Process>.

#include "adl/platform/error.hpp"
#include "adl/platform/owned.hpp"
#include "adl/platform/time.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace adl::platform
{

// The program to start. The views need to be valid only for the call.
struct ProcessSpec
{
    // Absolute path of an executable file: '/' separators, not empty, no NUL and no backslash. On Windows a
    // drive path ("C:/dir/tool.exe") or a UNC path ("//server/share/tool.exe"); elsewhere it starts with '/'.
    std::string_view program;
    // The arguments after the program's name, each UTF-8 text without NUL (an empty one is an empty argument).
    std::span<const std::string_view> arguments{};
    // The directory the program starts in. Empty: the caller's own current directory. Otherwise a path by the
    // rules of files.hpp; it has to exist.
    std::string_view working_directory{};
};

enum class ProcessStream : std::uint8_t
{
    standard_output,
    standard_error,
};

// What read() brought: `size` bytes, at the start of the caller's buffer, from `stream`. Never 0.
struct ProcessOutput
{
    ProcessStream stream = ProcessStream::standard_output;
    std::size_t size = 0;
};

// What ended a program.
//   signalled == false   it ended by itself; `code` is its exit code (0 to 255 on POSIX, any 32-bit value
//                        read as an int on Windows).
//   signalled == true    the system ended it. `code` is the signal number on POSIX (15 for SIGTERM that the
//                        program did not handle). On Windows it is the status the system gave (an NTSTATUS such
//                        as 0xC000013A, the end of a program that does not handle Ctrl-Break, as an int), and
//                        process_kill_signal when kill() ended it.
struct ProcessExit
{
    bool signalled = false;
    int code = 0;

    friend constexpr bool operator==(const ProcessExit&, const ProcessExit&) noexcept = default;
};

// What a program that was ended by kill() reports as ProcessExit::code, on every platform (it is SIGKILL on
// POSIX), and the signal that request_stop() sends there.
inline constexpr int process_kill_signal = 9;
inline constexpr int process_stop_signal = 15;

class Process
{
public:
    // Ends the program and its group if they are still running, waits for that, and releases everything.
    virtual ~Process() = default;

    // The system's number of the program, for a log line. Never branch on it.
    [[nodiscard]] virtual std::uint32_t id() const noexcept = 0;

    // Waits up to `timeout` for the program to write, and copies what is there into `buffer`, from one stream
    // only, up to buffer.size() bytes (so the size of the buffer is the limit of one call). Whatever is
    // there is returned at once: a call does not wait to fill the buffer. When both streams have something, they
    // are served in turn. `Duration::zero()` polls.
    //   timeout           nothing arrived in time. Not a fault.
    //   closed            both streams have ended (the program and everything that held them has closed
    //                     them) and everything was read. Output that the program wrote before it ended is
    //                     still read after wait() returned.
    //   invalid_argument  an empty buffer.
    // A program that has ended but whose output a program it started still holds open does not end the streams
    // until that program does: use wait() to learn that the program ended.
    [[nodiscard]] virtual Result<ProcessOutput> read(std::span<std::byte> buffer, Duration timeout) noexcept = 0;

    // Asks the program to stop, as a person does at a terminal: SIGTERM to its group, Ctrl-Break to its group.
    // Returns when the request was sent, not when the program stopped: use wait(). `closed` if the program
    // has already ended. Anything else is the system's reason that the request could not be sent.
    [[nodiscard]] virtual Result<void> request_stop() noexcept = 0;

    // Ends the program, and what it started that is still in its group, at once and without being asked: SIGKILL,
    // TerminateJobObject. It cannot be handled. Returns when it was sent; wait() for the end. `closed` if the
    // program has already ended.
    [[nodiscard]] virtual Result<void> kill() noexcept = 0;

    // Waits up to `timeout` for the program itself to end (not for the programs it started), and says how it
    // ended. `timeout` if it is still running; `Duration::zero()` asks. Once it has ended every call returns
    // the same answer.
    [[nodiscard]] virtual Result<ProcessExit> wait(Duration timeout) noexcept = 0;
};

class Processes
{
public:
    virtual ~Processes() = default;

    // The program is running when this returns. Errors:
    //   invalid_argument    a path that is not absolute, or breaks the rules of files.hpp; text that is not
    //                       UTF-8, or has a NUL
    //   not_found           the program, or the working directory, is not there
    //   permission_denied   not allowed to run it, or to enter the directory
    //   name_too_long       the arguments, together, are longer than the system allows
    //   resource_exhausted  no more processes, pipes or memory
    //   unsupported         this platform has no processes
    [[nodiscard]] virtual Result<Owned<Process>> start(const ProcessSpec& spec) noexcept = 0;
};

} // namespace adl::platform
