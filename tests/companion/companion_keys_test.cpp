// SPDX-License-Identifier: GPL-3.0-or-later OR BSD-2-Clause
// The list of the keys that sign companions (adl/licence/companion_keys.hpp), over bytes: the list reader and
// writer, the payload of companion-keys.sig, the order of the checks of the two files, the rule for a signing key's
// dates (rotation and withdrawal), the choice between two lists, and the file of the highest serial seen. Everything
// is signed with the published test key `test-companion-root` (RFC 8032, test vector 3). The golden lists were
// written by an independent program (tests/golden/make_golden_companion_keys.py). Choosing among files and keeping
// the highest serial on disk are key_list_test.cpp.

#include "adl/licence/companion.hpp"
#include "adl/licence/companion_keys.hpp"
#include "adl/licence/sign.hpp"
#include "adl/licence/signed_file.hpp"
#include "adl/licence/test_keys.hpp"
#include "golden_companion_keys.hpp"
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
namespace kl = adl::licence::companion_keys;
namespace cmp = adl::licence::companion;
namespace sf = adl::licence::signed_file;
namespace golden = adl::test::golden;
using adl::test::at;
using adl::test::hex_text;
using adl::test::span_of;
using Reason = kl::Reason;

namespace
{

const lic::TimePoint issued = at(2026, 12, 17, 10);

sf::PublicKey public_from(std::string_view hex)
{
    const auto bytes = adl::test::hex_bytes(hex);
    REQUIRE(bytes.size() == 32);
    sf::PublicKey key{};
    std::ranges::copy(bytes, key.begin());
    return key;
}

// A list with the test signing key, which is what most tests start from.
kl::KeyList one_key_list(std::int64_t serial = 1)
{
    kl::KeyList list;
    list.serial = serial;
    list.issued_at = issued;
    kl::ListedKey key;
    key.id = std::string(lic::test_keys::companion_key_id);
    key.key = lic::test_keys::companion_trusted()[0].key;
    list.keys.push_back(key);
    return list;
}

std::string text_of(const kl::KeyList& list)
{
    const auto text = kl::write_key_list(list);
    REQUIRE(text);
    return *text;
}

// companion-keys.sig for `payload`, signed with the key given.
std::string envelope_for(std::string_view payload, std::string_view purpose = kl::purpose,
                         std::string_view key_id = lic::test_keys::companion_root_key_id,
                         const lic::signing::Seed& seed = lic::test_keys::companion_root_private_key())
{
    return sf::write(lic::signing::sign(purpose, key_id, span_of(payload), seed));
}

// companion-keys.sig for a list, as the owner's tool writes it.
std::string signature_for(std::string_view list)
{
    const auto payload = kl::make_payload(list);
    REQUIRE(payload);
    return envelope_for(*payload);
}

std::span<const sf::TrustedKey> roots()
{
    return lic::test_keys::companion_root_trusted();
}

std::optional<Reason> reason_of(const kl::Outcome<kl::Verified>& verdict)
{
    if (verdict)
    {
        return std::nullopt;
    }
    return verdict.error().reason;
}

std::optional<Reason> check(std::string_view list, std::string_view signature)
{
    return reason_of(kl::check_key_list(list, signature, roots()));
}

std::optional<Reason> list_reason(std::string_view text)
{
    const auto read = kl::parse_key_list(text);
    if (read)
    {
        return std::nullopt;
    }
    return read.error().reason;
}

// `text` with the one place that holds `from` changed to `to`.
std::string edit(std::string text, std::string_view from, std::string_view to)
{
    const auto place = text.find(from);
    REQUIRE(place != std::string::npos);
    REQUIRE(text.find(from, place + 1) == std::string::npos);
    text.replace(place, from.size(), to);
    return text;
}

// A list that is right, written by hand, for the tests of the reader.
const std::string by_hand = R"({
  "format": 1,
  "serial": 4,
  "issued_at": "2026-12-17T10:00:00Z",
  "critical": [],
  "keys": [
    {
      "id": "companion-2026-a",
      "purpose": "companion",
      "public_key": "PUAXw-hDiVqStwqnTRt-vJyYLM8uxJaMwM1V8Sr0Zgw",
      "note": "hand"
    }
  ]
})";

std::string by_hand_text()
{
    return by_hand;
}

} // namespace

TEST_CASE("companion keys: the test root is a key of its own", "[companion][keys][unit]")
{
    REQUIRE(lic::test_keys::companion_root_trusted().size() == 1);
    const sf::TrustedKey& root = lic::test_keys::companion_root_trusted()[0];
    CHECK(root.purpose == "companion-root");
    CHECK(root.key_id.starts_with(sf::test_key_prefix));
    CHECK(root.key != lic::test_keys::companion_trusted()[0].key);
    CHECK(root.key != lic::test_keys::trusted()[0].key);
    CHECK(lic::signing::public_key_of(lic::test_keys::companion_root_private_key()) == root.key);
    CHECK(kl::root_purpose == "companion-root");
    CHECK(kl::listed_purpose == cmp::purpose);
}

