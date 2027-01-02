// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "adl/slot_target/esp_image.hpp"
#include "adl/slot_target/image_slot.hpp"

#include <esp_partition.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace adl::esp_idf
{

// An application partition as an ImageSlot. The application can be in the `factory` partition with
// the loader in an `ota` one, or the other way round: the boot data (`otadata`) selects the loader
// while a load is under way, and the application after it.
//
// ESP-IDF's bootloader checks that an image is complete, but in most configurations not its
// signature. So the first sector, without which nothing starts, is written last, and is erased
// again if the image does not pass esp_image_verify(). That function checks the signature when the
// loader is built with CONFIG_SECURE_SIGNED_ON_UPDATE_NO_SECURE_BOOT or with secure boot.
//
// It holds two flash sectors (8 KB): give it static storage, not the stack.
class OtaSlot final : public adl::slot_target::ImageSlot
{
public:
    // `partition` is where the application goes. It must not be the one the loader runs from.
    explicit OtaSlot(const esp_partition_t& partition) noexcept : partition_(partition) {}

    [[nodiscard]] std::uint64_t capacity() const noexcept override
    {
        return partition_.size;
    }
    [[nodiscard]] adl::slot_target::SlotResult begin() noexcept override;
    [[nodiscard]] adl::slot_target::SlotResult write(std::span<const std::byte> bytes) noexcept override;
    [[nodiscard]] adl::slot_target::SlotResult finish() noexcept override;
    void discard() noexcept override;
    [[nodiscard]] adl::slot_target::SlotResult select() noexcept override;
    [[nodiscard]] bool sound() noexcept override;
    [[nodiscard]] bool loader_selected() noexcept override;

private:
    static constexpr std::size_t sector_bytes = 4096;

    [[nodiscard]] bool store_sector(std::size_t used) noexcept;

    const esp_partition_t& partition_;
    std::size_t at_ = 0;     // the address of sector_ in the partition
    std::size_t filled_ = 0; // bytes of sector_
    std::size_t erased_ = 0; // the partition is erased up to here
    std::size_t first_used_ = 0;
    bool first_in_flash_ = true; // the first sector may hold the start of an image
    std::array<std::byte, sector_bytes> sector_{};
    std::array<std::byte, sector_bytes> first_{}; // the image's first sector, until finish()
};

// The rules for an image that runs on this chip. Set project_name and min_secure_version as well.
[[nodiscard]] adl::slot_target::EspImageRules this_chip() noexcept;

} // namespace adl::esp_idf
