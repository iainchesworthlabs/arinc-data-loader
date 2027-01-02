// SPDX-License-Identifier: GPL-3.0-or-later
// Starting programs on Windows (interfaces/adl/platform/process.hpp, docs/platform-abstraction.md "Area 5:
// processes"). The program is created suspended, in a new process group (CREATE_NEW_PROCESS_GROUP) and inside a
// job object that ends everything in it when the job is closed, and then resumed. Its standard input is the null
// device, and its standard output and error are named pipes whose read ends are overlapped, so that a read can wait
// for either of them with a time-out (an anonymous pipe cannot). Only the three handles that the program is to
// have are inherited (PROC_THREAD_ATTRIBUTE_HANDLE_LIST), so a program that another thread starts at the same
// moment does not get them.
//
// How a request to stop reaches the program. Ctrl-Break is sent to the program's group with
// GenerateConsoleCtrlEvent, and that works only between processes that share a console. A program that is started by
// a caller that has a console shares it (and a request is one call). A caller that has none, as a window has not,
// starts the program with CREATE_NO_WINDOW, which gives it a console of its own that has no window, and a request
// attaches the caller to that console for the length of the call, sends the event to the group, and detaches. The
// attach is a state of the whole process, so requests are serialised. Both ways were tried on Windows 11 and the
// result is in docs/platform-abstraction.md.

// The Windows SDK headers depend on their order, so clang-format leaves them as they are.
// clang-format off
#include <windows.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cwchar>
#include <memory>
#include <span>
#include <string_view>
#include <type_traits>
#include <utility>

#include "adl/platform/process.hpp"
#include "detail/command_line.hpp"
#include "detail/nothrow.hpp"
#include "detail/process_rules.hpp"
#include "windows/windows_services.hpp"
// clang-format on

namespace adl::platform::windows
{
namespace
{

// The exit status that TerminateJobObject gives the programs it ends: no program of its own chooses it, so it says
// that kill() did it, and it is reported as the signal that kill is on POSIX.
constexpr DWORD kill_status = 0xE0000009;
constexpr DWORD ntstatus_severity_mask = 0xC0000000;
constexpr std::size_t command_line_limit = 32766; // CreateProcess: 32767 units with the end
constexpr std::size_t pipe_chunk = 16384;

// Attaching to another program's console is a state of this whole process: one request at a time.
SRWLOCK console_lock = SRWLOCK_INIT;

class Handle
{
public:
    Handle() noexcept = default;
    explicit Handle(HANDLE handle) noexcept : handle_(handle) {}
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    Handle(Handle&& other) noexcept : handle_(other.release()) {}
    Handle& operator=(Handle&& other) noexcept
    {
        if (this != &other)
        {
            reset(other.release());
        }
        return *this;
    }
    ~Handle()
    {
        reset();
    }

    [[nodiscard]] HANDLE get() const noexcept
    {
        return handle_;
    }
    [[nodiscard]] bool valid() const noexcept
    {
        return handle_ != nullptr && handle_ != INVALID_HANDLE_VALUE;
    }
    [[nodiscard]] HANDLE release() noexcept
    {
        return std::exchange(handle_, nullptr);
    }
    void reset(HANDLE handle = nullptr) noexcept
    {
        if (valid())
        {
            ::CloseHandle(handle_);
        }
        handle_ = handle;
    }

private:
    HANDLE handle_ = nullptr;
};

// UTF-8 text as the wide, NUL-terminated text Windows wants, with '/' turned into '\'. Allocated without throwing.
class WideText
{
public:
    [[nodiscard]] static Result<WideText> from_utf8(std::string_view text) noexcept
    {
        if (text.size() > 32767)
        {
            return fail(ErrorCode::name_too_long);
        }
        WideText wide;
        const int size = static_cast<int>(text.size());
        const int length = ::MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), size, nullptr, 0);
        if (length <= 0)
        {
            return fail(ErrorCode::invalid_argument, static_cast<int>(::GetLastError()));
        }
        wide.units_.reset(new (std::nothrow) wchar_t[static_cast<std::size_t>(length) + 1]);
        if (!wide.units_)
        {
            return fail(ErrorCode::resource_exhausted);
        }
        if (::MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), size, wide.units_.get(), length) !=
            length)
        {
            return fail(ErrorCode::invalid_argument, static_cast<int>(::GetLastError()));
        }
        wide.units_[static_cast<std::size_t>(length)] = L'\0';
        for (int i = 0; i < length; ++i)
        {
            if (wide.units_[static_cast<std::size_t>(i)] == L'/')
            {
                wide.units_[static_cast<std::size_t>(i)] = L'\\';
            }
        }
        return wide;
    }

    [[nodiscard]] wchar_t* data() const noexcept
    {
        return units_.get();
    }

