// SPDX-License-Identifier: GPL-3.0-or-later OR BSD-2-Clause
// The manifest of a companion and the checks of docs/plan/companion-seam.md, section 5.3, steps 1 to 5, over bytes
// (adl/licence/companion.hpp): SHA-512, the payload of companion.sig, the paths a manifest may list, the manifest
// reader, and the order in which the signature, the payload and the manifest are judged. The files of a folder are
// folder_test.cpp. Everything is signed with the published test key `test-companion` (RFC 8032, test vector 2).

#include "adl/licence/companion.hpp"
#include "adl/licence/sign.hpp"
#include "adl/licence/signed_file.hpp"
#include "adl/licence/test_keys.hpp"
#include "golden_companion.hpp"
#include "support.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace lic = adl::licence;
namespace cmp = adl::licence::companion;
namespace sf = adl::licence::signed_file;
using adl::test::at;
using adl::test::hex_text;
using adl::test::span_of;
using Reason = cmp::Reason;

namespace
{

constexpr std::string_view system_name = "linux-x64";

// A manifest that is right, with a place for each hash.
const std::string base_manifest = R"({
  "manifest_version": 1,
  "id": "adl-pro",
  "name": "ARINC Data Loader Pro tools",
  "version": "0.1.0",
  "system": "linux-x64",
  "seam": 1,
  "critical": [],
  "tools": [
    { "name": "adl_rig", "file": "bin/adl_rig", "feature": "pro.automation", "roles": ["run_plan"] },
    { "name": "adl_records", "file": "bin/adl_records", "feature": "pro.records", "roles": ["keep_record"] }
  ],
  "files": [
    { "path": "bin/adl_rig", "size": 12, "sha512": "@" },
    { "path": "bin/adl_records", "size": 13, "sha512": "@" },
    { "path": "README.txt", "size": 5, "sha512": "@" }
  ]
})";

// `text` with the one place that holds `from` changed to `to`.
std::string edit(std::string text, std::string_view from, std::string_view to)
{
    std::string with_hashes;
    const std::string hash(128, 'a');
    for (const char c : text)
    {
        if (c == '@')
        {
            with_hashes += hash;
        }
        else
        {
            with_hashes += c;
        }
    }
    text = with_hashes;
    const auto place = text.find(from);
    REQUIRE(place != std::string::npos);
    REQUIRE(text.find(from, place + 1) == std::string::npos);
    text.replace(place, from.size(), to);
    return text;
}

std::string base()
{
    return edit(base_manifest, "\"seam\": 1", "\"seam\": 1");
}

const lic::TimePoint issued = at(2026, 12, 17, 10);

// companion.sig for `payload`, signed with the key given.
std::string envelope_for(std::string_view payload, std::string_view purpose = cmp::purpose,
                         std::string_view key_id = lic::test_keys::companion_key_id,
                         const lic::signing::Seed& seed = lic::test_keys::companion_private_key())
{
    return sf::write(lic::signing::sign(purpose, key_id, span_of(payload), seed));
}

// companion.sig for a manifest, as the owner's tool writes it.
std::string signature_for(std::string_view manifest, lic::TimePoint when = issued)
{
    const auto payload = cmp::make_payload(manifest, when);
    REQUIRE(payload);
    return envelope_for(*payload);
}

cmp::Expect expect()
{
    return {lic::test_keys::companion_trusted(), system_name};
}

// The reason a check ended with, or nothing when it passed.
std::optional<Reason> reason_of(const cmp::Outcome<cmp::Verified>& verdict)
{
    if (verdict)
    {
        return std::nullopt;
    }
    return verdict.error().reason;
}

std::optional<Reason> check(std::string_view manifest, std::string_view signature)
{
    return reason_of(cmp::check_signed_manifest(manifest, signature, expect()));
}

std::optional<Reason> manifest_reason(const std::string& text)
{
    const auto read = cmp::parse_manifest(text);
    if (read)
    {
        return std::nullopt;
    }
    return read.error().reason;
}

} // namespace

TEST_CASE("companion: SHA-512 gives the FIPS 180 values, whole and in pieces", "[companion][sha512][unit]")
{
    CHECK(cmp::sha512_hex(std::string_view{}) ==
          "cf83e1357eefb8bdf1542850d66d8007d620e4050b5715dc83f4a921d36ce9ce47d0d13c5d85f2b0ff8318d2877eec2f63b931bd47"
          "417a81a538327af927da3e");
    CHECK(cmp::sha512_hex("abc") == "ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a2192992a274fc1a836"
                                    "ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f");
    const std::string two_blocks = "abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmnhijklmnoijklmnopjklmnopqklm"
                                   "nopqrlmnopqrsmnopqrstnopqrstu";
    CHECK(cmp::sha512_hex(two_blocks) ==
          "8e959b75dae313da8cf4f72814fc143f8f7779c6eb9f7fa17299aeadb6889018501d289e4900f7"
          "e4331b99dec4b5433ac7d329eeb6dd26545e96e55b874be909");

    // A million letters a, given a piece at a time, in pieces that cut the 128 byte blocks anywhere.
    const std::string million(1'000'000, 'a');
    CHECK(cmp::sha512_hex(million) ==
          "e718483d0ce769644e2e42c7bc15b4638e1f98b13b2044285632a803afa973ebde0ff244877ea60a4c"
          "b0432ce577c31beb009c5c2c49aa2e4eadb217ad8cc09b");
    cmp::Sha512 pieces;
    std::size_t at_byte = 0;
    for (std::size_t size = 1; at_byte < million.size(); size = size * 3 + 1)
    {
        const std::size_t take = std::min(size, million.size() - at_byte);
        pieces.update(span_of(std::string_view(million).substr(at_byte, take)));
        pieces.update({});
        at_byte += take;
    }
    CHECK(cmp::to_hex(pieces.finish()) == cmp::sha512_hex(million));

    // A moved hash goes on hashing.
    cmp::Sha512 first;
    first.update(span_of("ab"));
    cmp::Sha512 second = std::move(first);
    second.update(span_of("c"));
    CHECK(cmp::to_hex(second.finish()) == cmp::sha512_hex("abc"));
}

