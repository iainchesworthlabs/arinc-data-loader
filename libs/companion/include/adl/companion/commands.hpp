// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The command lines of the three roles (docs/plan/companion-seam.md, section 6). Each is a fixed list of arguments
// that the window builds from paths and one word. Nothing from a manifest is in them, and nothing is a secret: a
// key is given as the path of a file, never as its content. A path is full, so that no argument can be taken for
// an option, and the window always gives `--out`, so that the tool writes nothing to its working directory.
//
//   keep_record   adl_records keep <record>... --archive <folder> [--key <file>] [--signed-by <text>] --json
//   audit_record  adl_records audit <baseline> --target <id> --from-records <folder> --out <folder> --json
//   run_plan      adl_rig check <plan>
//                 adl_rig run <plan> --out <folder> --json [--loader <adl_load>]
//
// A request that cannot be made into a command line (a path that is not full, an id that is not one) is refused
// with a sentence for a person who maintains the window. It is a fault of the caller, not of the user.

#include <expected>
#include <string>
#include <string_view>
#include <vector>

namespace adl::companion
{

struct KeepRecord
{
    // The record files to keep: at least one, at most `max_records`. Full paths.
    std::vector<std::string> records;
    // The archive folder (a full path).
    std::string archive;
    // The key file to sign with (a full path), or empty to keep the record unsigned.
    std::string key_file;
    // The text for `--signed-by`, or empty for none.
    std::string signed_by;
};

struct AuditRecord
{
    // The baseline file the user chose (a full path).
    std::string baseline;
    // The id of the one target to compare: lower-case letters, digits and '-', at most 63.
    std::string target_id;
    // The folder that holds the record of the operation (a full path).
    std::string records_folder;
    // Where the tool makes its run folder (a full path).
    std::string out_folder;
};

struct RunPlan
{
    // The load plan the user chose (a full path).
    std::string plan;
    // Where the tool makes its run folder (a full path).
    std::string out_folder;
    // The `adl_load` that is in the window's own folder (a full path), or empty to let the tool look for it.
    std::string loader;
};

inline constexpr std::size_t max_records = 256;
inline constexpr std::size_t max_signed_by = 256;

using Arguments = std::vector<std::string>;
using Refusal = std::string;

// Whether a text is a full path as the platform layer writes one: '/' between names, and a drive letter, a
// leading '/' or a leading "//". Not empty, no NUL, no backslash, no control character.
[[nodiscard]] bool is_full_path(std::string_view path) noexcept;

[[nodiscard]] std::expected<Arguments, Refusal> keep_arguments(const KeepRecord& request);
[[nodiscard]] std::expected<Arguments, Refusal> audit_arguments(const AuditRecord& request);
[[nodiscard]] std::expected<Arguments, Refusal> check_plan_arguments(const RunPlan& request);
[[nodiscard]] std::expected<Arguments, Refusal> run_plan_arguments(const RunPlan& request);

// What `<tool> --version` is asked with.
[[nodiscard]] Arguments version_arguments();

} // namespace adl::companion
