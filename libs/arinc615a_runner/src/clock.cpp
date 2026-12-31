// SPDX-License-Identifier: GPL-3.0-or-later
// The conversion both runners use. It has a file of its own so that equipment which only runs a
// Target does not have to compile the data loader's runner.
#include "adl/arinc615a/runner.hpp"

namespace adl::arinc615a
{

Instant to_instant(adl::platform::Instant at) noexcept
{
    return Instant{at.since_origin};
}

} // namespace adl::arinc615a