TEST_CASE("companion: a hash is 128 lower-case hexadecimal characters and nothing else", "[companion][sha512][unit]")
{
    CHECK(cmp::is_sha512_hex(std::string(128, 'a')));
    CHECK(cmp::is_sha512_hex(std::string(128, '0')));
    CHECK_FALSE(cmp::is_sha512_hex(std::string(127, 'a')));
    CHECK_FALSE(cmp::is_sha512_hex(std::string(129, 'a')));
    CHECK_FALSE(cmp::is_sha512_hex(std::string(128, 'A')));
    CHECK_FALSE(cmp::is_sha512_hex(std::string(127, 'a') + "g"));
    CHECK_FALSE(cmp::is_sha512_hex(""));
}

TEST_CASE("companion: the reasons have the names of the plan", "[companion][unit]")
{
    CHECK(cmp::reason_name(Reason::manifest_missing) == "manifest_missing");
    CHECK(cmp::reason_name(Reason::signature_missing) == "signature_missing");
    CHECK(cmp::reason_name(Reason::unreadable) == "unreadable");
    CHECK(cmp::reason_name(Reason::needs_newer_window) == "needs_newer_window");
    CHECK(cmp::reason_name(Reason::signature_invalid) == "signature_invalid");
    CHECK(cmp::reason_name(Reason::key_withdrawn) == "key_withdrawn");
    CHECK(cmp::reason_name(Reason::manifest_invalid) == "manifest_invalid");
    CHECK(cmp::reason_name(Reason::wrong_system) == "wrong_system");
    CHECK(cmp::reason_name(Reason::files_differ) == "files_differ");
    CHECK(cmp::purpose == "companion");
    CHECK(cmp::manifest_file_name == "companion.json");
    CHECK(cmp::signature_file_name == "companion.sig");
}

TEST_CASE("companion payload: the form it is written in, and read back", "[companion][payload][unit]")
{
    cmp::Payload value;
    value.id = "adl-pro";
    value.version = "0.1.0";
    value.issued_at = at(2026, 11, 20, 10);
    value.manifest_sha512 = std::string(128, 'b');

    const auto text = cmp::write_payload(value);
    REQUIRE(text);
    CHECK(*text == "{\"format\":1,\"id\":\"adl-pro\",\"version\":\"0.1.0\",\"issued_at\":\"2026-11-20T10:00:00Z\","
                   "\"manifest_sha512\":\"" +
                       std::string(128, 'b') + "\"}");
    const auto read = cmp::parse_payload(span_of(*text));
    REQUIRE(read);
    CHECK(*read == value);

    SECTION("a field it does not know is ignored")
    {
        std::string more = *text;
        more.insert(more.size() - 1, ",\"note\":\"x\"");
        REQUIRE(cmp::parse_payload(span_of(more)));
    }
    SECTION("a format or a critical name from a newer version is newer_version")
    {
        std::string newer = *text;
        newer.replace(newer.find("\"format\":1"), 10, "\"format\":2");
        const auto read_newer = cmp::parse_payload(span_of(newer));
        REQUIRE_FALSE(read_newer);
        CHECK(read_newer.error() == lic::Error::newer_version);

        std::string critical = *text;
        critical.insert(critical.size() - 1, ",\"critical\":[\"max_ports\"],\"max_ports\":4");
        const auto read_critical = cmp::parse_payload(span_of(critical));
        REQUIRE_FALSE(read_critical);
        CHECK(read_critical.error() == lic::Error::newer_version);

        std::string known = *text;
        known.insert(known.size() - 1, ",\"critical\":[\"id\"]");
        CHECK(cmp::parse_payload(span_of(known)));
    }
    SECTION("everything else that is wrong is malformed")
    {
        const auto refused = [&](std::string_view from, std::string_view to)
        {
            std::string changed = *text;
            const auto place = changed.find(from);
            REQUIRE(place != std::string::npos);
            changed.replace(place, from.size(), to);
            const auto bad = cmp::parse_payload(span_of(changed));
            REQUIRE_FALSE(bad);
            CHECK(bad.error() == lic::Error::malformed);
        };
        refused("\"id\":\"adl-pro\"", "\"id\":\"ADL-PRO\"");
        refused("\"id\":\"adl-pro\"", "\"id\":\"\"");
        refused("\"id\":\"adl-pro\"", "\"identity\":\"adl-pro\"");
        refused("\"version\":\"0.1.0\"", "\"version\":\"0 1\"");
        refused("2026-11-20T10:00:00Z", "2026-11-20 10:00:00");
        refused("2026-11-20T10:00:00Z", "1999-11-20T10:00:00Z");
        refused(std::string(128, 'b'), std::string(127, 'b'));
        refused(std::string(128, 'b'), std::string(128, 'B'));
        refused("\"format\":1", "\"format\":0");
        refused("\"format\":1", "\"format\":\"1\"");
        refused("\"format\":1,", "\"format\":1,\"format\":1,");
    }
    SECTION("it is read as strict JSON")
    {
        for (const std::string_view bad :
             {"", "[]", "{}", "null", "{\"format\":1} x", "// a\n{\"format\":1}", "\xEF\xBB\xBF{\"format\":1}"})
        {
            CHECK_FALSE(cmp::parse_payload(span_of(bad)));
        }
    }
    SECTION("it is written only when it could be read back")
    {
        cmp::Payload bad = value;
        bad.id = "Not An Id";
        CHECK_FALSE(cmp::write_payload(bad));
        bad = value;
        bad.manifest_sha512 = "abc";
        CHECK_FALSE(cmp::write_payload(bad));
        bad = value;
        bad.version = "";
        CHECK_FALSE(cmp::write_payload(bad));
        bad = value;
        bad.format = 2;
        CHECK_FALSE(cmp::write_payload(bad));
        bad = value;
        bad.issued_at = at(1999, 1, 1);
        CHECK_FALSE(cmp::write_payload(bad));
    }
}

