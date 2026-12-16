// SPDX-License-Identifier: GPL-3.0-or-later
// The folder of a companion, checked through the platform's file system (adl/companion/folder.hpp): the two golden
// companions in an in-memory file system and in a scratch folder of this computer, and every way a folder can differ
// from its manifest (docs/plan/companion-seam.md, section 5.3, steps 1, 2 and 6). The signature and the manifest
// themselves are companion_test.cpp.

#include "adl/companion/folder.hpp"
#include "adl/licence/companion.hpp"
#include "adl/licence/sign.hpp"
#include "adl/licence/test_keys.hpp"
#include "adl/platform/host.hpp"
#include "adl/platform/owned.hpp"
#include "adl/platform/paths.hpp"
#include "fake_storage.hpp"
#include "golden_package.hpp"
#include "temp_dir.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace lic = adl::licence;
namespace cmp = adl::licence::companion;
namespace comp = adl::companion;
namespace plat = adl::platform;
using adl::fake::MemoryFileSystem;
using adl::test::Package;
using Reason = cmp::Reason;

namespace
{

// The memory file system, until a test makes it misbehave: a read that fails, a listing that fails, an entry that
// is a device, a file that grows while it is read, a size that is not the file's. It records every file opened.
class Meddling final : public plat::FileSystem
{
public:
    explicit Meddling(MemoryFileSystem& inner) : inner_(inner) {}

    // Paths, matched at their end.
    std::map<std::string, plat::ErrorCode> stat_fails;
    std::map<std::string, plat::ErrorCode> open_fails;
    std::map<std::string, plat::ErrorCode> read_fails;
    std::map<std::string, plat::ErrorCode> list_fails;
    // Extra bytes that a file has when it is read, beyond what stat says.
    std::map<std::string, std::size_t> grows_by;
    // The size stat says a file has.
    std::map<std::string, std::uint64_t> stat_size;
    // Entries that a listing of a folder holds besides its own: the folder (matched at its end) and the entry.
    std::vector<std::pair<std::string, std::pair<std::string, plat::FileKind>>> extra_entries;

    // Every path given to open_read, in order.
    std::vector<std::string> opened;

    plat::Result<plat::Owned<plat::ReadFile>> open_read(std::string_view path) noexcept override;

    plat::Result<plat::Owned<plat::WriteFile>> create(std::string_view path, plat::CreateMode mode) noexcept override
    {
        return inner_.create(path, mode);
    }
    plat::Result<plat::FileInfo> stat(std::string_view path) noexcept override
    {
        if (const auto code = find(stat_fails, path))
        {
            return plat::fail(*code);
        }
        auto info = inner_.stat(path);
        if (info)
        {
            if (const auto size = find(stat_size, path))
            {
                info->size = *size;
            }
        }
        return info;
    }
    plat::Result<void> make_directory(std::string_view path) noexcept override
    {
        return inner_.make_directory(path);
    }
    plat::Result<void> remove(std::string_view path) noexcept override
    {
        return inner_.remove(path);
    }
    plat::Result<void> rename(std::string_view from, std::string_view to) noexcept override
    {
        return inner_.rename(from, to);
    }
    plat::Result<void> list(std::string_view directory, plat::DirectoryVisitor visitor, void* context) noexcept override
    {
        if (const auto code = find(list_fails, directory))
        {
            return plat::fail(*code);
        }
        auto listed = inner_.list(directory, visitor, context);
        if (!listed)
        {
            return listed;
        }
        for (const auto& [folder, entry] : extra_entries)
        {
            if (directory.ends_with(folder))
            {
                if (!visitor(context, entry.first, entry.second))
                {
                    break;
                }
            }
        }
        return listed;
    }

    template <typename T>
    static std::optional<T> find(const std::map<std::string, T>& faults, std::string_view path) noexcept
    {
        for (const auto& [suffix, value] : faults)
        {
            if (path.ends_with(suffix))
            {
                return value;
            }
        }
        return std::nullopt;
    }

private:
    MemoryFileSystem& inner_;
};

class MeddlingRead final : public plat::ReadFile
{
public:
    MeddlingRead(plat::Owned<plat::ReadFile> inner, std::optional<plat::ErrorCode> fails, std::size_t grows)
        : inner_(std::move(inner)), fails_(fails), grows_(grows)
    {
    }

