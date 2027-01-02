// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// lwIP's Ethernet interface on a Linux TAP device, for the kernel's POSIX simulator port. On a
// board, the network interface of your Ethernet driver takes its place.

#include <cstdint>

namespace example
{

struct Ipv4
{
    std::uint8_t a;
    std::uint8_t b;
    std::uint8_t c;
    std::uint8_t d;
};

struct InterfaceAddress
{
    Ipv4 address;
    Ipv4 netmask;
    Ipv4 gateway;
};

// Opens the TAP device `name`, which must exist, adds it to lwIP as the default interface and
// starts the task that receives from it. Call it once, after tcpip_init.
[[nodiscard]] bool start_tap_interface(const char* name, const InterfaceAddress& address) noexcept;

} // namespace example
