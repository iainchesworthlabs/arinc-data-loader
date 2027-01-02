// SPDX-License-Identifier: GPL-3.0-or-later
// In place of files_freertos.cpp when the product has no file system (ADL_FREERTOS_FILES=none in
// platform.cmake). It includes no littlefs header, so the product needs no littlefs.
#include "adl/platform/unsupported_files.hpp"
#include "detail/nothrow.hpp"
#include "freertos/freertos_os.hpp"

#include <memory>

namespace adl::platform::freertos
{

std::unique_ptr<FileSystem> make_files(::lfs* /*mounted*/) noexcept
{
    return detail::make_unique_nothrow<UnsupportedFiles>();
}

} // namespace adl::platform::freertos
