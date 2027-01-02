// SPDX-License-Identifier: GPL-3.0-or-later
// The Processes of a POSIX system that cannot start a program from a program: INTEGRITY 5.0.8 has no fork, and
// its programs are linked into the image, so every call says `unsupported` (interfaces/adl/platform/
// unsupported_processes.hpp). The platform's fragment names this file in place of posix/process_posix.cpp.

#include "adl/platform/unsupported_processes.hpp"
#include "detail/nothrow.hpp"
#include "posix/posix_os.hpp"

#include <memory>

namespace adl::platform::posix
{

std::unique_ptr<Processes> make_processes(Clock& /*clock*/) noexcept
{
    return detail::make_unique_nothrow<UnsupportedProcesses>();
}

} // namespace adl::platform::posix
