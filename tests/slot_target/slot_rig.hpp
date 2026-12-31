// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// A board and its flash slot in memory, and the ESP-IDF image that is loaded into it.

#include "adl/slot_target/esp_image.hpp"
#include "adl/slot_target/loader_program.hpp"
#include "rig.hpp"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace adl::test
{

inline void put(Bytes& bytes, std::size_t at, std::uint32_t value, std::size_t size)
{
    for (std::size_t i = 0; i < size; ++i)
    {
        bytes.at(at + i) = static_cast<std::byte>((value >> (8 * i)) & 0xFFU);
    }
}

inline void put(Bytes& bytes, std::size_t at, std::string_view text)
{
    for (const char c : text)
    {
        bytes.at(at++) = static_cast<std::byte>(c);
    }
}

// An image as far as a board can tell from its start, for an ESP32-S3 of revision 0.0 to 0.99, with
// `custom` as the project's own description. The offsets are the ones of ESP-IDF's
// esp_image_header_t, esp_image_segment_header_t and esp_app_desc_t, written out here again and not
// taken from the code under test.
[[nodiscard]] inline Bytes make_esp_image(std::size_t size, std::string_view project = "flight", std::uint16_t chip = 9,
                                          std::string_view custom = "board-A")
{
    Bytes image = pattern(size, 77);
    std::fill_n(image.begin(), 288, std::byte{0});
    put(image, 0, 0xE9, 1);
    put(image, 1, 5, 1); // segments
    put(image, 12, chip, 2);
    put(image, 15, 0, 2);
    put(image, 17, 99, 2);
    put(image, 28, 4096, 4); // the first segment's length
    put(image, 32, 0xABCD5432, 4);
    put(image, 36, 3, 4); // secure version
    put(image, 48, "1.2.3");
    put(image, 80, project);
    put(image, 288, custom);
    return image;
}

class MemorySlot final : public adl::slot_target::ImageSlot
{
public:
    Bytes flash = pattern(5000, 3);
    Bytes replaced; // what was in flash at the last begin()
    std::uint64_t size = std::uint64_t{256} * 1024;
    bool is_sound = true;
    bool selects_loader = true;
    std::vector<std::string> calls; // without the writes
    std::string_view fail_begin;
    std::string_view fail_write;
    std::string_view fail_finish;
    bool fail_select = false;
    std::function<void()> on_write = [] {};

    std::uint64_t capacity() const noexcept override
    {
        return size;
    }
    adl::slot_target::SlotResult begin() noexcept override
    {
        calls.emplace_back("begin");
        is_sound = false;
        selects_loader = true;
        replaced = std::move(flash);
        flash.clear();
        return result(fail_begin);
    }
    adl::slot_target::SlotResult write(std::span<const std::byte> bytes) noexcept override
    {
        flash.insert(flash.end(), bytes.begin(), bytes.end());
        on_write();
        return result(fail_write);
    }
    adl::slot_target::SlotResult finish() noexcept override
    {
        calls.emplace_back("finish");
        is_sound = fail_finish.empty();
        return result(fail_finish);
    }
    void discard() noexcept override
    {
        calls.emplace_back("discard");
        is_sound = false;
    }
    adl::slot_target::SlotResult select() noexcept override
    {
        calls.emplace_back("select");
        if (fail_select || !is_sound)
        {
            return std::unexpected(std::string_view{"not selected"});
        }
        selects_loader = false;
        return {};
    }
    bool sound() noexcept override
    {
        return is_sound;
    }
    bool loader_selected() noexcept override
    {
        return selects_loader;
    }

private:
    static adl::slot_target::SlotResult result(std::string_view failure)
    {
        if (!failure.empty())
        {
            return std::unexpected(failure);
        }
        return {};
    }
};

class MemoryBoard final : public adl::slot_target::LoaderBoard
{
public:
    std::function<bool()> armed = [] { return false; };
    std::optional<std::string_view> refuse_loads;
    std::string installed = "OLD-PART";
    std::size_t start_bytes_seen = 0;
    bool network_works = true;
    std::function<void()> on_network_off = [] {};
    int networks_on = 0;
    int network_starts = 0;
    std::vector<adl::slot_target::LoaderState> states;

    std::optional<std::string_view> refusal() noexcept override
    {
        return armed() ? std::optional<std::string_view>{"the board is armed"} : std::nullopt;
    }
    std::optional<std::string_view> refuse_load(const adl::arinc665::HeaderFile&) noexcept override
    {
        return refuse_loads;
    }
    std::optional<std::string_view> refuse_image(std::span<const std::byte> start) noexcept override
    {
        start_bytes_seen = start.size();
        return adl::slot_target::refuse_esp_image(start, {9, 1, "flight", 2});
    }
    void on_erase() noexcept override
    {
        installed.clear();
    }
    void on_installed(std::string_view part_number) noexcept override
    {
        installed = part_number;
    }
    std::string_view installed_part_number() noexcept override
    {
        return installed;
    }
    bool start_network() noexcept override
    {
        ++networks_on;
        ++network_starts;
        return network_works;
    }
    void stop_network() noexcept override
    {
        --networks_on;
        on_network_off();
    }
    void on_state(adl::slot_target::LoaderState state) noexcept override
    {
        states.push_back(state);
    }
};

[[nodiscard]] inline adl::slot_target::SlotTargetConfig slot_config()
{
    adl::slot_target::SlotTargetConfig config;
    config.hardware_id = "ACME";
    config.position = "L";
    config.literal_name = "FLIGHT COMPUTER";
    config.manufacturer = "ACM";
    config.serial_number = "SN-0001";
    return config;
}

} // namespace adl::test