    plat::Result<std::uint64_t> size() noexcept override
    {
        auto size = inner_->size();
        if (size)
        {
            *size += grows_;
        }
        return size;
    }

    plat::Result<std::size_t> read_at(std::uint64_t offset, std::span<std::byte> out) noexcept override
    {
        if (fails_)
        {
            return plat::fail(*fails_);
        }
        const auto real = inner_->size();
        if (!real)
        {
            return std::unexpected(real.error());
        }
        std::size_t done = 0;
        if (offset < *real)
        {
            const auto got = inner_->read_at(offset, out);
            if (!got)
            {
                return got;
            }
            done = *got;
        }
        // The bytes that the file grew by come after its own.
        const std::uint64_t end = *real + grows_;
        while (done < out.size() && offset + done < end)
        {
            out[done++] = std::byte{'g'};
        }
        return done;
    }

private:
    plat::Owned<plat::ReadFile> inner_;
    std::optional<plat::ErrorCode> fails_;
    std::size_t grows_;
};

plat::Result<plat::Owned<plat::ReadFile>> Meddling::open_read(std::string_view path) noexcept
{
    opened.emplace_back(path);
    if (const auto code = find(open_fails, path))
    {
        return plat::fail(*code);
    }
    auto file = inner_.open_read(path);
    if (!file)
    {
        return file;
    }
    return plat::adopt<plat::ReadFile>(
        std::make_unique<MeddlingRead>(std::move(*file), find(read_fails, path), find(grows_by, path).value_or(0)));
}

constexpr std::string_view folder = "/pkg";

void put(MemoryFileSystem& files, const Package& package, std::string_view where = folder)
{
    files.put(comp::join(where, "companion.json"), package.manifest);
    files.put(comp::join(where, "companion.sig"), package.signature);
    for (const auto& [path, bytes] : package.files)
    {
        files.put(comp::join(where, path), bytes);
    }
}

cmp::Expect expect_for(const Package& package)
{
    return {lic::test_keys::companion_trusted(), package.system};
}

std::optional<Reason> reason_of(const comp::Outcome<cmp::Verified>& verdict)
{
    if (verdict)
    {
        return std::nullopt;
    }
    return verdict.error().reason;
}

std::string detail_of(const comp::Outcome<cmp::Verified>& verdict)
{
    return verdict ? std::string() : verdict.error().detail;
}

} // namespace

TEST_CASE("companion folder: both golden companions pass", "[companion][folder][integration]")
{
    for (const Package& package : {adl::test::minimal_package(), adl::test::full_package()})
    {
        INFO(package.system);
        MemoryFileSystem files;
        put(files, package);
        const auto verdict = comp::check_folder(files, folder, expect_for(package));
        REQUIRE(verdict);
        CHECK(verdict->key_id == "test-companion");
        CHECK(verdict->manifest.files.size() == package.files.size());
    }
}

TEST_CASE("companion folder: the folder may be given in any of its spellings", "[companion][folder][integration]")
{
    const Package package = adl::test::minimal_package();
    MemoryFileSystem files;
    put(files, package, "/a/b c/\xC3\xA9 \xE6\x97\xA5\xE6\x9C\xAC/pkg");
    CHECK_FALSE(
        reason_of(comp::check_folder(files, "/a/b c/\xC3\xA9 \xE6\x97\xA5\xE6\x9C\xAC/pkg", expect_for(package))));
    CHECK_FALSE(
        reason_of(comp::check_folder(files, "/a/b c/\xC3\xA9 \xE6\x97\xA5\xE6\x9C\xAC/pkg/", expect_for(package))));
    CHECK(reason_of(comp::check_folder(files, "", expect_for(package))) == Reason::unreadable);
    CHECK(comp::join("/a", "b") == "/a/b");
    CHECK(comp::join("/a/", "b") == "/a/b");
    CHECK(comp::join("/a//", "b/c") == "/a/b/c");
    CHECK(comp::join("/", "b") == "/b");
    CHECK(comp::join("", "b") == "b");
}

