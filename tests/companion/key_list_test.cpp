// SPDX-License-Identifier: GPL-3.0-or-later
// Where a window finds the list of the keys that sign companions, and which list it uses (adl/companion/keylist.hpp,
// docs/plan/companion-seam.md, sections 5.4 and 5.6): the places, the choice of the list with the highest serial,
// the highest serial seen kept in a file, a list that is invalid or unsigned or older ignored with its reason, and
// what a rotation and a withdrawal do to a companion that is searched with the keys of the list. Files are in memory.

#include "adl/companion/folder.hpp"
#include "adl/companion/keylist.hpp"
#include "adl/companion/search.hpp"
#include "adl/licence/companion_keys.hpp"
#include "adl/licence/sign.hpp"
#include "adl/licence/test_keys.hpp"
#include "built_companion.hpp"
#include "built_key_list.hpp"
#include "fake_storage.hpp"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <optional>
#include <string>
#include <vector>

namespace comp = adl::companion;
namespace lic = adl::licence;
namespace kl = adl::licence::companion_keys;
namespace plat = adl::platform;
using adl::fake::MemoryFileSystem;
using adl::test::build_key_list;
using adl::test::listed;
using adl::test::listed_test_companion;
using adl::test::test_roots;

namespace
{

constexpr std::string_view system_name = "linux-x64";
const std::string user_folder = "/home/me/ADL";
const std::string seen_file = "/home/me/ADL/companion-keys-seen.json";

comp::KeyListPlaces places()
{
    comp::KeyListPlaces result;
    result.user_folder = user_folder;
    result.companion_roots = {"/opt/adl/companions", "/home/me/ADL/companions"};
    return result;
}

std::optional<kl::Reason> reason_of(const comp::ListFound& found)
{
    if (found.failure)
    {
        return found.failure->reason;
    }
    return std::nullopt;
}

std::string text_of(MemoryFileSystem& files, const std::string& path)
{
    const auto bytes = files.get(path);
    REQUIRE(bytes);
    std::string text;
    for (const std::byte b : *bytes)
    {
        text.push_back(static_cast<char>(b));
    }
    return text;
}

// A second signing key, which signs a manifest that the first list does not know.
const lic::signing::Seed second_seed = lic::test_keys::private_key();

lic::signed_file::PublicKey second_public()
{
    return lic::signing::public_key_of(second_seed);
}

// A companion whose manifest is signed by the second key, as `companion-2027-a`.
adl::test::BuiltCompanion companion_by_second_key()
{
    auto built = adl::test::build_companion("adl-pro", system_name, {}, {{"README.txt", "readme"}});
    const auto payload = lic::companion::make_payload(built.manifest, adl::test::signing_time());
    REQUIRE(payload);
    built.signature = adl::test::sign_with(*payload, "companion-2027-a", second_seed, lic::companion::purpose);
    return built;
}

} // namespace

TEST_CASE("key list: the places of a window", "[companion][keylist][unit]")
{
    adl::licence_platform::Roots base;
    base.host_name = "windows";
    base.user_data_directory = "C:/Users/me/AppData/Local";
    SECTION("the product folder of the user, and the roots of the search")
    {
        const auto result = comp::key_list_places_for(base, "C:/Program Files/ADL");
        CHECK(result.user_folder == "C:/Users/me/AppData/Local/ARINC Data Loader");
        REQUIRE(result.companion_roots.size() == 2);
        CHECK(result.companion_roots[0] == "C:/Program Files/ADL/companions");
        CHECK(result.companion_roots[1] == "C:/Users/me/AppData/Local/ARINC Data Loader/companions");
    }
    SECTION("the product folder is spelled as the licence folders spell it")
    {
        base.host_name = "linux";
        base.user_data_directory = "/home/me/.local/share";
        CHECK(comp::key_list_places_for(base, "/opt/adl").user_folder == "/home/me/.local/share/arinc-data-loader");
    }
    SECTION("ADL_SETTINGS_DIR is the folder, and the only root, so a test never finds a real list")
    {
        base.settings_directory = "/tmp/settings";
        const auto result = comp::key_list_places_for(base, "C:/Program Files/ADL");
        CHECK(result.user_folder == "/tmp/settings");
        REQUIRE(result.companion_roots.size() == 1);
        CHECK(result.companion_roots[0] == "/tmp/settings/companions");
    }
    SECTION("a base that is not known is left out")
    {
        base.user_data_directory.clear();
        const auto result = comp::key_list_places_for(base, "/opt/adl");
        CHECK(result.user_folder.empty());
        REQUIRE(result.companion_roots.size() == 1);
        CHECK(result.companion_roots[0] == "/opt/adl/companions");
    }
}

