// SPDX-License-Identifier: GPL-3.0-or-later
#include "adl/companion/search.hpp"

#include <algorithm>
#include <utility>

namespace adl::companion
{

namespace
{

constexpr std::string_view companions_folder = "companions";

[[nodiscard]] std::string with_companions(std::string_view base)
{
    return join(base, companions_folder);
}

struct Names
{
    std::vector<std::string> folders;
    bool cut = false;
    bool readable = true;
    bool missing = false;
};

// The names of the entries of a root that can be companion folders, in byte order.
[[nodiscard]] Names list_root(platform::FileSystem& files, std::string_view root)
{
    Names names;
    const auto listed =
        platform::for_each_entry(files, root,
                                 [&](std::string_view name, platform::FileKind kind) noexcept
                                 {
                                     if (name.empty() || name.front() == '.' || kind != platform::FileKind::directory)
                                     {
                                         return true;
                                     }
                                     if (names.folders.size() >= max_root_entries)
                                     {
                                         names.cut = true;
                                         return false;
                                     }
                                     names.folders.emplace_back(name);
                                     return true;
                                 });
    if (!listed)
    {
        names.readable = false;
        names.missing = listed.error().code == platform::ErrorCode::not_found ||
                        listed.error().code == platform::ErrorCode::not_a_directory;
    }
    std::ranges::sort(names.folders);
    return names;
}

} // namespace

std::vector<Root> roots_for(const licence_platform::Roots& base, std::string_view program_folder)
{
    std::vector<Root> roots;
    if (!base.settings_directory.empty())
    {
        roots.push_back({with_companions(base.settings_directory), RootKind::settings});
        return roots;
    }
    if (!program_folder.empty())
    {
        roots.push_back({with_companions(program_folder), RootKind::beside_window});
    }
    if (!base.user_data_directory.empty())
    {
        const std::string product(licence_platform::product_folder_name(base.host_name));
        roots.push_back({with_companions(join(base.user_data_directory, product)), RootKind::user});
    }
    return roots;
}

bool has_companion_key(std::span<const licence::signed_file::TrustedKey> keys) noexcept
{
    return std::ranges::any_of(keys, [](const licence::signed_file::TrustedKey& key)
                               { return key.purpose == licence::companion::purpose; });
}

Search search(platform::FileSystem& files, std::span<const Root> roots, const licence::companion::Expect& expect)
{
    // Copied into a list of its own and moved in, and not assigned to the empty list: an optimising GCC reads the
    // assignment as a possible destruction of strings that are not there.
    std::vector<Root> searched(roots.begin(), roots.end());
    Search result;
    result.roots = std::move(searched);
    if (!has_companion_key(expect.keys))
    {
        result.no_key = true;
        return result;
    }
    std::size_t looked_at = 0;
    for (std::size_t index = 0; index < roots.size(); ++index)
    {
        const Names names = list_root(files, roots[index].path);
        if (!names.readable && !names.missing)
        {
            result.unreadable_roots.push_back(roots[index].path);
        }
        if (names.cut)
        {
            result.cut_short = true;
        }
        for (const std::string& name : names.folders)
        {
            if (looked_at >= max_companion_folders)
            {
                result.cut_short = true;
                break;
            }
            ++looked_at;
            Found entry;
            entry.folder = join(roots[index].path, name);
            entry.root = index;
            auto checked = check_folder(files, entry.folder, expect);
            if (checked)
            {
                entry.verified = std::move(*checked);
                const auto earlier =
                    std::ranges::find_if(result.found,
                                         [&](const Found& other)
                                         {
                                             return other.verified && !other.shadowed &&
                                                    other.verified->manifest.id == entry.verified->manifest.id;
                                         });
                if (earlier != result.found.end())
                {
                    entry.shadowed = true;
                    entry.shadowed_by = earlier->folder;
                }
            }
            else if (checked.error().reason == Reason::manifest_missing)
            {
                continue;
            }
            else
            {
                entry.failure = std::move(checked.error());
            }
            result.found.push_back(std::move(entry));
        }
    }
    return result;
}

Search search_without_keys(platform::FileSystem& files, std::span<const Root> roots, std::string_view why)
{
    std::vector<Root> searched(roots.begin(), roots.end());
    Search result;
    result.roots = std::move(searched);
    result.keys_unavailable = true;
    std::size_t looked_at = 0;
    for (std::size_t index = 0; index < roots.size(); ++index)
    {
        const Names names = list_root(files, roots[index].path);
        if (!names.readable && !names.missing)
        {
            result.unreadable_roots.push_back(roots[index].path);
        }
        if (names.cut)
        {
            result.cut_short = true;
        }
        for (const std::string& name : names.folders)
        {
            if (looked_at >= max_companion_folders)
            {
                result.cut_short = true;
                break;
            }
            ++looked_at;
            Found entry;
            entry.folder = join(roots[index].path, name);
            entry.root = index;
            const auto manifest = files.stat(join(entry.folder, licence::companion::manifest_file_name));
            if (!manifest || manifest->kind != platform::FileKind::regular)
            {
                continue;
            }
            entry.failure = Failure{Reason::keys_unavailable, std::string(why)};
            result.found.push_back(std::move(entry));
        }
    }
    return result;
}

const licence::companion::Tool* tool_of(const licence::companion::Manifest& manifest, std::string_view name) noexcept
{
    const auto found =
        std::ranges::find_if(manifest.tools, [&](const licence::companion::Tool& tool) { return tool.name == name; });
    return found == manifest.tools.end() ? nullptr : &*found;
}

std::optional<Target> offer_for(const Search& result, Role role)
{
    for (const Found& entry : result.found)
    {
        if (!entry.verified || !entry.usable())
        {
            continue;
        }
        const licence::companion::Manifest& manifest = entry.verified->manifest;
        for (const licence::companion::Tool& tool : manifest.tools)
        {
            const bool fills =
                std::ranges::any_of(tool.roles, [&](const std::string& word) { return role_from_name(word) == role; });
            if (fills)
            {
                return Target{entry.folder, manifest.id, manifest.version, tool.name};
            }
        }
    }
    return std::nullopt;
}

} // namespace adl::companion
