// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// What a window says about a call that ran, read from the events of its report (docs/plan/companion-seam.md,
// section 6, "The roles of the first version"). Only the keys that the window uses are read, and a key that is not
// there is the empty text or nothing: a tool that adds a key, or leaves one out, does not stop the window. A
// summary is never a promise by the tool: the window decides what to say from the exit code and the reason words
// it knows (roles.hpp).

#include "adl/companion/runner.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace adl::companion
{

struct KeptFile
{
    std::string file;     // the record file that was read
    std::string path;     // the file in the archive that now holds the record
    std::string relative; // as the index has it, below the archive
    bool already_kept = false;
    bool signed_copy = false;
};

// `keep_record`: from `record_kept` and `finished` of `adl_records keep --json`.
struct KeepSummary
{
    std::vector<KeptFile> files;
    std::optional<std::int64_t> kept;
    std::optional<std::int64_t> already_kept;
    std::string archive;
    bool signed_copies = false; // `started.signed`
    std::string result;
    std::string reason;
    std::string detail;
};

[[nodiscard]] KeepSummary summarize_keep(const Report& report);

struct TargetResult
{
    std::string target_id;
    std::string result; // audit: `match` or `findings`; run: the status of the target
    std::optional<std::int64_t> findings;
    std::optional<std::int64_t> completed;
    std::optional<std::int64_t> failed;
    std::optional<std::int64_t> skipped;
    std::optional<std::int64_t> not_done;
};

// `audit_record`: from `target_ended` and `finished` of `adl_records audit --json`.
struct AuditSummary
{
    std::vector<TargetResult> targets;
    std::optional<std::int64_t> findings;
    std::string run_folder;
    // `<run folder>/audit.txt`, the report for a person, or empty when the tool named no run folder.
    std::string report_file;
    std::string result;
    std::string reason;
    std::string detail;
};

[[nodiscard]] AuditSummary summarize_audit(const Report& report);

// `run_plan`: from `step_ended`, `target_ended` and `finished` of `adl_rig run --json`.
struct PlanSummary
{
    // Tries of steps that have ended, among the events the report kept (a step that is tried again counts each
    // try), and the counts of `finished`.
    std::int64_t tries_ended = 0;
    std::optional<std::int64_t> completed;
    std::optional<std::int64_t> failed;
    std::optional<std::int64_t> skipped;
    std::optional<std::int64_t> not_done;
    std::vector<TargetResult> targets;
    std::string run_folder;
    // The records the run wrote are below `<run folder>/records`.
    std::string records_folder;
    std::string result;
    std::string reason;
    std::string detail;
};

[[nodiscard]] PlanSummary summarize_plan(const Report& report);

} // namespace adl::companion