TEST_CASE("key list: with no root key nothing is looked for", "[companion][keylist][integration]")
{
    MemoryFileSystem files;
    adl::test::put(files, build_key_list(1, {listed_test_companion()}), user_folder);
    const auto choice = comp::choose_key_list(files, places(), {});
    CHECK(choice.no_root_key);
    CHECK(choice.found.empty());
    CHECK(choice.used() == nullptr);
    CHECK(choice.keys().empty());
    // A key of another purpose is not a root key.
    const auto choice_other = comp::choose_key_list(files, places(), lic::test_keys::companion_trusted());
    CHECK(choice_other.no_root_key);
    // The root keys of a release are keys, so there is a root key to look for a list with.
    CHECK_FALSE(comp::choose_key_list(files, places(), lic::signed_file::product_root_keys()).no_root_key);
    CHECK(comp::remember_key_list(files, places(), choice) == comp::Remembered::not_needed);
    CHECK_FALSE(files.get(seen_file));
}

TEST_CASE("key list: no list at all", "[companion][keylist][integration]")
{
    MemoryFileSystem files;
    const auto choice = comp::choose_key_list(files, places(), test_roots());
    CHECK_FALSE(choice.no_root_key);
    CHECK(choice.found.empty());
    CHECK(choice.used() == nullptr);
    CHECK(choice.keys().empty());
    CHECK(choice.highest_seen == 0);
    CHECK(comp::remember_key_list(files, places(), choice) == comp::Remembered::not_needed);
    CHECK_FALSE(files.get(seen_file));
}

TEST_CASE("key list: a list in the user's folder is used and its serial is remembered",
          "[companion][keylist][integration]")
{
    MemoryFileSystem files;
    adl::test::put(files, build_key_list(4, {listed_test_companion()}), user_folder);
    const auto choice = comp::choose_key_list(files, places(), test_roots());
    REQUIRE(choice.found.size() == 1);
    const comp::ListFound* used = choice.used();
    REQUIRE(used != nullptr);
    CHECK(used->path == user_folder + "/companion-keys.json");
    CHECK(used->origin == comp::ListOrigin::user_folder);
    CHECK(used->serial == 4);
    REQUIRE(used->verified);
    CHECK(used->verified->root_key_id == "test-companion-root");
    const auto keys = choice.keys();
    REQUIRE(keys.size() == 1);
    CHECK(keys[0].key_id == "test-companion");
    CHECK(keys[0].purpose == "companion");

    // Choosing wrote nothing.
    CHECK_FALSE(files.get(seen_file));
    CHECK(comp::remember_key_list(files, places(), choice) == comp::Remembered::written);
    CHECK(text_of(files, seen_file) == "{\"format\": 1, \"highest_serial\": 4}\n");
    // The same list again: the serial is not higher than the one seen, and nothing is written.
    const auto again = comp::choose_key_list(files, places(), test_roots());
    CHECK(again.highest_seen == 4);
    REQUIRE(again.used() != nullptr);
    CHECK(comp::remember_key_list(files, places(), again) == comp::Remembered::not_needed);
}