TEST_CASE("companion keys: a release holds no signing key and no root key yet", "[companion][keys][unit]")
{
    for (const sf::TrustedKey& key : sf::builtin_keys())
    {
        CHECK(key.purpose != "companion");
        CHECK(key.purpose != "companion-root");
    }
    // The root list is the anchor and it is empty until the owner adds the keys; none is ever a test key.
    for (const sf::TrustedKey& key : sf::builtin_root_keys())
    {
        CHECK(key.purpose == "companion-root");
        CHECK_FALSE(key.key_id.starts_with(sf::test_key_prefix));
    }
    CHECK(sf::product_root_keys().size() == sf::builtin_root_keys().size());
    // The keys of a release do not know the test root, so a list it signs is for a newer release.
    const std::string list = text_of(one_key_list());
    const auto release = sf::product_root_keys();
    CHECK(reason_of(kl::check_key_list(list, signature_for(list), release)) == Reason::needs_newer_window);
}

TEST_CASE("companion keys: a list is written and read back", "[companion][keys][unit]")
{
    kl::KeyList list = one_key_list(9);
    list.keys[0].not_before = at(2026, 12, 1);
    list.keys[0].not_after = at(2027, 6, 30, 23);
    list.keys[0].note = "Signs the Pro package.";
    kl::ListedKey second;
    second.id = "companion-2027-a";
    second.key = public_from("fc51cd8e6218a1a38da47ed00230f0580816ed13ba3303ac5deb911548908025");
    second.revoked_from = at(2027, 3, 1);
    list.keys.push_back(second);

    const std::string text = text_of(list);
    const auto read = kl::parse_key_list(text);
    REQUIRE(read);
    CHECK(*read == list);
    CHECK(text_of(*read) == text);
    CHECK(text.ends_with("}\n"));
    // Times that are not set are not written.
    CHECK(text.find("\"revoked_from\": \"2027-03-01T00:00:00Z\"") != std::string::npos);
    CHECK(text.find("\"note\"") != std::string::npos);

    // An empty list is a list: it withdraws every key by leaving it out.
    kl::KeyList empty;
    empty.issued_at = issued;
    const std::string empty_text = text_of(empty);
    CHECK(empty_text.find("\"keys\": []") != std::string::npos);
    const auto empty_read = kl::parse_key_list(empty_text);
    REQUIRE(empty_read);
    CHECK(empty_read->keys.empty());
}

TEST_CASE("companion keys: a list written by hand is read", "[companion][keys][unit]")
{
    const auto read = kl::parse_key_list(by_hand_text());
    REQUIRE(read);
    CHECK(read->serial == 4);
    CHECK(read->issued_at == issued);
    REQUIRE(read->keys.size() == 1);
    CHECK(read->keys[0].id == "companion-2026-a");
    CHECK(read->keys[0].key == lic::test_keys::companion_trusted()[0].key);
    CHECK(read->keys[0].note == "hand");
    CHECK_FALSE(read->keys[0].not_before);

    // A key of the list that this version does not know is ignored.
    CHECK(list_reason(edit(by_hand_text(), "\"critical\": []", "\"critical\": [], \"future\": 1")) == std::nullopt);
    CHECK(list_reason(edit(by_hand_text(), "\"note\": \"hand\"", "\"note\": \"hand\", \"future\": [1]")) ==
          std::nullopt);
    // Names the list calls critical that it knows are fine.
    CHECK(list_reason(edit(by_hand_text(), "\"critical\": []", "\"critical\": [\"serial\"]")) == std::nullopt);
}

