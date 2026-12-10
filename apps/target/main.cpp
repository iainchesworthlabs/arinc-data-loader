// SPDX-License-Identifier: GPL-3.0-or-later
// adl_target: an ARINC 615A target as a command. Everything it does is in src/command.cpp; this
// is only the call to it.

#include "adl/platform/arguments.hpp"
#include "adl/target_cli/command.hpp"

#include <cstddef>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

int main(int argc, char** argv)
{
    // Not argv: on Windows that has lost any character outside the code page (docs/architecture.md,
    // "Command-line programs").
    const std::vector<std::string> command_line = adl::platform::arguments(argc, argv);
    std::vector<std::string_view> arguments;
    for (std::size_t i = 1; i < command_line.size(); ++i)
    {
        arguments.emplace_back(command_line[i]);
    }
    return adl::target_cli::run_command(arguments, std::cout, std::cerr);
}