TEST_CASE("companion paths: what a manifest may list", "[companion][path][unit]")
{
    for (const std::string_view good :
         {"README.txt", "bin/adl_rig", "bin/adl_rig.exe", "doc/img/logo.png", "a", ".hidden", "name with space.txt",
          "caf\xC3\xA9/\xE6\x97\xA5\xE6\x9C\xAC.txt", "a.b.c", "x/.config/y", "console.txt", "com10.txt", "lpt0"})
    {
        INFO(good);
        CHECK(cmp::is_listable_path(good));
    }
    const std::string long_name(cmp::max_name_length + 1, 'a');
    const std::string long_path =
        std::string(cmp::max_path_length / 2, 'a') + "/" + std::string(cmp::max_path_length / 2, 'b');
    for (const std::string_view bad : {"",
                                       "/",
                                       "/etc/passwd",
                                       "a/",
                                       "a//b",
                                       "./a",
                                       "a/./b",
                                       "../a",
                                       "a/../b",
                                       "a/..",
                                       "..",
                                       ".",
                                       "\\a",
                                       "a\\b",
                                       "C:/a",
                                       "C:a",
                                       "c:\\a",
                                       "a:b",
                                       "a/b.txt:stream",
                                       "a/b.txt::$DATA",
                                       "a.",
                                       "a /b",
                                       "a/b ",
                                       "a/b.",
                                       "con",
                                       "CON",
                                       "nul.txt",
                                       "bin/aux",
                                       "bin/Aux.exe",
                                       "com1",
                                       "LPT9.log",
                                       "a<b",
                                       "a>b",
                                       "a\"b",
                                       "a|b",
                                       "a?b",
                                       "a*b",
                                       "a\tb",
                                       "a\nb",
                                       "a\x7f",
                                       "companion.json",
                                       "Companion.JSON",
                                       "companion.sig",
                                       "COMPANION.SIG"})
    {
        INFO(bad);
        CHECK_FALSE(cmp::is_listable_path(bad));
    }
    CHECK_FALSE(cmp::is_listable_path(long_name));
    CHECK_FALSE(cmp::is_listable_path(long_path));
    CHECK_FALSE(cmp::is_listable_path(std::string_view("a\0b", 3)));
    // The two files of the companion are not listable in a folder either.
    CHECK(cmp::is_listable_path("bin/companion.json"));
    CHECK(cmp::is_listable_path("companion.json.bak"));
}

TEST_CASE("companion manifest: the form of the plan reads", "[companion][manifest][unit]")
{
    const auto manifest = cmp::parse_manifest(base());
    REQUIRE(manifest);
    CHECK(manifest->manifest_version == 1);
    CHECK(manifest->id == "adl-pro");
    CHECK(manifest->name == "ARINC Data Loader Pro tools");
    CHECK(manifest->version == "0.1.0");
    CHECK(manifest->system == "linux-x64");
    CHECK(manifest->seam == 1);
    CHECK(manifest->critical.empty());
    REQUIRE(manifest->tools.size() == 2);
    CHECK(manifest->tools[0].name == "adl_rig");
    CHECK(manifest->tools[0].file == "bin/adl_rig");
    CHECK(manifest->tools[0].feature == "pro.automation");
    CHECK(manifest->tools[0].roles == std::vector<std::string>{"run_plan"});
    REQUIRE(manifest->files.size() == 3);
    CHECK(manifest->files[2].path == "README.txt");
    CHECK(manifest->files[2].size == 5);
    CHECK(manifest->files[2].sha512 == std::string(128, 'a'));
}

TEST_CASE("companion manifest: a key this version does not know is ignored, a role too", "[companion][manifest][unit]")
{
    const std::string more = edit(base(), "\"seam\": 1,", "\"seam\": 1, \"future\": {\"a\": [1, 2]}, \"note\": null,");
    REQUIRE(cmp::parse_manifest(more));
    const std::string role = edit(base(), "\"keep_record\"", "\"keep_record\", \"a_role_of_a_later_window\"");
    const auto read = cmp::parse_manifest(role);
    REQUIRE(read);
    CHECK(read->tools[1].roles.size() == 2);
    // No tools and no files is a manifest that lists nothing.
    const std::string none = R"({"manifest_version":1,"id":"x","name":"n","version":"1","system":"linux-x64","seam":1,
                                 "tools":[],"files":[]})";
    CHECK(cmp::parse_manifest(none));
}

TEST_CASE("companion manifest: what is for a newer window", "[companion][manifest][unit]")
{
    CHECK(manifest_reason(edit(base(), "\"manifest_version\": 1", "\"manifest_version\": 2")) ==
          Reason::needs_newer_window);
    CHECK(manifest_reason(edit(base(), "\"seam\": 1", "\"seam\": 2")) == Reason::needs_newer_window);
    CHECK(manifest_reason(edit(base(), "\"critical\": []", "\"critical\": [\"sandbox\"]")) ==
          Reason::needs_newer_window);
    // A critical name that this version knows is no reason.
    CHECK_FALSE(manifest_reason(edit(base(), "\"critical\": []", "\"critical\": [\"tools\", \"files\", \"seam\"]")));
    // A newer format is judged first: nothing else in the file is held to the rules of this version.
    const std::string newer_and_broken = R"({"manifest_version": 2, "id": 7, "tools": "no", "files": 3})";
    CHECK(manifest_reason(newer_and_broken) == Reason::needs_newer_window);
    const std::string seam_and_broken = R"({"manifest_version": 1, "seam": 9, "id": 7, "tools": "no"})";
    CHECK(manifest_reason(seam_and_broken) == Reason::needs_newer_window);
    const auto newer = cmp::parse_manifest(edit(base(), "\"seam\": 1", "\"seam\": 2"));
    REQUIRE_FALSE(newer);
    CHECK(newer.error().detail == "seam 2");
}

