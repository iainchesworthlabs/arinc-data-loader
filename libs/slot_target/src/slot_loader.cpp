// SPDX-License-Identifier: GPL-3.0-or-later
#include "adl/slot_target/slot_loader.hpp"

#include <array>
#include <chrono>
#include <memory>
#include <new>
#include <optional>
#include <string_view>

namespace adl::slot_target
{
namespace
{

using namespace adl::arinc615a;

class Controller final : public TargetController
{
public:
    Controller(Board& board, const SlotEquipment& equipment, const SlotLoaderConfig& config) noexcept
        : board_(board), equipment_(equipment), config_(config)
    {
    }

    bool stop_requested() noexcept override
    {
        return end_.has_value();
    }

    void on_poll(Target& target, Instant now) noexcept override
    {
        const bool busy = target.busy();
        // Any operation holds back the end after an installation, but only an Upload counts as use
        // of the loader: a program that asks for Information again and again must not keep it here.
        if (!quiet_since_ || (busy && (equipment_.installed() || equipment_.uploads() != uploads_)))
        {
            quiet_since_ = now;
        }
        if (!busy)
        {
            uploads_ = equipment_.uploads();
        }
        const Duration quiet = now - *quiet_since_;
        if (!refused_at_)
        {
            if (const auto reason = board_.refusal())
            {
                refused_at_ = now;
                loading_ = busy && (equipment_.installed() || equipment_.uploads() != uploads_);
                if (!equipment_.installed())
                {
                    target.abort(now, *reason);
                }
            }
        }
        if (refused_at_)
        {
            // A load that ran has stopped, or is complete. The data loader is told so, if it answers soon.
            if (!loading_ || !target.busy() || now - *refused_at_ >= config_.refusal_linger)
            {
                end_ = equipment_.installed() ? SlotLoaderEnd::installed : SlotLoaderEnd::refused;
            }
            return;
        }
        if (equipment_.installed())
        {
            if (quiet >= config_.linger)
            {
                end_ = SlotLoaderEnd::installed;
            }
            return;
        }
        if (!busy && config_.idle_limit > Duration::zero() && quiet >= config_.idle_limit)
        {
            end_ = SlotLoaderEnd::idle;
        }
    }

    [[nodiscard]] SlotLoaderEnd end() const noexcept
    {
        return end_.value_or(SlotLoaderEnd::idle);
    }

private:
    Board& board_;
    const SlotEquipment& equipment_;
    const SlotLoaderConfig& config_;
    std::optional<Instant> quiet_since_;
    std::optional<Instant> refused_at_;
    bool loading_ = false; // when the board refused
    std::uint32_t uploads_ = 0;
    std::optional<SlotLoaderEnd> end_;
};

// "<hardware ID>_<position>", or the hardware ID alone.
constexpr std::size_t max_name_bytes = 64;

} // namespace

std::expected<SlotLoaderEnd, SlotLoaderError> run_slot_loader(adl::platform::Host& host, Board& board, ImageSlot& slot,
                                                              const SlotLoaderConfig& config) noexcept
{
    const SlotTargetConfig& names = config.target;
    std::array<char, max_name_bytes> name{};
    std::size_t length = 0;
    const auto append = [&name, &length](std::string_view part) noexcept
    {
        for (const char c : part)
        {
            if (length < name.size())
            {
                name[length++] = c;
            }
        }
    };
    if (names.hardware_id.size() + 1 + names.position.size() > name.size() || names.literal_name.empty() ||
        names.serial_number.empty())
    {
        return std::unexpected(SlotLoaderError::configuration);
    }
    append(names.hardware_id);
    if (!names.position.empty())
    {
        append("_");
        append(names.position);
    }

    TargetConfig target_config;
    target_config.thw_id_pos = std::string_view{name.data(), length};
    target_config.identity =
        FindAnswer{names.hardware_id, names.hardware_id, names.position, names.literal_name, names.manufacturer};
    target_config.control_port = config.control_port;
    target_config.max_block_size = config.block_size;
    target_config.preferred_block_size = config.block_size;
    // One load of one file: its header file and the protocol's files are a few hundred bytes.
    target_config.max_header_file_bytes = 4096;
    target_config.max_protocol_file_bytes = 4096;

    const std::size_t workspace_bytes = Target::workspace_bytes(target_config);
    const std::unique_ptr<std::byte[]> workspace{new (std::nothrow) std::byte[workspace_bytes]};
    const std::unique_ptr<SlotEquipment> equipment{new (std::nothrow) SlotEquipment(board, slot, names)};
    if (!workspace || !equipment)
    {
        return std::unexpected(SlotLoaderError::memory);
    }
    const std::unique_ptr<Target> target{
        new (std::nothrow) Target(target_config, std::span<std::byte>{workspace.get(), workspace_bytes},
                                  TargetServices{equipment.get(), equipment.get(), nullptr})};
    if (!target)
    {
        return std::unexpected(SlotLoaderError::memory);
    }
    if (!target->start())
    {
        return std::unexpected(SlotLoaderError::configuration);
    }

    Controller controller(board, *equipment, config);
    TargetRunOptions options;
    options.controller = &controller;
    options.local_address = config.local_address;
    options.find_port = config.find_port;
    options.poll_interval = std::chrono::milliseconds(20); // how soon a refusal is seen
    const auto served = serve(host, *target, options);
    equipment->close();
    if (!served)
    {
        return std::unexpected(SlotLoaderError::network);
    }
    return controller.end();
}

} // namespace adl::slot_target
