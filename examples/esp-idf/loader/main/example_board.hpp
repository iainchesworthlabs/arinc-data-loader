// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "adl/slot_target/loader_program.hpp"

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <string_view>

namespace example
{

// The rules of the example's board. Yours has more: refusal() is where an arm switch goes, and
// refuse_image() is where the project's own description of an image is compared.
class ExampleBoard final : public adl::slot_target::LoaderBoard
{
public:
    [[nodiscard]] std::optional<std::string_view> refusal() noexcept override;
    [[nodiscard]] std::optional<std::string_view> refuse_image(std::span<const std::byte> start) noexcept override;
    void on_erase() noexcept override;
    void on_installed(std::string_view part_number) noexcept override;
    [[nodiscard]] std::string_view installed_part_number() noexcept override;
    void on_event(adl::arinc615a::TargetEvent event, std::string_view subject) noexcept override;

    [[nodiscard]] bool start_network() noexcept override;
    void stop_network() noexcept override;
    void on_state(adl::slot_target::LoaderState state) noexcept override;

private:
    std::array<char, 255> part_number_{};
};

} // namespace example