TEST_CASE("key list: a list in a companion's folder is used", "[companion][keylist][integration]")
{
    MemoryFileSystem files;
    adl::test::put(files, build_key_list(2, {listed_test_companion()}), "/opt/adl/companions/pro");
    const auto choice = comp::choose_key_list(files, places(), test_roots());
    const comp::ListFound* used = choice.used();
    REQUIRE(used != nullptr);
    CHECK(used->path == "/opt/adl/companions/pro/companion-keys.json");
    CHECK(used->origin == comp::ListOrigin::companion_folder);
    // A folder with no list, a name that starts with a dot and a file are no lists and no faults.
    files.put("/opt/adl/companions/other/README.txt", "x");
    files.put("/opt/adl/companions/.hidden/companion-keys.json", "{}");
    files.put("/opt/adl/companions/file.txt", "x");
    CHECK(comp::choose_key_list(files, places(), test_roots()).found.size() == 1);
}

TEST_CASE("key list: the list with the highest serial is used", "[companion][keylist][integration]")
{
    MemoryFileSystem files;
    adl::test::put(files, build_key_list(3, {listed_test_companion()}), "/opt/adl/companions/pro");
    adl::test::put(files, build_key_list(7, {listed_test_companion(), listed("companion-2027-a", second_public())}),
                   user_folder);
    adl::test::put(files, build_key_list(5, {listed_test_companion()}), "/home/me/ADL/companions/pro");
    const auto choice = comp::choose_key_list(files, places(), test_roots());
    REQUIRE(choice.found.size() == 3);
    const comp::ListFound* used = choice.used();
    REQUIRE(used != nullptr);
    CHECK(used->serial == 7);
    CHECK(used->origin == comp::ListOrigin::user_folder);
    CHECK(choice.keys().size() == 2);
    // Only one is used, and the others are listed with no failure: they are valid and not the best.
    int marked = 0;
    for (const comp::ListFound& list : choice.found)
    {
        marked += list.used ? 1 : 0;
        CHECK_FALSE(list.failure);
    }
    CHECK(marked == 1);

    SECTION("the highest serial is the one in a companion's folder")
    {
        MemoryFileSystem other;
        adl::test::put(other, build_key_list(9, {listed_test_companion()}), "/opt/adl/companions/pro");
        adl::test::put(other, build_key_list(7, {listed_test_companion(), listed("companion-2027-a", second_public())}),
                       user_folder);
        const auto found = comp::choose_key_list(other, places(), test_roots());
        REQUIRE(found.used() != nullptr);
        CHECK(found.used()->serial == 9);
        CHECK(found.keys().size() == 1);
    }
}

TEST_CASE("key list: a tie in the serial goes to the later time, then to the first found",
          "[companion][keylist][integration]")
{
    SECTION("the later issued_at")
    {
        MemoryFileSystem files;
        adl::test::put(files, build_key_list(5, {listed_test_companion()}, 0), user_folder);
        adl::test::put(files,
                       build_key_list(5, {listed_test_companion(), listed("companion-2027-a", second_public())}, 1),
                       "/opt/adl/companions/pro");
        const auto choice = comp::choose_key_list(files, places(), test_roots());
        REQUIRE(choice.used() != nullptr);
        CHECK(choice.used()->origin == comp::ListOrigin::companion_folder);
        CHECK(choice.keys().size() == 2);
    }
    SECTION("the same time: the user's folder, which is looked at first")
    {
        MemoryFileSystem files;
        adl::test::put(files, build_key_list(5, {listed_test_companion()}), user_folder);
        adl::test::put(files, build_key_list(5, {listed_test_companion(), listed("companion-2027-a", second_public())}),
                       "/opt/adl/companions/pro");
        const auto choice = comp::choose_key_list(files, places(), test_roots());
        REQUIRE(choice.used() != nullptr);
        CHECK(choice.used()->origin == comp::ListOrigin::user_folder);
        CHECK(choice.keys().size() == 1);
    }
}

