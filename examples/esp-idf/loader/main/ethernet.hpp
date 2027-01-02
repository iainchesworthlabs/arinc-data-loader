// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <esp_eth.h>

namespace example
{

// The driver of this chip's Ethernet controller and its PHY, not started, or null
// (ethernet_open_eth.cpp, ethernet_esp32p4.cpp).
[[nodiscard]] esp_eth_handle_t make_ethernet_driver() noexcept;

// A fixed address (menuconfig, "ADL loader example") on that driver. The driver is made the first
// time and kept.
[[nodiscard]] bool start_ethernet() noexcept;
[[nodiscard]] bool ethernet_is_up() noexcept;
void stop_ethernet() noexcept;

} // namespace example
