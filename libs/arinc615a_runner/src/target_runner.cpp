// SPDX-License-Identifier: GPL-3.0-or-later
#include "adl/arinc615a/target_runner.hpp"

#include "adl/arinc615a/runner.hpp"

#include <algorithm>
#include <array>
#include <span>
#include <utility>
#include <vector>

namespace adl::arinc615a
{
namespace
{

using adl::platform::Owned;
using adl::platform::UdpSocket;

[[nodiscard]] adl::platform::Endpoint to_platform(const Endpoint& endpoint) noexcept
{
    return adl::platform::Endpoint{adl::platform::Ipv4Address{endpoint.address.octets}, endpoint.port};
}

[[nodiscard]] Endpoint from_platform(const adl::platform::Endpoint& endpoint) noexcept
{
    return Endpoint{Address{endpoint.address.octets}, endpoint.port};
}

// The sockets the target uses: control, FIND, and one for each slot, opened when the slot
// first sends and closed when the target says.
class TargetSockets
{
public:
    // What a gathered socket is: a slot, or one of the two below.
    static constexpr std::size_t control_owner = Target::slot_count;
    static constexpr std::size_t find_owner = Target::slot_count + 1;
    static constexpr std::size_t capacity = Target::slot_count + 2;

    TargetSockets(adl::platform::Network& network, adl::platform::Ipv4Address local) noexcept
        : network_(network), local_(local)
    {
    }

    [[nodiscard]] adl::platform::Result<void> open(std::size_t owner, const adl::platform::UdpOptions& options) noexcept
    {
        auto opened = network_.open_udp(options);
        if (!opened)
        {
            return std::unexpected(opened.error());
        }
        sockets_[owner] = std::move(*opened);
        return {};
    }

    // A datagram that cannot be sent is a lost datagram, which the target's time-outs are for.
    void execute(std::span<const Command> commands) noexcept
    {
        for (const Command& command : commands)
        {
            switch (command.kind)
            {
            case Command::Kind::send_from_control:
                send(control_owner, command.to, command.bytes);
                break;
            case Command::Kind::send_from_slot:
                if (!sockets_[command.slot])
                {
                    adl::platform::UdpOptions options; // any free port
                    options.local.address = local_;
                    if (!open(command.slot, options))
                    {
                        break;
                    }
                }
                send(command.slot, command.to, command.bytes);
                break;
            case Command::Kind::release_slot:
                sockets_[command.slot].reset();
                break;
            }
        }
    }

    void send(std::size_t owner, const Endpoint& to, std::span<const std::byte> bytes) noexcept
    {
        if (sockets_[owner])
        {
            static_cast<void>(sockets_[owner]->send_to(to_platform(to), bytes));
        }
    }

    [[nodiscard]] UdpSocket* find(std::size_t owner) noexcept
    {
        return sockets_[owner].get();
    }

    std::size_t gather(std::array<UdpSocket*, capacity>& sockets, std::array<std::size_t, capacity>& owners) noexcept
    {
        std::size_t count = 0;
        for (std::size_t i = 0; i < capacity; ++i)
        {
            if (sockets_[i])
            {
                sockets[count] = sockets_[i].get();
                owners[count++] = i;
            }
        }
        return count;
    }

private:
    adl::platform::Network& network_;
    adl::platform::Ipv4Address local_;
    std::array<Owned<UdpSocket>, capacity> sockets_;
};

} // namespace

std::expected<void, TargetRunError> serve(adl::platform::Host& host, Target& target,
                                          const TargetRunOptions& options) noexcept
{
    auto& network = host.network();
    auto& clock = host.clock();
    TargetSockets sockets(network, options.local_address);

    adl::platform::UdpOptions control;
    control.local = adl::platform::Endpoint{options.local_address, target.control_port()};
    if (const auto opened = sockets.open(TargetSockets::control_owner, control); !opened)
    {
        return std::unexpected(TargetRunError{TargetRunError::Stage::control_socket, opened.error().code});
    }
    if (options.find_port != 0)
    {
        adl::platform::UdpOptions find;
        find.local = adl::platform::Endpoint{options.local_address, options.find_port};
        find.allow_broadcast = true;
        find.reuse_address = true; // a data loader on this machine listens on the port too
        if (const auto opened = sockets.open(TargetSockets::find_owner, find); !opened)
        {
            return std::unexpected(TargetRunError{TargetRunError::Stage::find_socket, opened.error().code});
        }
    }

    std::vector<std::byte> buffer(target.datagram_buffer_bytes());
    std::array<UdpSocket*, TargetSockets::capacity> waiting{};
    std::array<std::size_t, TargetSockets::capacity> owners{};
    std::array<bool, TargetSockets::capacity> ready{};

    while (options.controller == nullptr || !options.controller->stop_requested())
    {
        Instant now = to_instant(clock.now());
        Duration timeout = Duration::max();
        if (const Instant wake = target.next_wake(); wake != never)
        {
            timeout = wake > now ? wake - now : Duration::zero();
        }
        if (options.controller != nullptr)
        {
            timeout = std::min(timeout, options.poll_interval);
        }
        const std::size_t count = sockets.gather(waiting, owners);
        const auto waited =
            network.wait_readable(std::span<UdpSocket* const>{waiting}.first(count), adl::platform::Duration{timeout},
                                  std::span<bool>{ready}.first(count));
        if (!waited)
        {
            if (waited.error().code == adl::platform::ErrorCode::interrupted)
            {
                continue;
            }
            return std::unexpected(TargetRunError{TargetRunError::Stage::wait, waited.error().code});
        }
        now = to_instant(clock.now());
        for (std::size_t i = 0; *waited != 0 && i < count; ++i)
        {
            // An earlier datagram of this round may have closed this socket.
            UdpSocket* const socket = ready[i] ? sockets.find(owners[i]) : nullptr;
            if (socket == nullptr)
            {
                continue;
            }
            const auto datagram = socket->receive_from(buffer, adl::platform::Duration::zero());
            if (!datagram || datagram->truncated)
            {
                continue;
            }
            const std::span<const std::byte> bytes{buffer.data(), datagram->size};
            const Endpoint from = from_platform(datagram->source);
            if (owners[i] == TargetSockets::find_owner)
            {
                if (const auto answer = target.answer_find(bytes); !answer.empty())
                {
                    sockets.send(TargetSockets::find_owner, from, answer);
                }
                continue;
            }
            if (owners[i] == TargetSockets::control_owner)
            {
                target.on_control_datagram(now, from, bytes);
            }
            else
            {
                target.on_transfer_datagram(now, owners[i], from, bytes);
            }
            sockets.execute(target.take_commands());
        }
        if (options.controller != nullptr)
        {
            options.controller->on_poll(target, now);
            sockets.execute(target.take_commands());
        }
        target.on_timer(now);
        sockets.execute(target.take_commands());
    }
    return {};
}

} // namespace adl::arinc615a
