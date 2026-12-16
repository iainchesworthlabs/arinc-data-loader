// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Where the test child program is (tests/process_child), for the platform's process tests, and the one question
// about a path that the tests ask of the host's file system. The RTOS test programs have no child and no
// std::filesystem; tests/platform/rtos_support/process_child.hpp stands in for this file there, as its temp_dir.hpp
// does for tests/support/temp_dir.hpp.

#include "adl/licence_platform/environment.hpp"
#include "adl/platform/paths.hpp"

#include <filesystem>
#include <string>

namespace adl::test
{

// The absolute path of adl_process_child, with '/' separators, as the build named it
// (ADL_PROCESS_CHILD_PROGRAM is a compile definition of the test program). Empty where there is none.
[[nodiscard]] inline std::string child_program()
{
    return ADL_PROCESS_CHILD_PROGRAM;
}

// Whether two paths name the same directory, whatever the spelling (a short name on Windows, a link that a system
// folder is reached through on macOS). Neither has to be spelled as the other.
[[nodiscard]] inline bool same_directory(const std::string& a, const std::string& b)
{
    std::error_code error;
    return std::filesystem::equivalent(std::filesystem::path(std::u8string(a.begin(), a.end())),
                                       std::filesystem::path(std::u8string(b.begin(), b.end())), error);
}

// The value of an environment variable of this process as UTF-8 text, or "<unset>". It is read as the product reads
// ADL_SETTINGS_DIR (adl::licence_platform::environment_variable): the C run-time's getenv gives the code page on
// Windows and is deprecated there.
[[nodiscard]] inline std::string environment_text(const std::string& name)
{
    return adl::licence_platform::environment_variable(name).value_or("<unset>");
}

// The current directory of this process, as the UTF-8 text with '/' separators that a path in the interface is.
[[nodiscard]] inline std::string current_directory()
{
    return adl::platform::to_platform_path(std::filesystem::current_path());
}

} // namespace adl::test
