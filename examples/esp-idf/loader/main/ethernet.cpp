// SPDX-License-Identifier: GPL-3.0-or-later
#include "ethernet.hpp"

#include <esp_event.h>
#include <esp_netif.h>
#include <sdkconfig.h>

namespace example
{
namespace
{

esp_eth_handle_t driver = nullptr;
esp_netif_t* network = nullptr;

[[nodiscard]] bool make_interface() noexcept
{
    if (esp_netif_init() != ESP_OK || esp_event_loop_create_default() != ESP_OK)
    {
        return false;
    }
    const esp_netif_config_t config = ESP_NETIF_DEFAULT_ETH();
    esp_netif_t* const interface = esp_netif_new(&config);
    esp_eth_handle_t made = make_ethernet_driver();
    if (interface == nullptr || made == nullptr || esp_netif_attach(interface, esp_eth_new_netif_glue(made)) != ESP_OK)
    {
        return false;
    }
    esp_netif_ip_info_t address{};
    if (esp_netif_str_to_ip4(CONFIG_LOADER_ADDRESS, &address.ip) != ESP_OK ||
        esp_netif_str_to_ip4(CONFIG_LOADER_NETMASK, &address.netmask) != ESP_OK ||
        esp_netif_dhcpc_stop(interface) != ESP_OK || esp_netif_set_ip_info(interface, &address) != ESP_OK)
    {
        return false;
    }
    driver = made;
    network = interface;
    return true;
}

} // namespace

bool start_ethernet() noexcept
{
    static const bool made = make_interface();
    return made && esp_eth_start(driver) == ESP_OK;
}

bool ethernet_is_up() noexcept
{
    return network != nullptr && esp_netif_is_netif_up(network);
}

void stop_ethernet() noexcept
{
    if (driver != nullptr)
    {
        static_cast<void>(esp_eth_stop(driver)); // an error says that it was not started
    }
}

} // namespace example
