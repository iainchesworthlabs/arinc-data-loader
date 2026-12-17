// SPDX-License-Identifier: GPL-3.0-or-later
// Starting programs on the POSIX systems that have fork (Linux, macOS, QNX): the program runs in a process
// group of its own, with its standard input at its end and its two output streams on pipes that the caller
// reads with a time-out. docs/platform-abstraction.md ("Area 5: processes") says why each choice was made.
//
// How a program is started. The parent makes the pipes and forks. The child does only what is safe between fork
// and exec in a program that has other threads (system calls, no allocation, no lock): it joins a group of its
// own, gives back the signals it inherited as ignored, puts the pipes on 0, 1 and 2, changes directory and
// executes the program. If any of that fails the child writes the errno to a fifth descriptor, a pipe that
// closes when the exec succeeds, and the parent reads it: so a program that is not there is an error of
// start() with the system's own reason, and the exit code 127 of a failed exec never reaches the caller.
//
// How the end of a program is seen. The parent never reaps it before the Process is destroyed: waitid with
// WNOWAIT reports that it ended and how, and leaves the zombie in place. So the number of the group (the
// program's own) stays reserved for as long as the object lives and a signal to the group cannot reach another
// group, whatever other threads do. The destructor ends what is left of the group and then reaps.

#include "adl/platform/process.hpp"
#include "detail/nothrow.hpp"
#include "detail/process_rules.hpp"
#include "posix/posix_os.hpp"

#include <sys/types.h>
#include <sys/wait.h>

#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <initializer_list>
#include <memory>
#include <utility>

namespace adl::platform::posix
{
namespace
{

using posix_os::fail_errno;
using namespace std::chrono_literals;

// Serialises the making of pipes and the fork, so that a program that another thread of this process starts at the
// same moment does not inherit the ends of this one's pipes (where there is no pipe2 the ends are not close-on-exec
// for the instant between pipe and fcntl).
pthread_mutex_t start_mutex = PTHREAD_MUTEX_INITIALIZER;

class Lock
{
public:
    explicit Lock(pthread_mutex_t& mutex) noexcept : mutex_(mutex)
    {
        ::pthread_mutex_lock(&mutex_);
    }
    Lock(const Lock&) = delete;
    Lock& operator=(const Lock&) = delete;
    ~Lock()
    {
        ::pthread_mutex_unlock(&mutex_);
    }

private:
    pthread_mutex_t& mutex_;
};

class Fd
{
public:
    Fd() noexcept = default;
    explicit Fd(int fd) noexcept : fd_(fd) {}
    Fd(const Fd&) = delete;
    Fd& operator=(const Fd&) = delete;
    Fd(Fd&& other) noexcept : fd_(other.release()) {}
    Fd& operator=(Fd&& other) noexcept
    {
        if (this != &other)
        {
            reset(other.release());
        }
        return *this;
    }
    ~Fd()
    {
        reset();
    }

