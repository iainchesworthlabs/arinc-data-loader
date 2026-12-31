// SPDX-License-Identifier: GPL-3.0-or-later
#include "adl/esp_idf/ota_slot.hpp"

#include <esp_chip_info.h>
#include <esp_image_format.h>
#include <esp_ota_ops.h>
#include <sdkconfig.h>

#include <algorithm>
#include <string_view>

namespace adl::esp_idf
{
namespace
{

using adl::slot_target::SlotResult;

// One erase command of the flash. Erasing 64 KB takes about 0.15 s, against 0.7 s for its sixteen
// sectors one by one, and the time-out that a data loader waits for is 2 s.
constexpr std::size_t erase_bytes = std::size_t{64} * 1024;
// With flash encryption, writes are of whole blocks of 16 bytes.
constexpr std::size_t write_unit = 16;

[[nodiscard]] std::unexpected<std::string_view> refuse(std::string_view reason) noexcept
{
    return std::unexpected(reason);
}

[[nodiscard]] bool verify(const esp_partition_t& partition, esp_image_load_mode_t mode) noexcept
{
    const esp_partition_pos_t position{partition.address, partition.size};
    esp_image_metadata_t data{};
    return esp_image_verify(mode, &position, &data) == ESP_OK;
}

} // namespace

SlotResult OtaSlot::begin() noexcept
{
    at_ = 0;
    filled_ = 0;
    erased_ = 0;
    first_used_ = 0;
    first_in_flash_ = true;
    const esp_partition_t* const loader = esp_ota_get_running_partition();
    if (loader == nullptr || loader->address == partition_.address)
    {
        return refuse("the loader runs from the place the image is for");
    }
    // Before anything is erased: a power cut from here on starts the loader.
    const esp_partition_t* const next = esp_ota_get_boot_partition();
    if (next == nullptr || next->address != loader->address)
    {
        // The loader is running, so its image is good. Checking it again would map the flash that the
        // program runs from a second time, which stops Espressif's emulator.
        if (esp_ota_set_boot_partition_skip_validate(loader) != ESP_OK)
        {
            return refuse("could not select the loader for the next restart");
        }
        // With CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE the choice is on trial until it is confirmed.
        // An error only says that there is nothing to confirm.
        static_cast<void>(esp_ota_mark_app_valid_cancel_rollback());
    }
    const std::size_t count = std::min<std::size_t>(erase_bytes, partition_.size);
    if (esp_partition_erase_range(&partition_, 0, count) != ESP_OK)
    {
        return refuse("could not erase the flash");
    }
    erased_ = count;
    first_in_flash_ = false;
    return {};
}

SlotResult OtaSlot::write(std::span<const std::byte> bytes) noexcept
{
    while (!bytes.empty())
    {
        const std::size_t count = std::min(bytes.size(), sector_bytes - filled_);
        std::ranges::copy(bytes.first(count), sector_.begin() + static_cast<std::ptrdiff_t>(filled_));
        filled_ += count;
        bytes = bytes.subspan(count);
        if (filled_ == sector_bytes && !store_sector(sector_bytes))
        {
            return refuse("could not write the flash");
        }
    }
    return {};
}

// Stores sector_, `used` bytes of it, and begins the next one.
bool OtaSlot::store_sector(std::size_t used) noexcept
{
    if (at_ == 0)
    {
        std::ranges::copy(sector_, first_.begin());
        first_used_ = used;
    }
    else
    {
        if (at_ + used > partition_.size)
        {
            return false;
        }
        if (at_ >= erased_)
        {
            const std::size_t count = std::min<std::size_t>(erase_bytes, partition_.size - erased_);
            if (esp_partition_erase_range(&partition_, erased_, count) != ESP_OK)
            {
                return false;
            }
            erased_ += count;
        }
        if (esp_partition_write(&partition_, at_, sector_.data(), used) != ESP_OK)
        {
            return false;
        }
    }
    at_ += sector_bytes;
    filled_ = 0;
    return true;
}

SlotResult OtaSlot::finish() noexcept
{
    if (filled_ != 0)
    {
        const std::size_t used = (filled_ + write_unit - 1) / write_unit * write_unit;
        std::fill(sector_.begin() + static_cast<std::ptrdiff_t>(filled_),
                  sector_.begin() + static_cast<std::ptrdiff_t>(used), std::byte{0xFF});
        if (!store_sector(used))
        {
            return refuse("could not write the flash");
        }
    }
    first_in_flash_ = true;
    if (first_used_ == 0 || esp_partition_write(&partition_, 0, first_.data(), first_used_) != ESP_OK)
    {
        return refuse("could not write the flash");
    }
    if (!verify(partition_, ESP_IMAGE_VERIFY))
    {
        discard();
        return refuse("the image is damaged, or has no signature that this board accepts");
    }
    return {};
}

void OtaSlot::discard() noexcept
{
    // An image with no first sector cannot start, and a load that is broken off has not written it yet:
    // the flash is then left alone. If the erase fails, the boot data still selects the loader.
    if (first_in_flash_)
    {
        static_cast<void>(esp_partition_erase_range(&partition_, 0, sector_bytes));
        first_in_flash_ = false;
    }
}

SlotResult OtaSlot::select() noexcept
{
    const esp_partition_t* const next = esp_ota_get_boot_partition();
    if (next != nullptr && next->address == partition_.address)
    {
        if (!sound())
        {
            return refuse("the image does not pass its check");
        }
        return {};
    }
    // It verifies the image again. For a `factory` partition it erases the boot data.
    if (esp_ota_set_boot_partition(&partition_) != ESP_OK)
    {
        return refuse("could not select the image for the next restart");
    }
    return {};
}

bool OtaSlot::sound() noexcept
{
    return verify(partition_, ESP_IMAGE_VERIFY_SILENT);
}

bool OtaSlot::loader_selected() noexcept
{
    const esp_partition_t* const next = esp_ota_get_boot_partition();
    const esp_partition_t* const loader = esp_ota_get_running_partition();
    return next != nullptr && loader != nullptr && next->address == loader->address;
}

adl::slot_target::EspImageRules this_chip() noexcept
{
    esp_chip_info_t info{};
    esp_chip_info(&info);
    adl::slot_target::EspImageRules rules;
    rules.chip_id = static_cast<std::uint16_t>(CONFIG_IDF_FIRMWARE_CHIP_ID);
    rules.chip_revision = info.revision;
    return rules;
}

} // namespace adl::esp_idf