TEST_CASE("companion folder: companion.json and companion.sig", "[companion][folder][integration]")
{
    const Package package = adl::test::minimal_package();
    MemoryFileSystem files;
    put(files, package);
    const auto verdict = [&] { return comp::check_folder(files, folder, expect_for(package)); };
    REQUIRE(verdict());

    SECTION("no folder, and no companion.json")
    {
        CHECK(reason_of(comp::check_folder(files, "/nowhere", expect_for(package))) == Reason::manifest_missing);
        REQUIRE(files.remove("/pkg/companion.json"));
        CHECK(reason_of(verdict()) == Reason::manifest_missing);
    }
    SECTION("no companion.sig")
    {
        REQUIRE(files.remove("/pkg/companion.sig"));
        CHECK(reason_of(verdict()) == Reason::signature_missing);
        // With no companion.json too, it is the manifest that is missing: it is read first.
        REQUIRE(files.remove("/pkg/companion.json"));
        CHECK(reason_of(verdict()) == Reason::manifest_missing);
    }
    SECTION("a folder where a file should be")
    {
        REQUIRE(files.remove("/pkg/companion.json"));
        REQUIRE(files.make_directory("/pkg/companion.json"));
        CHECK(reason_of(verdict()) == Reason::unreadable);
        REQUIRE(files.remove("/pkg/companion.json"));
        files.put("/pkg/companion.json", package.manifest);
        REQUIRE(files.remove("/pkg/companion.sig"));
        REQUIRE(files.make_directory("/pkg/companion.sig"));
        CHECK(reason_of(verdict()) == Reason::unreadable);
    }
    SECTION("too large")
    {
        files.put("/pkg/companion.json", std::string(cmp::max_manifest_size + 1, ' '));
        CHECK(reason_of(verdict()) == Reason::manifest_invalid);
        files.put("/pkg/companion.json", package.manifest);
        files.put("/pkg/companion.sig", std::string(lic::signed_file::max_file_size + 1, ' '));
        CHECK(reason_of(verdict()) == Reason::signature_invalid);
    }
    SECTION("empty")
    {
        files.put("/pkg/companion.json", "");
        CHECK(reason_of(verdict()) == Reason::signature_invalid);
        files.put("/pkg/companion.json", package.manifest);
        files.put("/pkg/companion.sig", "");
        CHECK(reason_of(verdict()) == Reason::signature_invalid);
    }
    SECTION("a file that cannot be read")
    {
        Meddling meddling(files);
        meddling.stat_fails["companion.json"] = plat::ErrorCode::permission_denied;
        CHECK(reason_of(comp::check_folder(meddling, folder, expect_for(package))) == Reason::unreadable);
        meddling.stat_fails.clear();
        meddling.open_fails["companion.sig"] = plat::ErrorCode::io_error;
        CHECK(reason_of(comp::check_folder(meddling, folder, expect_for(package))) == Reason::unreadable);
        meddling.open_fails.clear();
        meddling.read_fails["companion.json"] = plat::ErrorCode::io_error;
        CHECK(reason_of(comp::check_folder(meddling, folder, expect_for(package))) == Reason::unreadable);
        meddling.read_fails.clear();
        meddling.read_fails["companion.sig"] = plat::ErrorCode::io_error;
        CHECK(reason_of(comp::check_folder(meddling, folder, expect_for(package))) == Reason::unreadable);
        meddling.read_fails.clear();
        CHECK_FALSE(reason_of(comp::check_folder(meddling, folder, expect_for(package))));
    }
    SECTION("a file that grew since it was looked at is read as it is")
    {
        // The extra byte is read, so the manifest is not the one that was signed.
        Meddling meddling(files);
        meddling.grows_by["companion.json"] = 1;
        const auto grown = comp::check_folder(meddling, folder, expect_for(package));
        REQUIRE_FALSE(grown);
        CHECK(grown.error().reason == Reason::signature_invalid);
    }
}