    [[nodiscard]] int get() const noexcept
    {
        return fd_;
    }
    [[nodiscard]] bool valid() const noexcept
    {
        return fd_ >= 0;
    }
    [[nodiscard]] int release() noexcept
    {
        return std::exchange(fd_, -1);
    }
    void reset(int fd = -1) noexcept
    {
        if (fd_ >= 0)
        {
            ::close(fd_);
        }
        fd_ = fd;
    }

private:
    int fd_ = -1;
};

// A descriptor above 2, so that the child's dup2 onto 0, 1 and 2 cannot overwrite one that it still has to copy
// from (a program that was started with one of its own standard descriptors closed gets such a pipe).
[[nodiscard]] Result<Fd> lifted(Fd fd) noexcept
{
    if (fd.get() > 2)
    {
        return fd;
    }
    const int moved = ::fcntl(fd.get(), F_DUPFD_CLOEXEC, 3);
    if (moved < 0)
    {
        return fail_errno(errno);
    }
    return Fd(moved);
}

struct Pipe
{
    Fd reader;
    Fd writer;
};

[[nodiscard]] Result<Pipe> make_pipe_pair() noexcept
{
    int ends[2] = {-1, -1};
    if (const int error = posix_os::make_pipe(ends); error != 0)
    {
        return fail_errno(error);
    }
    Fd reader(ends[0]);
    Fd writer(ends[1]);
    auto moved_reader = lifted(std::move(reader));
    if (!moved_reader)
    {
        return std::unexpected(moved_reader.error());
    }
    auto moved_writer = lifted(std::move(writer));
    if (!moved_writer)
    {
        return std::unexpected(moved_writer.error());
    }
    return Pipe{std::move(*moved_reader), std::move(*moved_writer)};
}

void reap(pid_t pid) noexcept
{
    int status = 0;
    while (::waitpid(pid, &status, 0) < 0 && errno == EINTR)
    {
        continue;
    }
}

// Everything the child needs, prepared before the fork: it may not allocate afterwards.
struct ChildSetup
{
    int input = -1;
    int output = -1;
    int error_output = -1;
    int report = -1;
    const char* directory = nullptr;
    const char* program = nullptr;
    char* const* argv = nullptr;
};

// Runs in the child between fork and exec: only calls that are safe there.
[[noreturn]] void run_child(const ChildSetup& setup) noexcept
{
    ::setpgid(0, 0);

    // What the caller ignores or blocks must not be ignored or blocked in the program: a Stop that is a SIGTERM
    // has to be able to reach it, and a program that writes to a closed pipe has to get SIGPIPE.
    sigset_t none;
    sigemptyset(&none); // not ::sigemptyset: on macOS it is a macro
    ::pthread_sigmask(SIG_SETMASK, &none, nullptr);
    struct sigaction action;
    std::memset(&action, 0, sizeof action);
    action.sa_handler = SIG_DFL;
    sigemptyset(&action.sa_mask);
    for (const int number : {SIGPIPE, SIGINT, SIGTERM, SIGQUIT, SIGHUP, SIGCHLD})
    {
        ::sigaction(number, &action, nullptr);
    }

    int failure = 0;
    if (::dup2(setup.input, 0) < 0 || ::dup2(setup.output, 1) < 0 || ::dup2(setup.error_output, 2) < 0)
    {
        failure = errno;
    }
    else if (setup.directory != nullptr && ::chdir(setup.directory) != 0)
    {
        failure = errno;
    }
    else
    {
        ::execv(setup.program, setup.argv);
        failure = errno;
    }
    const ssize_t written = ::write(setup.report, &failure, sizeof failure);
    static_cast<void>(written);
    ::_exit(127);
}

class PosixProcess final : public Process
{
public:
    PosixProcess(Clock& clock, pid_t pid, Fd output, Fd error_output) noexcept
        : clock_(clock), pid_(pid), pipes_{std::move(output), std::move(error_output)}
    {
    }
    PosixProcess(const PosixProcess&) = delete;
    PosixProcess& operator=(const PosixProcess&) = delete;

    ~PosixProcess() override
    {
        // The group's number is the program's own, and the program, a zombie or not, has not been reaped, so the
        // number is still ours and nothing else can have it.
        ::kill(-pid_, SIGKILL);
        reap(pid_);
    }

    std::uint32_t id() const noexcept override
    {
        return static_cast<std::uint32_t>(pid_);
    }

