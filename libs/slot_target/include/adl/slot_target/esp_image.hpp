// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Reads the start of an ESP-IDF application image, so that a board can refuse an image for another
// chip or of another project before it erases the one it has. It needs no ESP-IDF header and is
// tested on a computer. The layout is the one of esp_app_format.h and esp_app_desc.h of ESP-IDF 6.1:
// an image header, the first segment's header, the application's description, and straight after it
// the project's own description (the section .rodata_custom_desc), if it has one.

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string_view>

namespace adl::slot_target
{

// The smallest start that can be read. Give more for the project's own description.
inline constexpr std::size_t esp_image_start_bytes = 288;

struct EspImageStart
{
    std::uint16_t chip_id = 0; // esp_chip_id_t: 9 is the ESP32-S3, 18 the ESP32-P4
    // The chip revisions the image runs on, as 100 * major + minor.
    std::uint16_t min_chip_revision = 0;
    std::uint16_t max_chip_revision = 0;
    std::uint32_t secure_version = 0;
    std::string_view version;
    std::string_view project_name;
    // The first segment's bytes after the application's description, as far as they were given.
    std::span<const std::byte> custom;
};

enum class EspImageError : std::uint8_t
{
    too_short,
    not_an_image,   // not the magic number of an ESP-IDF image
    no_description, // an image, but it does not start with an application's description
};

// The views in the result are of `start`.
[[nodiscard]] std::expected<EspImageStart, EspImageError>
read_esp_image_start(std::span<const std::byte> start) noexcept;

struct EspImageRules
{
    std::uint16_t chip_id = 0;
    std::uint16_t chip_revision = 0; // of this chip, as 100 * major + minor
    std::string_view project_name;   // empty: any
    std::uint32_t min_secure_version = 0;
};

// Why this image is not for this board, or nothing. The reasons are string literals.
[[nodiscard]] std::optional<std::string_view> refuse_esp_image(std::span<const std::byte> start,
                                                               const EspImageRules& rules) noexcept;

} // namespace adl::slot_target