TEST_CASE("companion folder: nothing but the two files is read before the signature has been checked",
          "[companion][folder][integration]")
{
    const Package package = adl::test::minimal_package();
    MemoryFileSystem files;
    put(files, package);
    Meddling meddling(files);
    const std::vector<std::string> both{"/pkg/companion.json", "/pkg/companion.sig"};

    SECTION("a signature that does not verify")
    {
        std::string bad = package.signature;
        const auto place = bad.find("\"signature\":\"") + 13;
        bad[place] = bad[place] == 'A' ? 'B' : 'A';
        files.put("/pkg/companion.sig", bad);
        CHECK(reason_of(comp::check_folder(meddling, folder, expect_for(package))) == Reason::signature_invalid);
        CHECK(meddling.opened == both);
    }
    SECTION("a manifest for another system")
    {
        CHECK(reason_of(comp::check_folder(meddling, folder, {lic::test_keys::companion_trusted(), "macos-arm64"})) ==
              Reason::wrong_system);
        CHECK(meddling.opened == both);
    }
    SECTION("a key that the window does not hold")
    {
        CHECK(reason_of(comp::check_folder(meddling, folder, {{}, package.system})) == Reason::needs_newer_window);
        CHECK(meddling.opened == both);
    }
    SECTION("a signature that fails is judged before the files that differ")
    {
        files.put("/pkg/bin/adl_rig", "changed");
        files.put("/pkg/extra", "x");
        std::string bad = package.signature;
        bad.replace(bad.find("\"key_id\":\"test-companion\""), 25, "\"key_id\":\"test-companioN\"");
        files.put("/pkg/companion.sig", bad);
        CHECK(reason_of(comp::check_folder(meddling, folder, expect_for(package))) == Reason::signature_invalid);
        CHECK(meddling.opened == both);
    }
    SECTION("a pass reads each program once, after both")
    {
        REQUIRE(comp::check_folder(meddling, folder, expect_for(package)));
        REQUIRE(meddling.opened.size() == 2 + package.files.size());
        CHECK(std::vector<std::string>(meddling.opened.begin(), meddling.opened.begin() + 2) == both);
    }
}

TEST_CASE("companion folder: a listed file that is not as listed", "[companion][folder][integration]")
{
    const Package package = adl::test::full_package();
    MemoryFileSystem files;
    put(files, package);
    const auto verdict = [&] { return comp::check_folder(files, folder, expect_for(package)); };
    REQUIRE(verdict());

    const auto differs = [&](std::string_view needle)
    {
        const auto result = verdict();
        REQUIRE_FALSE(result);
        CHECK(result.error().reason == Reason::files_differ);
        CHECK(result.error().detail.find(needle) != std::string::npos);
    };

    SECTION("one byte of a program changed")
    {
        std::string bytes = package.files[1].second;
        bytes[3] = static_cast<char>(bytes[3] ^ 1);
        files.put("/pkg/bin/adl_records", bytes);
        differs("changed: bin/adl_records");
    }
    SECTION("the last byte of the big file changed, past two blocks")
    {
        std::string bytes = package.files[2].second;
        bytes.back() = static_cast<char>(bytes.back() ^ 0x80);
        files.put("/pkg/bin/adl_lab", bytes);
        differs("changed: bin/adl_lab");
    }
    SECTION("a file shorter or longer")
    {
        files.put("/pkg/bin/adl_rig", package.files[0].second.substr(1));
        differs("size differs: bin/adl_rig");
        files.put("/pkg/bin/adl_rig", package.files[0].second + "x");
        differs("size differs: bin/adl_rig");
        files.put("/pkg/empty.txt", "x");
        files.put("/pkg/bin/adl_rig", package.files[0].second);
        differs("size differs: empty.txt");
    }
    SECTION("a listed file that is gone")
    {
        REQUIRE(files.remove("/pkg/doc/img/logo.txt"));
        differs("missing: doc/img/logo.txt");
    }
    SECTION("a listed file that is a folder")
    {
        REQUIRE(files.remove("/pkg/empty.txt"));
        REQUIRE(files.make_directory("/pkg/empty.txt"));
        differs("empty.txt");
    }
    SECTION("a name that differs only in case is not the listed name")
    {
        REQUIRE(files.remove("/pkg/bin/adl_rig"));
        files.put("/pkg/bin/ADL_RIG", package.files[0].second);
        differs("not listed: bin/ADL_RIG");
    }
    SECTION("a name in a folder whose own name differs in case")
    {
        REQUIRE(files.remove("/pkg/doc/guide.html"));
        files.put("/pkg/Doc/guide.html", package.files[3].second);
        differs("not listed: Doc/guide.html");
    }
    SECTION("a file that grew while it was read")
    {
        Meddling meddling(files);
        meddling.grows_by["bin/adl_rig"] = 5;
        const auto grown = comp::check_folder(meddling, folder, expect_for(package));
        REQUIRE_FALSE(grown);
        CHECK(grown.error().reason == Reason::files_differ);
        CHECK(grown.error().detail.find("bin/adl_rig") != std::string::npos);
    }
    SECTION("a size that stat does not give")
    {
        Meddling meddling(files);
        meddling.stat_size["bin/adl_rig"] = 7;
        const auto lied = comp::check_folder(meddling, folder, expect_for(package));
        REQUIRE_FALSE(lied);
        CHECK(lied.error().reason == Reason::files_differ);
        CHECK(lied.error().detail.find("size differs: bin/adl_rig") != std::string::npos);
    }
    SECTION("a file that cannot be read")
    {
        Meddling meddling(files);
        meddling.read_fails["bin/adl_records"] = plat::ErrorCode::io_error;
        CHECK(reason_of(comp::check_folder(meddling, folder, expect_for(package))) == Reason::unreadable);
        meddling.read_fails.clear();
        meddling.open_fails["doc/guide.html"] = plat::ErrorCode::permission_denied;
        CHECK(reason_of(comp::check_folder(meddling, folder, expect_for(package))) == Reason::unreadable);
        meddling.open_fails.clear();
        meddling.stat_fails["empty.txt"] = plat::ErrorCode::io_error;
        CHECK(reason_of(comp::check_folder(meddling, folder, expect_for(package))) == Reason::unreadable);
    }
}

