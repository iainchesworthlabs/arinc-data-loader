// SPDX-License-Identifier: GPL-3.0-or-later
#include "adl/companion/keylist.hpp"

#include "adl/licence_platform/files.hpp"

#include <algorithm>
#include <utility>

namespace adl::companion
{

namespace
{

namespace sf = licence::signed_file;

[[nodiscard]] std::string path_in(std::string_view folder, std::string_view name)
{
    return join(folder, name);
}

[[nodiscard]] ck::Failure failure_of(ck::Reason reason, std::string detail)
{
    return ck::Failure{reason, std::move(detail)};
}

// The names of the folders of a root, in byte order, with the same skips as the search of companions (a name that
// starts with a dot, and what is not a folder).
[[nodiscard]] std::vector<std::string> folders_of(platform::FileSystem& files, std::string_view root)
{
    std::vector<std::string> names;
    static_cast<void>(platform::for_each_entry(files, root,
                                               [&](std::string_view name, platform::FileKind kind) noexcept
                                               {
                                                   if (name.empty() || name.front() == '.' ||
                                                       kind != platform::FileKind::directory)
                                                   {
                                                       return true;
                                                   }
                                                   if (names.size() >= max_root_entries)
                                                   {
                                                       return false;
                                                   }
                                                   names.emplace_back(name);
                                                   return true;
                                               }));
    std::ranges::sort(names);
    return names;
}

// Reads the two files of a list in `folder`. Nothing when there is no `companion-keys.json` there: a folder with no
// list is no fault and is not listed.
[[nodiscard]] std::optional<ListFound> read_list(licence::store::Files& store, std::string_view folder,
                                                 ListOrigin origin, std::span<const sf::TrustedKey> root_keys)
{
    const std::string list_path = path_in(folder, ck::list_file_name);
    const auto list_text = store.read(list_path, ck::max_list_size);
    if (!list_text && list_text.error() == licence::store::FilesError::not_found)
    {
        return std::nullopt;
    }
    ListFound found;
    found.path = list_path;
    found.origin = origin;
    if (!list_text)
    {
        found.failure = failure_of(list_text.error() == licence::store::FilesError::too_large ? ck::Reason::list_invalid
                                                                                              : ck::Reason::unreadable,
                                   list_text.error() == licence::store::FilesError::too_large
                                       ? "companion-keys.json is larger than 64 KiB"
                                       : "companion-keys.json could not be read");
        return found;
    }
    const auto signature_text = store.read(path_in(folder, ck::signature_file_name), sf::max_file_size);
    if (!signature_text)
    {
        switch (signature_text.error())
        {
        case licence::store::FilesError::not_found:
            found.failure = failure_of(ck::Reason::signature_missing, "there is no companion-keys.sig beside it");
            break;
        case licence::store::FilesError::too_large:
            found.failure = failure_of(ck::Reason::signature_invalid, "companion-keys.sig is larger than 64 KiB");
            break;
        default:
            found.failure = failure_of(ck::Reason::unreadable, "companion-keys.sig could not be read");
            break;
        }
        return found;
    }
    auto checked = ck::check_key_list(*list_text, *signature_text, root_keys);
    if (!checked)
    {
        found.failure = std::move(checked.error());
        return found;
    }
    found.serial = checked->list.serial;
    found.verified = std::move(*checked);
    return found;
}

[[nodiscard]] std::string seen_path(const KeyListPlaces& places)
{
    return places.user_folder.empty() ? std::string{} : path_in(places.user_folder, ck::seen_file_name);
}

} // namespace

KeyListPlaces key_list_places_for(const licence_platform::Roots& base, std::string_view program_folder)
{
    KeyListPlaces places;
    if (!base.settings_directory.empty())
    {
        places.user_folder = base.settings_directory;
    }
    else if (!base.user_data_directory.empty())
    {
        places.user_folder = join(base.user_data_directory, licence_platform::product_folder_name(base.host_name));
    }
    for (const Root& root : roots_for(base, program_folder))
    {
        places.companion_roots.push_back(root.path);
    }
    return places;
}

const ListFound* KeyListChoice::used() const noexcept
{
    const auto at = std::ranges::find_if(found, [](const ListFound& list) { return list.used; });
    return at == found.end() ? nullptr : &*at;
}

std::vector<sf::TrustedKey> KeyListChoice::keys() const
{
    const ListFound* list = used();
    return list == nullptr || !list->verified ? std::vector<sf::TrustedKey>{} : ck::signing_keys(list->verified->list);
}

KeyListChoice choose_key_list(platform::FileSystem& files, const KeyListPlaces& places,
                              std::span<const sf::TrustedKey> root_keys)
{
    KeyListChoice choice;
    if (std::ranges::none_of(root_keys, [](const sf::TrustedKey& key) { return key.purpose == ck::root_purpose; }))
    {
        choice.no_root_key = true;
        return choice;
    }
    licence_platform::PlatformFiles store{files};

    // The highest serial seen before: a missing, unreadable or damaged file is nothing seen.
    if (const std::string seen = seen_path(places); !seen.empty())
    {
        if (const auto text = store.read(seen, sf::max_file_size))
        {
            if (const auto state = ck::parse_seen(*text))
            {
                choice.highest_seen = state->highest_serial;
            }
        }
    }

    if (!places.user_folder.empty())
    {
        if (auto found = read_list(store, places.user_folder, ListOrigin::user_folder, root_keys))
        {
            choice.found.push_back(std::move(*found));
        }
    }
    std::size_t looked_at = 0;
    for (const std::string& root : places.companion_roots)
    {
        for (const std::string& name : folders_of(files, root))
        {
            if (looked_at >= max_companion_folders)
            {
                choice.cut_short = true;
                break;
            }
            ++looked_at;
            if (auto found = read_list(store, join(root, name), ListOrigin::companion_folder, root_keys))
            {
                choice.found.push_back(std::move(*found));
            }
        }
    }

    // Lists older than one seen before are ignored, and of the rest the best is used.
    ListFound* best = nullptr;
    for (ListFound& list : choice.found)
    {
        if (!list.verified)
        {
            continue;
        }
        if (list.serial < choice.highest_seen)
        {
            list.failure = failure_of(ck::Reason::rolled_back,
                                      "serial " + std::to_string(list.serial) + " is lower than serial " +
                                          std::to_string(choice.highest_seen) + ", which was seen before");
            list.verified.reset();
            continue;
        }
        if (best == nullptr || !best->verified || ck::supersedes(*list.verified, *best->verified))
        {
            best = &list;
        }
    }
    if (best != nullptr)
    {
        best->used = true;
    }
    return choice;
}

Remembered remember_key_list(platform::FileSystem& files, const KeyListPlaces& places, const KeyListChoice& choice)
{
    const ListFound* used = choice.used();
    const std::string path = seen_path(places);
    if (used == nullptr || !used->verified || path.empty() || used->serial <= choice.highest_seen)
    {
        return Remembered::not_needed;
    }
    licence_platform::PlatformFiles store{files};
    return store.replace(path, ck::write_seen({used->serial})) ? Remembered::written : Remembered::failed;
}

} // namespace adl::companion
