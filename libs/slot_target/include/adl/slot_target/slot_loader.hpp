// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The loader program of a board: serves data loaders until an image is installed, the board stops
// taking loads, or nobody has sent one for a while.

#include "adl/arinc615a/limits.hpp"
#include "adl/arinc615a/target_runner.hpp"
#include "adl/platform/host.hpp"
#include "adl/slot_target/slot_equipment.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>

namespace adl::slot_target
{

struct SlotLoaderConfig
{
    SlotTargetConfig target;
    // The largest TFTP block. 1468 fills an Ethernet frame; more needs IP reassembly, which lwIP on
    // these boards does not have as configured by default.
    std::size_t block_size = 1468;
    // Stops after this long without an Upload operation. Zero: never.
    adl::arinc615a::Duration idle_limit = adl::arinc615a::Duration::zero();
    // Serves for this long after an installation, so that a last status file that was lost on the way
    // can be sent again. A refusal of the board ends it.
    adl::arinc615a::Duration linger = std::chrono::seconds(2);
    // When the board refuses while a load runs, the load and its writes stop at once. The network is
    // kept for this long at most to tell the data loader why. Zero: not at all, for a radio that has
    // to be off when the board is armed. With no load running it does not apply.
    adl::arinc615a::Duration refusal_linger = std::chrono::seconds(2);
    adl::platform::Ipv4Address local_address = adl::platform::Ipv4Address::any();
    std::uint16_t control_port = adl::arinc615a::tftp_control_port;
    std::uint16_t find_port = adl::arinc615a::find_port; // 0: FIND is not answered
};

enum class SlotLoaderEnd : std::uint8_t
{
    installed, // restart: the new image starts
    refused,   // Board::refusal() gave a reason; an operation under way was stopped
    idle,      // idle_limit has passed
};

enum class SlotLoaderError : std::uint8_t
{
    configuration, // a name, position or block size the protocol does not allow
    memory,        // no memory for the workspace
    network,       // a socket could not be opened or waited on
};

// Blocking, on the calling thread. loader_program.hpp has the decisions around it. After `refused` and `idle` the slot
// holds what it held before, or an image that cannot start if a load was broken off: ask the slot before you leave the
// loader.
[[nodiscard]] std::expected<SlotLoaderEnd, SlotLoaderError>
run_slot_loader(adl::platform::Host& host, Board& board, ImageSlot& slot, const SlotLoaderConfig& config) noexcept;

} // namespace adl::slot_target