TEST_CASE("companion manifest: every way it is invalid", "[companion][manifest][unit]")
{
    const auto invalid = [](const std::string& text)
    {
        INFO(text);
        CHECK(manifest_reason(text) == Reason::manifest_invalid);
    };

    SECTION("the JSON")
    {
        invalid("");
        invalid("[]");
        invalid("null");
        invalid("{}");
        invalid("not json");
        invalid(base() + " x");
        invalid("\xEF\xBB\xBF" + base());
        invalid(edit(base(), "\"seam\": 1,", "\"seam\": 1, \"seam\": 1,"));
        invalid(edit(base(), "\"seam\": 1,", "// a comment\n \"seam\": 1,"));
        invalid(edit(base(), "\"critical\": []", "\"critical\": [],"));
        invalid(edit(base(), "\"seam\": 1,", "\"seam\": 1, \"deep\": [[[[[[[[1]]]]]]]],"));
        invalid(edit(base(), "\"seam\": 1,", "\"seam\": 1, \"bad\": \"\xFF\","));
        invalid(edit(base(), "\"seam\": 1", "\"seam\": 1.0"));
        invalid(edit(base(), "\"seam\": 1", "\"seam\": 1e0"));
    }
    SECTION("larger than 64 KiB")
    {
        std::string big = base();
        big.insert(big.size() - 2, ",\"pad\":\"" + std::string(cmp::max_manifest_size, 'x') + "\"");
        invalid(big);
    }
    SECTION("the numbers")
    {
        invalid(edit(base(), "\"manifest_version\": 1", "\"manifest_version\": 0"));
        invalid(edit(base(), "\"manifest_version\": 1", "\"manifest_version\": \"1\""));
        invalid(edit(base(), "\"manifest_version\": 1,", ""));
        invalid(edit(base(), "\"seam\": 1,", ""));
        invalid(edit(base(), "\"seam\": 1", "\"seam\": 0"));
        invalid(edit(base(), "\"seam\": 1", "\"seam\": -1"));
        invalid(edit(base(), "\"size\": 12", "\"size\": -1"));
        invalid(edit(base(), "\"size\": 12", "\"size\": 1073741825"));
        invalid(edit(base(), "\"size\": 12", "\"size\": \"12\""));
        invalid(edit(base(), "\"size\": 12", "\"size\": 12.5"));
    }
    SECTION("the id, the name, the version and the system")
    {
        invalid(edit(base(), "\"id\": \"adl-pro\"", "\"id\": \"ADL-Pro\""));
        invalid(edit(base(), "\"id\": \"adl-pro\"", "\"id\": \"adl pro\""));
        invalid(edit(base(), "\"id\": \"adl-pro\"", "\"id\": \"\""));
        invalid(edit(base(), "\"id\": \"adl-pro\"", "\"id\": \"" + std::string(64, 'a') + "\""));
        invalid(edit(base(), "\"id\": \"adl-pro\"", "\"id\": 7"));
        invalid(edit(base(), "\"id\": \"adl-pro\",", ""));
        invalid(edit(base(), "\"name\": \"ARINC Data Loader Pro tools\"", "\"name\": \"\""));
        invalid(edit(base(), "\"name\": \"ARINC Data Loader Pro tools\"", "\"name\": \"a\\u0007b\""));
        invalid(edit(base(), "\"name\": \"ARINC Data Loader Pro tools\"", "\"name\": \"a\\nb\""));
        invalid(
            edit(base(), "\"name\": \"ARINC Data Loader Pro tools\"", "\"name\": \"" + std::string(129, 'a') + "\""));
        invalid(edit(base(), "\"version\": \"0.1.0\"", "\"version\": \"0 1\""));
        invalid(edit(base(), "\"version\": \"0.1.0\"", "\"version\": \"" + std::string(65, '1') + "\""));
        invalid(edit(base(), "\"version\": \"0.1.0\"", "\"version\": 1"));
        invalid(edit(base(), "\"system\": \"linux-x64\"", "\"system\": \"Linux x64\""));
        invalid(edit(base(), "\"system\": \"linux-x64\"", "\"system\": \"\""));
        invalid(edit(base(), "\"system\": \"linux-x64\",", ""));
        invalid(edit(base(), "\"critical\": []", "\"critical\": \"none\""));
        invalid(edit(base(), "\"critical\": []", "\"critical\": [7]"));
        invalid(edit(base(), "\"critical\": []", "\"critical\": [\"Not A Name\"]"));
    }
    SECTION("the tools")
    {
        invalid(edit(base(), "\"tools\": [", "\"tool\": ["));
        invalid(edit(base(), "\"adl_rig\"", "\"ADL_RIG\""));
        invalid(edit(base(), "\"adl_rig\"", "\"adl rig\""));
        invalid(edit(base(), "\"adl_rig\"", "\"adl_records\""));
        invalid(edit(base(), "\"pro.automation\"", "\"Pro Automation\""));
        invalid(edit(base(), "\"feature\": \"pro.automation\", ", ""));
        invalid(edit(base(), "\"run_plan\"", "\"Run Plan\""));
        invalid(edit(base(), "\"run_plan\"", "7"));
        invalid(edit(base(), "[\"run_plan\"]", "\"run_plan\""));
        invalid(edit(base(), "[\"run_plan\"]", "[\"a\",\"b\",\"c\",\"d\",\"e\",\"f\",\"g\",\"h\",\"i\"]"));
        // The program's file has to be listed, or the signature would not cover it.
        invalid(edit(base(), "\"file\": \"bin/adl_rig\"", "\"file\": \"bin/other\""));
        invalid(edit(base(), "\"file\": \"bin/adl_rig\"", "\"file\": \"BIN/adl_rig\""));
        invalid(edit(base(), "{ \"name\": \"adl_rig\"", "7, { \"name\": \"adl_rig\""));
        std::string many =
            "{\"manifest_version\":1,\"id\":\"x\",\"name\":\"n\",\"version\":\"1\",\"system\":\"linux-x64\","
            "\"seam\":1,\"files\":[{\"path\":\"p\",\"size\":1,\"sha512\":\"" +
            std::string(128, 'a') + "\"}],\"tools\":[";
        for (std::size_t i = 0; i <= cmp::max_tools; ++i)
        {
            many += std::string(i == 0 ? "" : ",") + "{\"name\":\"t" + std::to_string(i) +
                    "\",\"file\":\"p\",\"feature\":\"f\"}";
        }
        invalid(many + "]}");
    }
    SECTION("the files")
    {
        invalid(edit(base(), "\"files\": [", "\"file\": ["));
        invalid(edit(base(), "\"files\": [", "\"files\": 3, \"more\": ["));
    }
    SECTION("a hash in any other form than 128 lower-case hexadecimal characters")
    {
        const std::string hash(128, 'a');
        const auto with_hash = [&](const std::string& value)
        {
            std::string text = edit(base(), "\"README.txt\"", "\"README.txt\"");
            const auto place = text.rfind(hash);
            REQUIRE(place != std::string::npos);
            text.replace(place, hash.size(), value);
            return text;
        };
        CHECK_FALSE(manifest_reason(with_hash(hash)));
        invalid(with_hash(hash.substr(1)));
        invalid(with_hash(hash + "a"));
        invalid(with_hash(std::string(128, 'A')));
        invalid(with_hash(std::string(127, 'a') + "z"));
        invalid(with_hash(""));
    }
    SECTION("a path that is not allowed")
    {
        for (const std::string_view path : {"../bin/adl_rig", "/bin/adl_rig", "C:/bin/adl_rig", "bin\\\\adl_rig",
                                            "bin/adl_rig:stream", "bin//adl_rig", "bin/adl_rig.", "bin/nul", "bin/"})
        {
            INFO(path);
            invalid(edit(base(), "\"path\": \"README.txt\"", "\"path\": \"" + std::string(path) + "\""));
        }
        invalid(edit(base(), "\"path\": \"README.txt\"", "\"path\": \"companion.json\""));
        invalid(edit(base(), "\"path\": \"README.txt\"", "\"path\": \"companion.sig\""));
        invalid(edit(base(), "\"path\": \"README.txt\"", "\"path\": \"\""));
        invalid(edit(base(), "\"path\": \"README.txt\"", "\"path\": 7"));
    }
    SECTION("a path twice, twice but for case, or a file that is the folder of another")
    {
        invalid(edit(base(), "\"path\": \"README.txt\"", "\"path\": \"bin/adl_rig\""));
        invalid(edit(base(), "\"path\": \"README.txt\"", "\"path\": \"BIN/ADL_RIG\""));
        invalid(edit(base(), "\"path\": \"README.txt\"", "\"path\": \"bin\""));
        invalid(edit(base(), "\"path\": \"README.txt\"", "\"path\": \"bin/adl_rig/more\""));
        invalid(edit(base(), "\"path\": \"README.txt\"", "\"path\": \"Bin\""));
        // A name that differs only outside ASCII is not told from another here: the disk's own listing is what
        // the check of the folder compares with.
        CHECK_FALSE(manifest_reason(edit(base(), "\"path\": \"README.txt\"", "\"path\": \"\xC3\xA9.txt\"")));
    }
    SECTION("more than 64 files")
    {
        std::string text =
            "{\"manifest_version\":1,\"id\":\"x\",\"name\":\"n\",\"version\":\"1\",\"system\":\"linux-x64\","
            "\"seam\":1,\"tools\":[],\"files\":[";
        for (std::size_t i = 0; i <= cmp::max_files; ++i)
        {
            text += std::string(i == 0 ? "" : ",") + "{\"path\":\"f" + std::to_string(i) +
                    "\",\"size\":0,\"sha512\":\"" + std::string(128, 'c') + "\"}";
        }
        invalid(text + "]}");
        // Exactly 64 is allowed.
        const auto cut = text.rfind(",{\"path\":\"f64\"");
        REQUIRE(cut != std::string::npos);
        CHECK_FALSE(manifest_reason(text.substr(0, cut) + "]}"));
    }
}

