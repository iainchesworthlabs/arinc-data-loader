// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// A reference piece of equipment for the Target. Its "flash" is a directory of the platform's
// file system, so it runs wherever the platform layer does. It is what the adl_target command and
// the platform examples are, and the place to start from for real equipment.
//
//   <root>/incoming/                  the load that is arriving
//   <root>/installed/<part number>/   each load that was installed
//   <root>/files/                     what a data loader can download
//
// Installing is moving a load's files from incoming/ to installed/. Real equipment writes its
// flash there instead, and returns InstallResult::pending while it does.

#include "adl/arinc615a/directory_files.hpp"
#include "adl/arinc615a/target.hpp"
#include "adl/platform/error.hpp"
#include "adl/platform/files.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace adl::target_reference
{

// A store that is a folder. A load can hold two files of one name (the ARINC 615 layout of
// ARINC 665-3 Appendix F has two LOAD.BIN, from different disks), so a name that is taken is
// not refused and not overwritten: the second is kept as <name>.2.
class FolderStore final : public adl::arinc615a::FileSink
{
public:
    FolderStore(adl::platform::FileSystem& files, std::string_view directory)
        : files_(files), directory_(directory), sink_(files, directory)
    {
    }

    adl::arinc615a::IoResult<adl::arinc615a::SinkHandle>
    open(std::string_view name, std::optional<std::uint64_t> expected_size) noexcept override;
    adl::arinc615a::IoResult<void> write(adl::arinc615a::SinkHandle file,
                                         std::span<const std::byte> data) noexcept override
    {
        return sink_.write(file, data);
    }
    adl::arinc615a::IoResult<void> finish(adl::arinc615a::SinkHandle file,
                                          const adl::arinc615a::ReceivedFile& received) noexcept override
    {
        return sink_.finish(file, received);
    }
    void discard(adl::arinc615a::SinkHandle file) noexcept override
    {
        sink_.discard(file);
    }

private:
    adl::platform::FileSystem& files_;
    std::string directory_;
    adl::arinc615a::DirectoryFileSink sink_;
};

// Where the equipment writes what happens to it, a line at a time.
class Console
{
public:
    virtual ~Console() = default;
    virtual void line(std::string_view text) noexcept = 0;
};

class ReferenceEquipment final : public adl::arinc615a::TargetApplication
{
public:
    // `files` and `console` must outlive the equipment. `root` is a directory whose parent exists,
    // written as the platform's file system takes it, with '/' (adl::platform::to_platform_path).
    ReferenceEquipment(adl::platform::FileSystem& files, std::string_view root, std::string_view literal_name,
                       std::string_view serial_number, Console& console);

    // Makes the directories, empties incoming/ and, if there is nothing to download, writes a
    // small file to files/. Call it once, before the target is started.
    [[nodiscard]] adl::platform::Result<void> prepare() noexcept;

    // What the Target is given.
    [[nodiscard]] adl::arinc615a::TargetServices services() noexcept
    {
        return adl::arinc615a::TargetServices{this, &store_, &source_};
    }

    // How many operations have ended since the start.
    [[nodiscard]] unsigned operations_ended() const noexcept
    {
        return operations_ended_;
    }

    adl::arinc615a::ConfigurationList configuration() noexcept override;
    std::optional<std::string_view> on_load_header(const adl::arinc615a::LoadReference& load,
                                                   const adl::arinc665::HeaderFile& header) noexcept override;
    adl::arinc615a::InstallResult install(const adl::arinc615a::LoadReference& load) noexcept override;
    void abandon(const adl::arinc615a::LoadReference& load) noexcept override;
    adl::arinc615a::DownloadList downloadable_files() noexcept override;
    void on_operation_end(adl::arinc615a::OperationKind kind, adl::arinc615a::StatusCode status) noexcept override;
    void on_event(adl::arinc615a::TargetEvent event, std::string_view subject) noexcept override;

private:
    // The names of the entries of a directory that are of one kind, sorted.
    [[nodiscard]] std::vector<std::string> entries(const std::string& directory,
                                                   adl::platform::FileKind kind) const noexcept;
    void empty_directory(const std::string& directory) noexcept;

    adl::platform::FileSystem& files_;
    std::string root_;
    std::string incoming_;
    std::string installed_;
    std::string offered_;
    std::string literal_name_;
    std::string serial_number_;
    Console& console_;
    FolderStore store_;
    adl::arinc615a::DirectoryFileSource source_;

    // What the lists given to the engine view.
    std::vector<std::string> part_numbers_;
    std::vector<adl::arinc615a::HardwarePart> parts_;
    std::array<adl::arinc615a::HardwareItem, 1> hardware_{};
    std::vector<std::string> offered_names_;
    std::vector<adl::arinc615a::FileListing> listing_;

    unsigned operations_ended_ = 0;
};

} // namespace adl::target_reference