TEST_CASE("key list: a list older than one seen before is ignored", "[companion][keylist][integration]")
{
    MemoryFileSystem files;
    adl::test::put(files, build_key_list(3, {listed_test_companion()}), user_folder);
    files.put(seen_file, "{\"format\": 1, \"highest_serial\": 5}\n");

    SECTION("with no other list, nothing is used")
    {
        const auto choice = comp::choose_key_list(files, places(), test_roots());
        CHECK(choice.highest_seen == 5);
        REQUIRE(choice.found.size() == 1);
        CHECK(choice.found[0].serial == 3);
        CHECK(reason_of(choice.found[0]) == kl::Reason::rolled_back);
        CHECK_FALSE(choice.found[0].verified);
        CHECK(choice.found[0].failure->detail.find("serial 3") != std::string::npos);
        CHECK(choice.used() == nullptr);
        CHECK(choice.keys().empty());
        // Nothing is remembered, and the file is as it was.
        CHECK(comp::remember_key_list(files, places(), choice) == comp::Remembered::not_needed);
        CHECK(text_of(files, seen_file) == "{\"format\": 1, \"highest_serial\": 5}\n");
    }
    SECTION("a list with the serial that was seen is used")
    {
        adl::test::put(files, build_key_list(5, {listed_test_companion()}), "/opt/adl/companions/pro");
        const auto choice = comp::choose_key_list(files, places(), test_roots());
        REQUIRE(choice.used() != nullptr);
        CHECK(choice.used()->serial == 5);
        CHECK(reason_of(choice.found[0]) == kl::Reason::rolled_back);
    }
    SECTION("a higher serial is used and then remembered")
    {
        adl::test::put(files, build_key_list(6, {listed_test_companion()}), "/opt/adl/companions/pro");
        const auto choice = comp::choose_key_list(files, places(), test_roots());
        REQUIRE(choice.used() != nullptr);
        CHECK(choice.used()->serial == 6);
        CHECK(comp::remember_key_list(files, places(), choice) == comp::Remembered::written);
        CHECK(text_of(files, seen_file) == "{\"format\": 1, \"highest_serial\": 6}\n");
    }
    SECTION("a file that is damaged is nothing seen")
    {
        for (const char* text : {"", "not json", "{\"format\": 2, \"highest_serial\": 9}", "{\"format\": 1}",
                                 "{\"format\": 1, \"highest_serial\": -4}", "[]"})
        {
            INFO(text);
            files.put(seen_file, text);
            const auto choice = comp::choose_key_list(files, places(), test_roots());
            CHECK(choice.highest_seen == 0);
            REQUIRE(choice.used() != nullptr);
            CHECK(choice.used()->serial == 3);
        }
    }
    SECTION("the file is not written when the folder is not known")
    {
        auto none = places();
        none.user_folder.clear();
        adl::test::put(files, build_key_list(6, {listed_test_companion()}), "/opt/adl/companions/pro");
        const auto choice = comp::choose_key_list(files, none, test_roots());
        REQUIRE(choice.used() != nullptr);
        CHECK(comp::remember_key_list(files, none, choice) == comp::Remembered::not_needed);
    }
}

TEST_CASE("key list: a list that cannot be written to the seen file is still used", "[companion][keylist][integration]")
{
    MemoryFileSystem files;
    adl::test::put(files, build_key_list(2, {listed_test_companion()}), user_folder);
    const auto choice = comp::choose_key_list(files, places(), test_roots());
    REQUIRE(choice.used() != nullptr);
    files.set_capacity(files.used_bytes());
    CHECK(comp::remember_key_list(files, places(), choice) == comp::Remembered::failed);
    CHECK_FALSE(files.get(seen_file));
}

