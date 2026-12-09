// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The data loader's real engine against the target's real engine, on the fake network: the
// loader runs through its Runner on one host, and the Target is an Agent at another address,
// driven by what arrives and by timers on the same clock.

#include "adl/arinc615a/target.hpp"
#include "rig.hpp"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace adl::test
{

// What the equipment under test does, and a record of what it was asked.
class FakeEquipment final : public TargetApplication
{
public:
    OperationAnswer answer;
    unsigned wait_requests = 0; // this many requests are told to wait a second first
    InstallResult install_result = InstallResult::installed;
    std::optional<std::string> refuse_upload;
    std::optional<std::string> refuse_header;
    std::vector<FileListing> listing;

    std::vector<OperationKind> requested;
    std::vector<std::string> installed;
    std::vector<std::string> abandoned;
    std::vector<StatusCode> ended;
    std::vector<std::pair<TargetEvent, std::string>> events;

    OperationAnswer on_operation_request(OperationKind kind) noexcept override
    {
        requested.push_back(kind);
        if (wait_requests != 0)
        {
            --wait_requests;
            return OperationAnswer{OperationAnswer::Decision::wait, {}, 1};
        }
        return answer;
    }
    ConfigurationList configuration() noexcept override
    {
        return ConfigurationList{hardware_};
    }
    std::optional<std::string_view> on_upload_request(const UploadRequest&) noexcept override
    {
        if (refuse_upload)
        {
            return *refuse_upload;
        }
        return std::nullopt;
    }
    std::optional<std::string_view> on_load_header(const LoadReference&,
                                                   const adl::arinc665::HeaderFile&) noexcept override
    {
        if (refuse_header)
        {
            return *refuse_header;
        }
        return std::nullopt;
    }
    InstallResult install(const LoadReference& load) noexcept override
    {
        installed.emplace_back(load.load_part_number_name);
        return install_result;
    }
    void abandon(const LoadReference& load) noexcept override
    {
        abandoned.emplace_back(load.load_part_number_name);
    }
    DownloadList downloadable_files() noexcept override
    {
        return DownloadList{listing};
    }
    void on_operation_end(OperationKind, StatusCode status) noexcept override
    {
        ended.push_back(status);
    }
    void on_event(TargetEvent event, std::string_view subject) noexcept override
    {
        events.emplace_back(event, std::string{subject});
    }

    [[nodiscard]] std::size_t count(TargetEvent event) const
    {
        return static_cast<std::size_t>(
            std::ranges::count_if(events, [event](const auto& entry) { return entry.first == event; }));
    }

private:
    std::array<HardwarePart, 2> parts_{{{"ACM47-1234-5678", "", "FMS 1 OPS"}, {"ACM47-8765-4321", "A", "FMS 1 DATA"}}};
    std::array<HardwareItem, 1> hardware_{{{"FMS LEFT", "SN-0001", parts_}}};
};

// A Target at an address of the fake network: its control port, its FIND port and a port for
// each slot.
class TargetNode final : public adl::fake::Agent
{
public:
    TargetNode(adl::fake::FakeWorld& world, adl::fake::FakeNetwork& network, adl::platform::Ipv4Address address)
        : world_(world), network_(network), address_(address)
    {
        network_.attach_agent(address_, *this);
    }
    ~TargetNode() override
    {
        network_.detach_agent(address_);
    }
    TargetNode(const TargetNode&) = delete;
    TargetNode& operator=(const TargetNode&) = delete;

    // Starts a target with this configuration and these services.
    [[nodiscard]] Result<void> start(const TargetConfig& config, const TargetServices& services)
    {
        workspace_.assign(Target::workspace_bytes(config), std::byte{0});
        target_ = std::make_unique<Target>(config, workspace_, services);
        return target_->start();
    }

    [[nodiscard]] Target& target()
    {
        return *target_;
    }

    // Calls the target (to complete an installation, or to abort) and carries out the result.
    template <typename Call>
    void drive(Call&& call)
    {
        call(*target_, now());
        execute();
        arm();
    }

    void on_datagram(adl::platform::Instant, const adl::platform::Endpoint& from, const adl::platform::Endpoint& to,
                     std::span<const std::byte> payload) override
    {
        if (!target_)
        {
            return;
        }
        const Endpoint source{Address{from.address.octets}, from.port};
        if (to.port == find_port)
        {
            if (const auto answer = target_->answer_find(payload); !answer.empty())
            {
                network_.send(adl::platform::Endpoint{address_, find_port}, from, answer);
            }
            return;
        }
        if (to.port == target_->control_port())
        {
            target_->on_control_datagram(now(), source, payload);
        }
        else
        {
            std::size_t slot = 0;
            while (slot < ports_.size() && ports_[slot] != to.port)
            {
                ++slot;
            }
            if (slot == ports_.size())
            {
                return; // a socket that has been closed
            }
            target_->on_transfer_datagram(now(), slot, source, payload);
        }
        execute();
        arm();
    }

private:
    [[nodiscard]] Instant now() const
    {
        return Instant{world_.now().since_origin};
    }

    void execute()
    {
        for (const Command& command : target_->take_commands())
        {
            const adl::platform::Endpoint to{adl::platform::Ipv4Address{command.to.address.octets}, command.to.port};
            switch (command.kind)
            {
            case Command::Kind::send_from_control:
                network_.send(adl::platform::Endpoint{address_, target_->control_port()}, to, command.bytes);
                break;
            case Command::Kind::send_from_slot:
                if (ports_[command.slot] == 0)
                {
                    ports_[command.slot] = next_port_++;
                }
                network_.send(adl::platform::Endpoint{address_, ports_[command.slot]}, to, command.bytes);
                break;
            case Command::Kind::release_slot:
                ports_[command.slot] = 0;
                break;
            }
        }
    }

    // Wakes the target when it asked to be. A timer that has been overtaken does nothing.
    void arm()
    {
        const Instant wake = target_->next_wake();
        if (wake == never)
        {
            return;
        }
        const std::uint64_t generation = ++generation_;
        world_.schedule(adl::platform::Instant{wake.since_origin},
                        [this, generation]
                        {
                            if (generation != generation_)
                            {
                                return;
                            }
                            target_->on_timer(now());
                            execute();
                            arm();
                        });
    }

    adl::fake::FakeWorld& world_;
    adl::fake::FakeNetwork& network_;
    adl::platform::Ipv4Address address_;
    std::vector<std::byte> workspace_;
    std::unique_ptr<Target> target_;
    std::array<std::uint16_t, Target::slot_count> ports_{};
    std::uint16_t next_port_ = 50000;
    std::uint64_t generation_ = 0;
};

// The loader at 10.0.0.1 and a Target at 10.0.0.2.
class TargetRig
{
public:
    static constexpr adl::platform::Ipv4Address loader_address{{10, 0, 0, 1}};
    static constexpr adl::platform::Ipv4Address target_address{{10, 0, 0, 2}};

    explicit TargetRig(std::uint64_t seed = 1)
        : world(seed), network(world), loader_host(world, network, loader_address), node(world, network, target_address)
    {
        loader_config.target = Endpoint{Address{target_address.octets}, tftp_control_port};
        loader_config.thw_id_pos = "HNPFMS_L";
        target_config.thw_id_pos = "HNPFMS_L";
        target_config.identity = FindAnswer{"HNPFMS", "FMS", "L", "FMS LEFT", "HNP"};
    }

    [[nodiscard]] Result<void> start_target()
    {
        TargetServices services;
        services.application = &equipment;
        services.store = &store;
        services.files = held.get();
        return node.start(target_config, services);
    }

    std::expected<Outcome, RunError> run(const Operation& operation, const RunOptions& options = {})
    {
        workspace.assign(DataLoader::workspace_bytes(loader_config), std::byte{0});
        LoaderServices services;
        services.source = source.get();
        services.sink = &sink;
        services.listener = &recorder;
        loader = std::make_unique<DataLoader>(loader_config, workspace, services);
        Runner runner(loader_host);
        auto outcome = runner.run(*loader, operation, options);
        // The loader's last datagram was sent as it stopped: let the target receive it.
        world.advance_by(std::chrono::seconds(10));
        return outcome;
    }

    adl::fake::FakeWorld world;
    adl::fake::FakeNetwork network;
    adl::fake::FakeHost loader_host;
    TargetNode node;

    FakeEquipment equipment;
    MemoryFileSink store;              // what the target was sent
    std::unique_ptr<MediaSource> held; // what the target can be asked for
    TargetConfig target_config;

    LoaderConfig loader_config;
    std::vector<std::byte> workspace;
    std::unique_ptr<MediaSource> source; // what the loader uploads from
    MemoryFileSink sink;                 // what the loader downloaded
    Recorder recorder;
    std::unique_ptr<DataLoader> loader;
};

} // namespace adl::test
