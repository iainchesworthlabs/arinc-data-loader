// SPDX-License-Identifier: GPL-3.0-or-later
#include "adl/slot_target/esp_image.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <span>

// The start of an image, as a data loader sent it: any bytes, any number of them. What is read is a
// view of the input, and an image that cannot be read is refused.
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    using namespace adl::slot_target;
    const auto start = std::as_bytes(std::span{data, size});
    const auto image = read_esp_image_start(start);
    EspImageRules rules;
    if (image)
    {
        if (image->version.size() > 32 || image->project_name.size() > 32 ||
            image->custom.size() > size - esp_image_start_bytes)
        {
            std::abort();
        }
        rules = EspImageRules{image->chip_id, image->min_chip_revision, image->project_name, image->secure_version};
    }
    const bool refused = refuse_esp_image(start, rules).has_value();
    // An image is taken by the rules made from it, unless its own revisions exclude each other.
    const bool expected = !image || image->min_chip_revision > image->max_chip_revision;
    if (refused != expected)
    {
        std::abort();
    }
    return 0;
}
