// SPDX-License-Identifier: GPL-3.0-or-later
#include "fake_processes.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <string_view>
#include <utility>

namespace adl::fake
{

using platform::ErrorCode;

namespace
{

// The same refusals as the real hosts (detail/process_rules.hpp), written again here so that the fake does not
// share their code: a path is not empty and has no NUL and no backslash, and an argument has no NUL and is UTF-8.
[[nodiscard]] bool is_utf8(std::string_view text) noexcept
{
    for (std::size_t i = 0; i < text.size();)
    {
        const auto lead = static_cast<unsigned char>(text[i]);
        std::size_t length = 0;
        unsigned lowest = 0x80;
        unsigned highest = 0xBF;
        if (lead < 0x80)
        {
            ++i;
            continue;
        }
        if (lead >= 0xC2 && lead <= 0xDF)
        {
            length = 2;
        }
        else if (lead >= 0xE0 && lead <= 0xEF)
        {
            length = 3;
            lowest = lead == 0xE0 ? 0xA0 : 0x80;
            highest = lead == 0xED ? 0x9F : 0xBF;
        }
        else if (lead >= 0xF0 && lead <= 0xF4)
        {
            length = 4;
            lowest = lead == 0xF0 ? 0x90 : 0x80;
            highest = lead == 0xF4 ? 0x8F : 0xBF;
        }
        else
        {
            return false;
        }
        if (i + length > text.size())
        {
            return false;
        }
        for (std::size_t k = 1; k < length; ++k)
        {
            const auto next = static_cast<unsigned char>(text[i + k]);
            if (next < lowest || next > highest)
            {
                return false;
            }
            lowest = 0x80;
            highest = 0xBF;
        }
        i += length;
    }
    return true;
}

[[nodiscard]] bool is_good_path(std::string_view path) noexcept
{
    return !path.empty() && path.find('\0') == std::string_view::npos && path.find('\\') == std::string_view::npos &&
           is_utf8(path);
}

// Absolute on either kind of system: it starts with '/', or with a drive letter, a colon and a '/'.
[[nodiscard]] bool is_absolute(std::string_view path) noexcept
{
    if (!path.empty() && path.front() == '/')
    {
        return true;
    }
    const auto is_letter = [](char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); };
    return path.size() >= 3 && is_letter(path[0]) && path[1] == ':' && path[2] == '/';
}

// What the fake lets a program be given, in all: a megabyte, which is less than any system but Windows allows (and more
// than Windows does), so that a test of "too long" does not need the exact limit of any of them.
constexpr std::size_t max_arguments_bytes = 1 << 20;

} // namespace

// What a scripted program is and has done, shared by the Process that holds it and by the events that the world
// has scheduled for it, which can outlive the Process.
struct ChildState : std::enable_shared_from_this<ChildState>
{
    ChildState(FakeWorld& world_, ChildScript script_) : world(world_), script(std::move(script_)) {}

    FakeWorld& world;
    ChildScript script;
    std::size_t next_action = 0;
    std::uint64_t generation = 0; // a pause that was scheduled before a request to stop does not resume
    std::array<std::string, 2> output;
    bool ended = false;
    platform::ProcessExit exit{};

    void end(platform::ProcessExit how)
    {
        if (!ended)
        {
            ended = true;
            exit = how;
        }
    }

    // Runs the script until it pauses or ends.
    void run()
    {
        while (!ended)
        {
            if (next_action >= script.actions.size())
            {
                end(platform::ProcessExit{false, 0});
                return;
            }
            const ChildAction& action = script.actions[next_action++];
            switch (action.kind)
            {
            case ChildAction::Kind::write:
                output[action.stream == platform::ProcessStream::standard_output ? 0 : 1] += action.text;
                break;
            case ChildAction::Kind::pause:
                if (action.length == platform::forever)
                {
                    return;
                }
                world.schedule_after(action.length,
                                     [self = shared_from_this(), at = generation]
                                     {
                                         if (!self->ended && self->generation == at)
                                         {
                                             self->run();
                                         }
                                     });
                return;
            case ChildAction::Kind::exit:
                end(action.end);
                return;
            }
        }
    }

    void request_stop()
    {
        if (ended)
        {
            return;
        }
        switch (script.on_stop)
        {
        case StopBehaviour::default_signal:
            end(platform::ProcessExit{true, platform::process_stop_signal});
            break;
        case StopBehaviour::handled:
            ++generation;
            output[0] += script.stop_output;
            end(platform::ProcessExit{false, script.stop_code});
            break;
        case StopBehaviour::ignored:
            break;
        }
    }

