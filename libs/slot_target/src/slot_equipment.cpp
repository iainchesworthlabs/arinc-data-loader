// SPDX-License-Identifier: GPL-3.0-or-later
#include "adl/slot_target/slot_equipment.hpp"

#include <algorithm>

namespace adl::slot_target
{
namespace
{

using namespace adl::arinc615a;

constexpr SinkHandle header_file = 1;
constexpr SinkHandle image_file = 2;

[[nodiscard]] std::unexpected<IoFailure> refuse(std::string_view reason, IoError error = IoError::io_error) noexcept
{
    return std::unexpected(IoFailure{error, 0, reason});
}

// A load names the hardware it is for by ID alone, by ID and position, or both ways.
[[nodiscard]] std::optional<std::string_view> wrong_hardware(const adl::arinc665::HeaderFile& header,
                                                             const SlotTargetConfig& config) noexcept
{
    if (std::ranges::find(header.target_hardware_ids, config.hardware_id) == header.target_hardware_ids.end())
    {
        return "the load is for other hardware";
    }
    bool positions_given = false;
    for (const adl::arinc665::TargetHardware& entry : header.target_hardware_ids_with_positions)
    {
        if (entry.id != config.hardware_id)
        {
            continue;
        }
        positions_given = true;
        if (std::ranges::find(entry.positions, config.position) != entry.positions.end())
        {
            return std::nullopt;
        }
    }
    return positions_given ? std::optional<std::string_view>{"the load is for another position of this hardware"}
                           : std::nullopt;
}

} // namespace

SlotEquipment::SlotEquipment(Board& board, ImageSlot& slot, const SlotTargetConfig& config) noexcept
    : board_(board), slot_(slot), config_(config)
{
    config_.image_start_bytes = std::clamp<std::size_t>(config.image_start_bytes, 1, max_image_start_bytes);
}

OperationAnswer SlotEquipment::on_operation_request(OperationKind kind) noexcept
{
    if (kind == OperationKind::download_media || kind == OperationKind::download_operator)
    {
        return OperationAnswer{OperationAnswer::Decision::not_supported, {}, 0};
    }
    if (kind == OperationKind::upload)
    {
        if (installed())
        {
            return OperationAnswer{OperationAnswer::Decision::deny, "the board is about to restart", 0};
        }
        if (const auto reason = board_.refusal())
        {
            return OperationAnswer{OperationAnswer::Decision::deny, *reason, 0};
        }
        ++uploads_;
    }
    return {};
}

ConfigurationList SlotEquipment::configuration() noexcept
{
    const std::string_view part = board_.installed_part_number();
    parts_[0] = HardwarePart{part.empty() ? std::string_view{"NONE"} : part, {}, "SOFTWARE"};
    hardware_[0] = HardwareItem{config_.literal_name, config_.serial_number, parts_};
    return ConfigurationList{hardware_};
}

std::optional<std::string_view> SlotEquipment::on_upload_request(const UploadRequest& request) noexcept
{
    if (request.loads.size() != 1)
    {
        return "this board takes one load at a time";
    }
    return std::nullopt;
}

std::optional<std::string_view> SlotEquipment::on_load_header(const LoadReference& /*load*/,
                                                              const adl::arinc665::HeaderFile& header) noexcept
{
    if (const auto reason = wrong_hardware(header, config_))
    {
        return reason;
    }
    if (header.data_files.size() != 1 || !header.support_files.empty())
    {
        return "a load for this board is one data file and no support file";
    }
    if (const auto reason = board_.refuse_load(header))
    {
        return reason;
    }
    header_expected_ = true;
    return std::nullopt;
}

InstallResult SlotEquipment::install(const LoadReference& load) noexcept
{
    if (state_ != State::written || !slot_.select())
    {
        return InstallResult::failed; // abandon() follows
    }
    state_ = State::selected;
    board_.on_installed(load.load_part_number_name);
    return InstallResult::installed;
}

void SlotEquipment::abandon(const LoadReference& /*load*/) noexcept
{
    header_expected_ = false;
    drop();
}

void SlotEquipment::on_event(TargetEvent event, std::string_view subject) noexcept
{
    board_.on_event(event, subject);
}

IoResult<SinkHandle> SlotEquipment::open(std::string_view /*name*/, std::optional<std::uint64_t> expected_size) noexcept
{
    // The engine stores the header file first, once it has been accepted. The board needs nothing of
    // it after that, so it is not kept.
    if (header_expected_)
    {
        header_expected_ = false;
        return header_file;
    }
    drop(); // a transfer that is tried again starts over
    if (expected_size && *expected_size > slot_.capacity())
    {
        return refuse("the image is larger than its place in flash", IoError::no_space);
    }
    state_ = State::checking;
    received_ = 0;
    start_count_ = 0;
    return image_file;
}

IoResult<void> SlotEquipment::begin_slot() noexcept
{
    const auto start = std::span<const std::byte>{start_}.first(start_count_);
    if (const auto reason = board_.refuse_image(start))
    {
        state_ = State::idle;
        return refuse(*reason);
    }
    board_.on_erase();
    state_ = State::writing;
    if (const auto begun = slot_.begin(); !begun)
    {
        return refuse(begun.error());
    }
    if (const auto written = slot_.write(start); !written)
    {
        return refuse(written.error());
    }
    return {};
}

IoResult<void> SlotEquipment::write(SinkHandle file, std::span<const std::byte> data) noexcept
{
    if (file == header_file)
    {
        return {};
    }
    if (state_ != State::checking && state_ != State::writing)
    {
        return refuse("the image was refused");
    }
    // Asked here too, so that nothing is written between a refusal and the next poll.
    if (const auto reason = board_.refusal())
    {
        return refuse(*reason);
    }
    if (data.size() > slot_.capacity() - received_)
    {
        return refuse("the image is larger than its place in flash", IoError::no_space);
    }
    received_ += data.size();
    if (state_ == State::checking)
    {
        const std::size_t taken = std::min(data.size(), config_.image_start_bytes - start_count_);
        std::ranges::copy(data.first(taken), start_.begin() + static_cast<std::ptrdiff_t>(start_count_));
        start_count_ += taken;
        if (start_count_ < config_.image_start_bytes)
        {
            return {};
        }
        if (auto begun = begin_slot(); !begun)
        {
            return begun;
        }
        data = data.subspan(taken);
    }
    if (data.empty())
    {
        return {};
    }
    if (const auto written = slot_.write(data); !written)
    {
        return refuse(written.error());
    }
    return {};
}

IoResult<void> SlotEquipment::finish(SinkHandle file, const ReceivedFile& /*info*/) noexcept
{
    if (file == header_file)
    {
        return {};
    }
    if (const auto reason = board_.refusal())
    {
        return refuse(*reason);
    }
    if (state_ == State::checking) // an image shorter than the start the board is shown
    {
        if (auto begun = begin_slot(); !begun)
        {
            return begun;
        }
    }
    if (state_ != State::writing)
    {
        return refuse("the image was refused");
    }
    if (const auto finished = slot_.finish(); !finished)
    {
        return refuse(finished.error());
    }
    state_ = State::written;
    return {};
}

void SlotEquipment::discard(SinkHandle file) noexcept
{
    if (file != header_file)
    {
        drop();
    }
}

void SlotEquipment::drop() noexcept
{
    if (state_ == State::selected)
    {
        return;
    }
    if (state_ == State::writing || state_ == State::written)
    {
        slot_.discard();
    }
    state_ = State::idle;
}

} // namespace adl::slot_target
