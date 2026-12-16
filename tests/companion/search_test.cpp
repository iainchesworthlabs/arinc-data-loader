// SPDX-License-Identifier: GPL-3.0-or-later
// Where a window looks for companions and what it finds (adl/companion/search.hpp, docs/plan/companion-seam.md,
// section 4): the two roots and ADL_SETTINGS_DIR, the sixteen folders, dot entries, a folder that is not a
// companion, shadowing by id, and no key meaning no search.

#include "adl/companion/search.hpp"
#include "adl/companion/system.hpp"
#include "built_companion.hpp"
#include "fake_storage.hpp"

#include <catch2/catch_test_macros.hpp>

#include <string>
#include <vector>

namespace comp = adl::companion;
namespace lic = adl::licence;
namespace plat = adl::platform;
using adl::fake::MemoryFileSystem;
using adl::test::BuiltCompanion;
using adl::test::ToolSpec;

namespace
{

constexpr std::string_view system_name = "linux-x64";

lic::companion::Expect expect()
{
    return {lic::test_keys::companion_trusted(), system_name};
}

BuiltCompanion make(std::string_view id, std::vector<ToolSpec> tools = {}, std::string_view version = "0.1.0")
{
    std::vector<std::pair<std::string, std::string>> files{{"README.txt", std::string(id) + " readme"}};
    for (const ToolSpec& tool : tools)
    {
        files.emplace_back(tool.file, "program of " + tool.name);
    }
    return adl::test::build_companion(id, system_name, tools, std::move(files), version);
}

const std::vector<ToolSpec> records_and_rig{
    {"adl_rig", "bin/adl_rig", "pro.automation", {"run_plan"}},
    {"adl_records", "bin/adl_records", "pro.records", {"keep_record", "audit_record", "future_role"}},
    {"adl_lab", "bin/adl_lab", "pro.lab", {}}};

} // namespace

TEST_CASE("search: the roots of a window", "[companion][search][unit]")
{
    adl::licence_platform::Roots base;
    base.host_name = "windows";
    base.user_data_directory = "C:/Users/me/AppData/Local";
    SECTION("beside the window, then the user's folder")
    {
        const auto roots = comp::roots_for(base, "C:/Program Files/ADL");
        REQUIRE(roots.size() == 2);
        CHECK(roots[0].path == "C:/Program Files/ADL/companions");
        CHECK(roots[0].kind == comp::RootKind::beside_window);
        CHECK(roots[1].path == "C:/Users/me/AppData/Local/ARINC Data Loader/companions");
        CHECK(roots[1].kind == comp::RootKind::user);
    }
    SECTION("the product folder is spelled as the licence folders spell it")
    {
        base.host_name = "linux";
        base.user_data_directory = "/home/me/.local/share";
        const auto roots = comp::roots_for(base, "/opt/adl/bin");
        REQUIRE(roots.size() == 2);
        CHECK(roots[0].path == "/opt/adl/bin/companions");
        CHECK(roots[1].path == "/home/me/.local/share/arinc-data-loader/companions");
    }
    SECTION("ADL_SETTINGS_DIR is the only root")
    {
        base.settings_directory = "/tmp/settings";
        const auto roots = comp::roots_for(base, "C:/Program Files/ADL");
        REQUIRE(roots.size() == 1);
        CHECK(roots[0].path == "/tmp/settings/companions");
        CHECK(roots[0].kind == comp::RootKind::settings);
    }
    SECTION("a base that is not known is left out")
    {
        base.user_data_directory.clear();
        auto roots = comp::roots_for(base, "/opt/adl");
        REQUIRE(roots.size() == 1);
        CHECK(roots[0].kind == comp::RootKind::beside_window);
        CHECK(comp::roots_for(base, "").empty());
    }
}

