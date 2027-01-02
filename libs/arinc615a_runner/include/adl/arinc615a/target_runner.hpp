// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Runs a Target over the platform's sockets and clock: the target's counterpart of Runner. It
// opens the control port and the FIND port, and one socket per transfer, waits on all of them
// from one thread, hands each datagram and the time to the Target and carries out what it
// answers with. It is blocking and single-threaded, like Runner.

#include "adl/arinc615a/limits.hpp"
#include "adl/arinc615a/target.hpp"
#include "adl/platform/error.hpp"
#include "adl/platform/host.hpp"

#include <chrono>
#include <cstdint>
#include <expected>

namespace adl::arinc615a
{

// Polled by serve() between waits, on its thread.
class TargetController
{
public:
    virtual ~TargetController() = default;

    // True makes serve() return.
    [[nodiscard]] virtual bool stop_requested() noexcept
    {
        return false;
    }

    // May make one call that drives the target each time (complete_install() or abort()): the
    // runner carries out the commands that call left.
    virtual void on_poll(Target& /*target*/, Instant /*now*/) noexcept {}
};

struct TargetRunOptions
{
    TargetController* controller = nullptr;
    // The interface the sockets are bound to. 0.0.0.0 listens on every interface, which a data
    // loader on the network, and a FIND broadcast, need.
    adl::platform::Ipv4Address local_address = adl::platform::Ipv4Address::any();
    // The port FIND is answered on: 1001 by the standard. 0: FIND is not answered.
    std::uint16_t find_port = adl::arinc615a::find_port;
    // How often a controller is polled while nothing else is happening.
    Duration poll_interval = std::chrono::milliseconds(100);
};

// Why serve() stopped other than being asked to.
struct TargetRunError
{
    enum class Stage : std::uint8_t
    {
        control_socket, // the control port could not be opened
        find_socket,    // the FIND port could not be opened
        wait,           // waiting on the sockets failed
    };
    Stage stage = Stage::control_socket;
    adl::platform::ErrorCode platform = adl::platform::ErrorCode::other;
};

// Serves data loaders with `target`, which has been started, until the controller says to stop;
// without a controller, for ever.
[[nodiscard]] std::expected<void, TargetRunError> serve(adl::platform::Host& host, Target& target,
                                                        const TargetRunOptions& options = {}) noexcept;

} // namespace adl::arinc615a
