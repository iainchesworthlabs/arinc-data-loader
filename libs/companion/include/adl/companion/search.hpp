// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Where a window looks for companions, and what it finds (docs/plan/companion-seam.md, section 4).
//
// Two roots, in this order: `companions` beside the window's program, and `companions` in the user's data folder
// (below the product folder, beside `licences`). When `ADL_SETTINGS_DIR` is set, `companions` inside that folder is
// the only root, so that a test never finds a real companion. Nothing else is searched: not the PATH, not the
// registry, not a folder that a manifest names. A folder is never made, and nothing is written.
//
// A companion is a folder in a root. At most `max_companion_folders` folders are looked at in all, in the order of
// the roots and by name inside a root; the rest are not looked at, and the result says so. An entry whose name
// starts with a dot, and anything that is not a folder, is skipped. A folder with no `companion.json` is not a
// companion and is skipped without a word. The same `id` in two roots: the first wins and the other is listed as
// shadowed, so that a copy in the user's folder never takes the place of one that came with the installation.
//
// The platform layer reports a symbolic link or a junction as what it points to (folder.hpp), so a link in a root
// is followed here. What is found through one is still checked against the signature and the hashes.
//
// With no key of the purpose `companion` in the trust list, nothing is searched and nothing is said, as a window
// with no licence key is the Community edition. (The keys come from the signed list of signing keys, keylist.hpp. When
// the window has a root key and no list is valid, `search_without_keys` says so for each folder that is a companion.)

#include "adl/companion/folder.hpp"
#include "adl/companion/roles.hpp"
#include "adl/licence_platform/locations.hpp"
#include "adl/platform/files.hpp"

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace adl::companion
{

inline constexpr std::size_t max_companion_folders = 16;
// Names read from one root before they are sorted: a root with more is cut, and the result says so.
inline constexpr std::size_t max_root_entries = 1024;

enum class RootKind
{
    beside_window, // `companions` in the folder of the window's program
    user,          // `companions` in the user's data folder
    settings,      // `companions` in the folder that ADL_SETTINGS_DIR names
};

struct Root
{
    std::string path; // a platform path of the folder `companions`
    RootKind kind = RootKind::user;
};

// The roots for this window, in the order they are searched. `program_folder` is the folder of the window's
// program. A root whose base is not known is left out.
[[nodiscard]] std::vector<Root> roots_for(const licence_platform::Roots& base, std::string_view program_folder);

struct Found
{
    // The path of the companion's folder.
    std::string folder;
    // Which root it is in: an index into `Search::roots`.
    std::size_t root = 0;
    // The checked manifest, when every check of 5.3 (steps 1 to 6) held.
    std::optional<licence::companion::Verified> verified;
    // Why not, otherwise.
    std::optional<Failure> failure;
    // The same `id` was found in an earlier root. `shadowed_by` is that folder.
    bool shadowed = false;
    std::string shadowed_by;

    [[nodiscard]] bool usable() const noexcept
    {
        return verified.has_value() && !shadowed;
    }
};

struct Search
{
    std::vector<Root> roots;
    std::vector<Found> found;
    // The trust list holds no key for companions: nothing was searched.
    bool no_key = false;
    // `search_without_keys` made this result: each companion is listed, unchecked, as `keys_unavailable`.
    bool keys_unavailable = false;
    // More folders or names than the limits: the rest were not looked at.
    bool cut_short = false;
    // Roots that exist and could not be read (a root that is not there is no fault).
    std::vector<std::string> unreadable_roots;
};

// Whether the list holds a key whose purpose is `companion`.
[[nodiscard]] bool has_companion_key(std::span<const licence::signed_file::TrustedKey> keys) noexcept;

[[nodiscard]] Search search(platform::FileSystem& files, std::span<const Root> roots,
                            const licence::companion::Expect& expect);

// What a window does when it has a root key and no list of signing keys is valid: no check can be made, so none is
// tried. Each folder that has a `companion.json` is listed with the failure `keys_unavailable` and `why` as its
// detail, in the order of `search`, with its limits. Nothing is read from a folder but whether the file is there.
[[nodiscard]] Search search_without_keys(platform::FileSystem& files, std::span<const Root> roots,
                                         std::string_view why);

// One program of one found companion that fills a role, as a window hands it to the runner.
struct Target
{
    std::string folder;       // the companion's folder
    std::string companion_id; // its `id`
    std::string version;      // its `version`, for a message
    std::string tool;         // the tool's `name`
};

// The first usable companion (in the order of the roots) that has a tool for the role: the first such tool of its
// manifest. A role that the manifest names for no tool, or only in a companion that failed a check, has none.
[[nodiscard]] std::optional<Target> offer_for(const Search& result, Role role);

// The tool of `target` in a checked manifest, or null.
[[nodiscard]] const licence::companion::Tool* tool_of(const licence::companion::Manifest& manifest,
                                                      std::string_view name) noexcept;

} // namespace adl::companion