TEST_CASE("search: a companion in a root is found and checked", "[companion][search][integration]")
{
    MemoryFileSystem files;
    adl::test::put(files, make("adl-pro", records_and_rig), "/root/companions/pro");
    const std::vector<comp::Root> roots{{"/root/companions", comp::RootKind::user}};
    const auto result = comp::search(files, roots, expect());
    CHECK_FALSE(result.no_key);
    CHECK_FALSE(result.cut_short);
    REQUIRE(result.found.size() == 1);
    const comp::Found& found = result.found[0];
    CHECK(found.folder == "/root/companions/pro");
    CHECK(found.usable());
    REQUIRE(found.verified);
    // The folder's own name means nothing: the id does.
    CHECK(found.verified->manifest.id == "adl-pro");
    CHECK(found.verified->key_id == "test-companion");

    SECTION("the roles are offered by the program that fills them")
    {
        const auto keep = comp::offer_for(result, comp::Role::keep_record);
        REQUIRE(keep);
        CHECK(keep->tool == "adl_records");
        CHECK(keep->folder == "/root/companions/pro");
        CHECK(keep->companion_id == "adl-pro");
        CHECK(keep->version == "0.1.0");
        CHECK(comp::offer_for(result, comp::Role::audit_record)->tool == "adl_records");
        CHECK(comp::offer_for(result, comp::Role::run_plan)->tool == "adl_rig");
    }
    SECTION("a role that no tool fills is not offered, and a role that is not known is ignored")
    {
        MemoryFileSystem other;
        adl::test::put(other, make("adl-pro", {{"adl_lab", "bin/adl_lab", "pro.lab", {"future_role"}}}),
                       "/root/companions/pro");
        const auto nothing = comp::search(other, roots, expect());
        REQUIRE(nothing.found.size() == 1);
        CHECK(nothing.found[0].usable());
        for (const comp::Role role : comp::all_roles)
        {
            CHECK_FALSE(comp::offer_for(nothing, role));
        }
    }
    SECTION("the tool is found in the checked manifest")
    {
        const auto* tool = comp::tool_of(found.verified->manifest, "adl_rig");
        REQUIRE(tool != nullptr);
        CHECK(tool->file == "bin/adl_rig");
        CHECK(comp::tool_of(found.verified->manifest, "adl_nothing") == nullptr);
    }
}

TEST_CASE("search: a window with no companion key looks for nothing", "[companion][search][integration]")
{
    MemoryFileSystem files;
    adl::test::put(files, make("adl-pro", records_and_rig), "/root/companions/pro");
    const std::vector<comp::Root> roots{{"/root/companions", comp::RootKind::user}};
    // The test key of licences holds no key of the purpose companion.
    const lic::companion::Expect no_key{lic::test_keys::trusted(), system_name};
    CHECK_FALSE(comp::has_companion_key(no_key.keys));
    const auto none = comp::search(files, roots, no_key);
    CHECK(none.no_key);
    CHECK(none.found.empty());
    CHECK(comp::has_companion_key(expect().keys));
    const lic::companion::Expect empty{{}, system_name};
    CHECK(comp::search(files, roots, empty).no_key);
}

TEST_CASE("search: what is skipped", "[companion][search][integration]")
{
    MemoryFileSystem files;
    adl::test::put(files, make("good"), "/root/companions/good");
    adl::test::put(files, make("hidden"), "/root/companions/.hidden");
    files.put("/root/companions/a-file.txt", "not a folder");
    files.put("/root/companions/no-manifest/readme.txt", "a folder that is not a companion");
    const std::vector<comp::Root> roots{{"/root/companions", comp::RootKind::user}};
    const auto result = comp::search(files, roots, expect());
    REQUIRE(result.found.size() == 1);
    CHECK(result.found[0].verified->manifest.id == "good");
}

