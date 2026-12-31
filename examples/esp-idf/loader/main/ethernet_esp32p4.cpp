// SPDX-License-Identifier: GPL-3.0-or-later
// The Ethernet controller of the ESP32-P4, with an RMII PHY on the pins that ESP-IDF gives by
// default, which are the ones of Espressif's ESP32-P4-Function-EV-Board. Change them here for
// another board. Built, but not yet run on a board.
#include "ethernet.hpp"

#include <esp_eth_mac_esp.h>
#include <sdkconfig.h>

namespace example
{

esp_eth_handle_t make_ethernet_driver() noexcept
{
    const eth_mac_config_t mac = ETH_MAC_DEFAULT_CONFIG();
    const eth_esp32_emac_config_t pins = ETH_ESP32_EMAC_DEFAULT_CONFIG();
    eth_phy_config_t phy = ETH_PHY_DEFAULT_CONFIG();
    phy.phy_addr = CONFIG_LOADER_PHY_ADDRESS;
    phy.reset_gpio_num = CONFIG_LOADER_PHY_RESET_GPIO;
    const esp_eth_config_t config =
        ETH_DEFAULT_CONFIG(esp_eth_mac_new_esp32(&pins, &mac), esp_eth_phy_new_generic(&phy));
    esp_eth_handle_t driver = nullptr;
    return esp_eth_driver_install(&config, &driver) == ESP_OK ? driver : nullptr;
}

} // namespace example