TEST_CASE("companion keys: what the list reader refuses", "[companion][keys][unit]")
{
    const std::string good = by_hand_text();
    struct Case
    {
        const char* what;
        std::string text;
        Reason reason;
    };
    const std::vector<Case> cases{
        {"nothing", "", Reason::list_invalid},
        {"not JSON", "keys", Reason::list_invalid},
        {"an array", "[]", Reason::list_invalid},
        {"no format", edit(good, "\"format\": 1,", ""), Reason::list_invalid},
        {"format 0", edit(good, "\"format\": 1", "\"format\": 0"), Reason::list_invalid},
        {"a newer format", edit(good, "\"format\": 1", "\"format\": 2"), Reason::needs_newer_window},
        {"a newer format with other keys",
         edit(edit(good, "\"format\": 1", "\"format\": 2"), "\"keys\": [", "\"keys\": 7, \"x\": ["),
         Reason::needs_newer_window},
        {"a critical name that is not known", edit(good, "\"critical\": []", "\"critical\": [\"expiry\"]"),
         Reason::needs_newer_window},
        {"a critical name that is not a name", edit(good, "\"critical\": []", "\"critical\": [\"A B\"]"),
         Reason::list_invalid},
        {"serial 0", edit(good, "\"serial\": 4", "\"serial\": 0"), Reason::list_invalid},
        {"serial negative", edit(good, "\"serial\": 4", "\"serial\": -1"), Reason::list_invalid},
        {"serial too large", edit(good, "\"serial\": 4", "\"serial\": 1000000001"), Reason::list_invalid},
        {"serial as text", edit(good, "\"serial\": 4", "\"serial\": \"4\""), Reason::list_invalid},
        {"serial with a fraction", edit(good, "\"serial\": 4", "\"serial\": 4.5"), Reason::list_invalid},
        {"no serial", edit(good, "\"serial\": 4,", ""), Reason::list_invalid},
        {"no issued_at", edit(good, "\"issued_at\": \"2026-12-17T10:00:00Z\",", ""), Reason::list_invalid},
        {"issued_at not a time", edit(good, "2026-12-17T10:00:00Z", "yesterday"), Reason::list_invalid},
        {"no keys", edit(good, "\"keys\": [", "\"other\": ["), Reason::list_invalid},
        {"keys not a list", edit(good, "\"keys\": [", "\"keys\": {\"a\": ["), Reason::list_invalid},
        {"a key that is not an object", edit(good, "\"keys\": [", "\"keys\": [3, "), Reason::list_invalid},
        {"no id", edit(good, "\"id\": \"companion-2026-a\",", ""), Reason::list_invalid},
        {"an id in capitals", edit(good, "companion-2026-a", "Companion"), Reason::list_invalid},
        {"an id that is empty", edit(good, "companion-2026-a", ""), Reason::list_invalid},
        {"no purpose", edit(good, "\"purpose\": \"companion\",", ""), Reason::list_invalid},
        {"the purpose of a root key", edit(good, "\"purpose\": \"companion\"", "\"purpose\": \"companion-root\""),
         Reason::list_invalid},
        {"the purpose of a licence key", edit(good, "\"purpose\": \"companion\"", "\"purpose\": \"licence\""),
         Reason::list_invalid},
        {"a public key that is too short",
         edit(good, "PUAXw-hDiVqStwqnTRt-vJyYLM8uxJaMwM1V8Sr0Zgw", "PUAXw-hDiVqStwqnTRt"), Reason::list_invalid},
        {"a public key in hex",
         edit(good, "PUAXw-hDiVqStwqnTRt-vJyYLM8uxJaMwM1V8Sr0Zgw",
              "3d4017c3e843895a92b70aa74d1b7ebc9c982ccf2ec4968cc0cd55f12af4660c"),
         Reason::list_invalid},
        {"a public key with padding",
         edit(good, "PUAXw-hDiVqStwqnTRt-vJyYLM8uxJaMwM1V8Sr0Zgw", "PUAXw-hDiVqStwqnTRt-vJyYLM8uxJaMwM1V8Sr0Zg="),
         Reason::list_invalid},
        {"a date that is not a time", edit(good, "\"note\": \"hand\"", "\"not_before\": \"soon\""),
         Reason::list_invalid},
        {"a date that is a number", edit(good, "\"note\": \"hand\"", "\"revoked_from\": 7"), Reason::list_invalid},
        {"a key that ends before it begins",
         edit(good, "\"note\": \"hand\"",
              "\"not_before\": \"2027-01-01T00:00:00Z\", \"not_after\": \"2026-01-01T00:00:00Z\""),
         Reason::list_invalid},
        {"a note with a control character", edit(good, "\"note\": \"hand\"", "\"note\": \"a\\u0007b\""),
         Reason::list_invalid},
        {"a note that is too long", edit(good, "\"note\": \"hand\"", "\"note\": \"" + std::string(201, 'n') + "\""),
         Reason::list_invalid},
        {"the same id twice",
         edit(good, "    }\n  ]",
              "    },\n    {\"id\": \"companion-2026-a\", \"purpose\": "
              "\"companion\", \"public_key\": \"PUAXw-hDiVqStwqnTRt-vJyYLM8uxJaMwM1V8Sr0Zgw\"}\n  ]"),
         Reason::list_invalid},
        {"a repeated member", edit(good, "\"serial\": 4,", "\"serial\": 4, \"serial\": 5,"), Reason::list_invalid},
        {"a comment", edit(good, "\"serial\": 4,", "\"serial\": 4, // five\n"), Reason::list_invalid},
        {"a byte order mark", "\xEF\xBB\xBF" + good, Reason::list_invalid},
        {"text after the list", good + " x", Reason::list_invalid},
        {"too deep", edit(good, "\"critical\": []", "\"x\": [[[[[[[[1]]]]]]]]"), Reason::list_invalid},
        {"larger than 64 KiB", good + std::string(kl::max_list_size, ' '), Reason::list_invalid},
    };
    for (const Case& c : cases)
    {
        INFO(c.what);
        CHECK(list_reason(c.text) == c.reason);
    }

    // More keys than a list may hold, and the most that it may.
    kl::KeyList many = one_key_list();
    many.keys.clear();
    for (std::size_t i = 0; i < kl::max_keys; ++i)
    {
        kl::ListedKey key;
        key.id = "key-" + std::to_string(i);
        key.key = lic::test_keys::companion_trusted()[0].key;
        many.keys.push_back(key);
    }
    const std::string most = text_of(many);
    CHECK(list_reason(most) == std::nullopt);
    many.keys.push_back(many.keys.front());
    many.keys.back().id = "one-more";
    CHECK_FALSE(kl::write_key_list(many));
}

