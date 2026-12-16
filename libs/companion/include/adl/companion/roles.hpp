// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The roles of the first version, the reasons the window has words for, and what an exit code means
// (docs/plan/companion-seam.md, section 6). The roles are a fixed list in the window's code. A manifest says which
// of its programs fills which role, and never adds a role.

#include "adl/platform/process.hpp"

#include <array>
#include <optional>
#include <string_view>

namespace adl::companion
{

enum class Role
{
    keep_record,  // adl_records keep: put the record of an operation in the archive
    audit_record, // adl_records audit: compare the record of an Information operation with a baseline
    run_plan,     // adl_rig check, then adl_rig run: run a load plan
};

inline constexpr std::array<Role, 3> all_roles{Role::keep_record, Role::audit_record, Role::run_plan};

// The word the manifest uses: `keep_record`, `audit_record`, `run_plan`.
[[nodiscard]] constexpr std::string_view role_name(Role role) noexcept
{
    switch (role)
    {
    case Role::keep_record:
        return "keep_record";
    case Role::audit_record:
        return "audit_record";
    case Role::run_plan:
        return "run_plan";
    }
    return "";
}

// A role of this window by its word, or nothing for a word this window does not know (the program is then listed
// and not offered).
[[nodiscard]] constexpr std::optional<Role> role_from_name(std::string_view name) noexcept
{
    for (const Role role : all_roles)
    {
        if (role_name(role) == name)
        {
            return role;
        }
    }
    return std::nullopt;
}

// The program of a role, by the name the public contract gives it (a manifest's `tools[].name`).
[[nodiscard]] constexpr std::string_view role_program(Role role) noexcept
{
    return role == Role::run_plan ? "adl_rig" : "adl_records";
}

// What the exit codes of every Pro tool mean (section 6). The window has a sentence for each.
enum class ExitMeaning
{
    good,               // 0: done, and the outcome is good
    not_good,           // 1: done, and the outcome is not: a step failed, a finding. Not a fault of the tool
    options_not_taken,  // 2: the tool did not take the options the window gave it
    file_not_valid,     // 3: a file was read and is not valid
    loader_unavailable, // 4: adl_load was not found, or speaks an events number the tool does not know
    not_licensed,       // 5: the licence does not cover this tool
    file_not_usable,    // 6: a file or folder could not be read or made
    other,              // any other code: a tool that does not keep its contract
    ended_by_system,    // the program was ended by a signal or by the system, with no code of its own
};

[[nodiscard]] constexpr ExitMeaning exit_meaning(const platform::ProcessExit& end) noexcept
{
    if (end.signalled)
    {
        return ExitMeaning::ended_by_system;
    }
    switch (end.code)
    {
    case 0:
        return ExitMeaning::good;
    case 1:
        return ExitMeaning::not_good;
    case 2:
        return ExitMeaning::options_not_taken;
    case 3:
        return ExitMeaning::file_not_valid;
    case 4:
        return ExitMeaning::loader_unavailable;
    case 5:
        return ExitMeaning::not_licensed;
    case 6:
        return ExitMeaning::file_not_usable;
    default:
        return ExitMeaning::other;
    }
}

// The `reason` words of `finished` that this window has a sentence for. A word that is not here is shown as the
// tool's `detail`, in English, as plain text and quoted.
enum class KnownReason
{
    completed,
    step_failed,
    findings,
    not_read,
    interrupted,
    local_error,
    command_unavailable,
    not_kept,
    timeout,
    no_finished,
};

[[nodiscard]] constexpr std::optional<KnownReason> known_reason(std::string_view word) noexcept
{
    constexpr std::array<std::pair<std::string_view, KnownReason>, 10> table{{
        {"completed", KnownReason::completed},
        {"step_failed", KnownReason::step_failed},
        {"findings", KnownReason::findings},
        {"not_read", KnownReason::not_read},
        {"interrupted", KnownReason::interrupted},
        {"local_error", KnownReason::local_error},
        {"command_unavailable", KnownReason::command_unavailable},
        {"not_kept", KnownReason::not_kept},
        {"timeout", KnownReason::timeout},
        {"no_finished", KnownReason::no_finished},
    }};
    for (const auto& [name, reason] : table)
    {
        if (name == word)
        {
            return reason;
        }
    }
    return std::nullopt;
}

} // namespace adl::companion