TEST_CASE("companion folder: a file that the list does not hold", "[companion][folder][integration]")
{
    const Package package = adl::test::full_package();
    MemoryFileSystem files;
    put(files, package);
    const auto verdict = [&] { return comp::check_folder(files, folder, expect_for(package)); };
    REQUIRE(verdict());

    const auto differs = [&](std::string_view needle)
    {
        const auto result = verdict();
        REQUIRE_FALSE(result);
        CHECK(result.error().reason == Reason::files_differ);
        CHECK(result.error().detail.find(needle) != std::string::npos);
    };

    SECTION("a file beside the manifest")
    {
        files.put("/pkg/extra.txt", "x");
        differs("not listed: extra.txt");
    }
    SECTION("a file beside the programs, in a folder of the list, and in a folder that is not")
    {
        files.put("/pkg/bin/adl_other", "x");
        differs("not listed: bin/adl_other");
        REQUIRE(files.remove("/pkg/bin/adl_other"));
        files.put("/pkg/doc/img/deep/more.txt", "x");
        differs("not listed: doc/img/deep/more.txt");
        REQUIRE(files.remove("/pkg/doc/img/deep/more.txt"));
        files.put("/pkg/plugins/x.dll", "x");
        differs("not listed: plugins/x.dll");
    }
    SECTION("a file with a name like the two of the companion")
    {
        files.put("/pkg/Companion.json", "{}");
        differs("not listed: Companion.json");
        REQUIRE(files.remove("/pkg/Companion.json"));
        files.put("/pkg/companion.json.bak", "{}");
        differs("not listed: companion.json.bak");
        REQUIRE(files.remove("/pkg/companion.json.bak"));
        files.put("/pkg/bin/companion.sig", "x");
        differs("not listed: bin/companion.sig");
    }
    SECTION("a hidden file")
    {
        files.put("/pkg/.hidden", "x");
        differs("not listed: .hidden");
    }
    SECTION("a folder with nothing in it is no file")
    {
        REQUIRE(files.make_directory("/pkg/empty_folder"));
        CHECK_FALSE(reason_of(verdict()));
    }
    SECTION("an entry that is neither a file nor a folder")
    {
        Meddling meddling(files);
        meddling.extra_entries.push_back({"/pkg", {"a_device", plat::FileKind::other}});
        const auto result = comp::check_folder(meddling, folder, expect_for(package));
        REQUIRE_FALSE(result);
        CHECK(result.error().reason == Reason::files_differ);
        CHECK(result.error().detail.find("a_device") != std::string::npos);
    }
    SECTION("an entry that is neither, in a folder below")
    {
        Meddling meddling(files);
        meddling.extra_entries.push_back({"/pkg/doc", {"a_device", plat::FileKind::other}});
        CHECK(reason_of(comp::check_folder(meddling, folder, expect_for(package))) == Reason::files_differ);
    }
    SECTION("a folder that cannot be listed")
    {
        Meddling meddling(files);
        meddling.list_fails["/pkg/doc"] = plat::ErrorCode::permission_denied;
        CHECK(reason_of(comp::check_folder(meddling, folder, expect_for(package))) == Reason::unreadable);
        meddling.list_fails.clear();
        meddling.list_fails["/pkg"] = plat::ErrorCode::io_error;
        CHECK(reason_of(comp::check_folder(meddling, folder, expect_for(package))) == Reason::unreadable);
    }
    SECTION("more files than a manifest may list stops the walk")
    {
        for (std::size_t i = 0; i < cmp::max_files + 3; ++i)
        {
            files.put("/pkg/many/f" + std::to_string(i), "x");
        }
        const auto result = verdict();
        REQUIRE_FALSE(result);
        CHECK(result.error().reason == Reason::files_differ);
        CHECK(result.error().detail.find("more files") != std::string::npos);
    }
    SECTION("more folders than a companion has, and deeper ones")
    {
        for (std::size_t i = 0; i <= comp::max_folders; ++i)
        {
            REQUIRE(files.make_directory("/pkg/dir" + std::to_string(i)));
        }
        differs("folders");
    }
    SECTION("folders nested too deep")
    {
        std::string deep = "/pkg";
        for (std::size_t i = 0; i <= comp::max_folder_depth; ++i)
        {
            deep += "/d";
            REQUIRE(files.make_directory(deep));
        }
        differs("folders");
    }
    SECTION("folders nested as deep as is allowed")
    {
        std::string deep = "/pkg/doc/img";
        for (std::size_t i = 0; i < comp::max_folder_depth - 2; ++i)
        {
            deep += "/d";
            REQUIRE(files.make_directory(deep));
        }
        CHECK_FALSE(reason_of(verdict()));
    }
}