TEST_CASE("companion signature: a manifest signed with the test key passes", "[companion][signature][unit]")
{
    const std::string manifest = base();
    const auto verdict = cmp::check_signed_manifest(manifest, signature_for(manifest), expect());
    REQUIRE(verdict);
    CHECK(verdict->key_id == "test-companion");
    CHECK(verdict->payload.id == "adl-pro");
    CHECK(verdict->payload.version == "0.1.0");
    CHECK(verdict->payload.issued_at == issued);
    CHECK(verdict->payload.manifest_sha512 == cmp::sha512_hex(manifest));
    CHECK(verdict->manifest.id == "adl-pro");
    CHECK(verdict->manifest.files.size() == 3);
}

TEST_CASE("companion signature: no file, a damaged file, a file for another purpose", "[companion][signature][unit]")
{
    const std::string manifest = base();
    const std::string good = signature_for(manifest);

    CHECK(check(manifest, "") == Reason::signature_invalid);
    CHECK(check(manifest, "not json") == Reason::signature_invalid);
    CHECK(check(manifest, good.substr(0, good.size() / 2)) == Reason::signature_invalid);
    CHECK(check(manifest, std::string(lic::signed_file::max_file_size + 1, ' ')) == Reason::signature_invalid);

    SECTION("a one character change of the signature")
    {
        std::string bad = good;
        const auto place = bad.find("\"signature\":\"") + 13;
        bad[place] = bad[place] == 'A' ? 'B' : 'A';
        CHECK(check(manifest, bad) == Reason::signature_invalid);
    }
    SECTION("an envelope of a licence is not a manifest's, with the key of either purpose")
    {
        const auto payload = cmp::make_payload(manifest, issued);
        REQUIRE(payload);
        // Signed for the purpose licence: the purpose is inside the signed message, and the file says another.
        const std::string as_licence = envelope_for(*payload, "licence", lic::test_keys::companion_key_id);
        CHECK(check(manifest, as_licence) == Reason::signature_invalid);
        // Marked `companion` by someone who changed the word and kept the signature of a licence.
        std::string relabelled = as_licence;
        relabelled.replace(relabelled.find("\"licence\""), 9, "\"companion\"");
        CHECK(check(manifest, relabelled) == Reason::signature_invalid);
    }
    SECTION("a licence key is a companion key only if the list of keys says so")
    {
        const auto payload = cmp::make_payload(manifest, issued);
        REQUIRE(payload);
        const std::string by_licence_key =
            envelope_for(*payload, cmp::purpose, lic::test_keys::key_id, lic::test_keys::private_key());
        // The trust list holds the licence test key for the purposes licence and revocations only.
        std::vector<sf::TrustedKey> keys(lic::test_keys::trusted().begin(), lic::test_keys::trusted().end());
        keys.insert(keys.end(), lic::test_keys::companion_trusted().begin(), lic::test_keys::companion_trusted().end());
        CHECK(reason_of(cmp::check_signed_manifest(manifest, by_licence_key, {keys, system_name})) ==
              Reason::needs_newer_window);
        // Were the licence key listed as a companion key, the signature would hold: what keeps it out is the list.
        sf::TrustedKey listed = lic::test_keys::trusted()[0];
        listed.purpose = "companion";
        keys.push_back(listed);
        CHECK_FALSE(reason_of(cmp::check_signed_manifest(manifest, by_licence_key, {keys, system_name})));
    }
    SECTION("a signature made with another key under the id of this one does not verify")
    {
        const auto payload = cmp::make_payload(manifest, issued);
        REQUIRE(payload);
        const std::string forged =
            envelope_for(*payload, cmp::purpose, lic::test_keys::companion_key_id, lic::test_keys::private_key());
        CHECK(check(manifest, forged) == Reason::signature_invalid);
    }
}

