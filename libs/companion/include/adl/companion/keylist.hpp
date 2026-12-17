// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Where a window finds the list of the keys that sign companions, and which list it uses
// (docs/plan/companion-seam.md, sections 5.4 and 5.6; the format is adl/licence/companion_keys.hpp).
//
// A list is two files, `companion-keys.json` and `companion-keys.sig`, and a window looks for them in two places:
//
//   - inside a companion's folder, next to `companion.json` (the Pro package ships the list that was current when it
//     was built; the manifest lists both files like any other file of the folder), in each of the folders that the
//     search of companions looks at (search.hpp), and
//   - in the user's data folder, beside the licence clock file (the folder that `ADL_SETTINGS_DIR` names when it is
//     set, so that a test never finds a real list), where the user or an administrator can drop a newer one.
//
// `choose_key_list` reads every list it finds, checks each one against the compiled-in root keys and uses the valid
// list with the highest serial. A list that is invalid, unsigned, signed by a key that is not a root key, or older than
// the highest serial seen before (`companion-keys-seen.json` in the user's data folder) is ignored, with the reason,
// and never used. Two lists with the same serial: the later `issued_at`, then the first found (the user's folder
// before the companions' folders). It reads, and writes nothing.
//
// `remember_key_list` writes the highest serial seen, so that a list that is older than the one used is refused from
// then on. Only a window calls it, as only a window writes the licence clock file: no command that says it never
// writes does.
//
// With no root key there is nothing to check a list against, so nothing is looked for and nothing is said: a window
// with no key of its own is the Community edition.

#include "adl/companion/search.hpp"
#include "adl/licence/companion_keys.hpp"
#include "adl/licence/signed_file.hpp"
#include "adl/licence_platform/locations.hpp"
#include "adl/platform/files.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace adl::companion
{

namespace ck = licence::companion_keys;

struct KeyListPlaces
{
    // The folder that may hold `companion-keys.json` and `companion-keys.sig`, and `companion-keys-seen.json`. Empty
    // when the user's data folder is not known: nothing is looked for there and nothing is remembered.
    std::string user_folder;
    // The `companions` folders of the search (search.hpp): each folder in them may hold a list.
    std::vector<std::string> companion_roots;
};

// The places for this window: the user's folder (the settings folder when `ADL_SETTINGS_DIR` is set) and the roots of
// `roots_for`.
[[nodiscard]] KeyListPlaces key_list_places_for(const licence_platform::Roots& base, std::string_view program_folder);

enum class ListOrigin
{
    user_folder,      // the user's data folder
    companion_folder, // a folder of a companion
};

// One list that was found, whether or not it is used.
struct ListFound
{
    // The path of `companion-keys.json`.
    std::string path;
    ListOrigin origin = ListOrigin::user_folder;
    // The checked list, when every check held and it was not rolled back.
    std::optional<ck::Verified> verified;
    // Why not, otherwise.
    std::optional<ck::Failure> failure;
    // The serial of a list that was signed, whether or not it is used (0 when it could not be read).
    std::int64_t serial = 0;
    // This is the list that is used.
    bool used = false;
};

struct KeyListChoice
{
    // No root key was given, so nothing was looked for.
    bool no_root_key = false;
    // Every list found, in the order they were looked at: the user's folder first.
    std::vector<ListFound> found;
    // The highest serial seen before this choice (0 for none).
    std::int64_t highest_seen = 0;
    // More companion folders than the search looks at: the rest were not looked at.
    bool cut_short = false;

    // The list that is used, or null.
    [[nodiscard]] const ListFound* used() const noexcept;
    // The keys of the list that is used, as trusted keys of the purpose `companion` (none when no list is used).
    [[nodiscard]] std::vector<licence::signed_file::TrustedKey> keys() const;
};

// Looks for the lists in `places`, checks each against `root_keys` (keys of the purpose `companion-root`), reads the
// highest serial seen, and chooses. Writes nothing.
[[nodiscard]] KeyListChoice choose_key_list(platform::FileSystem& files, const KeyListPlaces& places,
                                            std::span<const licence::signed_file::TrustedKey> root_keys);

enum class Remembered
{
    not_needed, // no list is used, or its serial is not higher than the one seen
    written,
    failed, // the file could not be written: the choice stands, and nothing is remembered
};

// Writes the serial of the list that is used to `companion-keys-seen.json` when it is higher than the highest seen.
[[nodiscard]] Remembered remember_key_list(platform::FileSystem& files, const KeyListPlaces& places,
                                           const KeyListChoice& choice);

} // namespace adl::companion
