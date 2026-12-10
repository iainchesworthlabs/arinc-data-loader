// SPDX-License-Identifier: GPL-3.0-or-later
// An ARINC 615A target on FreeRTOS. It starts lwIP with an Ethernet interface, mounts littlefs,
// then serves data loaders with the reference equipment: a load that arrives whole and checks is
// kept in /adl/installed/<part number>. Real equipment replaces the reference equipment with a
// TargetApplication of its own (adl/arinc615a/target.hpp), and the TAP interface and the file
// system in RAM with its Ethernet driver and its flash.
//
//   adl_freertos_target [tap device, default zeth]

#include "adl/arinc615a/target.hpp"
#include "adl/arinc615a/target_runner.hpp"
#include "adl/platform/host.hpp"
#include "adl/target_reference/reference_equipment.hpp"
#include "freertos/environment.hpp"
#include "ram_file_system.hpp"
#include "tap_interface.hpp"

#include <lwip/tcpip.h>

#include <FreeRTOS.h>
#include <semphr.h>
#include <task.h>

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <string_view>
#include <vector>

extern "C" void adl_freertos_assert_failed(const char* file, int line)
{
    std::fprintf(stderr, "FreeRTOS assertion failed at %s:%d\n", file, line);
    std::fflush(stderr);
    std::abort();
}

namespace
{

// Who the target says it is. Set these for your equipment.
constexpr std::string_view thw_id_pos = "HNPFMS_L";
constexpr std::string_view hardware_id = "HNPFMS";
constexpr std::string_view type_name = "FMS";
constexpr std::string_view position = "L";
constexpr std::string_view literal_name = "FMS LEFT";
constexpr std::string_view manufacturer = "HNP";
constexpr std::string_view serial_number = "SN-0001";

constexpr example::InterfaceAddress address{{192, 0, 2, 1}, {255, 255, 255, 0}, {192, 0, 2, 2}};

// The "flash": 4 KB blocks, 8 MB, in RAM. What is installed is gone when the program ends.
constexpr std::size_t block_size = 4096;
constexpr std::size_t block_count = 2048;

constexpr configSTACK_DEPTH_TYPE target_stack_words = 65536;

class PrintConsole final : public adl::target_reference::Console
{
public:
    void line(std::string_view text) noexcept override
    {
        std::printf("%.*s\n", static_cast<int>(text.size()), text.data());
        std::fflush(stdout);
    }
};

void stack_is_up(void* done)
{
    xSemaphoreGive(static_cast<SemaphoreHandle_t>(done));
}

int run(const char* tap_device)
{
    SemaphoreHandle_t up = xSemaphoreCreateBinary();
    tcpip_init(&stack_is_up, up);
    xSemaphoreTake(up, portMAX_DELAY);
    vSemaphoreDelete(up);
    if (!example::start_tap_interface(tap_device, address))
    {
        std::fprintf(stderr, "the TAP device %s could not be opened\n", tap_device);
        return 1;
    }

    static adl::test::RamFileSystem file_system(block_size, block_count);
    if (!file_system.ok())
    {
        std::fprintf(stderr, "the file system could not be made and mounted\n");
        return 1;
    }
    adl::platform::freertos::Environment environment;
    environment.file_system = file_system.get();
    environment.network_task_priority = TCPIP_THREAD_PRIO;
    adl::platform::freertos::set_environment(environment);

    auto host = adl::platform::make_host();
    if (!host)
    {
        std::fprintf(stderr, "the platform could not be started\n");
        return 1;
    }

    static PrintConsole console;
    static adl::target_reference::ReferenceEquipment equipment((*host)->files(), "/adl", literal_name, serial_number,
                                                               console);
    if (!equipment.prepare())
    {
        std::fprintf(stderr, "the storage cannot be used\n");
        return 1;
    }

    adl::arinc615a::TargetConfig config;
    config.thw_id_pos = thw_id_pos;
    config.identity = adl::arinc615a::FindAnswer{hardware_id, type_name, position, literal_name, manufacturer};
    // A block and its headers in one Ethernet frame: no IP fragments to put back together.
    config.max_block_size = 1468;

    static std::vector<std::byte> workspace(adl::arinc615a::Target::workspace_bytes(config));
    static adl::arinc615a::Target target(config, workspace, equipment.services());
    if (!target.start())
    {
        std::fprintf(stderr, "the target's configuration is not valid\n");
        return 1;
    }

    std::printf("serving %.*s on port 59\n", static_cast<int>(thw_id_pos.size()), thw_id_pos.data());
    std::fflush(stdout);
    const auto served = adl::arinc615a::serve(**host, target);
    std::printf("stopped serving (%d)\n", served ? 0 : static_cast<int>(served.error().stage));
    return served ? 0 : 1;
}

void target_task(void* tap_device)
{
    const int status = run(static_cast<const char*>(tap_device));
    std::fflush(stdout);
    // The process ends here; the scheduler has no way back to main.
    std::exit(status);
}

} // namespace

int main(int argc, char** argv)
{
    static char default_device[] = "zeth";
    char* device = argc > 1 ? argv[1] : default_device;
    if (xTaskCreate(&target_task, "target", target_stack_words, device, 2, nullptr) != pdPASS)
    {
        std::fprintf(stderr, "no task for the target\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
