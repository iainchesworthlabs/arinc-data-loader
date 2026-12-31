// SPDX-License-Identifier: GPL-3.0-or-later
// The loader program of an ESP32 board. The bootloader starts it when the boot data selects it, or
// when the application cannot start. It puts one application image into flash and restarts.

#include "adl/esp_idf/host.hpp"
#include "adl/esp_idf/ota_slot.hpp"
#include "adl/slot_target/loader_program.hpp"
#include "example_board.hpp"

#include <esp_partition.h>
#include <esp_system.h>
#include <nvs_flash.h>
#include <sdkconfig.h>

#include <chrono>
#include <cstdio>

extern "C" void app_main()
{
    // Put the outputs of the board in their safe state here, before anything else.

    if (nvs_flash_init() != ESP_OK)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ESP_ERROR_CHECK(nvs_flash_init());
    }
    const esp_partition_t* const partition =
        esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, nullptr);
    if (partition == nullptr)
    {
        std::printf("the partition table has no application partition\n");
        return;
    }
    const auto host = adl::esp_idf::make_host();
    if (!host)
    {
        std::printf("not enough memory\n");
        return;
    }

    static adl::esp_idf::OtaSlot slot(*partition);
    static example::ExampleBoard board;
    adl::slot_target::LoaderProgramConfig config;
    config.loader.target.hardware_id = CONFIG_LOADER_HARDWARE_ID;
    config.loader.target.position = CONFIG_LOADER_POSITION;
    config.loader.target.literal_name = "ADL EXAMPLE";
    config.loader.target.manufacturer = "ADL";
    config.loader.target.serial_number = "SN-0001";
    config.loader.idle_limit = std::chrono::seconds(CONFIG_LOADER_WAIT_SECONDS);

    adl::slot_target::run_loader_program(*host, board, slot, config);
    esp_restart();
}
