// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "adl/platform/host.hpp"

#include <memory>

namespace adl::esp_idf
{

// The platform layer on ESP-IDF's FreeRTOS and lwIP, with no file system. It starts nothing: bring
// up esp_netif and an interface before a socket is opened. Null when there is no memory.
[[nodiscard]] std::unique_ptr<adl::platform::Host> make_host() noexcept;

} // namespace adl::esp_idf
