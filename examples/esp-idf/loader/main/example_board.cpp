// SPDX-License-Identifier: GPL-3.0-or-later
#include "example_board.hpp"

#include "adl/esp_idf/ota_slot.hpp"
#include "ethernet.hpp"

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <nvs.h>
#include <sdkconfig.h>

#include <algorithm>
#include <cstdio>

namespace example
{
namespace
{

using adl::slot_target::LoaderState;

// Where the part number of the installed load is kept. The application can read it too.
constexpr const char* name_space = "adl";
constexpr const char* part_number_key = "part_number";

template <typename Change>
void change_storage(Change&& change) noexcept
{
    nvs_handle_t storage = 0;
    if (nvs_open(name_space, NVS_READWRITE, &storage) == ESP_OK)
    {
        change(storage);
        static_cast<void>(nvs_commit(storage));
        nvs_close(storage);
    }
}

[[nodiscard]] const char* text(LoaderState state) noexcept
{
    switch (state)
    {
    case LoaderState::checking:
        return "checking";
    case LoaderState::serving:
        return "serving at " CONFIG_LOADER_ADDRESS;
    case LoaderState::fault:
        return "fault: there is no application that can start";
    case LoaderState::no_network:
        return "the network did not start";
    case LoaderState::restarting:
        return "restarting into the application";
    }
    return "unknown";
}

} // namespace

std::optional<std::string_view> ExampleBoard::refusal() noexcept
{
    return std::nullopt; // this board has no arm switch
}

std::optional<std::string_view> ExampleBoard::refuse_image(std::span<const std::byte> start) noexcept
{
    adl::slot_target::EspImageRules rules = adl::esp_idf::this_chip();
    rules.project_name = CONFIG_LOADER_PROJECT_NAME;
    return adl::slot_target::refuse_esp_image(start, rules);
}

void ExampleBoard::on_erase() noexcept
{
    change_storage([](nvs_handle_t storage) { static_cast<void>(nvs_erase_key(storage, part_number_key)); });
}

void ExampleBoard::on_installed(std::string_view part_number) noexcept
{
    std::array<char, 255> text{};
    std::copy_n(part_number.begin(), std::min(part_number.size(), text.size() - 1), text.begin());
    change_storage([&text](nvs_handle_t storage)
                   { static_cast<void>(nvs_set_str(storage, part_number_key, text.data())); });
}

std::string_view ExampleBoard::installed_part_number() noexcept
{
    part_number_.fill('\0');
    nvs_handle_t storage = 0;
    if (nvs_open(name_space, NVS_READONLY, &storage) == ESP_OK)
    {
        std::size_t size = part_number_.size();
        if (nvs_get_str(storage, part_number_key, part_number_.data(), &size) != ESP_OK)
        {
            part_number_.fill('\0');
        }
        nvs_close(storage);
    }
    return part_number_.data();
}

void ExampleBoard::on_event(adl::arinc615a::TargetEvent event, std::string_view subject) noexcept
{
    std::printf("%s: %.*s\n", adl::arinc615a::to_string(event), static_cast<int>(subject.size()), subject.data());
}

bool ExampleBoard::start_network() noexcept
{
    // The link comes up some time after the start: a frame that arrives before that is lost, and FIND
    // sends only one. With no cable this gives up, and the loader calls it again.
    constexpr TickType_t look_again = pdMS_TO_TICKS(10);
    constexpr TickType_t limit = pdMS_TO_TICKS(5000);
    if (!start_ethernet())
    {
        return false;
    }
    for (TickType_t waited = 0; !ethernet_is_up(); waited += look_again)
    {
        if (waited >= limit || refusal())
        {
            return false;
        }
        vTaskDelay(look_again);
    }
    return true;
}

void ExampleBoard::stop_network() noexcept
{
    stop_ethernet();
}

void ExampleBoard::on_state(LoaderState state) noexcept
{
    std::printf("%s\n", text(state));
    std::fflush(stdout);
}

} // namespace example