private:
    std::unique_ptr<wchar_t[]> units_;
};

struct PipeEnds
{
    Handle server; // ours: overlapped, for reading
    Handle client; // the program's: inheritable, for writing
};

// A named pipe whose server end is read with overlapped I/O. The name is unique to this call and the first instance
// is the only one, so nothing else can sit on it; only this computer's programs may connect.
[[nodiscard]] Result<PipeEnds> make_stream_pipe() noexcept
{
    static std::atomic<unsigned> counter{0};
    std::array<wchar_t, 128> name{};
    std::swprintf(name.data(), name.size(), L"\\\\.\\pipe\\adl-process-%lu-%u-%llu", ::GetCurrentProcessId(),
                  counter.fetch_add(1), static_cast<unsigned long long>(::GetTickCount64()));

    PipeEnds ends;
    ends.server.reset(::CreateNamedPipeW(
        name.data(), PIPE_ACCESS_INBOUND | FILE_FLAG_OVERLAPPED | FILE_FLAG_FIRST_PIPE_INSTANCE,
        PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS, 1, 4096, 65536, 0, nullptr));
    if (!ends.server.valid())
    {
        return fail_win32(::GetLastError());
    }
    SECURITY_ATTRIBUTES inheritable{};
    inheritable.nLength = sizeof inheritable;
    inheritable.bInheritHandle = TRUE;
    ends.client.reset(
        ::CreateFileW(name.data(), GENERIC_WRITE, 0, &inheritable, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
    if (!ends.client.valid())
    {
        return fail_win32(::GetLastError());
    }
    return ends;
}

// What the program wrote to one stream and the caller has not read yet, and the read that is waiting for more.
class StreamPipe
{
public:
    StreamPipe() = default;
    StreamPipe(const StreamPipe&) = delete;
    StreamPipe& operator=(const StreamPipe&) = delete;
    ~StreamPipe()
    {
        close();
    }

    void adopt(Handle pipe, Handle event) noexcept
    {
        pipe_ = std::move(pipe);
        event_ = std::move(event);
    }

    [[nodiscard]] bool ended() const noexcept
    {
        return ended_;
    }
    [[nodiscard]] bool pending() const noexcept
    {
        return pending_;
    }
    [[nodiscard]] HANDLE event() const noexcept
    {
        return event_.get();
    }
    [[nodiscard]] std::size_t available() const noexcept
    {
        return filled_ - taken_;
    }

    // Takes up to out.size() of what is there.
    [[nodiscard]] std::size_t take(std::span<std::byte> out) noexcept
    {
        const std::size_t count = std::min(out.size(), available());
        std::copy_n(buffer_.begin() + static_cast<std::ptrdiff_t>(taken_), count, out.begin());
        taken_ += count;
        return count;
    }

    // Brings the pipe up to date: collects a read that finished, and starts one when the buffer is empty and none is
    // running. On return there is something to take, or a read is pending, or the stream has ended.
    [[nodiscard]] Result<void> refresh() noexcept
    {
        for (;;)
        {
            if (ended_ || available() > 0)
            {
                return {};
            }
            if (pending_)
            {
                DWORD got = 0;
                if (::GetOverlappedResult(pipe_.get(), &overlapped_, &got, FALSE))
                {
                    pending_ = false;
                    filled_ = got;
                    taken_ = 0;
                    continue; // got == 0 asks again
                }
                const DWORD error = ::GetLastError();
                if (error == ERROR_IO_INCOMPLETE)
                {
                    return {};
                }
                pending_ = false;
                if (error == ERROR_BROKEN_PIPE || error == ERROR_PIPE_NOT_CONNECTED)
                {
                    ended_ = true;
                    return {};
                }
                return fail_win32(error);
            }

            filled_ = 0;
            taken_ = 0;
            overlapped_ = OVERLAPPED{};
            overlapped_.hEvent = event_.get();
            ::ResetEvent(event_.get());
            DWORD got = 0;
            if (::ReadFile(pipe_.get(), buffer_.data(), static_cast<DWORD>(buffer_.size()), &got, &overlapped_) != 0)
            {
                pending_ = true; // it finished at once; the result is collected the same way
                continue;
            }
            const DWORD error = ::GetLastError();
            if (error == ERROR_IO_PENDING)
            {
                pending_ = true;
                return {};
            }
            if (error == ERROR_BROKEN_PIPE || error == ERROR_PIPE_NOT_CONNECTED)
            {
                ended_ = true;
                return {};
            }
            return fail_win32(error);
        }
    }

    // A read that is running writes into this object's buffer, so it is stopped before the buffer goes.
    void close() noexcept
    {
        if (pending_)
        {
            ::CancelIoEx(pipe_.get(), &overlapped_);
            DWORD got = 0;
            ::GetOverlappedResult(pipe_.get(), &overlapped_, &got, TRUE);
            pending_ = false;
        }
        pipe_.reset();
        event_.reset();
        ended_ = true;
    }

private:
    Handle pipe_;
    Handle event_;
    OVERLAPPED overlapped_{};
    std::array<std::byte, pipe_chunk> buffer_{};
    std::size_t filled_ = 0;
    std::size_t taken_ = 0;
    bool pending_ = false;
    bool ended_ = false;
};

class WindowsProcess final : public Process
{
public:
    WindowsProcess(Clock& clock, Handle process, Handle job, DWORD id, bool shares_console) noexcept
        : clock_(clock), process_(std::move(process)), job_(std::move(job)), id_(id), shares_console_(shares_console)
    {
    }
    WindowsProcess(const WindowsProcess&) = delete;
    WindowsProcess& operator=(const WindowsProcess&) = delete;

    ~WindowsProcess() override
    {
        // Ends what is still running in the job, which is the program and what it started, and gives the system the
        // moment it takes to do it before the pipes that the program writes to are closed.
        ::TerminateJobObject(job_.get(), kill_status);
        ::WaitForSingleObject(process_.get(), 10'000);
    }

    [[nodiscard]] StreamPipe& stream(std::size_t index) noexcept
    {
        return pipes_[index];
    }

    std::uint32_t id() const noexcept override
    {
        return id_;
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
            bool open = false;
            for (std::size_t turn = 0; turn < 2; ++turn)
            {
                const std::size_t i = (next_ + turn) % 2;
                if (auto ok = pipes_[i].refresh(); !ok)
                {
                    return std::unexpected(ok.error());
                }
                if (pipes_[i].available() > 0)
                {
                    next_ = (i + 1) % 2;
                    return ProcessOutput{i == 0 ? ProcessStream::standard_output : ProcessStream::standard_error,
                                         pipes_[i].take(buffer)};
                }
                open = open || !pipes_[i].ended();
            }
            if (!open)
            {
                return fail(ErrorCode::closed);
            }

            // The events of the reads that are running: both, or the one that is.
            const bool first_pending = pipes_[0].pending();
            const bool second_pending = pipes_[1].pending();
            const std::array<HANDLE, 2> events{pipes_[0].event(), pipes_[1].event()};
            const HANDLE* const wait_on = first_pending ? events.data() : events.data() + 1;
            const DWORD count = (first_pending ? 1U : 0U) + (second_pending ? 1U : 0U);
            const Duration remaining =
                timeout == forever ? forever : std::max(deadline - clock_.now(), Duration::zero());
            const DWORD milliseconds = timeout == forever ? INFINITE : to_milliseconds(remaining, 0x7FFFFFFF);
            const DWORD waited = ::WaitForMultipleObjects(count, wait_on, FALSE, milliseconds);
            if (waited == WAIT_FAILED)
            {
                return fail_win32(::GetLastError());
            }
            if (waited == WAIT_TIMEOUT)
            {
                if (timeout != forever && deadline - clock_.now() > Duration::zero())
                {
                    continue; // the wait ended a little early by the clock
                }
                return fail(ErrorCode::timeout);
            }
        }
    }

    Result<void> request_stop() noexcept override
    {
        if (has_ended())
        {
            return fail(ErrorCode::closed);
        }
        if (shares_console_)
        {
            if (::GenerateConsoleCtrlEvent(CTRL_BREAK_EVENT, id_) == 0)
            {
                return fail_win32(::GetLastError());
            }
            return {};
        }

        // No console of the caller's own: take the program's for the length of the call. Ctrl-Break goes to the
        // program's group only, and the caller is not in it.
        ::AcquireSRWLockExclusive(&console_lock);
        DWORD error = ERROR_SUCCESS;
        if (::AttachConsole(id_) == 0)
        {
            error = ::GetLastError();
        }
        else
        {
            if (::GenerateConsoleCtrlEvent(CTRL_BREAK_EVENT, id_) == 0)
            {
                error = ::GetLastError();
            }
            ::FreeConsole();
        }
        ::ReleaseSRWLockExclusive(&console_lock);
        if (error != ERROR_SUCCESS)
        {
            return fail_win32(error);
        }
        return {};
    }

    Result<void> kill() noexcept override
    {
        if (has_ended())
        {
            return fail(ErrorCode::closed);
        }
        if (::TerminateJobObject(job_.get(), kill_status) == 0)
        {
            return fail_win32(::GetLastError());
        }
        return {};
    }

    Result<ProcessExit> wait(Duration timeout) noexcept override
    {
        const Instant deadline = clock_.now() + timeout;
        for (;;)
        {
            const Duration remaining =
                timeout == forever ? forever : std::max(deadline - clock_.now(), Duration::zero());
            const DWORD milliseconds = timeout == forever ? INFINITE : to_milliseconds(remaining, 0x7FFFFFFF);
            const DWORD waited = ::WaitForSingleObject(process_.get(), milliseconds);
            if (waited == WAIT_OBJECT_0)
            {
                DWORD code = 0;
                if (::GetExitCodeProcess(process_.get(), &code) == 0)
                {
                    return fail_win32(::GetLastError());
                }
                return exit_of(code);
            }
            if (waited != WAIT_TIMEOUT)
            {
                return fail_win32(::GetLastError());
            }
            if (timeout == forever || deadline - clock_.now() <= Duration::zero())
            {
                return fail(ErrorCode::timeout);
            }
        }
    }

private:
    [[nodiscard]] bool has_ended() const noexcept
    {
        return ::WaitForSingleObject(process_.get(), 0) == WAIT_OBJECT_0;
    }

    [[nodiscard]] static ProcessExit exit_of(DWORD code) noexcept
    {
        if (code == kill_status)
        {
            return ProcessExit{true, process_kill_signal};
        }
        // A status with the two top bits set is the system's (an unhandled exception, or the Ctrl-Break that a
        // program did not handle, 0xC000013A), not a number that the program chose.
        return ProcessExit{(code & ntstatus_severity_mask) == ntstatus_severity_mask, static_cast<int>(code)};
    }

    Clock& clock_;
    Handle process_;
    Handle job_;
    DWORD id_;
    bool shares_console_;
    std::array<StreamPipe, 2> pipes_;
    std::size_t next_ = 0; // the stream to look at first, so that neither starves the other
};

class WindowsProcesses final : public Processes
{
public:
    explicit WindowsProcesses(Clock& clock) noexcept : clock_(clock) {}

    Result<Owned<Process>> start(const ProcessSpec& spec) noexcept override
    {
        if (auto ok = detail::check_process_spec(spec); !ok)
        {
            return std::unexpected(ok.error());
        }
        if (!detail::is_absolute_windows_path(spec.program) || spec.program.find('"') != std::string_view::npos)
        {
            return fail(ErrorCode::invalid_argument);
        }

        auto program = WideText::from_utf8(spec.program);
        if (!program)
        {
            return std::unexpected(program.error());
        }
        WideText directory;
        if (!spec.working_directory.empty())
        {
            auto converted = WideText::from_utf8(spec.working_directory);
            if (!converted)
            {
                return std::unexpected(converted.error());
            }
            directory = std::move(*converted);
        }

        // The command line: counted, then written.
        std::size_t length = 0;
        if (!detail::emit_command_line(spec.program, spec.arguments, [&length](char16_t) noexcept { ++length; }))
        {
            return fail(ErrorCode::invalid_argument);
        }
        if (length > command_line_limit)
        {
            return fail(ErrorCode::name_too_long);
        }
        std::unique_ptr<wchar_t[]> command_line(new (std::nothrow) wchar_t[length + 1]);
        if (!command_line)
        {
            return fail(ErrorCode::resource_exhausted);
        }
        std::size_t written = 0;
        static_cast<void>(detail::emit_command_line(spec.program, spec.arguments,
                                                    [&command_line, &written](char16_t unit) noexcept
                                                    { command_line[written++] = static_cast<wchar_t>(unit); }));
        command_line[written] = L'\0';

        // The pipes, and the null device for standard input.
        auto output = make_stream_pipe();
        if (!output)
        {
            return std::unexpected(output.error());
        }
        auto error_output = make_stream_pipe();
        if (!error_output)
        {
            return std::unexpected(error_output.error());
        }
        SECURITY_ATTRIBUTES inheritable{};
        inheritable.nLength = sizeof inheritable;
        inheritable.bInheritHandle = TRUE;
        Handle input(::CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &inheritable,
                                   OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
        if (!input.valid())
        {
            return fail_win32(::GetLastError());
        }
        Handle output_event(::CreateEventW(nullptr, TRUE, FALSE, nullptr));
        Handle error_event(::CreateEventW(nullptr, TRUE, FALSE, nullptr));
        if (!output_event.valid() || !error_event.valid())
        {
            return fail_win32(::GetLastError());
        }

        // The job that ends the program's tree when it is closed or terminated.
        Handle job(::CreateJobObjectW(nullptr, nullptr));
        if (!job.valid())
        {
            return fail_win32(::GetLastError());
        }
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if (::SetInformationJobObject(job.get(), JobObjectExtendedLimitInformation, &limits, sizeof limits) == 0)
        {
            return fail_win32(::GetLastError());
        }

        // Only the three handles are inherited.
        std::array<HANDLE, 3> inherited{input.get(), output->client.get(), error_output->client.get()};
        SIZE_T list_bytes = 0;
        ::InitializeProcThreadAttributeList(nullptr, 1, 0, &list_bytes);
        std::unique_ptr<std::byte[]> list_storage(new (std::nothrow) std::byte[list_bytes]);
        if (!list_storage)
        {
            return fail(ErrorCode::resource_exhausted);
        }
        auto* const list = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(list_storage.get());
        if (::InitializeProcThreadAttributeList(list, 1, 0, &list_bytes) == 0)
        {
            return fail_win32(::GetLastError());
        }
        const auto delete_list = [](LPPROC_THREAD_ATTRIBUTE_LIST attributes) noexcept
        { ::DeleteProcThreadAttributeList(attributes); };
        std::unique_ptr<std::remove_pointer_t<LPPROC_THREAD_ATTRIBUTE_LIST>, decltype(delete_list)> list_guard(
            list, delete_list);
        if (::UpdateProcThreadAttribute(list, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, inherited.data(),
                                        inherited.size() * sizeof(HANDLE), nullptr, nullptr) == 0)
        {
            return fail_win32(::GetLastError());
        }

        STARTUPINFOEXW startup{};
        startup.StartupInfo.cb = sizeof startup;
        startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
        startup.StartupInfo.hStdInput = input.get();
        startup.StartupInfo.hStdOutput = output->client.get();
        startup.StartupInfo.hStdError = error_output->client.get();
        startup.lpAttributeList = list;

        // A caller that has a console shares it with the program (and a request to stop is then one call). One that
        // has none gives the program a console of its own with no window.
        DWORD attached = 0;
        const bool shares_console = ::GetConsoleProcessList(&attached, 1) != 0;
        DWORD flags = CREATE_NEW_PROCESS_GROUP | CREATE_SUSPENDED | EXTENDED_STARTUPINFO_PRESENT;
        if (!shares_console)
        {
            flags |= CREATE_NO_WINDOW;
        }

        PROCESS_INFORMATION created{};
        if (::CreateProcessW(program->data(), command_line.get(), nullptr, nullptr, TRUE, flags, nullptr,
                             directory.data(), &startup.StartupInfo, &created) == 0)
        {
            const DWORD error = ::GetLastError();
            // A working directory that is not there is not a program that is not a directory.
            if (error == ERROR_DIRECTORY && directory.data() != nullptr)
            {
                return fail(ErrorCode::not_found, static_cast<int>(error));
            }
            return fail_win32(error);
        }
        Handle process(created.hProcess);
        Handle thread(created.hThread);
        if (::AssignProcessToJobObject(job.get(), process.get()) == 0)
        {
            const DWORD error = ::GetLastError();
            ::TerminateProcess(process.get(), kill_status);
            return fail_win32(error);
        }
        if (::ResumeThread(thread.get()) == static_cast<DWORD>(-1))
        {
            const DWORD error = ::GetLastError();
            ::TerminateProcess(process.get(), kill_status);
            return fail_win32(error);
        }

        // The program's ends are its own now.
        input.reset();
        output->client.reset();
        error_output->client.reset();

        auto made = detail::make_unique_nothrow<WindowsProcess>(clock_, std::move(process), std::move(job),
                                                                created.dwProcessId, shares_console);
        if (!made)
        {
            return fail(ErrorCode::resource_exhausted); // the job, closed with its last handle, ends the program
        }
        made->stream(0).adopt(std::move(output->server), std::move(output_event));
        made->stream(1).adopt(std::move(error_output->server), std::move(error_event));
        return adopt<Process>(std::move(made));
    }

private:
    Clock& clock_;
};

} // namespace

std::unique_ptr<Processes> make_processes(Clock& clock) noexcept
{
    return detail::make_unique_nothrow<WindowsProcesses>(clock);
}

} // namespace adl::platform::windows