TEST_CASE("companion keys: the writer refuses a list the reader would", "[companion][keys][unit]")
{
    kl::KeyList list = one_key_list();
    list.serial = 0;
    CHECK_FALSE(kl::write_key_list(list));
    list = one_key_list();
    list.format = 2;
    CHECK_FALSE(kl::write_key_list(list));
    list = one_key_list();
    list.keys[0].id = "Not Allowed";
    CHECK_FALSE(kl::write_key_list(list));
    list = one_key_list();
    list.keys[0].not_before = at(2027, 1, 1);
    list.keys[0].not_after = at(2026, 1, 1);
    CHECK_FALSE(kl::write_key_list(list));
    list = one_key_list();
    list.keys.push_back(list.keys[0]);
    CHECK_FALSE(kl::write_key_list(list));
    list = one_key_list();
    list.keys[0].note = "a\nb";
    CHECK_FALSE(kl::write_key_list(list));
    list = one_key_list();
    list.issued_at =
        lic::TimePoint{std::chrono::sys_days{std::chrono::year{1990} / std::chrono::month{1} / std::chrono::day{1}}};
    CHECK_FALSE(kl::write_key_list(list));
}

TEST_CASE("companion keys: the payload is written and read back", "[companion][keys][unit]")
{
    const std::string list = text_of(one_key_list(5));
    const auto text = kl::make_payload(list);
    REQUIRE(text);
    const auto read = kl::parse_payload(span_of(*text));
    REQUIRE(read);
    CHECK(read->serial == 5);
    CHECK(read->issued_at == issued);
    CHECK(read->list_sha512 == cmp::sha512_hex(list));
    CHECK(*kl::write_payload(*read) == *text);

    // A payload for a list that does not read is not made.
    CHECK_FALSE(kl::make_payload("{}"));

    const std::string good = *text;
    CHECK_FALSE(kl::parse_payload(span_of("")));
    CHECK_FALSE(kl::parse_payload(span_of("[]")));
    CHECK(kl::parse_payload(span_of(edit(good, "\"format\":1", "\"format\":2"))).error() == lic::Error::newer_version);
    CHECK(kl::parse_payload(span_of(edit(good, "\"serial\":5", "\"serial\":0"))).error() == lic::Error::malformed);
    CHECK(kl::parse_payload(span_of(edit(good, "\"serial\":5", "\"serial\":\"5\""))).error() == lic::Error::malformed);
    CHECK(kl::parse_payload(span_of(edit(good, "2026-12-17T10:00:00Z", "tomorrow"))).error() == lic::Error::malformed);
    CHECK(kl::parse_payload(span_of(edit(good, cmp::sha512_hex(list), std::string(128, 'A')))).error() ==
          lic::Error::malformed);
    CHECK(kl::parse_payload(span_of(edit(good, ",\"list_sha512\"", ",\"list\""))).error() == lic::Error::malformed);
    // A field this version does not know is ignored.
    CHECK(kl::parse_payload(span_of(edit(good, "\"serial\":5", "\"serial\":5,\"extra\":1"))));

    kl::Payload value = *read;
    value.format = 2;
    CHECK_FALSE(kl::write_payload(value));
    value = *read;
    value.serial = 0;
    CHECK_FALSE(kl::write_payload(value));
    value = *read;
    value.list_sha512 = "abc";
    CHECK_FALSE(kl::write_payload(value));
}

TEST_CASE("companion keys: a list that a root key signed is accepted", "[companion][keys][unit]")
{
    const std::string list = text_of(one_key_list(3));
    const auto verdict = kl::check_key_list(list, signature_for(list), roots());
    REQUIRE(verdict);
    CHECK(verdict->root_key_id == "test-companion-root");
    CHECK(verdict->list.serial == 3);
    CHECK(verdict->payload.serial == 3);
    CHECK(verdict->payload.list_sha512 == cmp::sha512_hex(list));

    const auto keys = kl::signing_keys(verdict->list);
    REQUIRE(keys.size() == 1);
    CHECK(keys[0].key_id == "test-companion");
    CHECK(keys[0].purpose == "companion");
    CHECK(keys[0].key == lic::test_keys::companion_trusted()[0].key);
    CHECK(keys[0].not_before == lic::TimePoint::min());
    CHECK(keys[0].not_after == lic::TimePoint::max());
    CHECK_FALSE(keys[0].revoked_from);
}

