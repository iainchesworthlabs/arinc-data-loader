// SPDX-License-Identifier: GPL-3.0-or-later
#include "adl/target_reference/reference_equipment.hpp"

#include <algorithm>
#include <span>

namespace adl::target_reference
{
namespace
{

using adl::platform::ErrorCode;
using adl::platform::FileKind;

constexpr std::string_view sample_file_name = "TARGET.LOG";
constexpr std::string_view sample_file_text = "ARINC Data Loader reference target.\r\n"
                                              "A file for a data loader to download.\r\n";

// A part number as the name of a directory: what every file system takes.
[[nodiscard]] std::string directory_name(std::string_view part_number)
{
    std::string name{part_number};
    for (char& c : name)
    {
        const bool plain =
            (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
        if (!plain)
        {
            c = '_';
        }
    }
    return name.empty() ? std::string{"_"} : name;
}

[[nodiscard]] std::string path_in(const std::string& directory, std::string_view name)
{
    std::string path = directory;
    path += '/';
    path += name;
    return path;
}

} // namespace

adl::arinc615a::IoResult<adl::arinc615a::SinkHandle>
FolderStore::open(std::string_view name, std::optional<std::uint64_t> expected_size) noexcept
{
    // Checked here because the name goes into a path below, before the sink checks it.
    if (!adl::arinc615a::is_safe_file_name(name))
    {
        return std::unexpected(adl::arinc615a::IoFailure{adl::arinc615a::IoError::access_denied, 0});
    }
    // More files of one name than any load has.
    constexpr unsigned most_of_one_name = 64;
    std::string free_name{name};
    for (unsigned copy = 2; copy <= most_of_one_name && files_.stat(directory_ + "/" + free_name); ++copy)
    {
        free_name = std::string{name} + "." + std::to_string(copy);
    }
    return sink_.open(free_name, expected_size);
}

ReferenceEquipment::ReferenceEquipment(adl::platform::FileSystem& files, std::string_view root,
                                       std::string_view literal_name, std::string_view serial_number, Console& console)
    : files_(files), root_(root), incoming_(root_ + "/incoming"), installed_(root_ + "/installed"),
      offered_(root_ + "/files"), literal_name_(literal_name), serial_number_(serial_number), console_(console),
      store_(files, incoming_), source_(files, offered_)
{
}

adl::platform::Result<void> ReferenceEquipment::prepare() noexcept
{
    for (const std::string* directory : {&root_, &incoming_, &installed_, &offered_})
    {
        if (const auto made = files_.make_directory(*directory);
            !made && made.error().code != ErrorCode::already_exists)
        {
            return made;
        }
    }
    empty_directory(incoming_);
    if (!entries(offered_, FileKind::regular).empty())
    {
        return {};
    }
    auto file = files_.create(offered_ + "/" + std::string{sample_file_name}, adl::platform::CreateMode::replace);
    if (!file)
    {
        return std::unexpected(file.error());
    }
    if (const auto written = (*file)->write(std::as_bytes(std::span{sample_file_text})); !written)
    {
        return written;
    }
    return (*file)->close();
}

std::vector<std::string> ReferenceEquipment::entries(const std::string& directory, FileKind kind) const noexcept
{
    std::vector<std::string> names;
    // A directory that cannot be listed has nothing in it, as far as a data loader is told.
    static_cast<void>(adl::platform::for_each_entry(files_, directory,
                                                    [&names, kind](std::string_view name, FileKind found) noexcept
                                                    {
                                                        if (found == kind)
                                                        {
                                                            names.emplace_back(name);
                                                        }
                                                        return true;
                                                    }));
    std::ranges::sort(names);
    return names;
}

void ReferenceEquipment::empty_directory(const std::string& directory) noexcept
{
    for (const std::string& name : entries(directory, FileKind::regular))
    {
        static_cast<void>(files_.remove(path_in(directory, name)));
    }
}

adl::arinc615a::ConfigurationList ReferenceEquipment::configuration() noexcept
{
    part_numbers_ = entries(installed_, FileKind::directory);
    parts_.clear();
    for (const std::string& part_number : part_numbers_)
    {
        parts_.push_back(adl::arinc615a::HardwarePart{part_number, {}, "INSTALLED LOAD"});
    }
    hardware_[0] = adl::arinc615a::HardwareItem{literal_name_, serial_number_,
                                                std::span<const adl::arinc615a::HardwarePart>{parts_}};
    return adl::arinc615a::ConfigurationList{std::span<const adl::arinc615a::HardwareItem>{hardware_}};
}

std::optional<std::string_view> ReferenceEquipment::on_load_header(const adl::arinc615a::LoadReference& /*load*/,
                                                                   const adl::arinc665::HeaderFile& /*header*/) noexcept
{
    // Real equipment checks here that the load is for it: header.target_hardware_ids.
    empty_directory(incoming_);
    return std::nullopt;
}

adl::arinc615a::InstallResult ReferenceEquipment::install(const adl::arinc615a::LoadReference& load) noexcept
{
    const std::string destination = installed_ + "/" + directory_name(load.load_part_number_name);
    if (const auto made = files_.make_directory(destination); !made && made.error().code != ErrorCode::already_exists)
    {
        return adl::arinc615a::InstallResult::failed;
    }
    empty_directory(destination); // a load installed again replaces the one that was there
    for (const std::string& name : entries(incoming_, FileKind::regular))
    {
        if (!files_.rename(path_in(incoming_, name), path_in(destination, name)))
        {
            return adl::arinc615a::InstallResult::failed;
        }
    }
    return adl::arinc615a::InstallResult::installed;
}

void ReferenceEquipment::abandon(const adl::arinc615a::LoadReference& /*load*/) noexcept
{
    empty_directory(incoming_);
}

adl::arinc615a::DownloadList ReferenceEquipment::downloadable_files() noexcept
{
    offered_names_ = entries(offered_, FileKind::regular);
    std::erase_if(offered_names_, [](const std::string& name) { return !adl::arinc615a::is_safe_file_name(name); });
    listing_.clear();
    for (const std::string& name : offered_names_)
    {
        listing_.push_back(adl::arinc615a::FileListing{name, {}});
    }
    return adl::arinc615a::DownloadList{std::span<const adl::arinc615a::FileListing>{listing_}};
}

void ReferenceEquipment::on_operation_end(adl::arinc615a::OperationKind /*kind*/,
                                          adl::arinc615a::StatusCode /*status*/) noexcept
{
    ++operations_ended_;
}

void ReferenceEquipment::on_event(adl::arinc615a::TargetEvent event, std::string_view subject) noexcept
{
    std::string text{adl::arinc615a::to_string(event)};
    if (!subject.empty())
    {
        text += ": ";
        text += subject;
    }
    console_.line(text);
}

} // namespace adl::target_reference
