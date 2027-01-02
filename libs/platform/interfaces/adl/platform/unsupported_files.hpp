// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The FileSystem of a platform that has none: a microcontroller whose software is one image in a flash
// partition keeps no files. Every call says `unsupported`. It is portable code with no operating system
// header, like unsupported_processes.hpp.

#include "adl/platform/files.hpp"

#include <string_view>

namespace adl::platform
{

class UnsupportedFiles final : public FileSystem
{
public:
    [[nodiscard]] Result<Owned<ReadFile>> open_read(std::string_view /*path*/) noexcept override
    {
        return fail(ErrorCode::unsupported);
    }
    [[nodiscard]] Result<Owned<WriteFile>> create(std::string_view /*path*/, CreateMode /*mode*/) noexcept override
    {
        return fail(ErrorCode::unsupported);
    }
    [[nodiscard]] Result<FileInfo> stat(std::string_view /*path*/) noexcept override
    {
        return fail(ErrorCode::unsupported);
    }
    [[nodiscard]] Result<void> make_directory(std::string_view /*path*/) noexcept override
    {
        return fail(ErrorCode::unsupported);
    }
    [[nodiscard]] Result<void> remove(std::string_view /*path*/) noexcept override
    {
        return fail(ErrorCode::unsupported);
    }
    [[nodiscard]] Result<void> rename(std::string_view /*from*/, std::string_view /*to*/) noexcept override
    {
        return fail(ErrorCode::unsupported);
    }
    [[nodiscard]] Result<void> list(std::string_view /*directory*/, DirectoryVisitor /*visitor*/,
                                    void* /*context*/) noexcept override
    {
        return fail(ErrorCode::unsupported);
    }
};

} // namespace adl::platform