    void kill()
    {
        end(platform::ProcessExit{true, platform::process_kill_signal});
    }
};

class FakeProcess final : public platform::Process
{
public:
    FakeProcess(FakeProcesses& owner, std::shared_ptr<ChildState> state, std::uint32_t id) noexcept
        : owner_(owner), state_(std::move(state)), id_(id)
    {
        ++owner_.alive_;
    }

    ~FakeProcess() override
    {
        if (!state_->ended)
        {
            state_->kill();
            ++owner_.ended_by_destruction_;
        }
        --owner_.alive_;
    }

    std::uint32_t id() const noexcept override
    {
        return id_;
    }

    platform::Result<platform::ProcessOutput> read(std::span<std::byte> buffer,
                                                   platform::Duration timeout) noexcept override
    {
        if (buffer.empty())
        {
            return platform::fail(ErrorCode::invalid_argument);
        }
        const auto has_output = [this] { return !state_->output[0].empty() || !state_->output[1].empty(); };
        owner_.world_.wait_until([&] { return has_output() || state_->ended; }, timeout);
        if (!has_output())
        {
            return platform::fail(state_->ended ? ErrorCode::closed : ErrorCode::timeout);
        }
        for (std::size_t turn = 0; turn < 2; ++turn)
        {
            const std::size_t i = (next_ + turn) % 2;
            std::string& text = state_->output[i];
            if (text.empty())
            {
                continue;
            }
            const std::size_t count = std::min(buffer.size(), text.size());
            std::transform(text.begin(), text.begin() + static_cast<std::ptrdiff_t>(count), buffer.begin(),
                           [](char c) { return static_cast<std::byte>(c); });
            text.erase(0, count);
            next_ = (i + 1) % 2;
            return platform::ProcessOutput{
                i == 0 ? platform::ProcessStream::standard_output : platform::ProcessStream::standard_error, count};
        }
        return platform::fail(ErrorCode::other); // not reached
    }

    platform::Result<void> request_stop() noexcept override
    {
        if (state_->ended)
        {
            return platform::fail(ErrorCode::closed);
        }
        state_->request_stop();
        return {};
    }

    platform::Result<void> kill() noexcept override
    {
        if (state_->ended)
        {
            return platform::fail(ErrorCode::closed);
        }
        state_->kill();
        return {};
    }

    platform::Result<platform::ProcessExit> wait(platform::Duration timeout) noexcept override
    {
        if (!owner_.world_.wait_until([this] { return state_->ended; }, timeout))
        {
            return platform::fail(ErrorCode::timeout);
        }
        return state_->exit;
    }

private:
    FakeProcesses& owner_;
    std::shared_ptr<ChildState> state_;
    std::uint32_t id_;
    std::size_t next_ = 0;
};

platform::Result<platform::Owned<platform::Process>> FakeProcesses::start(const platform::ProcessSpec& spec) noexcept
{
    if (!is_good_path(spec.program) || !is_absolute(spec.program) ||
        (!spec.working_directory.empty() && !is_good_path(spec.working_directory)))
    {
        return platform::fail(ErrorCode::invalid_argument);
    }
    FakeStart start_request;
    std::size_t total = spec.program.size() + 1;
    for (const std::string_view argument : spec.arguments)
    {
        if (argument.find('\0') != std::string_view::npos || !is_utf8(argument))
        {
            return platform::fail(ErrorCode::invalid_argument);
        }
        start_request.arguments.emplace_back(argument);
        total += argument.size() + 1;
    }
    if (total > max_arguments_bytes)
    {
        return platform::fail(ErrorCode::name_too_long);
    }
    start_request.working_directory = std::string(spec.working_directory);

    const auto found = programs_.find(std::string(spec.program));
    if (found == programs_.end())
    {
        return platform::fail(ErrorCode::not_found);
    }
    if (!spec.working_directory.empty())
    {
        const auto info = files_.stat(spec.working_directory);
        if (!info)
        {
            return platform::fail(info.error().code);
        }
        if (info->kind != platform::FileKind::directory)
        {
            return platform::fail(ErrorCode::not_a_directory);
        }
    }
    auto script = found->second(start_request);
    if (!script)
    {
        return std::unexpected(script.error());
    }

    auto state = std::make_shared<ChildState>(world_, std::move(*script));
    ++started_;
    state->run();
    return platform::adopt<platform::Process>(
        std::make_unique<FakeProcess>(*this, std::move(state), static_cast<std::uint32_t>(1000 + started_)));
}

} // namespace adl::fake