    Result<ProcessOutput> read(std::span<std::byte> buffer, Duration timeout) noexcept override
    {
        if (buffer.empty())
        {
            return fail(ErrorCode::invalid_argument);
        }
        const Instant deadline = clock_.now() + timeout;
        for (;;)
        {
            std::array<pollfd, 2> wanted{};
            std::array<std::size_t, 2> which{};
            std::size_t count = 0;
            for (std::size_t turn = 0; turn < 2; ++turn)
            {
                const std::size_t i = (next_ + turn) % 2;
                if (pipes_[i].valid())
                {
                    wanted[count] = pollfd{pipes_[i].get(), POLLIN, 0};
                    which[count] = i;
                    ++count;
                }
            }
            if (count == 0)
            {
                return fail(ErrorCode::closed);
            }

            const Duration remaining =
                timeout == forever ? forever : std::max(deadline - clock_.now(), Duration::zero());
            const int ready =
                ::poll(wanted.data(), static_cast<nfds_t>(count), posix_os::to_poll_milliseconds(remaining));
            if (ready < 0)
            {
                if (errno == EINTR)
                {
                    continue;
                }
                return fail_errno(errno);
            }
            if (ready == 0)
            {
                if (timeout != forever && deadline - clock_.now() > Duration::zero())
                {
                    continue; // poll's whole milliseconds ended a little early
                }
                return fail(ErrorCode::timeout);
            }

            for (std::size_t k = 0; k < count; ++k)
            {
                if ((wanted[k].revents & (POLLIN | POLLHUP | POLLERR)) == 0)
                {
                    continue;
                }
                const std::size_t i = which[k];
                const ssize_t got = ::read(pipes_[i].get(), buffer.data(), buffer.size());
                if (got > 0)
                {
                    next_ = (i + 1) % 2;
                    return ProcessOutput{i == 0 ? ProcessStream::standard_output : ProcessStream::standard_error,
                                         static_cast<std::size_t>(got)};
                }
                if (got < 0 && (errno == EINTR || errno == EAGAIN))
                {
                    continue;
                }
                pipes_[i].reset(); // end of the stream, or a stream that cannot be read any more
            }
        }
    }

    Result<void> request_stop() noexcept override
    {
        return send(SIGTERM);
    }

    Result<void> kill() noexcept override
    {
        return send(SIGKILL);
    }

    Result<ProcessExit> wait(Duration timeout) noexcept override
    {
        const Instant deadline = clock_.now() + timeout;
        Duration pause = 1ms;
        for (;;)
        {
            if (has_ended())
            {
                return outcome();
            }
            const Duration remaining = deadline - clock_.now();
            if (timeout <= Duration::zero() || remaining <= Duration::zero())
            {
                return fail(ErrorCode::timeout);
            }
            // There is no timed waitpid, so it is a poll that backs off to 10 ms: a wait that ends because the
            // program ended is late by at most that.
            clock_.sleep_for(std::min<Duration>(pause, remaining));
            pause = std::min<Duration>(pause * 2, 10ms);
        }
    }

private:
    [[nodiscard]] Result<void> send(int number) noexcept
    {
        if (has_ended())
        {
            return fail(ErrorCode::closed);
        }
        if (::kill(-pid_, number) != 0)
        {
            return errno == ESRCH ? fail(ErrorCode::closed) : fail_errno(errno);
        }
        return {};
    }

    // Looks at the program without reaping it (waitid with WNOWAIT) and keeps what it finds. True once it ended.
    [[nodiscard]] bool has_ended() noexcept
    {
        Lock lock(state_);
        if (ended_)
        {
            return true;
        }
        siginfo_t info;
        std::memset(&info, 0, sizeof info);
        if (::waitid(P_PID, static_cast<id_t>(pid_), &info, WEXITED | WNOHANG | WNOWAIT) != 0)
        {
            if (errno == EINTR)
            {
                return false;
            }
            // Something else took the program's end (a SIGCHLD that is ignored in this process): it is over,
            // and how it ended is not known.
            ended_ = true;
            status_lost_ = true;
            return true;
        }
        if (info.si_pid == 0)
        {
            return false;
        }
        ended_ = true;
        exit_ = ProcessExit{info.si_code != CLD_EXITED, static_cast<int>(info.si_status)};
        return true;
    }

    [[nodiscard]] Result<ProcessExit> outcome() const noexcept
    {
        if (status_lost_)
        {
            return fail_errno(ECHILD);
        }
        return exit_;
    }

    Clock& clock_;
    pid_t pid_;
    std::array<Fd, 2> pipes_;
    std::size_t next_ = 0; // the stream to look at first, so that neither starves the other

    pthread_mutex_t state_ = PTHREAD_MUTEX_INITIALIZER;
    bool ended_ = false;
    bool status_lost_ = false;
    ProcessExit exit_{};
};

class PosixProcesses final : public Processes
{
public:
    explicit PosixProcesses(Clock& clock) noexcept : clock_(clock) {}

