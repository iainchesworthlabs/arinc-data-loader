// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The Processes of a platform that has no processes: an RTOS has tasks and no programs to start
// (FreeRTOS, Zephyr), or the system's image is fixed when it is built (INTEGRITY-178B). Every call says
// `unsupported`, as Threading::spawn does on INTEGRITY-178B. It is portable code with no operating system
// header, which is why it is here: the hosts of those platforms hold one, and so does the host of a port
// that has not got further yet.

#include "adl/platform/process.hpp"

namespace adl::platform
{

class UnsupportedProcesses final : public Processes
{
public:
    [[nodiscard]] Result<Owned<Process>> start(const ProcessSpec& /*spec*/) noexcept override
    {
        return fail(ErrorCode::unsupported);
    }
};

} // namespace adl::platform
