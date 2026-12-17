// SPDX-License-Identifier: GPL-3.0-or-later
#include "fake_host.hpp"

namespace adl::fake
{

FakeHost::FakeHost(FakeWorld& world, FakeNetwork& network, platform::Ipv4Address address)
    : clock_(world), threads_(world), network_(network, address), ipc_(threads_), processes_(world, files_)
{
}

} // namespace adl::fake
