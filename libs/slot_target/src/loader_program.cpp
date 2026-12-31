// SPDX-License-Identifier: GPL-3.0-or-later
#include "adl/slot_target/loader_program.hpp"

#include <algorithm>
#include <optional>

namespace adl::slot_target
{
namespace
{

using adl::arinc615a::Duration;

class Program
{
public:
    Program(adl::platform::Host& host, LoaderBoard& board, ImageSlot& slot, const LoaderProgramConfig& config) noexcept
        : host_(host), board_(board), slot_(slot), config_(config), waiting_since_(host.clock().now())
    {
    }

    void run() noexcept
    {
        while (!step())
        {
        }
        show(LoaderState::restarting);
    }

private:
    // One look at the image and the board, and what follows from it. True: restart the board.
    [[nodiscard]] bool step() noexcept
    {
        const bool refused = refused_now();
        const bool sound = slot_.sound();
        if (refused)
        {
            waiting_since_ = host_.clock().now();
            return (sound && slot_.select()) || pause(LoaderState::fault);
        }

        const Duration limit = config_.loader.idle_limit;
        const Duration waited = host_.clock().now() - waiting_since_;
        if (sound && (!slot_.loader_selected() || (limit > Duration::zero() && waited >= limit)))
        {
            return slot_.select() || pause(LoaderState::fault);
        }

        SlotLoaderConfig loader = config_.loader;
        loader.idle_limit = sound && limit > Duration::zero() ? limit - waited : Duration::zero();
        std::optional<SlotLoaderEnd> end;
        if (board_.start_network())
        {
            show(LoaderState::serving);
            if (const auto ran = run_slot_loader(host_, board_, slot_, loader))
            {
                end = *ran;
            }
        }
        board_.stop_network();
        if (!end)
        {
            return pause(LoaderState::no_network);
        }
        show(LoaderState::checking);
        return *end == SlotLoaderEnd::installed;
    }

    // A refusal that comes and goes (a switch that bounces) counts as one.
    [[nodiscard]] bool refused_now() noexcept
    {
        constexpr Duration look_again = std::chrono::milliseconds(10);
        auto& clock = host_.clock();
        const auto clear_at = clock.now() + config_.refusal_clear_time;
        for (;;)
        {
            if (board_.refusal())
            {
                return true;
            }
            const Duration left = clear_at - clock.now();
            if (left <= Duration::zero())
            {
                return false;
            }
            clock.sleep_for(std::min(left, look_again));
        }
    }

    // Always false: not done.
    [[nodiscard]] bool pause(LoaderState state) noexcept
    {
        show(state);
        host_.clock().sleep_for(config_.retry_interval);
        return false;
    }

    void show(LoaderState state) noexcept
    {
        if (state != shown_)
        {
            shown_ = state;
            board_.on_state(state);
        }
    }

    adl::platform::Host& host_;
    LoaderBoard& board_;
    ImageSlot& slot_;
    const LoaderProgramConfig& config_;
    adl::platform::Instant waiting_since_;
    std::optional<LoaderState> shown_;
};

} // namespace

void run_loader_program(adl::platform::Host& host, LoaderBoard& board, ImageSlot& slot,
                        const LoaderProgramConfig& config) noexcept
{
    Program{host, board, slot, config}.run();
}

} // namespace adl::slot_target