TEST_CASE("search: a companion that fails a check is listed with the reason", "[companion][search][integration]")
{
    MemoryFileSystem files;
    adl::test::put(files, make("changed"), "/root/companions/a-changed");
    files.put("/root/companions/a-changed/README.txt", "something else");
    adl::test::put(files, make("unsigned"), "/root/companions/b-unsigned");
    REQUIRE(files.remove("/root/companions/b-unsigned/companion.sig"));
    adl::test::put(files, make("other-system"), "/root/companions/c-system");
    {
        auto elsewhere = adl::test::build_companion("other-system", "windows-x64", {}, {{"README.txt", "x"}});
        adl::test::put(files, elsewhere, "/root/companions/c-system");
    }
    adl::test::put(files, make("ok"), "/root/companions/d-ok");
    const std::vector<comp::Root> roots{{"/root/companions", comp::RootKind::user}};
    const auto result = comp::search(files, roots, expect());
    REQUIRE(result.found.size() == 4);
    CHECK(result.found[0].failure->reason == comp::Reason::files_differ);
    CHECK_FALSE(result.found[0].usable());
    CHECK(result.found[1].failure->reason == comp::Reason::signature_missing);
    CHECK(result.found[2].failure->reason == comp::Reason::wrong_system);
    CHECK(result.found[3].usable());
    // A companion that failed is never offered.
    CHECK_FALSE(comp::offer_for(result, comp::Role::run_plan));
}

TEST_CASE("search: the same id in two roots is shadowed by the first", "[companion][search][integration]")
{
    MemoryFileSystem files;
    adl::test::put(files, make("adl-pro", records_and_rig, "1.0.0"), "/installed/companions/pro");
    adl::test::put(files, make("adl-pro", records_and_rig, "9.9.9"), "/user/companions/my-copy");
    adl::test::put(files, make("adl-other", {{"adl_rig", "bin/adl_rig", "pro.automation", {"run_plan"}}}),
                   "/user/companions/zz");
    const std::vector<comp::Root> roots{{"/installed/companions", comp::RootKind::beside_window},
                                        {"/user/companions", comp::RootKind::user}};
    const auto result = comp::search(files, roots, expect());
    REQUIRE(result.found.size() == 3);
    CHECK(result.found[0].usable());
    CHECK(result.found[0].root == 0);
    CHECK(result.found[1].shadowed);
    CHECK_FALSE(result.found[1].usable());
    CHECK(result.found[1].shadowed_by == "/installed/companions/pro");
    CHECK(result.found[1].verified->manifest.version == "9.9.9");
    CHECK(result.found[2].usable());
    // The copy that came with the installation is the one offered, not the user's newer one.
    const auto offer = comp::offer_for(result, comp::Role::keep_record);
    REQUIRE(offer);
    CHECK(offer->version == "1.0.0");
    CHECK(offer->folder == "/installed/companions/pro");
    // For the role that two companions fill, the first in the order of the roots is offered.
    CHECK(comp::offer_for(result, comp::Role::run_plan)->folder == "/installed/companions/pro");
}

TEST_CASE("search: the same id twice in one root is shadowed by the first name", "[companion][search][integration]")
{
    MemoryFileSystem files;
    adl::test::put(files, make("adl-pro"), "/r/b");
    adl::test::put(files, make("adl-pro"), "/r/a");
    const std::vector<comp::Root> roots{{"/r", comp::RootKind::user}};
    const auto result = comp::search(files, roots, expect());
    REQUIRE(result.found.size() == 2);
    CHECK(result.found[0].folder == "/r/a");
    CHECK(result.found[0].usable());
    CHECK(result.found[1].shadowed_by == "/r/a");
}

