// SPDX-License-Identifier: GPL-3.0-or-later
#include "tap_interface.hpp"

#include <linux/if.h>
#include <linux/if_tun.h>
#include <lwip/etharp.h>
#include <lwip/netif.h>
#include <lwip/pbuf.h>
#include <lwip/tcpip.h>
#include <netif/ethernet.h>
#include <sys/ioctl.h>

#include <FreeRTOS.h>
#include <fcntl.h>
#include <task.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstring>
#include <string_view>

namespace example
{
namespace
{

// An Ethernet header and 1500 bytes.
constexpr std::size_t frame_bytes = 1514;

int tap = -1;
netif interface_of_tap{};

err_t send_frame(netif* /*interface*/, pbuf* packet)
{
    std::array<std::byte, frame_bytes> frame{};
    if (packet->tot_len > frame.size())
    {
        return ERR_BUF;
    }
    const u16_t length = pbuf_copy_partial(packet, frame.data(), packet->tot_len, 0);
    return ::write(tap, frame.data(), length) == length ? ERR_OK : ERR_IF;
}

err_t initialise(netif* interface)
{
    interface->name[0] = 't';
    interface->name[1] = 'p';
    interface->output = etharp_output;
    interface->linkoutput = send_frame;
    interface->mtu = 1500;
    // A locally administered address.
    constexpr std::array<u8_t, ETH_HWADDR_LEN> hardware_address{0x02, 0x00, 0x00, 0x00, 0x06, 0x15};
    std::copy(hardware_address.begin(), hardware_address.end(), interface->hwaddr);
    interface->hwaddr_len = ETH_HWADDR_LEN;
    interface->flags = NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP | NETIF_FLAG_ETHERNET;
    return ERR_OK;
}

// Reads the device without blocking, and sleeps a tick when there is nothing: a task of the
// simulator that blocked in a Linux call would keep every task below it from running.
void receive(void* /*argument*/)
{
    std::array<std::byte, frame_bytes> frame{};
    for (;;)
    {
        const auto length = ::read(tap, frame.data(), frame.size());
        if (length <= 0)
        {
            vTaskDelay(1);
            continue;
        }
        pbuf* packet = pbuf_alloc(PBUF_RAW, static_cast<u16_t>(length), PBUF_POOL);
        if (packet == nullptr)
        {
            continue; // lost, as on a wire; the sender tries again
        }
        if (pbuf_take(packet, frame.data(), static_cast<u16_t>(length)) != ERR_OK ||
            interface_of_tap.input(packet, &interface_of_tap) != ERR_OK)
        {
            pbuf_free(packet);
        }
    }
}

[[nodiscard]] int open_tap(std::string_view name) noexcept
{
    ifreq request{};
    if (name.empty() || name.size() >= sizeof request.ifr_name)
    {
        return -1;
    }
    const int device = ::open("/dev/net/tun", O_RDWR | O_NONBLOCK);
    if (device < 0)
    {
        return -1;
    }
    std::copy(name.begin(), name.end(), request.ifr_name);
    request.ifr_flags = IFF_TAP | IFF_NO_PI;
    if (::ioctl(device, TUNSETIFF, &request) < 0)
    {
        ::close(device);
        return -1;
    }
    return device;
}

[[nodiscard]] ip4_addr_t to_lwip(const Ipv4& address) noexcept
{
    ip4_addr_t result{};
    IP4_ADDR(&result, address.a, address.b, address.c, address.d);
    return result;
}

} // namespace

bool start_tap_interface(const char* name, const InterfaceAddress& address) noexcept
{
    tap = open_tap(name);
    if (tap < 0)
    {
        return false;
    }
    const ip4_addr_t own = to_lwip(address.address);
    const ip4_addr_t netmask = to_lwip(address.netmask);
    const ip4_addr_t gateway = to_lwip(address.gateway);

    LOCK_TCPIP_CORE();
    const bool added =
        netif_add(&interface_of_tap, &own, &netmask, &gateway, nullptr, &initialise, &tcpip_input) != nullptr;
    if (added)
    {
        netif_set_default(&interface_of_tap);
        netif_set_up(&interface_of_tap);
        netif_set_link_up(&interface_of_tap);
    }
    UNLOCK_TCPIP_CORE();

    return added && xTaskCreate(&receive, "tap", 4096, nullptr, TCPIP_THREAD_PRIO - 1, nullptr) == pdPASS;
}

} // namespace example