TEST_CASE("companion keys: the order of the checks and what each says", "[companion][keys][unit]")
{
    const std::string list = text_of(one_key_list());
    const std::string good = signature_for(list);
    REQUIRE(check(list, good) == std::nullopt);

    SECTION("a list that is too large is refused before anything is read")
    {
        CHECK(check(list + std::string(kl::max_list_size, ' '), good) == Reason::list_invalid);
    }
    SECTION("an envelope that is not one")
    {
        CHECK(check(list, "") == Reason::signature_invalid);
        CHECK(check(list, "{}") == Reason::signature_invalid);
        CHECK(check(list, list) == Reason::signature_invalid);
        CHECK(check(list, edit(good, "\"format\":1", "\"format\":2")) == Reason::needs_newer_window);
    }
    SECTION("a signature made for another purpose, with the same key and the same payload")
    {
        const std::string payload = *kl::make_payload(list);
        CHECK(check(list, envelope_for(payload, cmp::purpose)) == Reason::signature_invalid);
        CHECK(check(list, envelope_for(payload, "companion-root")) == Reason::signature_invalid);
        CHECK(check(list, envelope_for(payload, "licence")) == Reason::signature_invalid);
        CHECK(check(list, envelope_for(payload, "revocations")) == Reason::signature_invalid);
    }
    SECTION("the envelope names a key this version does not know")
    {
        const std::string payload = *kl::make_payload(list);
        CHECK(check(list, envelope_for(payload, kl::purpose, "root-b")) == Reason::needs_newer_window);
        // A root key id that exists for another purpose is not a root key.
        CHECK(check(list, envelope_for(payload, kl::purpose, lic::test_keys::companion_key_id)) ==
              Reason::needs_newer_window);
    }
    SECTION("a signature by another key under the id of the root")
    {
        const std::string payload = *kl::make_payload(list);
        CHECK(check(list, envelope_for(payload, kl::purpose, lic::test_keys::companion_root_key_id,
                                       lic::test_keys::companion_private_key())) == Reason::signature_invalid);
    }
    SECTION("a list that was changed after it was signed")
    {
        CHECK(check(edit(list, "\"serial\": 1", "\"serial\": 2"), good) == Reason::signature_invalid);
        CHECK(check(list + " ", good) == Reason::signature_invalid);
    }
    SECTION("a list that is changed and has a payload made for it, signed by nobody trusted")
    {
        const std::string other = edit(list, "\"serial\": 1", "\"serial\": 2");
        CHECK(check(other, envelope_for(*kl::make_payload(other), kl::purpose, "root-b")) ==
              Reason::needs_newer_window);
    }
    SECTION("a payload that is not one, signed")
    {
        CHECK(check(list, envelope_for("{}")) == Reason::signature_invalid);
        CHECK(check(list, envelope_for("not JSON")) == Reason::signature_invalid);
        CHECK(check(list, envelope_for("{\"format\":2}")) == Reason::needs_newer_window);
    }
    SECTION("a payload that names another serial or another time")
    {
        std::string payload = *kl::make_payload(list);
        CHECK(check(list, envelope_for(edit(payload, "\"serial\":1", "\"serial\":2"))) == Reason::signature_invalid);
        CHECK(check(list, envelope_for(edit(payload, "2026-12-17T10:00:00Z", "2026-12-17T10:00:01Z"))) ==
              Reason::signature_invalid);
    }
    SECTION("a list that does not read, signed")
    {
        const std::string broken = "{\"format\": 1}";
        kl::Payload value;
        value.list_sha512 = cmp::sha512_hex(broken);
        value.issued_at = issued;
        CHECK(check(broken, envelope_for(*kl::write_payload(value))) == Reason::list_invalid);
        const std::string newer = edit(list, "\"format\": 1", "\"format\": 2");
        value.list_sha512 = cmp::sha512_hex(newer);
        CHECK(check(newer, envelope_for(*kl::write_payload(value))) == Reason::needs_newer_window);
    }
}

TEST_CASE("companion keys: a root key is withdrawn by a date", "[companion][keys][unit]")
{
    const std::string list = text_of(one_key_list());
    const std::string signature = signature_for(list);
    std::vector<sf::TrustedKey> keys(roots().begin(), roots().end());

    // The same rule as for every key: the list was issued at 2026-12-17T10:00:00Z.
    keys[0].revoked_from = issued;
    CHECK(reason_of(kl::check_key_list(list, signature, keys)) == Reason::root_key_withdrawn);
    keys[0].revoked_from = issued + std::chrono::seconds{1};
    CHECK(reason_of(kl::check_key_list(list, signature, keys)) == std::nullopt);
    keys[0].revoked_from = lic::TimePoint::min();
    CHECK(reason_of(kl::check_key_list(list, signature, keys)) == Reason::root_key_withdrawn);
    keys[0].revoked_from = std::nullopt;
    keys[0].not_before = issued + std::chrono::seconds{1};
    CHECK(reason_of(kl::check_key_list(list, signature, keys)) == Reason::root_key_withdrawn);
    keys[0].not_before = lic::TimePoint::min();
    keys[0].not_after = issued - std::chrono::seconds{1};
    CHECK(reason_of(kl::check_key_list(list, signature, keys)) == Reason::root_key_withdrawn);
    keys[0].not_after = issued;
    CHECK(reason_of(kl::check_key_list(list, signature, keys)) == std::nullopt);

    // A reserve root that is in the list too: a list signed by the first is not trusted when the first is gone, and one
    // signed by the reserve is.
    sf::TrustedKey reserve;
    reserve.key_id = "test-companion-root-b";
    reserve.purpose = "companion-root";
    reserve.key = lic::signing::public_key_of(lic::test_keys::private_key());
    std::vector<sf::TrustedKey> both;
    both.push_back(roots()[0]);
    both.push_back(reserve);
    both[0].revoked_from = lic::TimePoint::min();
    CHECK(reason_of(kl::check_key_list(list, signature, both)) == Reason::root_key_withdrawn);
    const std::string by_reserve =
        envelope_for(*kl::make_payload(list), kl::purpose, "test-companion-root-b", lic::test_keys::private_key());
    const auto verdict = kl::check_key_list(list, by_reserve, both);
    REQUIRE(verdict);
    CHECK(verdict->root_key_id == "test-companion-root-b");
}