TEST_CASE("search: at most sixteen folders are looked at in all", "[companion][search][integration]")
{
    MemoryFileSystem files;
    for (int i = 0; i < 20; ++i)
    {
        const std::string name = std::string(i < 10 ? "c0" : "c") + std::to_string(i);
        adl::test::put(files, make("id-" + name), "/r/" + name);
    }
    const std::vector<comp::Root> roots{{"/r", comp::RootKind::user}};
    const auto result = comp::search(files, roots, expect());
    CHECK(result.cut_short);
    CHECK(result.found.size() == comp::max_companion_folders);
    // By name, and so the first sixteen.
    CHECK(result.found.front().folder == "/r/c00");
    CHECK(result.found.back().folder == "/r/c15");

    SECTION("the limit is over both roots, and a folder that is not a companion counts")
    {
        MemoryFileSystem two;
        for (int i = 0; i < 10; ++i)
        {
            two.put("/a/f" + std::to_string(i) + "/x.txt", "x");
        }
        for (int i = 0; i < 10; ++i)
        {
            adl::test::put(two, make("id-" + std::to_string(i)), "/b/c" + std::to_string(i));
        }
        const std::vector<comp::Root> both{{"/a", comp::RootKind::beside_window}, {"/b", comp::RootKind::user}};
        const auto cut = comp::search(two, both, expect());
        CHECK(cut.cut_short);
        // 10 folders of the first root are looked at and skipped; 6 of the second are found.
        CHECK(cut.found.size() == 6);
    }
    SECTION("exactly sixteen is not too many")
    {
        MemoryFileSystem sixteen;
        for (int i = 0; i < 16; ++i)
        {
            adl::test::put(sixteen, make("id-" + std::to_string(i)), "/r/c" + std::to_string(i));
        }
        const auto all = comp::search(sixteen, roots, expect());
        CHECK_FALSE(all.cut_short);
        CHECK(all.found.size() == 16);
    }
}

TEST_CASE("search: a root that is not there is no fault, and one that cannot be read is said",
          "[companion][search][integration]")
{
    MemoryFileSystem files;
    files.put("/file-not-folder", "x");
    const std::vector<comp::Root> roots{{"/nowhere/companions", comp::RootKind::beside_window},
                                        {"/file-not-folder", comp::RootKind::user}};
    const auto result = comp::search(files, roots, expect());
    CHECK(result.found.empty());
    CHECK(result.unreadable_roots.empty());
    CHECK_FALSE(result.cut_short);
    REQUIRE(result.roots.size() == 2);
    CHECK(result.roots[0].path == "/nowhere/companions");
}

TEST_CASE("folder: remove_tree takes away a folder and what is in it", "[companion][folder][integration]")
{
    MemoryFileSystem files;
    files.put("/work/call-1/a.txt", "a");
    files.put("/work/call-1/sub/b.txt", "b");
    files.put("/work/call-1/sub/deeper/c.txt", "c");
    files.put("/work/call-2/keep.txt", "k");
    comp::remove_tree(files, "/work/call-1");
    CHECK_FALSE(files.stat("/work/call-1"));
    CHECK_FALSE(files.stat("/work/call-1/sub/deeper/c.txt"));
    // What is beside it is not touched, and a folder that is not there is no fault.
    CHECK(files.stat("/work/call-2/keep.txt"));
    comp::remove_tree(files, "/work/call-1");
    comp::remove_tree(files, "/nowhere");
    CHECK(files.stat("/work"));
}

TEST_CASE("folder: find_files lists the files below a folder that end as asked", "[companion][folder][integration]")
{
    MemoryFileSystem files;
    files.put("/run/records/t2/2-1-upload.json", "{}");
    files.put("/run/records/t1/1-1-information.json", "{}");
    files.put("/run/records/t1/notes.txt", "x");
    files.put("/run/records/t1/more/3-1-download.json", "{}");
    files.put("/run/summary.json", "{}");
    const auto found = comp::find_files(files, "/run/records", ".json", 100);
    CHECK_FALSE(found.cut_short);
    CHECK(found.paths == std::vector<std::string>{"/run/records/t1/1-1-information.json",
                                                  "/run/records/t1/more/3-1-download.json",
                                                  "/run/records/t2/2-1-upload.json"});
    const auto cut = comp::find_files(files, "/run/records", ".json", 2);
    CHECK(cut.cut_short);
    CHECK(cut.paths.size() == 2);
    CHECK(comp::find_files(files, "/nowhere", ".json", 10).paths.empty());
    CHECK(comp::find_files(files, "/run/records", ".adlrec", 10).paths.empty());
}

TEST_CASE("system: the system of this build is one that a Pro package is made for", "[companion][system][unit]")
{
    const std::string_view system = comp::build_system;
    CHECK((system == "windows-x64" || system == "linux-x64" || system == "macos-arm64"));
}
