// SPDX-License-Identifier: GPL-3.0-or-later
#include <esp_app_desc.h>
#include <esp_ota_ops.h>

#include <cstdio>

extern "C" void app_main()
{
    std::printf("application %s runs from %s\n", esp_app_get_description()->version,
                esp_ota_get_running_partition()->label);
    std::fflush(stdout);
}