TEST_CASE("key list: a list that is not valid is ignored with its reason and never blocks a valid one",
          "[companion][keylist][integration]")
{
    const auto good = build_key_list(2, {listed_test_companion()});
    MemoryFileSystem files;
    adl::test::put(files, good, "/home/me/ADL/companions/good");

    const auto ignored =
        [&](const std::string& name, const std::string& list, const std::string& signature, kl::Reason reason)
    {
        INFO(name);
        MemoryFileSystem copy;
        adl::test::put(copy, good, "/home/me/ADL/companions/good");
        copy.put(user_folder + "/companion-keys.json", list);
        if (!signature.empty())
        {
            copy.put(user_folder + "/companion-keys.sig", signature);
        }
        const auto choice = comp::choose_key_list(copy, places(), test_roots());
        REQUIRE(choice.found.size() == 2);
        // The user's folder is first.
        CHECK(choice.found[0].origin == comp::ListOrigin::user_folder);
        CHECK(reason_of(choice.found[0]) == reason);
        CHECK_FALSE(choice.found[0].verified);
        CHECK_FALSE(choice.found[0].used);
        REQUIRE(choice.used() != nullptr);
        CHECK(choice.used()->path == "/home/me/ADL/companions/good/companion-keys.json");
    };
    // A list with a higher serial that is broken in each way.
    const auto higher = build_key_list(9, {listed_test_companion()});
    ignored("unsigned", higher.list, "", kl::Reason::signature_missing);
    ignored("a signature that is not one", higher.list, "garbage", kl::Reason::signature_invalid);
    ignored("a signature of another list", higher.list, good.signature, kl::Reason::signature_invalid);
    ignored("a list that was changed", higher.list + " ", higher.signature, kl::Reason::signature_invalid);
    ignored("a list of another format", "{\"format\": 2}", higher.signature, kl::Reason::signature_invalid);
    ignored(
        "a list that is not one, signed", "{}",
        [&]
        {
            kl::Payload payload;
            payload.issued_at = adl::test::list_time();
            payload.list_sha512 = lic::companion::sha512_hex("{}");
            return adl::test::sign_with(*kl::write_payload(payload), lic::test_keys::companion_root_key_id,
                                        lic::test_keys::companion_root_private_key());
        }(),
        kl::Reason::list_invalid);
    ignored("a signature for a manifest", higher.list,
            adl::test::sign_with(*kl::make_payload(higher.list), lic::test_keys::companion_root_key_id,
                                 lic::test_keys::companion_root_private_key(), lic::companion::purpose),
            kl::Reason::signature_invalid);
    ignored("a signature by the signing key", higher.list,
            adl::test::sign_with(*kl::make_payload(higher.list), lic::test_keys::companion_key_id,
                                 lic::test_keys::companion_private_key()),
            kl::Reason::needs_newer_window);
    ignored(
        "a signature by a key this version does not know", higher.list,
        adl::test::sign_with(*kl::make_payload(higher.list), "root-b", lic::test_keys::companion_root_private_key()),
        kl::Reason::needs_newer_window);

    // A root key in the key slot of the list is refused whoever signed it.
    {
        kl::KeyList list;
        list.serial = 9;
        list.issued_at = adl::test::list_time();
        list.keys.push_back(listed_test_companion());
        std::string text = *kl::write_key_list(list);
        const auto place = text.find("\"purpose\": \"companion\"");
        REQUIRE(place != std::string::npos);
        text.replace(place, 22, "\"purpose\": \"companion-root\"");
        kl::Payload payload;
        payload.serial = 9;
        payload.issued_at = list.issued_at;
        payload.list_sha512 = lic::companion::sha512_hex(text);
        ignored("a root key in the list", text,
                adl::test::sign_with(*kl::write_payload(payload), lic::test_keys::companion_root_key_id,
                                     lic::test_keys::companion_root_private_key()),
                kl::Reason::list_invalid);
    }

    // A file that is larger than a signed file may be.
    ignored("a list that is too large", std::string(kl::max_list_size + 1, ' '), higher.signature,
            kl::Reason::list_invalid);
    {
        MemoryFileSystem copy;
        adl::test::put(copy, good, "/home/me/ADL/companions/good");
        copy.put(user_folder + "/companion-keys.json", higher.list);
        copy.put(user_folder + "/companion-keys.sig", std::string(lic::signed_file::max_file_size + 1, ' '));
        const auto choice = comp::choose_key_list(copy, places(), test_roots());
        CHECK(reason_of(choice.found.at(0)) == kl::Reason::signature_invalid);
    }

    // With nothing valid, nothing is used.
    MemoryFileSystem broken;
    broken.put(user_folder + "/companion-keys.json", good.list);
    const auto none = comp::choose_key_list(broken, places(), test_roots());
    REQUIRE(none.found.size() == 1);
    CHECK(none.used() == nullptr);
    CHECK(none.keys().empty());
}

