// SPDX-License-Identifier: GPL-3.0-or-later
// The Ethernet controller of Espressif's emulator (QEMU's "open_eth"). A real ESP32-S3 has none:
// there, connect an SPI Ethernet chip, or use a network over USB.
#include "ethernet.hpp"

#include <array>
#include <cstdint>

namespace example
{

esp_eth_handle_t make_ethernet_driver() noexcept
{
    const eth_mac_config_t mac = ETH_MAC_DEFAULT_CONFIG();
    eth_phy_config_t phy = ETH_PHY_DEFAULT_CONFIG();
    phy.autonego_timeout_ms = 100; // the emulated PHY never says that it has finished
    const esp_eth_config_t config = ETH_DEFAULT_CONFIG(esp_eth_mac_new_openeth(&mac), esp_eth_phy_new_generic(&phy));
    esp_eth_handle_t driver = nullptr;
    std::array<std::uint8_t, 6> address{0x02, 0, 0, 0, 0, 0x01};
    if (esp_eth_driver_install(&config, &driver) != ESP_OK ||
        esp_eth_ioctl(driver, ETH_CMD_S_MAC_ADDR, address.data()) != ESP_OK)
    {
        return nullptr;
    }
    return driver;
}

} // namespace example
