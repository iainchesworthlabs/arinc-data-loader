// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// A software load as a whole: the header file with its data and support files.
// build_load() makes one from what a person decides and works out the lengths,
// CRCs and check values; verify_load() checks a complete one end to end;
// StreamingLoadVerifier makes the same checks as the files arrive, without
// holding them; and check_load() reports where it departs from the standard's
// recommendations.

#include "adl/arinc665/check_value_type.hpp"
#include "adl/arinc665/crc.hpp"
#include "adl/arinc665/error.hpp"
#include "adl/arinc665/finding.hpp"
#include "adl/arinc665/header_file.hpp"
#include "adl/arinc665/integrity_checker.hpp"
#include "adl/arinc665/part_number.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace adl::arinc665
{

// The bytes of a file together with its name.
struct FileContent
{
    std::string name;
    std::vector<std::byte> bytes;

    friend bool operator==(const FileContent&, const FileContent&) = default;
};

// A data or support file to put into a load, and the check value to record for
// it in the header file.
struct LoadFileSpec
{
    std::string name;
    PartNumber part_number;
    std::vector<std::byte> content;
    CheckValueType check_type = CheckValueType::none; // none: record no check value
};

// What a person decides about a load. Everything else in it (the lengths, the
// CRCs, the check values, the pointers) follows from this, and build_load()
// works it out.
struct LoadSpec
{
    std::string header_file_name; // for example "ACM47.LUH"
    PartFlags part_flags;
    PartNumber part_number;
    std::optional<LoadType> load_type;
    std::vector<std::string> target_hardware_ids;
    std::vector<TargetHardware> target_hardware_ids_with_positions;
    std::vector<LoadFileSpec> data_files;    // at least one
    std::vector<LoadFileSpec> support_files; // for example CONFIG.LDR
    std::vector<std::byte> user_defined_data;
    CheckValueType load_check_type = CheckValueType::none; // none: record no load check value
};

// A complete software load: the header file as it is written, the model it
// decodes to, and the data and support files in the order the header lists them.
struct Load
{
    std::string header_file_name;
    HeaderFile header;
    std::vector<std::byte> header_bytes;
    std::vector<FileContent> data_files;
    std::vector<FileContent> support_files;
};

// Makes the load: records each file's length, CRC and check value in the header,
// works out the Load Check Value and then the Load CRC, which depend on
// everything before them, and writes the header file.
//
// What the Load Check Value and the Load CRC cover is described in sections
// 2.2.3.1.61 and 2.2.3.1.63 but not in what order the files are taken. This
// takes the header file first, then the data files, then the support files, each
// in the order the header lists them. The Load Check Value stops short of the
// Load Check Value fields and the CRCs; the Load CRC covers the header file up
// to its own last two words.
[[nodiscard]] Result<Load> build_load(const LoadSpec& spec);

// Checks a load end to end: the header file decodes (its length, pointers and
// Header File CRC are right), every listed file is there with the length, CRC
// and check value the header records, and the Load Check Value and the Load CRC
// are what the whole load works out to. A check value of a type this library
// does not know is not checked.
[[nodiscard]] Result<void> verify_load(const Load& load);

// The checks of verify_load() for a load that arrives a block at a time, as it
// does at a target: the header file first, then each file the header lists, the
// data files and then the support files, in the header's order. Only the header
// is held; the files' bytes go through the checks and are not kept.
//
// For each file call update() as often as there are bytes, then finish_file().
// After the last file call finish_load(). A file whose transfer starts again is
// forgotten with restart_file().
class StreamingLoadVerifier
{
public:
    // Reads the header file, with the checks of decode_header_file(). The bytes
    // need not outlive the call.
    [[nodiscard]] static Result<StreamingLoadVerifier> make(std::span<const std::byte> header_bytes);

    [[nodiscard]] const HeaderFile& header() const noexcept
    {
        return header_;
    }

    // The files that are wanted, in the order they are to be given.
    [[nodiscard]] std::size_t file_count() const noexcept
    {
        return header_.data_files.size() + header_.support_files.size();
    }
    // `index` is less than file_count().
    [[nodiscard]] const UserSuppliedFile& file(std::size_t index) const noexcept;
    // The index of the file now wanted: file_count() once all have been given.
    [[nodiscard]] std::size_t current_file() const noexcept
    {
        return current_;
    }
    // The bytes of all the load's files, from the lengths the header records.
    [[nodiscard]] std::uint64_t total_file_bytes() const noexcept;

    // The next bytes of the current file.
    void update(std::span<const std::byte> data) noexcept;

    // The current file is all in. Error::bad_length, bad_crc or bad_check_value if
    // it is not the file the header records; the verifier then stays at this file.
    // On success it moves to the next. Error::inconsistent if no file is wanted.
    [[nodiscard]] Result<void> finish_file();

    // Forgets what has been given of the current file.
    void restart_file() noexcept;

    // The Load Check Value and the Load CRC of the whole load. Error::inconsistent
    // if a file has not been given.
    [[nodiscard]] Result<void> finish_load() const;

private:
    // The running values over the whole load.
    struct Whole
    {
        Crc32 crc;
        std::optional<IntegrityChecker> check;
    };

    explicit StreamingLoadVerifier(HeaderFile header) noexcept : header_(std::move(header)) {}

    // Readies the checks of the file now wanted.
    void begin_file() noexcept;

    HeaderFile header_;
    Whole whole_;
    Whole before_file_; // whole_ as it was before the current file's first byte
    Crc16 file_crc_;
    std::optional<IntegrityChecker> file_check_;
    std::uint64_t file_length_ = 0;
    std::size_t current_ = 0;
};

// The places a load differs from what the standard says it "should" be, in the
// header file and in the header file's name.
[[nodiscard]] Findings check_load(const Load& load);

} // namespace adl::arinc665