TEST_CASE("key list: the root keys of a release do not accept a test list", "[companion][keylist][integration]")
{
    MemoryFileSystem files;
    adl::test::put(files, build_key_list(2, {listed_test_companion()}), user_folder);
    // A release with a root key of its own (the id is not a test id): it does not know the test root.
    lic::signed_file::TrustedKey real;
    real.key_id = "root-a";
    real.purpose = "companion-root";
    real.key = second_public();
    const auto choice = comp::choose_key_list(files, places(), std::span<const lic::signed_file::TrustedKey>(&real, 1));
    CHECK_FALSE(choice.no_root_key);
    REQUIRE(choice.found.size() == 1);
    CHECK(reason_of(choice.found[0]) == kl::Reason::needs_newer_window);
    CHECK(choice.used() == nullptr);
}

TEST_CASE("key list: at most sixteen companion folders are looked at", "[companion][keylist][integration]")
{
    MemoryFileSystem files;
    for (int i = 0; i < 18; ++i)
    {
        const std::string name = (i < 10 ? "c0" : "c") + std::to_string(i);
        adl::test::put(files, build_key_list(1 + i, {listed_test_companion()}), "/opt/adl/companions/" + name);
    }
    const auto choice = comp::choose_key_list(files, places(), test_roots());
    CHECK(choice.cut_short);
    CHECK(choice.found.size() == comp::max_companion_folders);
    // The lists of the folders that were not looked at, in the end of the order, are not used.
    REQUIRE(choice.used() != nullptr);
    CHECK(choice.used()->serial == 16);
}

TEST_CASE("key list: a rotation takes a list that names a new key, and no new release",
          "[companion][keylist][integration]")
{
    const auto by_second = companion_by_second_key();
    const std::vector<comp::Root> roots{{"/opt/adl/companions", comp::RootKind::beside_window}};

    const auto search_with = [&](MemoryFileSystem& fs)
    {
        const auto choice = comp::choose_key_list(fs, places(), test_roots());
        REQUIRE(choice.used() != nullptr);
        return comp::search(fs, roots, {choice.keys(), system_name});
    };

    // The list does not name the second key, so the key that signed the manifest is one this window does not know.
    const auto before = [&]
    {
        MemoryFileSystem fs;
        adl::test::put(fs, by_second, "/opt/adl/companions/pro");
        adl::test::put(fs, build_key_list(1, {listed_test_companion()}), "/home/me/ADL");
        return search_with(fs);
    }();
    REQUIRE(before.found.size() == 1);
    REQUIRE(before.found[0].failure);
    CHECK(before.found[0].failure->reason == lic::companion::Reason::needs_newer_window);

    // A newer list in the user's folder names it, and the companion is then usable: the same files, the same
    // program, a new list.
    const auto after = [&]
    {
        MemoryFileSystem fs;
        adl::test::put(fs, by_second, "/opt/adl/companions/pro");
        adl::test::put(fs, build_key_list(2, {listed_test_companion(), listed("companion-2027-a", second_public())}),
                       "/home/me/ADL");
        return search_with(fs);
    }();
    REQUIRE(after.found.size() == 1);
    CHECK(after.found[0].usable());
    REQUIRE(after.found[0].verified);
    CHECK(after.found[0].verified->key_id == "companion-2027-a");
}

