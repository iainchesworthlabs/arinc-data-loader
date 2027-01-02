// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// What the POSIX implementations share, and the few things on which the POSIX
// systems differ. The differences are functions declared here and defined once
// per operating system (linux/os_linux.cpp, macos/os_macos.cpp, and the
// unbuilt qnx/os_qnx.cpp), chosen by that platform's platform.cmake, so that
// the shared code has no #ifdef and asks nobody which system it is on.
//
// This header is internal to libs/platform: it includes OS headers.

#include "adl/platform/error.hpp"
#include "adl/platform/host.hpp"
#include "adl/platform/threads.hpp"
#include "adl/platform/time.hpp"

#include <pthread.h>

#include <cstddef>
#include <string>

namespace adl::platform::posix_os
{

// ---- per operating system -------------------------------------------------

[[nodiscard]] const char* host_name() noexcept;

// Whether this system has real-time scheduling worth the name, for
// HostInfo::real_time. A desktop is not: it can be late, and the loader's
// time-outs are written to tolerate that. An RTOS is.
[[nodiscard]] bool is_real_time() noexcept;

// A condition variable that waits on the monotonic clock, so that a wall-clock
// step (an NTP correction, someone setting the date) cannot make a time-out
// early or endless. Linux sets the clock on the condition's attributes; macOS
// has a relative wait instead. Returns 0 or an errno value.
[[nodiscard]] int init_condition(pthread_cond_t& condition) noexcept;

// Waits on `condition` (with `mutex` held) for at most `timeout`, which is
// positive and finite. Returns 0 when woken (possibly spuriously), ETIMEDOUT
// when the time ran out, or another errno value.
[[nodiscard]] int wait_condition(pthread_cond_t& condition, pthread_mutex_t& mutex, Duration timeout) noexcept;

// Gives a thread the scheduling the abstract level maps to; the thread calls it
// on itself before its entry function runs. Always called, for `normal` too,
// because a thread inherits its creator's policy and a runner at `high` must not
// start application threads at `high`. `applied` on success,
// `not_permitted` when the system refuses the process that scheduling, and
// `unsupported` otherwise.
[[nodiscard]] PriorityOutcome apply_priority(pthread_t thread, Priority level) noexcept;

// Names the calling thread for a debugger; the name is cut to what the system
// allows.
void name_current_thread(const char* name) noexcept;

// Makes what was written to `fd` durable (fsync on Linux; macOS needs
// F_FULLFSYNC for the disk to be asked, not just the driver). Returns 0 or an
// errno value.
[[nodiscard]] int flush_to_storage(int fd) noexcept;

// Makes a pipe whose two ends are close-on-exec from the start, so that a program started on another
// thread at the same moment cannot inherit them: pipe2(O_CLOEXEC) where the system has it, pipe and
// fcntl where it has not. `ends[0]` is for reading, `ends[1]` for writing. Returns 0 or an errno value.
// Only the systems that start programs need it (posix/process_posix.cpp).
[[nodiscard]] int make_pipe(int (&ends)[2]) noexcept;

// ---- shared -----------------------------------------------------------------

// The signed-in user's home directory: $HOME when it holds an absolute path, otherwise what the
// password database says. Empty when neither gives an absolute path. Defined in
// posix/locations_posix.cpp, which only the systems that have a signed-in user compile.
[[nodiscard]] std::string home_directory();

[[nodiscard]] ErrorCode map_errno(int error) noexcept;
[[nodiscard]] inline std::unexpected<Error> fail_errno(int error) noexcept
{
    return fail(map_errno(error), error);
}

// Milliseconds for poll(): rounded up so that a wait never ends early, capped at
// what an int holds, -1 for `forever`.
[[nodiscard]] int to_poll_milliseconds(Duration timeout) noexcept;

} // namespace adl::platform::posix_os

namespace adl::platform::posix
{

[[nodiscard]] std::unique_ptr<Clock> make_clock() noexcept;
[[nodiscard]] std::unique_ptr<MemoryProvider> make_memory() noexcept;
[[nodiscard]] std::unique_ptr<FileSystem> make_files() noexcept;
[[nodiscard]] std::unique_ptr<Threading> make_threading(Clock& clock) noexcept;
[[nodiscard]] std::unique_ptr<Network> make_network(Clock& clock) noexcept;
// Starts programs with fork and exec (posix/process_posix.cpp), or says `unsupported` where the system cannot
// (posix/process_unsupported.cpp); the platform's fragment names one of the two.
[[nodiscard]] std::unique_ptr<Processes> make_processes(Clock& clock) noexcept;

} // namespace adl::platform::posix