    Result<Owned<Process>> start(const ProcessSpec& spec) noexcept override
    {
        if (auto ok = detail::check_process_spec(spec); !ok)
        {
            return std::unexpected(ok.error());
        }
        if (!detail::is_absolute_posix_path(spec.program))
        {
            return fail(ErrorCode::invalid_argument);
        }

        // The text of the program, the arguments and the directory, as C strings in one block, and the pointers.
        std::size_t bytes = spec.program.size() + 1 + spec.working_directory.size() + 1;
        for (const std::string_view argument : spec.arguments)
        {
            bytes += argument.size() + 1;
        }
        const std::size_t pointers = spec.arguments.size() + 2; // the program's name, the arguments, the null
        std::unique_ptr<char[]> text(new (std::nothrow) char[bytes]);
        std::unique_ptr<char*[]> argv(new (std::nothrow) char*[pointers]);
        if (!text || !argv)
        {
            return fail(ErrorCode::resource_exhausted);
        }
        std::size_t used = 0;
        const auto put = [&text, &used](std::string_view piece)
        {
            char* const at = text.get() + used;
            std::memcpy(at, piece.data(), piece.size());
            at[piece.size()] = '\0';
            used += piece.size() + 1;
            return at;
        };
        argv[0] = put(spec.program);
        for (std::size_t i = 0; i < spec.arguments.size(); ++i)
        {
            argv[i + 1] = put(spec.arguments[i]);
        }
        argv[pointers - 1] = nullptr;
        const char* const directory = spec.working_directory.empty() ? nullptr : put(spec.working_directory);

        pid_t pid = -1;
        Pipe output;
        Pipe error_output;
        Pipe report;
        {
            Lock lock(start_mutex);
            auto made_output = make_pipe_pair();
            if (!made_output)
            {
                return std::unexpected(made_output.error());
            }
            output = std::move(*made_output);
            auto made_error = make_pipe_pair();
            if (!made_error)
            {
                return std::unexpected(made_error.error());
            }
            error_output = std::move(*made_error);
            auto made_report = make_pipe_pair();
            if (!made_report)
            {
                return std::unexpected(made_report.error());
            }
            report = std::move(*made_report);
            const int null_device = ::open("/dev/null", O_RDONLY | O_CLOEXEC);
            if (null_device < 0)
            {
                return fail_errno(errno);
            }
            auto input = lifted(Fd(null_device));
            if (!input)
            {
                return std::unexpected(input.error());
            }

            ChildSetup setup;
            setup.input = input->get();
            setup.output = output.writer.get();
            setup.error_output = error_output.writer.get();
            setup.report = report.writer.get();
            setup.directory = directory;
            setup.program = argv[0];
            setup.argv = argv.get();
            pid = ::fork();
            if (pid < 0)
            {
                return fail_errno(errno);
            }
            if (pid == 0)
            {
                run_child(setup);
            }
            // The program's group exists before this returns, whichever of the two got there first.
            ::setpgid(pid, pid);
        }

        // The ends that belong to the child, so that the streams end when it does, and the report's.
        output.writer.reset();
        error_output.writer.reset();
        report.writer.reset();

        int failure = 0;
        ssize_t got = 0;
        do
        {
            got = ::read(report.reader.get(), &failure, sizeof failure);
        } while (got < 0 && errno == EINTR);
        if (got != 0)
        {
            // The exec did not happen (the report says why), or the report could not be read.
            const int error = got == static_cast<ssize_t>(sizeof failure) ? failure : (got < 0 ? errno : EIO);
            ::kill(pid, SIGKILL);
            reap(pid);
            return fail_errno(error);
        }

        Owned<Process> process = make_owned_nothrow<Process, PosixProcess>(clock_, pid, std::move(output.reader),
                                                                           std::move(error_output.reader));
        if (!process)
        {
            ::kill(-pid, SIGKILL);
            reap(pid);
            return fail(ErrorCode::resource_exhausted);
        }
        return process;
    }

private:
    Clock& clock_;
};

} // namespace

std::unique_ptr<Processes> make_processes(Clock& clock) noexcept
{
    return detail::make_unique_nothrow<PosixProcesses>(clock);
}

} // namespace adl::platform::posix
