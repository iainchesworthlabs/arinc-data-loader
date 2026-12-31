// SPDX-License-Identifier: GPL-3.0-or-later
#include "adl/esp_idf/host.hpp"

#include "freertos/environment.hpp"

#include <sdkconfig.h>

#include <utility>

namespace adl::esp_idf
{

std::unique_ptr<adl::platform::Host> make_host() noexcept
{
    adl::platform::freertos::set_environment({nullptr, CONFIG_LWIP_TCPIP_TASK_PRIO});
    auto host = adl::platform::make_host();
    return host ? std::move(*host) : nullptr;
}

} // namespace adl::esp_idf