TEST_CASE("companion signature: a key this window does not hold is for a newer window", "[companion][signature][unit]")
{
    const std::string manifest = base();
    const std::string good = signature_for(manifest);
    // No keys at all: a window with no companion key.
    CHECK(reason_of(cmp::check_signed_manifest(manifest, good, {{}, system_name})) == Reason::needs_newer_window);
    // The keys of a customer's window: no test key, and today no companion key either.
    const auto product = sf::product_trust_list();
    CHECK(reason_of(cmp::check_signed_manifest(manifest, good, {product, system_name})) == Reason::needs_newer_window);
    // A key id that no list has.
    const auto payload = cmp::make_payload(manifest, issued);
    REQUIRE(payload);
    CHECK(check(manifest, envelope_for(*payload, cmp::purpose, "comp-2099-z")) == Reason::needs_newer_window);
    // An envelope of a format that this version does not read.
    std::string newer = good;
    newer.replace(newer.find("\"format\":1"), 10, "\"format\":2");
    CHECK(check(manifest, newer) == Reason::needs_newer_window);
}

TEST_CASE("companion signature: the dates of the key and a key that was withdrawn", "[companion][signature][unit]")
{
    const std::string manifest = base();
    const std::string good = signature_for(manifest);
    const auto with = [&](auto change)
    {
        sf::TrustedKey key = lic::test_keys::companion_trusted()[0];
        change(key);
        const std::array<sf::TrustedKey, 1> keys{key};
        return reason_of(cmp::check_signed_manifest(manifest, good, {keys, system_name}));
    };
    CHECK_FALSE(with([](sf::TrustedKey&) {}));
    CHECK(with([](sf::TrustedKey& key) { key.revoked_from = sf::TimePoint::min(); }) == Reason::key_withdrawn);
    CHECK(with([](sf::TrustedKey& key) { key.revoked_from = issued; }) == Reason::key_withdrawn);
    CHECK(with([](sf::TrustedKey& key) { key.revoked_from = issued - std::chrono::seconds{1}; }) ==
          Reason::key_withdrawn);
    CHECK_FALSE(with([](sf::TrustedKey& key) { key.revoked_from = issued + std::chrono::seconds{1}; }));
    CHECK(with([](sf::TrustedKey& key) { key.not_after = issued - std::chrono::seconds{1}; }) == Reason::key_withdrawn);
    CHECK_FALSE(with([](sf::TrustedKey& key) { key.not_after = issued; }));
    CHECK(with([](sf::TrustedKey& key) { key.not_before = issued + std::chrono::seconds{1}; }) ==
          Reason::key_withdrawn);
    CHECK_FALSE(with([](sf::TrustedKey& key) { key.not_before = issued; }));
}

