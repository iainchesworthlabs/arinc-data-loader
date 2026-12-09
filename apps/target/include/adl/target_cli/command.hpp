// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// adl_target as a function, so that a test can run it in a thread and put the data loader
// against it (docs/target-command.md).

#include <iosfwd>
#include <span>
#include <string_view>

namespace adl::target_cli
{

inline constexpr int exit_stopped = 0; // it served, and stopped when it was told to
inline constexpr int exit_usage = 2;   // the command line was wrong
inline constexpr int exit_failed = 6;  // the directory or a port could not be used

// `arguments` is the command line without the program's name.
int run_command(std::span<const std::string_view> arguments, std::ostream& out, std::ostream& err);

} // namespace adl::target_cli
