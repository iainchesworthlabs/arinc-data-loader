// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Checking the folder of a companion (docs/plan/companion-seam.md, section 5.3). `check_folder` is the whole
// check, steps 1 to 6, and what a window runs when it starts and when the user asks for a role. `check_file` is
// step 6 for one file: the program's own file is hashed once more just before it is started.
//
// Every file is reached through `platform::FileSystem`: a path is UTF-8 with '/' between names, and a name is
// exactly what the file system lists, so a name that differs only in case from the manifest's is a name the
// manifest does not list. The platform layer reports a symbolic link as what it points to, so a link is not told
// from a file and is not refused here; the hash of what it points to is what is checked.
//
// Nothing here writes a file or makes a folder. Nothing here runs a program.

#include "adl/licence/companion.hpp"
#include "adl/platform/files.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace adl::companion
{

namespace lc = licence::companion;

using lc::Failure;
using lc::Outcome;
using lc::Reason;

// How many folders may be inside one another in a companion, and how many folders it may hold.
inline constexpr std::size_t max_folder_depth = 8;
inline constexpr std::size_t max_folders = 64;

struct FileHash
{
    std::uint64_t size = 0;
    // 128 lower-case hexadecimal characters.
    std::string sha512;
};

// The size and SHA-512 of the file as it is read now: every byte until the file ends, at most `max_file_size`
// of them. `unreadable` when it cannot be opened or read, `files_differ` when it is larger than a manifest may list.
[[nodiscard]] Outcome<FileHash> hash_file(platform::FileSystem& files, std::string_view path);

// A listed file against the disk: it is there, is a regular file, and has the listed size and SHA-512.
// `files_differ` says which of these fails. `folder` is the companion's folder and `entry.path` is relative to it.
[[nodiscard]] Outcome<void> check_file(platform::FileSystem& files, std::string_view folder,
                                       const lc::FileEntry& entry);

// Step 6: every listed file is as listed (`check_file`), and no other file is in the folder or in a folder
// below it, `companion.json` and `companion.sig` at the top excepted. A name the file system lists that is not a
// regular file or a folder (a device) is a file the list does not hold. A walk that finds more than
// `lc::max_files` + 2 files, more than `max_folders` folders or a folder deeper than `max_folder_depth` stops at
// once: the list cannot be right.
[[nodiscard]] Outcome<void> check_files(platform::FileSystem& files, std::string_view folder,
                                        const lc::Manifest& manifest);

// Steps 1 to 6 for the companion in `folder`. The two files are read once, whole, into memory, and every later
// step works on those bytes. `manifest_missing` when there is no companion.json (the folder is not a
// companion), `signature_missing` when there is no companion.sig, `unreadable` when a file or folder cannot be read,
// and for everything else the reasons of `lc::check_signed_manifest` and `check_files`.
[[nodiscard]] Outcome<lc::Verified> check_folder(platform::FileSystem& files, std::string_view folder,
                                                 const lc::Expect& expect);

// Removes a folder and what is in it, as far as `max_folder_depth` folders down and at most 10,000 entries of a
// folder, and says nothing of what it could not remove. For the folders that a caller made for its own work.
void remove_tree(platform::FileSystem& files, std::string_view folder) noexcept;

// The files below `folder` (as far as `max_folder_depth` folders down, at most `max_count`) whose name ends in
// `suffix`, as paths: the folder, '/' and the path below it, in byte order of those paths. A folder that cannot be
// listed is skipped. `cut_short` says that there were more.
struct FoundFiles
{
    std::vector<std::string> paths;
    bool cut_short = false;
};
[[nodiscard]] FoundFiles find_files(platform::FileSystem& files, std::string_view folder, std::string_view suffix,
                                    std::size_t max_count);

// `folder` and `relative` joined with one '/'.
[[nodiscard]] std::string join(std::string_view folder, std::string_view relative);

} // namespace adl::companion