TEST_CASE("companion signature: the payload has to be about these bytes", "[companion][signature][unit]")
{
    const std::string manifest = base();
    const auto payload_of = [&](std::string_view text) { return *cmp::make_payload(text, issued); };

    SECTION("a manifest changed by one byte")
    {
        const std::string signature = signature_for(manifest);
        CHECK(check(manifest + " ", signature) == Reason::signature_invalid);
        CHECK(check(edit(manifest, "\"size\": 12", "\"size\": 13"), signature) == Reason::signature_invalid);
        // A change that no reader sees is a change all the same.
        CHECK(check(edit(manifest, "\"seam\": 1,", "\"seam\":  1,"), signature) == Reason::signature_invalid);
    }
    SECTION("an id or a version that the manifest does not say")
    {
        auto payload = cmp::parse_payload(span_of(payload_of(manifest)));
        REQUIRE(payload);
        payload->id = "adl-other";
        CHECK(check(manifest, envelope_for(*cmp::write_payload(*payload))) == Reason::signature_invalid);
        payload = cmp::parse_payload(span_of(payload_of(manifest)));
        payload->version = "0.1.1";
        CHECK(check(manifest, envelope_for(*cmp::write_payload(*payload))) == Reason::signature_invalid);
    }
    SECTION("a payload of a newer format, or one that is not one")
    {
        std::string newer = payload_of(manifest);
        newer.replace(newer.find("\"format\":1"), 10, "\"format\":2");
        CHECK(check(manifest, envelope_for(newer)) == Reason::needs_newer_window);
        std::string critical = payload_of(manifest);
        critical.insert(critical.size() - 1, ",\"critical\":[\"max_ports\"]");
        CHECK(check(manifest, envelope_for(critical)) == Reason::needs_newer_window);
        CHECK(check(manifest, envelope_for("not json")) == Reason::signature_invalid);
        CHECK(check(manifest, envelope_for("{}")) == Reason::signature_invalid);
        CHECK(check(manifest, envelope_for("")) == Reason::signature_invalid);
    }
    SECTION("the hash of another manifest, signed")
    {
        const std::string other = edit(manifest, "\"size\": 12", "\"size\": 14");
        CHECK(check(manifest, envelope_for(payload_of(other))) == Reason::signature_invalid);
    }
}

TEST_CASE("companion signature: the order of the checks", "[companion][signature][unit]")
{
    const std::string manifest = base();

    SECTION("the manifest's size is judged before the signature")
    {
        std::string big = manifest;
        big.insert(big.size() - 2, ",\"pad\":\"" + std::string(cmp::max_manifest_size, 'x') + "\"");
        const auto verdict = cmp::check_signed_manifest(big, "not a signature", expect());
        REQUIRE_FALSE(verdict);
        CHECK(verdict.error().reason == Reason::manifest_invalid);
    }
    SECTION("the signature is judged before the manifest is read")
    {
        // A manifest that cannot be read, with a signature that does not verify: the signature says so first.
        CHECK(check("not json", signature_for(manifest)) == Reason::signature_invalid);
        // And with a signature that does: the manifest is what is wrong.
        CHECK(check("not json",
                    envelope_for(*cmp::write_payload({1, "adl-pro", "0.1.0", issued, cmp::sha512_hex("not json")}))) ==
              Reason::manifest_invalid);
    }
    SECTION("a manifest for a newer window is judged before its system")
    {
        const std::string newer = edit(manifest, "\"seam\": 1", "\"seam\": 2");
        CHECK(check(newer, signature_for(manifest)) == Reason::signature_invalid);
        const auto payload = cmp::write_payload({1, "adl-pro", "0.1.0", issued, cmp::sha512_hex(newer)});
        REQUIRE(payload);
        CHECK(check(newer, envelope_for(*payload)) == Reason::needs_newer_window);
    }
    SECTION("the id of the payload is judged before the system")
    {
        const std::string other_system = edit(manifest, "\"system\": \"linux-x64\"", "\"system\": \"windows-x64\"");
        const auto bad_id = cmp::write_payload({1, "adl-other", "0.1.0", issued, cmp::sha512_hex(other_system)});
        REQUIRE(bad_id);
        CHECK(check(other_system, envelope_for(*bad_id)) == Reason::signature_invalid);
        CHECK(check(other_system, signature_for(other_system)) == Reason::wrong_system);
    }
}

TEST_CASE("companion signature: the system", "[companion][signature][unit]")
{
    const std::string manifest = base();
    const std::string signature = signature_for(manifest);
    for (const std::string_view other : {"windows-x64", "macos-arm64", "linux-arm64", "", "Linux-x64"})
    {
        INFO(other);
        const auto verdict =
            cmp::check_signed_manifest(manifest, signature, {lic::test_keys::companion_trusted(), other});
        REQUIRE_FALSE(verdict);
        CHECK(verdict.error().reason == Reason::wrong_system);
        CHECK(verdict.error().detail.find("linux-x64") != std::string::npos);
    }
}

TEST_CASE("companion: a customer's window trusts no test key", "[companion][signature][unit]")
{
    // There is no companion key in a release until the owner adds one, and none may be a test key.
    for (const sf::TrustedKey& key : sf::builtin_keys())
    {
        if (key.purpose == "companion")
        {
            CHECK_FALSE(key.key_id.starts_with(sf::test_key_prefix));
        }
    }
    for (const sf::TrustedKey& key : sf::product_trust_list())
    {
        CHECK_FALSE(key.key_id.starts_with(sf::test_key_prefix));
    }
    CHECK(lic::test_keys::companion_key_id.starts_with(sf::test_key_prefix));
    // The test key of the companion is its own: the key of the licences does not hold it, and it holds none of theirs.
    for (const sf::TrustedKey& key : lic::test_keys::trusted())
    {
        CHECK(key.purpose != "companion");
    }
    REQUIRE(lic::test_keys::companion_trusted().size() == 1);
    CHECK(lic::test_keys::companion_trusted()[0].purpose == "companion");
    CHECK(lic::test_keys::companion_trusted()[0].key != lic::test_keys::trusted()[0].key);
    // The private half is the one of the public half.
    CHECK(lic::signing::public_key_of(lic::test_keys::companion_private_key()) ==
          lic::test_keys::companion_trusted()[0].key);
    // And the manifest the test key signs is refused by the keys of a release.
    const std::string manifest = base();
    const auto release = sf::product_trust_list();
    CHECK(reason_of(cmp::check_signed_manifest(manifest, signature_for(manifest), {release, system_name})) ==
          Reason::needs_newer_window);
}