TEST_CASE("companion folder: hashing a file", "[companion][folder][integration]")
{
    MemoryFileSystem files;
    const std::size_t block = std::size_t{256} * 1024;
    for (const std::size_t size : {std::size_t{0}, std::size_t{1}, block - 1, block, block + 1, 2 * block + 7})
    {
        INFO(size);
        const std::string bytes = adl::test::golden_pattern(size);
        files.put("/h/file", bytes);
        const auto hash = comp::hash_file(files, "/h/file");
        REQUIRE(hash);
        CHECK(hash->size == size);
        CHECK(hash->sha512 == cmp::sha512_hex(bytes));
    }
    const auto missing = comp::hash_file(files, "/h/none");
    REQUIRE_FALSE(missing);
    CHECK(missing.error().reason == Reason::unreadable);
    Meddling meddling(files);
    meddling.read_fails["/h/file"] = plat::ErrorCode::io_error;
    const auto failing = comp::hash_file(meddling, "/h/file");
    REQUIRE_FALSE(failing);
    CHECK(failing.error().reason == Reason::unreadable);
    // The full companion lists a file of two blocks and a bit: its listed hash is the independent writer's.
    const adl::test::Package full = adl::test::full_package();
    MemoryFileSystem pkg;
    put(pkg, full);
    const auto manifest = cmp::parse_manifest(full.manifest);
    REQUIRE(manifest);
    const auto big = std::ranges::find(manifest->files, "bin/adl_lab", &cmp::FileEntry::path);
    REQUIRE(big != manifest->files.end());
    const auto big_hash = comp::hash_file(pkg, "/pkg/bin/adl_lab");
    REQUIRE(big_hash);
    CHECK(big_hash->size == adl::test::golden_big_size);
    CHECK(big_hash->sha512 == big->sha512);
}

TEST_CASE("companion folder: a program is checked again just before it is started", "[companion][folder][integration]")
{
    const Package package = adl::test::minimal_package();
    MemoryFileSystem files;
    put(files, package);
    const auto verdict = comp::check_folder(files, folder, expect_for(package));
    REQUIRE(verdict);
    const cmp::FileEntry& program = verdict->manifest.files[0];
    REQUIRE(program.path == "bin/adl_rig");
    CHECK(comp::check_file(files, folder, program));

    // The file is replaced by one of the same size, after the folder was checked.
    std::string other = package.files[0].second;
    other[0] = static_cast<char>(other[0] ^ 1);
    files.put("/pkg/bin/adl_rig", other);
    const auto changed = comp::check_file(files, folder, program);
    REQUIRE_FALSE(changed);
    CHECK(changed.error().reason == Reason::files_differ);

    REQUIRE(files.remove("/pkg/bin/adl_rig"));
    const auto gone = comp::check_file(files, folder, program);
    REQUIRE_FALSE(gone);
    CHECK(gone.error().reason == Reason::files_differ);
    CHECK(gone.error().detail == "missing: bin/adl_rig");

    // And again from the start: the folder as it is now is not the folder that was checked.
    CHECK(reason_of(comp::check_folder(files, folder, expect_for(package))) == Reason::files_differ);
}

