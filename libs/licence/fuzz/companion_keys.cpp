// SPDX-License-Identifier: GPL-3.0-or-later OR BSD-2-Clause
// The fuzz harness for the list of the keys that sign companions and for the file that signs it
// (adl/licence/companion_keys.hpp), and for the file of the highest serial seen. The two files of a list can be put in
// a folder by anyone, so the readers must refuse bad input with a reason and never crash. The signature keeps a
// fuzzer away from the list reader and the payload reader, so the same bytes are also signed with the published test
// root key and given to them behind it. What a reader accepts must have the shape the format allows, must be written
// and read again as the same list, and must pass the check when it is signed.

#include "adl/licence/companion_keys.hpp"

#include "adl/licence/companion.hpp"
#include "adl/licence/sign.hpp"
#include "adl/licence/signed_file.hpp"
#include "adl/licence/test_keys.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <set>
#include <span>
#include <string>
#include <string_view>

namespace
{

namespace lic = adl::licence;
namespace kl = adl::licence::companion_keys;
namespace sf = adl::licence::signed_file;

// A list that is right, for the signature file and the payload to be given to.
constexpr std::string_view fixed_list =
    R"({"format":1,"serial":2,"issued_at":"2026-12-17T10:00:00Z","critical":[],"keys":[{"id":"test-companion",)"
    R"("purpose":"companion","public_key":"PUAXw-hDiVqStwqnTRt-vJyYLM8uxJaMwM1V8Sr0Zgw"}]})";

[[nodiscard]] std::span<const std::uint8_t> as_bytes(std::string_view text) noexcept
{
    return {reinterpret_cast<const std::uint8_t*>(text.data()), text.size()};
}

[[nodiscard]] std::string signed_text(std::string_view payload)
{
    return sf::write(lic::signing::sign(kl::purpose, lic::test_keys::companion_root_key_id, as_bytes(payload),
                                        lic::test_keys::companion_root_private_key()));
}

void require(bool condition)
{
    if (!condition)
    {
        std::abort();
    }
}

// What a list that the reader accepted has to look like.
void require_well_formed(const kl::KeyList& list)
{
    require(list.format == kl::list_format && list.serial >= 1 && list.serial <= kl::max_serial);
    require(list.keys.size() <= kl::max_keys);
    std::set<std::string> ids;
    for (const kl::ListedKey& key : list.keys)
    {
        require(!key.id.empty() && key.id.size() <= 64 && ids.insert(key.id).second);
        require(std::ranges::all_of(key.id, [](char c)
                                    { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-'; }));
        require(!(key.not_before && key.not_after) || *key.not_before <= *key.not_after);
        require(key.note.size() <= kl::max_note_length);
    }
}

} // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    const std::string_view text(reinterpret_cast<const char*>(data), size);
    const std::span<const std::uint8_t> bytes(data, size);
    const auto roots = lic::test_keys::companion_root_trusted();
    const auto release = sf::product_root_keys();

    // As companion-keys.json.
    const auto list = kl::parse_key_list(text);
    const auto payload_text = kl::make_payload(text);
    if (list)
    {
        require_well_formed(*list);
        require(payload_text.has_value());
        const auto written = kl::write_key_list(*list);
        require(written.has_value());
        const auto again = kl::parse_key_list(*written);
        require(again.has_value() && *again == *list);
        require(kl::signing_keys(*list).size() == list->keys.size());

        const std::string signature = signed_text(*payload_text);
        const auto passed = kl::check_key_list(text, signature, roots);
        require(passed.has_value());
        require(passed->list == *list && passed->payload.serial == list->serial &&
                passed->root_key_id == lic::test_keys::companion_root_key_id);
        const auto unknown = kl::check_key_list(text, signature, release);
        require(!unknown && unknown.error().reason == kl::Reason::needs_newer_window);

        // The same list under a root that is not a test key: refused exactly when it names a test key.
        sf::TrustedKey real = roots[0];
        real.key_id = "root-a";
        const std::string by_real = sf::write(lic::signing::sign(kl::purpose, "root-a", as_bytes(*payload_text),
                                                                 lic::test_keys::companion_root_private_key()));
        const bool names_test_key = std::ranges::any_of(list->keys, [](const kl::ListedKey& key)
                                                        { return key.id.starts_with(sf::test_key_prefix); });
        const auto real_verdict = kl::check_key_list(text, by_real, std::span<const sf::TrustedKey>(&real, 1));
        require(real_verdict.has_value() != names_test_key);
    }
    else
    {
        require(!payload_text);
        const kl::Reason why = list.error().reason;
        require(why == kl::Reason::list_invalid || why == kl::Reason::needs_newer_window);
        require(payload_text.error().reason == why);
        // Signed, it is refused for the same reason, and not before the signature has been read.
        kl::Payload named;
        named.issued_at = sf::TimePoint{std::chrono::sys_days{std::chrono::year{2026} / std::chrono::December / 17}};
        named.list_sha512 = lic::companion::sha512_hex(text);
        const auto signed_hash = kl::write_payload(named);
        require(signed_hash.has_value());
        const auto refused = kl::check_key_list(text, signed_text(*signed_hash), roots);
        require(!refused && refused.error().reason == why);
    }

    // As companion-keys.sig of a list that is right.
    static_cast<void>(kl::check_key_list(fixed_list, text, roots));

    // As the payload of the signature, read directly and behind a signature that holds.
    if (const auto payload = kl::parse_payload(bytes))
    {
        require(payload->serial >= 1 && payload->serial <= kl::max_serial);
        const auto written = kl::write_payload(*payload);
        require(written.has_value());
        const auto again = kl::parse_payload(as_bytes(*written));
        require(again.has_value() && *again == *payload);

        // The same payload made to name the right list is accepted, whatever else it said.
        kl::Payload right = *payload;
        right.serial = 2;
        right.issued_at = sf::TimePoint{std::chrono::sys_days{std::chrono::year{2026} / std::chrono::December / 17}} +
                          std::chrono::hours{10};
        right.list_sha512 = lic::companion::sha512_hex(fixed_list);
        const auto right_text = kl::write_payload(right);
        require(right_text.has_value());
        require(kl::check_key_list(fixed_list, signed_text(*right_text), roots).has_value());
    }
    const auto behind = kl::check_key_list(fixed_list, signed_text(text), roots);
    require(!behind.has_value() || kl::parse_payload(bytes).has_value());

    // As the file of the highest serial seen.
    if (const auto seen = kl::parse_seen(text))
    {
        require(seen->highest_serial >= 0 && seen->highest_serial <= kl::max_serial);
        const auto again = kl::parse_seen(kl::write_seen(*seen));
        require(again.has_value() && *again == *seen);
    }
    return 0;
}
