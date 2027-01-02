// SPDX-License-Identifier: GPL-3.0-or-later
#include "adl/slot_target/esp_image.hpp"

#include <algorithm>

namespace adl::slot_target
{
namespace
{

constexpr std::size_t image_header_bytes = 24;
constexpr std::size_t segment_header_bytes = 8;
constexpr std::size_t description_bytes = 256;
constexpr std::size_t description_at = image_header_bytes + segment_header_bytes;
constexpr std::byte image_magic{0xE9};
constexpr std::uint32_t description_magic = 0xABCD5432;

static_assert(description_at + description_bytes == esp_image_start_bytes);

[[nodiscard]] std::uint16_t u16(std::span<const std::byte> bytes, std::size_t at) noexcept
{
    return static_cast<std::uint16_t>(std::to_integer<unsigned>(bytes[at]) |
                                      (std::to_integer<unsigned>(bytes[at + 1]) << 8U));
}

[[nodiscard]] std::uint32_t u32(std::span<const std::byte> bytes, std::size_t at) noexcept
{
    return static_cast<std::uint32_t>(u16(bytes, at)) | (static_cast<std::uint32_t>(u16(bytes, at + 2)) << 16U);
}

// A text field of fixed size: it ends at the first zero, or at the end of the field.
[[nodiscard]] std::string_view text(std::span<const std::byte> bytes, std::size_t at, std::size_t size) noexcept
{
    const auto field = bytes.subspan(at, size);
    const auto end = std::ranges::find(field, std::byte{0});
    return {reinterpret_cast<const char*>(field.data()), static_cast<std::size_t>(end - field.begin())};
}

} // namespace

std::expected<EspImageStart, EspImageError> read_esp_image_start(std::span<const std::byte> start) noexcept
{
    if (start.empty())
    {
        return std::unexpected(EspImageError::too_short);
    }
    if (start[0] != image_magic)
    {
        return std::unexpected(EspImageError::not_an_image);
    }
    if (start.size() < esp_image_start_bytes)
    {
        return std::unexpected(EspImageError::too_short);
    }
    const std::uint32_t segment_bytes = u32(start, image_header_bytes + 4);
    if (segment_bytes < description_bytes || u32(start, description_at) != description_magic)
    {
        return std::unexpected(EspImageError::no_description);
    }

    EspImageStart image;
    image.chip_id = u16(start, 12);
    image.min_chip_revision = u16(start, 15);
    image.max_chip_revision = u16(start, 17);
    image.secure_version = u32(start, description_at + 4);
    image.version = text(start, description_at + 16, 32);
    image.project_name = text(start, description_at + 48, 32);
    const auto rest = start.subspan(esp_image_start_bytes);
    image.custom = rest.first(std::min<std::size_t>(rest.size(), segment_bytes - description_bytes));
    return image;
}

std::optional<std::string_view> refuse_esp_image(std::span<const std::byte> start, const EspImageRules& rules) noexcept
{
    const auto image = read_esp_image_start(start);
    if (!image)
    {
        return "the file is not an ESP-IDF application image";
    }
    if (image->chip_id != rules.chip_id)
    {
        return "the image is for another chip";
    }
    if (rules.chip_revision < image->min_chip_revision || rules.chip_revision > image->max_chip_revision)
    {
        return "the image is for other revisions of this chip";
    }
    if (!rules.project_name.empty() && image->project_name != rules.project_name)
    {
        return "the image is of another project";
    }
    if (image->secure_version < rules.min_secure_version)
    {
        return "the image is older than this board accepts";
    }
    return std::nullopt;
}

} // namespace adl::slot_target