namespace
{

namespace fs = std::filesystem;

std::string utf8_of(const fs::path& path)
{
    return plat::to_platform_path(path);
}

void write_file(const fs::path& path, const std::string& bytes)
{
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    REQUIRE(out);
}

fs::path utf8_path(const std::string& text)
{
    return fs::path{std::u8string{reinterpret_cast<const char8_t*>(text.data()), text.size()}};
}

void write_package(const fs::path& where, const Package& package)
{
    write_file(where / "companion.json", package.manifest);
    write_file(where / "companion.sig", package.signature);
    for (const auto& [path, bytes] : package.files)
    {
        write_file(where / utf8_path(path), bytes);
    }
}

} // namespace

TEST_CASE("companion folder on the real file system: both golden companions, and what changes them",
          "[companion][folder][integration][real]")
{
    auto host = plat::make_host();
    REQUIRE(host);
    plat::FileSystem& files = (*host)->files();
    adl::test::TempDir temp;

    // A folder name with a space and letters outside ASCII, as a user's folder may have, written as UTF-8 bytes so
    // that no setting of the compiler can change it.
    const std::string name = "companion \xC3\xA9 \xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E";
    for (const Package& package : {adl::test::minimal_package(), adl::test::full_package()})
    {
        INFO(package.system);
        const fs::path where = temp.path() / utf8_path(name + "-" + package.system);
        write_package(where, package);
        const std::string path = utf8_of(where);

        const auto verdict = comp::check_folder(files, path, expect_for(package));
        REQUIRE(verdict);
        CHECK(verdict->manifest.files.size() == package.files.size());
        CHECK(reason_of(comp::check_folder(files, path, {lic::test_keys::companion_trusted(), "macos-arm64"})) ==
              Reason::wrong_system);

        // A byte changed in a program, and put back.
        const fs::path program = where / utf8_path(package.files[0].first);
        write_file(program, package.files[0].second + "x");
        CHECK(reason_of(comp::check_folder(files, path, expect_for(package))) == Reason::files_differ);
        std::string flipped = package.files[0].second;
        flipped[0] = static_cast<char>(flipped[0] ^ 1);
        write_file(program, flipped);
        CHECK(reason_of(comp::check_folder(files, path, expect_for(package))) == Reason::files_differ);
        write_file(program, package.files[0].second);
        CHECK_FALSE(reason_of(comp::check_folder(files, path, expect_for(package))));

        // A file that the list does not hold, beside the manifest and below it.
        write_file(where / "stray.txt", "x");
        CHECK(reason_of(comp::check_folder(files, path, expect_for(package))) == Reason::files_differ);
        fs::remove(where / "stray.txt");
        write_file(where / "bin" / "stray" / "more.txt", "x");
        CHECK(reason_of(comp::check_folder(files, path, expect_for(package))) == Reason::files_differ);
        fs::remove_all(where / "bin" / "stray");
        CHECK_FALSE(reason_of(comp::check_folder(files, path, expect_for(package))));

        // A listed file that is gone, and a signature that is gone.
        fs::remove(program);
        CHECK(reason_of(comp::check_folder(files, path, expect_for(package))) == Reason::files_differ);
        write_file(program, package.files[0].second);
        fs::remove(where / "companion.sig");
        CHECK(reason_of(comp::check_folder(files, path, expect_for(package))) == Reason::signature_missing);
        fs::remove(where / "companion.json");
        CHECK(reason_of(comp::check_folder(files, path, expect_for(package))) == Reason::manifest_missing);
    }
    CHECK(reason_of(comp::check_folder(files, utf8_of(temp.path() / "none"),
                                       expect_for(adl::test::minimal_package()))) == Reason::manifest_missing);
}
