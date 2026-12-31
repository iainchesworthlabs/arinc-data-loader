// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "adl/arinc615a/target.hpp"
#include "adl/arinc665/header_file.hpp"

#include <cstddef>
#include <optional>
#include <span>
#include <string_view>

namespace adl::slot_target
{

// What the product decides. Every call is made on the thread that serves the data loader and is
// expected to be quick. A returned reason goes to the data loader's operator: it must last until
// the operation ends, and a string literal does.
class Board
{
public:
    virtual ~Board() = default;

    // Why the board takes no load now (an arm switch is on, a battery is low), or nothing. It is
    // asked before each operation, before each write, and again and again while an operation runs: a
    // reason given then stops the operation. A board with no switch or other condition says so by
    // always returning nothing; there is no default, so that a switch is not forgotten.
    [[nodiscard]] virtual std::optional<std::string_view> refusal() noexcept = 0;

    // The header file of a load for this hardware has arrived. Nothing has been erased.
    [[nodiscard]] virtual std::optional<std::string_view>
    refuse_load(const adl::arinc665::HeaderFile& /*header*/) noexcept
    {
        return std::nullopt;
    }

    // The first bytes of the image: SlotTargetConfig::image_start_bytes of them, or all of a shorter
    // image. Nothing has been erased, so an image refused here leaves the old one in place.
    // esp_image.hpp reads the start of an ESP-IDF image.
    [[nodiscard]] virtual std::optional<std::string_view> refuse_image(std::span<const std::byte> start) noexcept = 0;

    // The slot is about to be erased: installed_part_number() has to be empty from here, also after a
    // restart.
    virtual void on_erase() noexcept {}

    // The image is verified and the next restart starts it. Keep the part number.
    virtual void on_installed(std::string_view /*part_number*/) noexcept {}

    // The part number of the load in the slot, for an Information operation. Empty: none is known. The
    // view must last until the next call of the board.
    [[nodiscard]] virtual std::string_view installed_part_number() noexcept
    {
        return {};
    }

    virtual void on_event(adl::arinc615a::TargetEvent /*event*/, std::string_view /*subject*/) noexcept {}
};

} // namespace adl::slot_target
