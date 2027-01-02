// SPDX-License-Identifier: GPL-3.0-or-later
#include "adl/companion/folder.hpp"

#include "adl/platform/error.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <set>
#include <span>
#include <utility>
#include <vector>

namespace adl::companion
{

namespace
{

// Bytes read at a time when a file is hashed.
constexpr std::size_t block_size = std::size_t{256} * 1024;

[[nodiscard]] std::string_view without_trailing_slashes(std::string_view folder) noexcept
{
    while (folder.size() > 1 && folder.back() == '/')
    {
        folder.remove_suffix(1);
    }
    return folder;
}

[[nodiscard]] std::unexpected<Failure> fail(Reason reason, std::string detail)
{
    return std::unexpected(Failure{reason, std::move(detail)});
}

[[nodiscard]] std::unexpected<Failure> unreadable(std::string_view what, const platform::Error& error)
{
    return fail(Reason::unreadable, "cannot read " + std::string(what) + ": " + platform::to_string(error.code));
}

enum class ReadStatus
{
    done,
    not_found,
    too_large,
    not_regular,
    failed,
};

struct Read
{
    ReadStatus status = ReadStatus::failed;
    platform::Error error;
    std::string bytes;
};

// The whole file, if it is a regular file of at most `max_bytes`.
[[nodiscard]] Read read_whole(platform::FileSystem& files, std::string_view path, std::size_t max_bytes)
{
    Read result;
    const auto info = files.stat(path);
    if (!info)
    {
        result.error = info.error();
        result.status =
            info.error().code == platform::ErrorCode::not_found ? ReadStatus::not_found : ReadStatus::failed;
        return result;
    }
    if (info->kind != platform::FileKind::regular)
    {
        result.status = ReadStatus::not_regular;
        return result;
    }
    if (info->size > max_bytes)
    {
        result.status = ReadStatus::too_large;
        return result;
    }
    auto file = files.open_read(path);
    if (!file)
    {
        result.error = file.error();
        result.status =
            file.error().code == platform::ErrorCode::not_found ? ReadStatus::not_found : ReadStatus::failed;
        return result;
    }
    // One byte more than the size, so that a file that grew since `stat` is seen to be larger than it was.
    std::string bytes(static_cast<std::size_t>(info->size) + 1, '\0');
    std::size_t done = 0;
    while (done < bytes.size())
    {
        const auto got = (*file)->read_at(done, std::as_writable_bytes(std::span{bytes}.subspan(done)));
        if (!got)
        {
            result.error = got.error();
            return result;
        }
        if (*got == 0)
        {
            break;
        }
        done += *got;
    }
    if (done > max_bytes)
    {
        result.status = ReadStatus::too_large;
        return result;
    }
    bytes.resize(done);
    result.status = ReadStatus::done;
    result.bytes = std::move(bytes);
    return result;
}

// What the folder's entries are, relative to it.
struct Found
{
    std::string path;
    platform::FileKind kind = platform::FileKind::regular;
};

struct Walk
{
    std::vector<Found> files;
    // Why the walk stopped early, if it did.
    std::string stopped;
};

// Lists `folder` and every folder below it, to at most `max_folder_depth` and `max_folders` and at most
// `lc::max_files` + 2 entries that are not folders.
[[nodiscard]] Outcome<Walk> walk_folder(platform::FileSystem& files, std::string_view folder)
{
    constexpr std::size_t most_entries = lc::max_files + 2;
    struct Pending
    {
        std::string relative;
        std::size_t depth = 0;
    };
    Walk walk;
    std::vector<Pending> pending{Pending{}};
    std::size_t folders = 0;
    while (!pending.empty())
    {
        const Pending here = std::move(pending.back());
        pending.pop_back();
        std::vector<Found> entries;
        const auto listed = platform::for_each_entry(
            files, here.relative.empty() ? std::string(without_trailing_slashes(folder)) : join(folder, here.relative),
            [&](std::string_view name, platform::FileKind kind)
            {
                std::string relative =
                    here.relative.empty() ? std::string(name) : here.relative + "/" + std::string(name);
                entries.push_back(Found{std::move(relative), kind});
                return entries.size() <= most_entries + max_folders;
            });
        if (!listed)
        {
            return unreadable("the folder " + (here.relative.empty() ? std::string("itself") : here.relative),
                              listed.error());
        }
        for (Found& entry : entries)
        {
            if (entry.kind == platform::FileKind::directory)
            {
                if (here.depth + 1 > max_folder_depth || ++folders > max_folders)
                {
                    return fail(Reason::files_differ,
                                "the folder holds more folders, or deeper ones, than a companion has");
                }
                pending.push_back(Pending{entry.path, here.depth + 1});
            }
            else
            {
                walk.files.push_back(std::move(entry));
                if (walk.files.size() > most_entries)
                {
                    return fail(Reason::files_differ, "the folder holds more files than a manifest may list");
                }
            }
        }
    }
    return walk;
}

} // namespace

std::string join(std::string_view folder, std::string_view relative)
{
    std::string path(without_trailing_slashes(folder));
    if (!path.empty() && path.back() != '/')
    {
        path.push_back('/');
    }
    path += relative;
    return path;
}

Outcome<FileHash> hash_file(platform::FileSystem& files, std::string_view path)
{
    auto file = files.open_read(path);
    if (!file)
    {
        return unreadable(path, file.error());
    }
    lc::Sha512 hash;
    std::vector<std::byte> block(block_size);
    std::uint64_t total = 0;
    for (;;)
    {
        const auto got = (*file)->read_at(total, block);
        if (!got)
        {
            return unreadable(path, got.error());
        }
        if (*got == 0)
        {
            break;
        }
        total += *got;
        if (total > lc::max_file_size)
        {
            return fail(Reason::files_differ, std::string(path) + " is larger than a manifest may list");
        }
        hash.update({reinterpret_cast<const std::uint8_t*>(block.data()), *got});
    }
    return FileHash{total, lc::to_hex(hash.finish())};
}

Outcome<void> check_file(platform::FileSystem& files, std::string_view folder, const lc::FileEntry& entry)
{
    const std::string path = join(folder, entry.path);
    const auto info = files.stat(path);
    if (!info)
    {
        if (info.error().code == platform::ErrorCode::not_found ||
            info.error().code == platform::ErrorCode::not_a_directory)
        {
            return fail(Reason::files_differ, "missing: " + entry.path);
        }
        return unreadable(entry.path, info.error());
    }
    if (info->kind != platform::FileKind::regular)
    {
        return fail(Reason::files_differ, "not a regular file: " + entry.path);
    }
    if (info->size != entry.size)
    {
        return fail(Reason::files_differ, "size differs: " + entry.path + " is " + std::to_string(info->size) +
                                              " bytes, listed " + std::to_string(entry.size));
    }
    const auto hash = hash_file(files, path);
    if (!hash)
    {
        return std::unexpected(hash.error());
    }
    if (hash->size != entry.size || hash->sha512 != entry.sha512)
    {
        return fail(Reason::files_differ,
                    "changed: " + entry.path + " has SHA-512 " + hash->sha512 + ", listed " + entry.sha512);
    }
    return {};
}

Outcome<void> check_files(platform::FileSystem& files, std::string_view folder, const lc::Manifest& manifest)
{
    const auto walk = walk_folder(files, folder);
    if (!walk)
    {
        return std::unexpected(walk.error());
    }

    std::set<std::string> listed;
    for (const lc::FileEntry& entry : manifest.files)
    {
        listed.insert(entry.path);
    }
    std::set<std::string> present;
    for (const Found& found : walk->files)
    {
        const bool own = found.path == lc::manifest_file_name || found.path == lc::signature_file_name;
        if (found.kind != platform::FileKind::regular)
        {
            return fail(Reason::files_differ, "not a regular file: " + found.path);
        }
        if (!own && !listed.contains(found.path))
        {
            return fail(Reason::files_differ, "not listed: " + found.path);
        }
        present.insert(found.path);
    }
    for (const lc::FileEntry& entry : manifest.files)
    {
        if (!present.contains(entry.path))
        {
            return fail(Reason::files_differ, "missing: " + entry.path);
        }
    }
    for (const lc::FileEntry& entry : manifest.files)
    {
        if (const auto same = check_file(files, folder, entry); !same)
        {
            return same;
        }
    }
    return {};
}

Outcome<lc::Verified> check_folder(platform::FileSystem& files, std::string_view folder, const lc::Expect& expect)
{
    if (folder.empty())
    {
        return fail(Reason::unreadable, "no folder was given");
    }

    // Step 1: the manifest, once, into memory, and not parsed.
    const std::string manifest_path = join(folder, lc::manifest_file_name);
    const Read manifest = read_whole(files, manifest_path, lc::max_manifest_size);
    switch (manifest.status)
    {
    case ReadStatus::done:
        break;
    case ReadStatus::not_found:
        return fail(Reason::manifest_missing, "there is no companion.json");
    case ReadStatus::too_large:
        return fail(Reason::manifest_invalid, "companion.json is larger than 64 KiB");
    case ReadStatus::not_regular:
        return fail(Reason::unreadable, "companion.json is not a regular file");
    case ReadStatus::failed:
        return unreadable("companion.json", manifest.error);
    }

    // Step 2: the envelope, and nothing else of the companion before its signature has been checked.
    const std::string signature_path = join(folder, lc::signature_file_name);
    const Read signature = read_whole(files, signature_path, licence::signed_file::max_file_size);
    switch (signature.status)
    {
    case ReadStatus::done:
        break;
    case ReadStatus::not_found:
        return fail(Reason::signature_missing, "there is no companion.sig");
    case ReadStatus::too_large:
        return fail(Reason::signature_invalid, "companion.sig is larger than 64 KiB");
    case ReadStatus::not_regular:
        return fail(Reason::unreadable, "companion.sig is not a regular file");
    case ReadStatus::failed:
        return unreadable("companion.sig", signature.error);
    }

    // Steps 3 to 5, over the bytes in memory.
    auto verified = lc::check_signed_manifest(manifest.bytes, signature.bytes, expect);
    if (!verified)
    {
        return std::unexpected(verified.error());
    }

    // Step 6.
    if (const auto same = check_files(files, folder, verified->manifest); !same)
    {
        return std::unexpected(same.error());
    }
    return verified;
}

namespace
{

struct Entries
{
    std::vector<std::pair<std::string, platform::FileKind>> entries;
};

[[nodiscard]] bool list_entries(platform::FileSystem& files, std::string_view folder, Entries& out)
{
    constexpr std::size_t max_entries = 10'000;
    const auto listed = platform::for_each_entry(files, folder,
                                                 [&](std::string_view name, platform::FileKind kind)
                                                 {
                                                     if (out.entries.size() >= max_entries)
                                                     {
                                                         return false;
                                                     }
                                                     out.entries.emplace_back(std::string(name), kind);
                                                     return true;
                                                 });
    std::ranges::sort(out.entries);
    return listed.has_value();
}

void remove_below(platform::FileSystem& files, const std::string& folder, std::size_t depth) noexcept
{
    Entries entries;
    if (list_entries(files, folder, entries))
    {
        for (const auto& [name, kind] : entries.entries)
        {
            const std::string child = join(folder, name);
            if (kind == platform::FileKind::directory)
            {
                if (depth < max_folder_depth)
                {
                    remove_below(files, child, depth + 1);
                }
            }
            else
            {
                (void)files.remove(child);
            }
        }
    }
    (void)files.remove(folder);
}

void find_below(platform::FileSystem& files, const std::string& folder, std::string_view suffix, std::size_t depth,
                std::size_t max_count, FoundFiles& found)
{
    Entries entries;
    if (!list_entries(files, folder, entries))
    {
        return;
    }
    for (const auto& [name, kind] : entries.entries)
    {
        const std::string child = join(folder, name);
        if (kind == platform::FileKind::directory)
        {
            if (depth < max_folder_depth)
            {
                find_below(files, child, suffix, depth + 1, max_count, found);
            }
        }
        else if (kind == platform::FileKind::regular && name.size() >= suffix.size() && name.ends_with(suffix))
        {
            if (found.paths.size() >= max_count)
            {
                found.cut_short = true;
                return;
            }
            found.paths.push_back(child);
        }
    }
}

} // namespace

void remove_tree(platform::FileSystem& files, std::string_view folder) noexcept
{
    remove_below(files, std::string(folder), 0);
}

FoundFiles find_files(platform::FileSystem& files, std::string_view folder, std::string_view suffix,
                      std::size_t max_count)
{
    FoundFiles found;
    find_below(files, std::string(folder), suffix, 0, max_count, found);
    std::ranges::sort(found.paths);
    return found;
}

} // namespace adl::companion