TEST_CASE("companion keys: a key of another purpose is not a root key", "[companion][keys][unit]")
{
    const std::string list = text_of(one_key_list());
    const std::string payload = *kl::make_payload(list);
    // The envelope is for the purpose `companion-keys`, and a key of the purpose `companion` has that id and a
    // signature that verifies: it is still not a root key, and it is not looked at.
    sf::TrustedKey impostor = lic::test_keys::companion_trusted()[0];
    const std::string file =
        envelope_for(payload, kl::purpose, impostor.key_id, lic::test_keys::companion_private_key());
    CHECK(reason_of(kl::check_key_list(list, file, std::span<const sf::TrustedKey>(&impostor, 1))) ==
          Reason::needs_newer_window);
    // A trusted key whose purpose is the file's purpose, and not a root purpose, is not offered either.
    impostor.purpose = std::string(kl::purpose);
    CHECK(reason_of(kl::check_key_list(list, file, std::span<const sf::TrustedKey>(&impostor, 1))) ==
          Reason::needs_newer_window);
}

TEST_CASE("companion keys: a test key is named by a test root only", "[companion][keys][unit]")
{
    // The test root signs a list of the test signing key, and it is accepted.
    const std::string list = text_of(one_key_list());
    REQUIRE(check(list, signature_for(list)) == std::nullopt);

    // A root that is not a test key signs the same list, and it is refused.
    const lic::signing::Seed seed = lic::test_keys::companion_root_private_key();
    sf::TrustedKey real;
    real.key_id = "root-a";
    real.purpose = "companion-root";
    real.key = lic::signing::public_key_of(seed);
    const std::string file = envelope_for(*kl::make_payload(list), kl::purpose, "root-a", seed);
    const auto verdict = kl::check_key_list(list, file, std::span<const sf::TrustedKey>(&real, 1));
    REQUIRE_FALSE(verdict);
    CHECK(verdict.error().reason == Reason::list_invalid);
    CHECK(verdict.error().detail.find("test-companion") != std::string::npos);

    // The same root with a list of keys that are not test keys is accepted.
    kl::KeyList own = one_key_list();
    own.keys[0].id = "companion-2026-a";
    const std::string own_text = text_of(own);
    const std::string own_file = envelope_for(*kl::make_payload(own_text), kl::purpose, "root-a", seed);
    CHECK(reason_of(kl::check_key_list(own_text, own_file, std::span<const sf::TrustedKey>(&real, 1))) == std::nullopt);
}

TEST_CASE("companion keys: rotation, a new key in a new list", "[companion][keys][unit]")
{
    // The manifest is signed with a key that the first list does not hold.
    const std::string manifest = R"({
  "manifest_version": 1, "id": "adl-pro", "name": "Pro", "version": "0.1.0", "system": "linux-x64", "seam": 1,
  "critical": [], "tools": [],
  "files": []
})";
    const lic::signing::Seed new_seed = lic::test_keys::private_key();
    const sf::PublicKey new_public = lic::signing::public_key_of(new_seed);
    const std::string payload = *cmp::make_payload(manifest, issued);
    const std::string manifest_signature =
        sf::write(lic::signing::sign(cmp::purpose, "companion-2027-a", span_of(payload), new_seed));

    const std::string first = text_of(one_key_list(1));
    const auto first_list = kl::check_key_list(first, signature_for(first), roots());
    REQUIRE(first_list);
    const auto before =
        cmp::check_signed_manifest(manifest, manifest_signature, {kl::signing_keys(first_list->list), "linux-x64"});
    REQUIRE_FALSE(before);
    CHECK(before.error().reason == cmp::Reason::needs_newer_window);

    kl::KeyList next = one_key_list(2);
    kl::ListedKey added;
    added.id = "companion-2027-a";
    added.key = new_public;
    next.keys.push_back(added);
    const std::string second = text_of(next);
    const auto second_list = kl::check_key_list(second, signature_for(second), roots());
    REQUIRE(second_list);
    const auto after =
        cmp::check_signed_manifest(manifest, manifest_signature, {kl::signing_keys(second_list->list), "linux-x64"});
    REQUIRE(after);
    CHECK(after->key_id == "companion-2027-a");
    // The old key still signs what it signed.
    const std::string old_signature = sf::write(lic::signing::sign(
        cmp::purpose, lic::test_keys::companion_key_id, span_of(payload), lic::test_keys::companion_private_key()));
    CHECK(cmp::check_signed_manifest(manifest, old_signature, {kl::signing_keys(second_list->list), "linux-x64"}));
    CHECK(kl::supersedes(*second_list, *first_list));
    CHECK_FALSE(kl::supersedes(*first_list, *second_list));
}

