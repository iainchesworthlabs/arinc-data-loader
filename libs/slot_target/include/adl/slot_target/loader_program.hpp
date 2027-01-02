// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// What the loader program of a board does from its start to its restart: when to go back to the
// installed image, when to start the network and serve data loaders, and when to do neither.
//
// The board's refusal (an arm switch, say) comes first. While there is one the network is off, and a
// sound image is started at once. Without one, and with a restart that was told to start the loader,
// the board waits for a load; if none starts in time, a sound image is started again. If the loader
// runs only because the image could not start, it waits without a time limit.

#include "adl/platform/host.hpp"
#include "adl/slot_target/slot_loader.hpp"

#include <chrono>
#include <cstdint>

namespace adl::slot_target
{

enum class LoaderState : std::uint8_t
{
    checking,   // reading the image and the board's refusal
    serving,    // the network is on, waiting for a load or taking one
    fault,      // the image is not sound and the board takes no load
    no_network, // the network or the target did not start; tried again
    restarting, // done: run_loader_program() is about to return
};

// The board of a loader program. Before it calls run_loader_program(), the program has put its outputs
// in their safe state.
class LoaderBoard : public Board
{
public:
    // True when the network can receive: a data loader sends its FIND request only one time. If this
    // waits (for a link, or for a radio to join), it must return false as soon as refusal() gives a reason.
    [[nodiscard]] virtual bool start_network() noexcept = 0;
    // Called for each start_network(), also for one that failed.
    virtual void stop_network() noexcept = 0;

    // For a light or a log. Called when the state changes.
    virtual void on_state(LoaderState /*state*/) noexcept {}
};

struct LoaderProgramConfig
{
    // idle_limit is how long the loader waits for a load when the image is sound. Zero: for ever.
    SlotLoaderConfig loader;
    // A refusal counts at once. It has gone when the board has given none for this long. Zero suits a
    // board that never refuses.
    adl::arinc615a::Duration refusal_clear_time = std::chrono::seconds(1);
    // How long until the next look at the image, or the next try of the network, after a fault.
    adl::arinc615a::Duration retry_interval = std::chrono::seconds(1);
};

// Blocking. When it returns, the network is off and the image in the slot is sound and selected:
// restart the board.
void run_loader_program(adl::platform::Host& host, LoaderBoard& board, ImageSlot& slot,
                        const LoaderProgramConfig& config) noexcept;

} // namespace adl::slot_target
