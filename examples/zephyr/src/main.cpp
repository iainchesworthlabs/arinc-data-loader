// SPDX-License-Identifier: GPL-3.0-or-later
// An ARINC 615A target on Zephyr. It mounts littlefs on the board's storage partition, then
// serves data loaders with the reference equipment: a load that arrives whole and checks is kept
// in /lfs/adl/installed/<part number>. Real equipment replaces the reference equipment with a
// TargetApplication of its own (adl/arinc615a/target.hpp).

#include "adl/arinc615a/target.hpp"
#include "adl/arinc615a/target_runner.hpp"
#include "adl/platform/host.hpp"
#include "adl/target_reference/reference_equipment.hpp"

#include <zephyr/fs/fs.h>
#include <zephyr/fs/littlefs.h>
#include <zephyr/kernel.h>
#include <zephyr/storage/flash_map.h>
#include <zephyr/sys/printk.h>

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

FS_LITTLEFS_DECLARE_DEFAULT_CONFIG(target_storage);

namespace
{

fs_mount_t storage_mount;

// Mounts the storage as it is, and formats it only when there is no file system on it yet, so
// that what was installed is still there after a restart.
[[nodiscard]] bool mount_storage()
{
    const auto partition = static_cast<std::uintptr_t>(DT_FIXED_PARTITION_ID(DT_NODELABEL(storage_partition)));
    storage_mount.type = FS_LITTLEFS;
    storage_mount.mnt_point = "/lfs";
    storage_mount.fs_data = &target_storage;
    storage_mount.storage_dev = reinterpret_cast<void*>(partition);
    if (fs_mount(&storage_mount) == 0)
    {
        return true;
    }
    if (const int error = fs_mkfs(FS_LITTLEFS, partition, &target_storage, 0); error != 0)
    {
        printk("fs_mkfs failed: %d\n", error);
        return false;
    }
    if (const int error = fs_mount(&storage_mount); error != 0)
    {
        printk("fs_mount failed: %d\n", error);
        return false;
    }
    return true;
}

class KernelConsole final : public adl::target_reference::Console
{
public:
    void line(std::string_view text) noexcept override
    {
        printk("%.*s\n", static_cast<int>(text.size()), text.data());
    }
};

} // namespace

int main()
{
    if (!mount_storage())
    {
        return 1;
    }
    auto host = adl::platform::make_host();
    if (!host)
    {
        printk("the platform could not be started\n");
        return 1;
    }

    static KernelConsole console;
    static adl::target_reference::ReferenceEquipment equipment(
        (*host)->files(), "/lfs/adl", CONFIG_ADL_TARGET_LITERAL_NAME, CONFIG_ADL_TARGET_SERIAL_NUMBER, console);
    if (!equipment.prepare())
    {
        printk("the storage cannot be used\n");
        return 1;
    }

    adl::arinc615a::TargetConfig config;
    config.thw_id_pos = CONFIG_ADL_TARGET_THW_ID_POS;
    config.identity = adl::arinc615a::FindAnswer{CONFIG_ADL_TARGET_HARDWARE_ID, CONFIG_ADL_TARGET_TYPE_NAME,
                                                 CONFIG_ADL_TARGET_POSITION, CONFIG_ADL_TARGET_LITERAL_NAME,
                                                 CONFIG_ADL_TARGET_MANUFACTURER};
    // A block and its headers in one Ethernet frame: no IP fragments to put back together.
    config.max_block_size = 1468;

    static std::vector<std::byte> workspace(adl::arinc615a::Target::workspace_bytes(config));
    static adl::arinc615a::Target target(config, workspace, equipment.services());
    if (!target.start())
    {
        printk("the target's configuration is not valid\n");
        return 1;
    }

    printk("serving %s on port 59\n", CONFIG_ADL_TARGET_THW_ID_POS);
    const auto served = adl::arinc615a::serve(**host, target);
    printk("stopped serving (%d)\n", served ? 0 : static_cast<int>(served.error().stage));
    return served ? 0 : 1;
}