TEST_CASE("companion keys: withdrawal by revoked_from and by leaving a key out", "[companion][keys][unit]")
{
    const std::string manifest = R"({
  "manifest_version": 1, "id": "adl-pro", "name": "Pro", "version": "0.1.0", "system": "linux-x64", "seam": 1,
  "critical": [], "tools": [],
  "files": []
})";
    const auto verdict = [&](const kl::KeyList& list, lic::TimePoint manifest_issued_at) -> std::optional<cmp::Reason>
    {
        const std::string text = text_of(list);
        const auto verified = kl::check_key_list(text, signature_for(text), roots());
        REQUIRE(verified);
        const std::string payload = *cmp::make_payload(manifest, manifest_issued_at);
        const std::string signature = sf::write(lic::signing::sign(
            cmp::purpose, lic::test_keys::companion_key_id, span_of(payload), lic::test_keys::companion_private_key()));
        const auto checked =
            cmp::check_signed_manifest(manifest, signature, {kl::signing_keys(verified->list), "linux-x64"});
        if (checked)
        {
            return std::nullopt;
        }
        return checked.error().reason;
    };

    const lic::TimePoint cut = at(2027, 3, 1);
    kl::KeyList list = one_key_list(5);
    CHECK(verdict(list, cut) == std::nullopt);

    // revoked_from: what was issued before it still holds, and what was issued at it or after does not.
    list.keys[0].revoked_from = cut;
    CHECK(verdict(list, cut - std::chrono::seconds{1}) == std::nullopt);
    CHECK(verdict(list, cut) == cmp::Reason::key_withdrawn);
    CHECK(verdict(list, cut + std::chrono::hours{24}) == cmp::Reason::key_withdrawn);

    // A date at or before the key's own beginning, or before the year 2000 that a time cannot be written before,
    // withdraws it outright.
    list.keys[0].revoked_from = at(2000, 1, 1);
    CHECK(verdict(list, at(2000, 1, 1)) == cmp::Reason::key_withdrawn);
    CHECK(verdict(list, cut) == cmp::Reason::key_withdrawn);
    list.keys[0].not_before = at(2026, 1, 1);
    list.keys[0].revoked_from = at(2026, 1, 1);
    CHECK(verdict(list, at(2025, 12, 31)) == cmp::Reason::key_withdrawn);
    CHECK(verdict(list, at(2026, 1, 1)) == cmp::Reason::key_withdrawn);
    CHECK(verdict(list, cut) == cmp::Reason::key_withdrawn);

    // The dates of the key: not yet, and no longer.
    list = one_key_list(5);
    list.keys[0].not_before = at(2026, 12, 1);
    list.keys[0].not_after = at(2027, 6, 30);
    CHECK(verdict(list, at(2026, 11, 30)) == cmp::Reason::key_withdrawn);
    CHECK(verdict(list, at(2026, 12, 1)) == std::nullopt);
    CHECK(verdict(list, at(2027, 6, 30)) == std::nullopt);
    CHECK(verdict(list, at(2027, 7, 1)) == cmp::Reason::key_withdrawn);

    // A key that is left out is a key this version does not know: the same word as for any unknown key.
    list = one_key_list(6);
    list.keys.clear();
    CHECK(verdict(list, cut) == cmp::Reason::needs_newer_window);
}

TEST_CASE("companion keys: which of two lists is used", "[companion][keys][unit]")
{
    const auto verified = [](std::int64_t serial, lic::TimePoint when)
    {
        kl::KeyList list = one_key_list(serial);
        list.issued_at = when;
        const std::string text = text_of(list);
        const auto verdict = kl::check_key_list(text, signature_for(text), roots());
        REQUIRE(verdict);
        return *verdict;
    };
    const auto low = verified(3, at(2026, 12, 1));
    const auto high = verified(4, at(2026, 11, 1));
    const auto tie_early = verified(4, at(2026, 12, 1));
    const auto tie_late = verified(4, at(2026, 12, 2));
    // The serial decides before the time: a list that is newer by its time and older by its serial loses.
    CHECK(kl::supersedes(high, low));
    CHECK_FALSE(kl::supersedes(low, high));
    // The same serial: the later time wins.
    CHECK(kl::supersedes(tie_late, tie_early));
    CHECK_FALSE(kl::supersedes(tie_early, tie_late));
    // The same serial and the same time: neither is better, so the one that was found first stays.
    CHECK_FALSE(kl::supersedes(tie_early, tie_early));
}

TEST_CASE("companion keys: the file of the highest serial seen", "[companion][keys][unit]")
{
    CHECK(kl::write_seen({7}) == "{\"format\": 1, \"highest_serial\": 7}\n");
    const auto read = kl::parse_seen(kl::write_seen({1234}));
    REQUIRE(read);
    CHECK(read->highest_serial == 1234);
    CHECK(kl::parse_seen("{\"format\": 1, \"highest_serial\": 0}")->highest_serial == 0);
    // A key that is not known is ignored.
    CHECK(kl::parse_seen("{\"format\": 1, \"highest_serial\": 3, \"x\": []}")->highest_serial == 3);

    CHECK(kl::parse_seen("").error() == lic::Error::malformed);
    CHECK(kl::parse_seen("[]").error() == lic::Error::malformed);
    CHECK(kl::parse_seen("{\"format\": 2, \"highest_serial\": 3}").error() == lic::Error::newer_version);
    CHECK(kl::parse_seen("{\"format\": 0, \"highest_serial\": 3}").error() == lic::Error::malformed);
    CHECK_FALSE(kl::parse_seen("{\"format\": 1}"));
    CHECK_FALSE(kl::parse_seen("{\"format\": 1, \"highest_serial\": -1}"));
    CHECK_FALSE(kl::parse_seen("{\"format\": 1, \"highest_serial\": 1000000001}"));
    CHECK_FALSE(kl::parse_seen("{\"format\": 1, \"highest_serial\": \"3\"}"));
    CHECK_FALSE(kl::parse_seen("{\"format\": 1, \"highest_serial\": 3, \"highest_serial\": 4}"));
    CHECK(kl::parse_seen(std::string(sf::max_file_size + 1, ' ')).error() == lic::Error::too_large);
    // What is written is always something the reader takes.
    CHECK(kl::parse_seen(kl::write_seen({-5}))->highest_serial == 0);
    CHECK(kl::parse_seen(kl::write_seen({kl::max_serial * 2}))->highest_serial == kl::max_serial);
}

