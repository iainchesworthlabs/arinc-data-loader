// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The rules every platform applies to a ProcessSpec before it starts anything (interfaces/adl/platform/process.hpp
// states them): the paths follow the rules of files.hpp, and the arguments are UTF-8 text without a NUL. They
// are checked in one place so that no platform is more lenient than another. They read no system state, so every
// case is tested on every host (tests/unit/process_rules_test.cpp).

#include "adl/platform/process.hpp"
#include "detail/command_line.hpp"
#include "detail/path_rules.hpp"

#include <string_view>

namespace adl::platform::detail
{

// A path that starts at the root of a POSIX file system.
[[nodiscard]] constexpr bool is_absolute_posix_path(std::string_view path) noexcept
{
    return !path.empty() && path.front() == '/';
}

// A path on a drive ("C:/dir"), or a UNC path ("//server/share"). Not "C:dir" (relative to a drive's own
// current directory), not "/dir" (relative to the current drive) and not "dir".
[[nodiscard]] constexpr bool is_absolute_windows_path(std::string_view path) noexcept
{
    const auto is_letter = [](char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); };
    if (path.size() >= 3 && is_letter(path[0]) && path[1] == ':' && path[2] == '/')
    {
        return true;
    }
    return path.size() >= 2 && path[0] == '/' && path[1] == '/';
}

// What is wrong with the spec whichever the platform is, as `invalid_argument`. The program being absolute is
// the platform's to say (is_absolute_*_path above), because what is absolute is its own.
[[nodiscard]] inline Result<void> check_process_spec(const ProcessSpec& spec) noexcept
{
    if (auto ok = check_path(spec.program); !ok)
    {
        return ok;
    }
    if (!is_valid_utf8(spec.program))
    {
        return fail(ErrorCode::invalid_argument);
    }
    if (!spec.working_directory.empty())
    {
        if (auto ok = check_path(spec.working_directory); !ok)
        {
            return ok;
        }
        if (!is_valid_utf8(spec.working_directory))
        {
            return fail(ErrorCode::invalid_argument);
        }
    }
    for (const std::string_view argument : spec.arguments)
    {
        if (argument.find('\0') != std::string_view::npos || !is_valid_utf8(argument))
        {
            return fail(ErrorCode::invalid_argument);
        }
    }
    return {};
}

} // namespace adl::platform::detail