TEST_CASE("key list: a withdrawal by revoked_from refuses what the key signed at or after it",
          "[companion][keylist][integration]")
{
    const auto by_second = companion_by_second_key();
    const std::vector<comp::Root> roots{{"/opt/adl/companions", comp::RootKind::beside_window}};
    const auto run = [&](std::optional<lic::TimePoint> revoked_from)
    {
        MemoryFileSystem fs;
        adl::test::put(fs, by_second, "/opt/adl/companions/pro");
        auto second = listed("companion-2027-a", second_public());
        second.revoked_from = revoked_from;
        adl::test::put(fs, build_key_list(3, {listed_test_companion(), second}), "/home/me/ADL");
        const auto choice = comp::choose_key_list(fs, places(), test_roots());
        REQUIRE(choice.used() != nullptr);
        const auto found = comp::search(fs, roots, {choice.keys(), system_name});
        REQUIRE(found.found.size() == 1);
        return found.found[0].failure ? std::optional<lic::companion::Reason>{found.found[0].failure->reason}
                                      : std::nullopt;
    };
    // The manifest was issued at 2026-12-17T10:00:00Z.
    CHECK(run(std::nullopt) == std::nullopt);
    CHECK(run(adl::test::signing_time() + std::chrono::seconds{1}) == std::nullopt);
    CHECK(run(adl::test::signing_time()) == lic::companion::Reason::key_withdrawn);
    CHECK(run(adl::test::signing_time() - std::chrono::hours{24}) == lic::companion::Reason::key_withdrawn);
}

TEST_CASE("key list: the two files of a list in a companion's folder are files like the others",
          "[companion][keylist][integration]")
{
    // The Pro package puts the list that was current in its folder, and the manifest lists both files with their
    // hashes. A list the manifest does not list is a file that the list does not hold.
    const auto list = build_key_list(1, {listed_test_companion()});
    const std::vector<std::pair<std::string, std::string>> files{
        {"README.txt", "readme"}, {"companion-keys.json", list.list}, {"companion-keys.sig", list.signature}};
    const auto listed_built = adl::test::build_companion("adl-pro", system_name, {}, files);
    MemoryFileSystem with;
    adl::test::put(with, listed_built, "/c/pro");
    const lic::companion::Expect expect{lic::test_keys::companion_trusted(), system_name};
    CHECK(comp::check_folder(with, "/c/pro", expect));

    const auto unlisted = adl::test::build_companion("adl-pro", system_name, {}, {{"README.txt", "readme"}});
    MemoryFileSystem without;
    adl::test::put(without, unlisted, "/c/pro");
    adl::test::put(without, list, "/c/pro");
    const auto refused = comp::check_folder(without, "/c/pro", expect);
    REQUIRE_FALSE(refused);
    CHECK(refused.error().reason == lic::companion::Reason::files_differ);

    // The list is found there all the same, by the choice.
    const comp::KeyListPlaces in_folder{"", {"/c"}};
    const auto choice = comp::choose_key_list(with, in_folder, test_roots());
    REQUIRE(choice.used() != nullptr);
    CHECK(choice.used()->path == "/c/pro/companion-keys.json");
}

TEST_CASE("search: with a root key and no valid list each companion says why it was not checked",
          "[companion][keylist][search][integration]")
{
    MemoryFileSystem files;
    adl::test::put(files, adl::test::build_companion("adl-pro", system_name, {}, {{"README.txt", "readme"}}),
                   "/opt/adl/companions/pro");
    files.put("/opt/adl/companions/not-a-companion/README.txt", "x");
    files.put("/opt/adl/companions/.hidden/companion.json", "{}");
    const std::vector<comp::Root> roots{{"/opt/adl/companions", comp::RootKind::beside_window}};
    const auto result = comp::search_without_keys(files, roots, "no list");
    CHECK(result.keys_unavailable);
    CHECK_FALSE(result.no_key);
    REQUIRE(result.found.size() == 1);
    CHECK(result.found[0].folder == "/opt/adl/companions/pro");
    CHECK_FALSE(result.found[0].usable());
    REQUIRE(result.found[0].failure);
    CHECK(result.found[0].failure->reason == lic::companion::Reason::keys_unavailable);
    CHECK(result.found[0].failure->detail == "no list");
    for (const comp::Role role : comp::all_roles)
    {
        CHECK_FALSE(comp::offer_for(result, role));
    }
    CHECK(lic::companion::reason_name(lic::companion::Reason::keys_unavailable) == "keys_unavailable");

    // An ordinary search with no key is still the silent one.
    const auto silent = comp::search(files, roots, {{}, system_name});
    CHECK(silent.no_key);
    CHECK_FALSE(silent.keys_unavailable);
    CHECK(silent.found.empty());
}