TEST_CASE("companion: the payload for a manifest, for the owner's tool", "[companion][payload][unit]")
{
    const std::string manifest = base();
    const auto text = cmp::make_payload(manifest, issued);
    REQUIRE(text);
    const auto read = cmp::parse_payload(span_of(*text));
    REQUIRE(read);
    CHECK(read->id == "adl-pro");
    CHECK(read->version == "0.1.0");
    CHECK(read->issued_at == issued);
    CHECK(read->manifest_sha512 == cmp::sha512_hex(manifest));
    // Nothing is signed that a window would refuse to read.
    const auto refused = cmp::make_payload("{}", issued);
    REQUIRE_FALSE(refused);
    CHECK(refused.error().reason == Reason::manifest_invalid);
    const auto newer = cmp::make_payload(edit(manifest, "\"seam\": 1", "\"seam\": 2"), issued);
    REQUIRE_FALSE(newer);
    CHECK(newer.error().reason == Reason::needs_newer_window);
    // A time that a payload cannot hold.
    CHECK_FALSE(cmp::make_payload(manifest, at(1999, 12, 31)));
}

namespace
{

// The golden companions: the manifest, the envelope and the payload are the bytes that
// tests/golden/make_golden_companion.py wrote.
struct Golden
{
    std::string manifest;
    std::string signature;
    std::string payload;
    std::string system;
    std::string id;
    std::string version;
    lic::TimePoint issued_at;
    std::size_t files;
    std::size_t tools;
};

Golden minimal_golden()
{
    return {hex_text(adl::test::golden::companion_minimal_manifest_hex),
            hex_text(adl::test::golden::companion_minimal_signature_hex),
            hex_text(adl::test::golden::companion_minimal_payload_hex),
            "linux-x64",
            "adl-pro-golden",
            "0.1.0",
            at(2026, 12, 17, 10),
            2,
            1};
}

Golden full_golden()
{
    return {hex_text(adl::test::golden::companion_full_manifest_hex),
            hex_text(adl::test::golden::companion_full_signature_hex),
            hex_text(adl::test::golden::companion_full_payload_hex),
            "windows-x64",
            "adl-pro-golden-full",
            "1.0.0-rc.1+build.5",
            at(2026, 12, 17, 10) + std::chrono::seconds{5},
            6,
            3};
}

} // namespace

TEST_CASE("companion golden: a manifest and its envelope from an independent writer", "[companion][golden][unit]")
{
    for (const Golden& golden : {minimal_golden(), full_golden()})
    {
        INFO(golden.id);
        const auto verdict = cmp::check_signed_manifest(golden.manifest, golden.signature,
                                                        {lic::test_keys::companion_trusted(), golden.system});
        REQUIRE(verdict);
        CHECK(verdict->key_id == "test-companion");
        CHECK(verdict->manifest.id == golden.id);
        CHECK(verdict->manifest.version == golden.version);
        CHECK(verdict->manifest.files.size() == golden.files);
        CHECK(verdict->manifest.tools.size() == golden.tools);
        CHECK(verdict->payload.issued_at == golden.issued_at);

        // The library writes the same payload, and, as Ed25519 signs the same bytes the same way, the same file.
        CHECK(*cmp::make_payload(golden.manifest, golden.issued_at) == golden.payload);
        CHECK(*cmp::write_payload(verdict->payload) == golden.payload);
        CHECK(signature_for(golden.manifest, golden.issued_at) == golden.signature);
        CHECK(cmp::sha512_hex(golden.manifest) == verdict->payload.manifest_sha512);

        // On another system it is the system that is wrong, and nothing else.
        const auto elsewhere = cmp::check_signed_manifest(golden.manifest, golden.signature,
                                                          {lic::test_keys::companion_trusted(), "macos-arm64"});
        REQUIRE_FALSE(elsewhere);
        CHECK(elsewhere.error().reason == Reason::wrong_system);

        // The keys of a release do not know the key that signed it.
        const auto release = sf::product_trust_list();
        CHECK(reason_of(cmp::check_signed_manifest(golden.manifest, golden.signature, {release, golden.system})) ==
              Reason::needs_newer_window);
    }
}

TEST_CASE("companion golden: what the full manifest says", "[companion][golden][unit]")
{
    const Golden golden = full_golden();
    const auto manifest = cmp::parse_manifest(golden.manifest);
    REQUIRE(manifest);
    // A name outside ASCII, a version with a build, a key and a role this version does not know.
    CHECK(manifest->name == "ARINC Data Loader Pro \xE2\x80\x93 golden tools \xC3\xA9");
    CHECK(manifest->tools[1].roles.size() == 3);
    CHECK(manifest->tools[2].roles.empty());
    // Every listed hash is the independent writer's.
    CHECK(manifest->files[3].path == "doc/guide.html");
    CHECK(manifest->files[3].sha512 ==
          cmp::sha512_hex(hex_text(adl::test::golden::companion_full_file_doc_guide_html_hex)));
    CHECK(manifest->files[5].path == "empty.txt");
    CHECK(manifest->files[5].size == 0);
    CHECK(manifest->files[5].sha512 == cmp::sha512_hex(std::string_view{}));
}