namespace
{

struct GoldenList
{
    std::string list;
    std::string payload;
    std::string signature;
};

GoldenList golden_minimal()
{
    return {hex_text(golden::keys_minimal_list_hex), hex_text(golden::keys_minimal_payload_hex),
            hex_text(golden::keys_minimal_signature_hex)};
}

GoldenList golden_full()
{
    return {hex_text(golden::keys_full_list_hex), hex_text(golden::keys_full_payload_hex),
            hex_text(golden::keys_full_signature_hex)};
}

GoldenList golden_empty()
{
    return {hex_text(golden::keys_empty_list_hex), hex_text(golden::keys_empty_payload_hex),
            hex_text(golden::keys_empty_signature_hex)};
}

} // namespace

TEST_CASE("companion keys golden: a list and its envelope from an independent writer",
          "[companion][keys][golden][unit]")
{
    for (const GoldenList& golden : {golden_minimal(), golden_full(), golden_empty()})
    {
        INFO(golden.list);
        const auto verdict = kl::check_key_list(golden.list, golden.signature, roots());
        REQUIRE(verdict);
        CHECK(verdict->root_key_id == "test-companion-root");

        // The library writes the same list, the same payload and, as Ed25519 signs the same bytes the same way, the
        // same file.
        CHECK(text_of(verdict->list) == golden.list);
        CHECK(*kl::make_payload(golden.list) == golden.payload);
        CHECK(*kl::write_payload(verdict->payload) == golden.payload);
        CHECK(signature_for(golden.list) == golden.signature);
        CHECK(cmp::sha512_hex(golden.list) == verdict->payload.list_sha512);

        // The keys of a release do not know the test root.
        CHECK(reason_of(kl::check_key_list(golden.list, golden.signature, sf::product_root_keys())) ==
              Reason::needs_newer_window);
    }
}

TEST_CASE("companion keys golden: what the lists say", "[companion][keys][golden][unit]")
{
    const auto minimal = kl::parse_key_list(golden_minimal().list);
    REQUIRE(minimal);
    CHECK(minimal->serial == 1);
    CHECK(minimal->issued_at == at(2026, 12, 17, 10));
    REQUIRE(minimal->keys.size() == 1);
    CHECK(minimal->keys[0].key == lic::test_keys::companion_trusted()[0].key);

    const auto full = kl::parse_key_list(golden_full().list);
    REQUIRE(full);
    CHECK(full->serial == 12);
    REQUIRE(full->keys.size() == 3);
    CHECK(full->keys[0].id == "test-companion");
    CHECK(full->keys[0].not_before == at(2026, 12, 1));
    CHECK(full->keys[0].not_after == at(2027, 6, 30, 23) + std::chrono::minutes{59} + std::chrono::seconds{59});
    CHECK(full->keys[0].note == "Signs the Pro package until the middle of 2027. \xC3\xA9");
    CHECK(full->keys[1].id == "companion-2027-a");
    CHECK(full->keys[1].key == public_from(golden::keys_golden_key_2027_a_public_hex));
    CHECK(full->keys[1].not_before == at(2027, 1, 1));
    CHECK_FALSE(full->keys[1].not_after);
    CHECK(full->keys[2].id == "companion-2026-old");
    CHECK(full->keys[2].revoked_from == at(2026, 12, 20));

    const auto empty = kl::parse_key_list(golden_empty().list);
    REQUIRE(empty);
    CHECK(empty->serial == 3);
    CHECK(empty->keys.empty());
}

TEST_CASE("companion keys golden: a real root may not name a test key", "[companion][keys][golden][unit]")
{
    sf::TrustedKey real;
    real.key_id = "root-golden";
    real.purpose = "companion-root";
    real.key = public_from(golden::keys_real_root_public_hex);
    const std::string list = hex_text(golden::keys_real_root_test_key_list_hex);
    const std::string signature = hex_text(golden::keys_real_root_test_key_signature_hex);
    // The list reads, and the signature is that of the independent writer's key.
    REQUIRE(kl::parse_key_list(list));
    const auto refused = kl::check_key_list(list, signature, std::span<const sf::TrustedKey>(&real, 1));
    REQUIRE_FALSE(refused);
    CHECK(refused.error().reason == Reason::list_invalid);
    // The rule is about the id of the root. The id is not under the signature, so a test window that trusts the same
    // key under a test id takes the same file, and the list may then name a test key.
    real.key_id = "test-root-golden";
    const std::string renamed = edit(signature, "\"key_id\":\"root-golden\"", "\"key_id\":\"test-root-golden\"");
    CHECK(reason_of(kl::check_key_list(list, renamed, std::span<const sf::TrustedKey>(&real, 1))) == std::nullopt);
}
