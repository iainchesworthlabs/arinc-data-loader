// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// For the RTOS test programs (tests/platform/zephyr, tests/platform/freertos): there is no child program to start
// and no host file system to ask. tests/support/process_child.hpp finds the child with std::filesystem and a
// compile definition; this one, found first because tests/platform/rtos_support comes first on the include path,
// says there is none. The platform's Processes says `unsupported` there, and the tests that start a program on the
// real host return at once.

#include <string>

namespace adl::test
{

[[nodiscard]] inline std::string child_program()
{
    return {};
}

[[nodiscard]] inline bool same_directory(const std::string& a, const std::string& b)
{
    return a == b;
}

[[nodiscard]] inline std::string environment_text(const std::string&)
{
    return "<unset>";
}

[[nodiscard]] inline std::string current_directory()
{
    return {};
}

} // namespace adl::test
