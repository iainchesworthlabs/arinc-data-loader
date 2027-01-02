// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// A target whose software is one image in one flash slot: a microcontroller. A load is one header
// file and one data file, the image, which goes into the slot as it arrives and is never held in
// memory or in a file system.

#include "adl/arinc615a/file_io.hpp"
#include "adl/arinc615a/target.hpp"
#include "adl/slot_target/board.hpp"
#include "adl/slot_target/image_slot.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace adl::slot_target
{

// The views must outlive what they are given to.
struct SlotTargetConfig
{
    std::string_view hardware_id;   // the target hardware ID in a load for this board
    std::string_view position;      // "L", "1"; empty where the hardware has one position only
    std::string_view literal_name;  // "FLIGHT COMPUTER"
    std::string_view manufacturer;  // the manufacturer code FIND answers with
    std::string_view serial_number; // 1 character at least
    // How much of an image Board::refuse_image() is shown. At most max_image_start_bytes.
    std::size_t image_start_bytes = 1024;
};

inline constexpr std::size_t max_image_start_bytes = 1024;

class SlotEquipment final : public adl::arinc615a::TargetApplication, public adl::arinc615a::FileSink
{
public:
    // The board and the slot must outlive this.
    SlotEquipment(Board& board, ImageSlot& slot, const SlotTargetConfig& config) noexcept;

    // An image is installed and selected: the board has to restart to run it.
    [[nodiscard]] bool installed() const noexcept
    {
        return state_ == State::selected;
    }

    // How many Upload operations have been taken.
    [[nodiscard]] std::uint32_t uploads() const noexcept
    {
        return uploads_;
    }
    // The data loader is no longer served: what a load has left in the slot must not start.
    void close() noexcept
    {
        drop();
    }

    // ---- TargetApplication -------------------------------------------------------------------
    [[nodiscard]] adl::arinc615a::OperationAnswer
    on_operation_request(adl::arinc615a::OperationKind kind) noexcept override;
    [[nodiscard]] adl::arinc615a::ConfigurationList configuration() noexcept override;
    [[nodiscard]] std::optional<std::string_view>
    on_upload_request(const adl::arinc615a::UploadRequest& request) noexcept override;
    [[nodiscard]] std::optional<std::string_view>
    on_load_header(const adl::arinc615a::LoadReference& load,
                   const adl::arinc665::HeaderFile& header) noexcept override;
    [[nodiscard]] adl::arinc615a::InstallResult install(const adl::arinc615a::LoadReference& load) noexcept override;
    void abandon(const adl::arinc615a::LoadReference& load) noexcept override;
    void on_event(adl::arinc615a::TargetEvent event, std::string_view subject) noexcept override;

    // ---- FileSink ----------------------------------------------------------------------------
    [[nodiscard]] adl::arinc615a::IoResult<adl::arinc615a::SinkHandle>
    open(std::string_view name, std::optional<std::uint64_t> expected_size) noexcept override;
    [[nodiscard]] adl::arinc615a::IoResult<void> write(adl::arinc615a::SinkHandle file,
                                                       std::span<const std::byte> data) noexcept override;
    [[nodiscard]] adl::arinc615a::IoResult<void> finish(adl::arinc615a::SinkHandle file,
                                                        const adl::arinc615a::ReceivedFile& info) noexcept override;
    void discard(adl::arinc615a::SinkHandle file) noexcept override;

private:
    enum class State : std::uint8_t
    {
        idle,     // nothing of a load has reached the slot
        checking, // the start of the image is being collected; the slot is as it was
        writing,  // the slot has been begun
        written,  // the slot has verified the image
        selected, // the next restart starts it
    };

    [[nodiscard]] adl::arinc615a::IoResult<void> begin_slot() noexcept;
    void drop() noexcept;

    Board& board_;
    ImageSlot& slot_;
    SlotTargetConfig config_;
    State state_ = State::idle;
    bool header_expected_ = false;
    std::uint32_t uploads_ = 0;
    std::uint64_t received_ = 0;
    std::size_t start_count_ = 0;
    std::array<std::byte, max_image_start_bytes> start_{};
    std::array<adl::arinc615a::HardwarePart, 1> parts_{};
    std::array<adl::arinc615a::HardwareItem, 1> hardware_{};
};

} // namespace adl::slot_target
