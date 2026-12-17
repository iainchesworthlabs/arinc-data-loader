// SPDX-License-Identifier: GPL-3.0-or-later OR BSD-2-Clause
#include "adl/licence/companion_keys.hpp"

#include "adl/licence/companion.hpp"
#include "adl/licence/licence.hpp"
#include "json.hpp"

#include <algorithm>
#include <array>
#include <limits>
#include <set>
#include <utility>

namespace adl::licence::companion_keys
{

namespace
{

constexpr std::int64_t max_number = 1'000;
constexpr std::size_t max_id_length = 64;
constexpr std::size_t max_critical_name_length = 64;
constexpr std::size_t time_text_length = 20;
constexpr std::size_t public_key_text_length = 43;

// The keys of companion-keys.json that this version understands. A name in `critical` that is not here makes the list
// one for a newer window.
constexpr std::array<std::string_view, 5> known_list_keys{"format", "serial", "issued_at", "critical", "keys"};

[[nodiscard]] std::unexpected<Failure> fail(Reason reason, std::string detail)
{
    return std::unexpected(Failure{reason, std::move(detail)});
}

[[nodiscard]] std::unexpected<Error> malformed()
{
    return std::unexpected(Error::malformed);
}

[[nodiscard]] bool is_display_text(std::string_view text) noexcept
{
    return std::ranges::none_of(text,
                                [](char c)
                                {
                                    const auto byte = static_cast<unsigned char>(c);
                                    return byte < 0x20 || byte == 0x7f;
                                });
}

[[nodiscard]] bool is_key_id(std::string_view text) noexcept
{
    return detail::is_token(text, max_id_length, "-");
}

[[nodiscard]] Result<signed_file::TimePoint> required_time(const detail::JsonObject& object, std::string_view key)
{
    const auto text = detail::required_string(object, key, time_text_length);
    if (!text)
    {
        return malformed();
    }
    return parse_time(*text);
}

// An optional time: absent or null is nothing, anything else has to be a time.
[[nodiscard]] Result<std::optional<signed_file::TimePoint>> optional_time(const detail::JsonObject& object,
                                                                          std::string_view key)
{
    const auto text = detail::optional_string(object, key, time_text_length);
    if (!text)
    {
        return malformed();
    }
    if (text->empty())
    {
        return std::optional<signed_file::TimePoint>{};
    }
    const auto time = parse_time(*text);
    if (!time)
    {
        return malformed();
    }
    return std::optional<signed_file::TimePoint>{*time};
}

[[nodiscard]] Outcome<ListedKey> read_key(const detail::JsonObject& entry)
{
    const auto id = detail::required_string(entry, "id", max_id_length);
    if (!id || !is_key_id(*id))
    {
        return fail(Reason::list_invalid, "an entry of keys has an id that is missing or is not allowed");
    }
    const auto purpose_text = detail::required_string(entry, "purpose", max_id_length);
    if (!purpose_text)
    {
        return fail(Reason::list_invalid, "the key " + *id + " has no purpose");
    }
    if (*purpose_text != listed_purpose)
    {
        return fail(Reason::list_invalid, "the key " + *id + " is for the purpose " + *purpose_text +
                                              ", and a list holds keys of the purpose companion only");
    }
    const auto key_text = detail::required_string(entry, "public_key", public_key_text_length);
    const auto bytes = key_text ? signed_file::base64url_decode(*key_text) : malformed();
    if (!key_text || key_text->size() != public_key_text_length || !bytes ||
        bytes->size() != signed_file::PublicKey{}.size())
    {
        return fail(Reason::list_invalid, "the public key of " + *id + " is not 43 characters of base64url");
    }
    const auto not_before = optional_time(entry, "not_before");
    const auto not_after = optional_time(entry, "not_after");
    const auto revoked_from = optional_time(entry, "revoked_from");
    if (!not_before || !not_after || !revoked_from)
    {
        return fail(Reason::list_invalid, "a date of the key " + *id + " is not a time like 2026-12-17T10:00:00Z");
    }
    if (*not_before && *not_after && **not_after < **not_before)
    {
        return fail(Reason::list_invalid, "the key " + *id + " ends before it begins");
    }
    const auto note = detail::optional_string(entry, "note", max_note_length);
    if (!note || !is_display_text(*note))
    {
        return fail(Reason::list_invalid, "the note of the key " + *id + " is too long or holds a control character");
    }
    ListedKey key;
    key.id = *id;
    std::ranges::copy(*bytes, key.key.begin());
    key.not_before = *not_before;
    key.not_after = *not_after;
    key.revoked_from = *revoked_from;
    key.note = *note;
    return key;
}

[[nodiscard]] Outcome<void> check_list(const KeyList& list)
{
    if (list.format != list_format)
    {
        return fail(Reason::list_invalid, "format " + std::to_string(list.format));
    }
    if (list.serial < 1 || list.serial > max_serial)
    {
        return fail(Reason::list_invalid, "the serial is not a whole number from 1 to 1000000000");
    }
    if (list.keys.size() > max_keys)
    {
        return fail(Reason::list_invalid, "the list holds more than 16 keys");
    }
    std::set<std::string> ids;
    for (const ListedKey& key : list.keys)
    {
        if (!is_key_id(key.id))
        {
            return fail(Reason::list_invalid, "an entry of keys has an id that is not allowed");
        }
        if (!ids.insert(key.id).second)
        {
            return fail(Reason::list_invalid, "the key " + key.id + " is listed twice");
        }
        if (key.not_before && key.not_after && *key.not_after < *key.not_before)
        {
            return fail(Reason::list_invalid, "the key " + key.id + " ends before it begins");
        }
        if (key.note.size() > max_note_length || !is_display_text(key.note))
        {
            return fail(Reason::list_invalid, "the note of the key " + key.id + " is not allowed");
        }
        for (const auto& time : {key.not_before, key.not_after, key.revoked_from})
        {
            if (time && !parse_time(format_time(*time)))
            {
                return fail(Reason::list_invalid, "a date of the key " + key.id + " is outside the years 2000 to 9999");
            }
        }
    }
    return {};
}

void put_time(std::string& text, std::string_view name, const std::optional<signed_file::TimePoint>& time)
{
    if (time)
    {
        text += ",\n      \"" + std::string(name) + "\": " + detail::quote(format_time(*time));
    }
}

} // namespace

Outcome<KeyList> parse_key_list(std::string_view text)
{
    if (text.size() > max_list_size)
    {
        return fail(Reason::list_invalid, "companion-keys.json is larger than 64 KiB");
    }
    const auto document = detail::parse_strict(text);
    const detail::JsonObject* object = document ? document->as_object() : nullptr;
    if (object == nullptr)
    {
        return fail(Reason::list_invalid, "companion-keys.json is not one JSON object that the strict reader accepts");
    }

    // What makes a list one for a newer window comes first, so that nothing else in it is judged by the rules of this
    // version.
    const auto format = detail::required_integer(*object, "format", 1, max_number);
    if (!format)
    {
        return fail(Reason::list_invalid, "format is missing or is not a whole number from 1");
    }
    if (*format > list_format)
    {
        return fail(Reason::needs_newer_window, "format " + std::to_string(*format));
    }
    const auto critical = detail::string_list(*object, "critical", max_critical, max_critical_name_length);
    if (!critical)
    {
        return fail(Reason::list_invalid, "critical is not a list of names");
    }
    for (const std::string& name : *critical)
    {
        if (!detail::is_token(name, max_critical_name_length, "_-"))
        {
            return fail(Reason::list_invalid, "critical holds a name that is not allowed");
        }
        if (std::ranges::find(known_list_keys, name) == known_list_keys.end())
        {
            return fail(Reason::needs_newer_window, "critical names " + name);
        }
    }

    const auto serial = detail::required_integer(*object, "serial", 1, max_serial);
    if (!serial)
    {
        return fail(Reason::list_invalid, "serial is missing or is not a whole number from 1 to 1000000000");
    }
    const auto issued = required_time(*object, "issued_at");
    if (!issued)
    {
        return fail(Reason::list_invalid, "issued_at is missing or is not a time like 2026-12-17T10:00:00Z");
    }
    const detail::JsonValue* member = detail::find(*object, "keys");
    const detail::JsonArray* entries = member == nullptr ? nullptr : member->as_array();
    if (entries == nullptr || entries->size() > max_keys)
    {
        return fail(Reason::list_invalid, "keys is missing, is not a list, or lists more than 16 keys");
    }

    KeyList list;
    list.format = static_cast<int>(*format);
    list.serial = *serial;
    list.issued_at = *issued;
    for (const detail::JsonValue& item : *entries)
    {
        const detail::JsonObject* entry = item.as_object();
        if (entry == nullptr)
        {
            return fail(Reason::list_invalid, "an entry of keys is not an object");
        }
        auto key = read_key(*entry);
        if (!key)
        {
            return std::unexpected(key.error());
        }
        list.keys.push_back(std::move(*key));
    }
    if (const auto checked = check_list(list); !checked)
    {
        return std::unexpected(checked.error());
    }
    return list;
}

Outcome<std::string> write_key_list(const KeyList& list)
{
    if (const auto checked = check_list(list); !checked)
    {
        return std::unexpected(checked.error());
    }
    const std::string issued = format_time(list.issued_at);
    if (issued.size() != time_text_length || !parse_time(issued))
    {
        return fail(Reason::list_invalid, "issued_at is outside the years 2000 to 9999");
    }
    std::string text = "{\n  \"format\": " + std::to_string(list.format) + ",\n";
    text += "  \"serial\": " + std::to_string(list.serial) + ",\n";
    text += "  \"issued_at\": " + detail::quote(issued) + ",\n";
    text += "  \"critical\": [],\n";
    text += "  \"keys\": [";
    bool first = true;
    for (const ListedKey& key : list.keys)
    {
        text += first ? "\n" : ",\n";
        first = false;
        text += "    {\n      \"id\": " + detail::quote(key.id);
        text += ",\n      \"purpose\": " + detail::quote(listed_purpose);
        text += ",\n      \"public_key\": " + detail::quote(signed_file::base64url_encode(key.key));
        put_time(text, "not_before", key.not_before);
        put_time(text, "not_after", key.not_after);
        put_time(text, "revoked_from", key.revoked_from);
        if (!key.note.empty())
        {
            text += ",\n      \"note\": " + detail::quote(key.note);
        }
        text += "\n    }";
    }
    text += first ? "]\n}\n" : "\n  ]\n}\n";
    return text;
}

Result<Payload> parse_payload(std::span<const std::uint8_t> payload)
{
    const std::string_view text(reinterpret_cast<const char*>(payload.data()), payload.size());
    const auto document = detail::parse_strict(text);
    const detail::JsonObject* object = document ? document->as_object() : nullptr;
    if (object == nullptr)
    {
        return malformed();
    }
    // The format first: a later format may have other fields.
    const auto format = detail::required_integer(*object, "format", 1, max_number);
    if (!format)
    {
        return malformed();
    }
    if (*format != payload_format)
    {
        return std::unexpected(Error::newer_version);
    }
    const auto serial = detail::required_integer(*object, "serial", 1, max_serial);
    const auto issued = required_time(*object, "issued_at");
    const auto hash = detail::required_string(*object, "list_sha512", 128);
    if (!serial || !issued || !hash || !companion::is_sha512_hex(*hash))
    {
        return malformed();
    }
    Payload value;
    value.serial = *serial;
    value.issued_at = *issued;
    value.list_sha512 = *hash;
    return value;
}

Result<std::string> write_payload(const Payload& value)
{
    if (value.format != payload_format || value.serial < 1 || value.serial > max_serial ||
        !companion::is_sha512_hex(value.list_sha512))
    {
        return malformed();
    }
    const std::string issued = format_time(value.issued_at);
    if (issued.size() != time_text_length || !parse_time(issued))
    {
        return malformed();
    }
    std::string text = "{\"format\":" + std::to_string(value.format);
    text += ",\"serial\":" + std::to_string(value.serial);
    text += ",\"issued_at\":" + detail::quote(issued);
    text += ",\"list_sha512\":" + detail::quote(value.list_sha512);
    text += "}";
    return text;
}

Outcome<std::string> make_payload(std::string_view list_text)
{
    const auto list = parse_key_list(list_text);
    if (!list)
    {
        return std::unexpected(list.error());
    }
    Payload value;
    value.serial = list->serial;
    value.issued_at = list->issued_at;
    value.list_sha512 = companion::sha512_hex(list_text);
    auto text = write_payload(value);
    if (!text)
    {
        return fail(Reason::list_invalid, "the payload cannot be written (the time is outside the years 2000 to 9999)");
    }
    return *text;
}

Outcome<Verified> check_key_list(std::string_view list_text, std::string_view signature_text,
                                 std::span<const signed_file::TrustedKey> root_keys)
{
    // The size. The list is not parsed yet.
    if (list_text.size() > max_list_size)
    {
        return fail(Reason::list_invalid, "companion-keys.json is larger than 64 KiB");
    }

    // The envelope, which nothing but its five fields is read from before the signature is checked.
    const auto envelope = signed_file::parse(signature_text);
    if (!envelope)
    {
        return fail(envelope.error() == Error::newer_version ? Reason::needs_newer_window : Reason::signature_invalid,
                    std::string("companion-keys.sig: ") + std::string(to_string(envelope.error())));
    }

    // The signature, against the root keys of this window and no others. `signed_file::verify` looks for a key whose
    // purpose is the envelope's, and a root key's purpose is `companion-root`, so each root key is offered under the
    // purpose of the envelope; a key of any other purpose is not offered at all, so it is never found.
    std::vector<signed_file::TrustedKey> offered;
    for (const signed_file::TrustedKey& root : root_keys)
    {
        if (root.purpose == root_purpose)
        {
            offered.push_back(root);
            offered.back().purpose = std::string(purpose);
        }
    }
    const auto key = signed_file::verify(*envelope, purpose, offered);
    if (!key)
    {
        Reason why = Reason::signature_invalid;
        if (key.error() == Error::unknown_key || key.error() == Error::newer_version)
        {
            why = Reason::needs_newer_window;
        }
        else if (key.error() == Error::key_not_valid)
        {
            why = Reason::root_key_withdrawn;
        }
        return fail(why, "root key " + envelope->key_id + ": " + std::string(to_string(key.error())));
    }
    const auto payload = parse_payload(envelope->payload);
    if (!payload)
    {
        return fail(payload.error() == Error::newer_version ? Reason::needs_newer_window : Reason::signature_invalid,
                    std::string("the signed payload: ") + std::string(to_string(payload.error())));
    }
    if (!signed_file::check_key_window(**key, payload->issued_at))
    {
        return fail(Reason::root_key_withdrawn, "root key " + envelope->key_id + " was withdrawn or was not valid at " +
                                                    format_time(payload->issued_at));
    }

    // The payload names these bytes.
    if (companion::sha512_hex(list_text) != payload->list_sha512)
    {
        return fail(Reason::signature_invalid, "the signature names another companion-keys.json (the SHA-512 differs)");
    }

    // The list, and what it has to say that the payload also says.
    auto list = parse_key_list(list_text);
    if (!list)
    {
        return std::unexpected(list.error());
    }
    if (list->serial != payload->serial || list->issued_at != payload->issued_at)
    {
        return fail(Reason::signature_invalid, "the serial or the time of companion-keys.json is not the signed one");
    }

    // A published test key never signs a companion in a release: only a test root may list one.
    if (!envelope->key_id.starts_with(signed_file::test_key_prefix))
    {
        for (const ListedKey& listed : list->keys)
        {
            if (listed.id.starts_with(signed_file::test_key_prefix))
            {
                return fail(Reason::list_invalid, "the key " + listed.id +
                                                      " is a test key, and a list that a real root key signed may "
                                                      "not name one");
            }
        }
    }
    return Verified{std::move(*list), *payload, envelope->key_id};
}

std::vector<signed_file::TrustedKey> signing_keys(const KeyList& list)
{
    std::vector<signed_file::TrustedKey> keys;
    keys.reserve(list.keys.size());
    for (const ListedKey& listed : list.keys)
    {
        signed_file::TrustedKey key;
        key.key_id = listed.id;
        key.purpose = std::string(listed_purpose);
        key.key = listed.key;
        key.not_before = listed.not_before.value_or(signed_file::TimePoint::min());
        key.not_after = listed.not_after.value_or(signed_file::TimePoint::max());
        key.revoked_from = listed.revoked_from;
        keys.push_back(std::move(key));
    }
    return keys;
}

bool supersedes(const Verified& candidate, const Verified& current) noexcept
{
    if (candidate.list.serial != current.list.serial)
    {
        return candidate.list.serial > current.list.serial;
    }
    return candidate.list.issued_at > current.list.issued_at;
}

Result<SeenState> parse_seen(std::string_view text)
{
    if (text.size() > signed_file::max_file_size)
    {
        return std::unexpected(Error::too_large);
    }
    const auto document = detail::parse_strict(text);
    if (!document)
    {
        return std::unexpected(document.error());
    }
    const auto* object = document->as_object();
    if (object == nullptr)
    {
        return malformed();
    }
    const auto format = detail::required_integer(*object, "format", 0, std::numeric_limits<std::int32_t>::max());
    if (!format)
    {
        return std::unexpected(format.error());
    }
    if (*format > seen_format)
    {
        return std::unexpected(Error::newer_version);
    }
    if (*format != seen_format)
    {
        return malformed();
    }
    const auto serial = detail::required_integer(*object, "highest_serial", 0, max_serial);
    if (!serial)
    {
        return std::unexpected(serial.error());
    }
    return SeenState{*serial};
}

std::string write_seen(const SeenState& state)
{
    return "{\"format\": " + std::to_string(seen_format) +
           ", \"highest_serial\": " + std::to_string(std::clamp<std::int64_t>(state.highest_serial, 0, max_serial)) +
           "}\n";
}

} // namespace adl::licence::companion_keys
