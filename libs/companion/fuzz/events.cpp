// SPDX-License-Identifier: GPL-3.0-or-later
// The fuzz harness for what a companion writes with --json (adl/companion/lines.hpp and events.hpp): any bytes are
// cut into lines, each line is read as an event, and the events are held to the contract. The reader must give the
// same lines however the bytes arrive, no line may be longer than the limit, and an event that is read must have
// `event` first and a word for a name. checks.hpp is the whole of it, so that the seeds are also run by a test under
// the ordinary compilers.

#include "checks.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string_view>

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    const std::string_view input(reinterpret_cast<const char*>(data), size);
    if (!adl::companion::fuzz::check_output(input))
    {
        std::abort();
    }
    return 0;
}
