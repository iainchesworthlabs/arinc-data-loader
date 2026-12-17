// SPDX-License-Identifier: GPL-3.0-or-later OR BSD-2-Clause
#pragma once

// The signed list of the keys that sign companions (docs/plan/companion-seam.md, sections 5.4 and 5.6).
//
// The public keys that sign a companion's manifest are not compiled into the programs one by one. They are in a list,
// two files that travel together:
//
//   companion-keys.json   the list: `format`, `serial`, `issued_at`, `critical` and `keys`, plain JSON that a person
//                         can read. Each entry of `keys` is `{ id, purpose: "companion", public_key, not_before,
//                         not_after, revoked_from, note }`: the public key is 43 characters of base64url, as the
//                         `.adlownerpub` file of `adl_licence_owner keygen` writes it, and the three times are
//                         optional.
//   companion-keys.sig    a signed-file envelope (signed_file.hpp) of the purpose `companion-keys`, signed by a key
//                         of the purpose `companion-root`, whose payload names the list by the SHA-512 of its exact
//                         bytes and repeats its `serial` and `issued_at`.
//
// What is compiled in is the trust anchor, the public keys of the purpose `companion-root` (trusted_keys.cpp). A
// release holds a pair, one to sign with and one in reserve. A list adds a signing key (a rotation), withdraws one
// (`revoked_from`), or both, and a window uses it without a new release. A root key that leaks, or a move to the
// reserve root, needs a release.
//
// The rule for a signing key is the licence library's (`signed_file::check_key_window`): a key may have signed what
// was issued at `issued_at` when `not_before <= issued_at <= not_after` and `issued_at < revoked_from`. A key that is
// not listed is a key this version does not know (`needs_newer_window`, as for any unknown key). A listed key whose
// `revoked_from` is at or before the manifest's `issued_at`, or that was not yet valid then, is withdrawn
// (`key_withdrawn`). A `revoked_from` that is not later than the key's `not_before` (or, with none, the year 2000)
// withdraws it outright.
//
// A window uses the valid list with the highest `serial` that a compiled-in root key signed. A list with a lower
// serial than one a window has seen is ignored (`rolled_back`), and so is an invalid or unsigned one, with a reason.
// Ties in the serial are broken by the later `issued_at`. The highest serial seen is kept in a small file
// (companion-keys-seen.json) in the user's data folder, as the licence clock file is, and only a window writes it.
//
// This header is what needs no file system: reading and writing the list, the payload and the file of the highest
// serial, and the check of the two files over bytes. Finding the files and choosing among them is adl::companion
// (libs/companion/include/adl/companion/keylist.hpp).
//
// Every failure is a `Reason`, and a `detail` in English for a person who asks what was compared. The detail is never
// a promise: a program tests the reason.

#include "adl/licence/error.hpp"
#include "adl/licence/signed_file.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace adl::licence::companion_keys
{

// The purpose of the key that signs the list, and the purpose of the envelope, which is inside what the signature
// covers: a manifest or a licence never passes as a list.
inline constexpr std::string_view root_purpose = "companion-root";
inline constexpr std::string_view purpose = "companion-keys";
// The purpose that every key in the list has: a list holds signing keys and nothing else.
inline constexpr std::string_view listed_purpose = "companion";

// The names of the files, in a companion's folder and in the user's data folder.
inline constexpr std::string_view list_file_name = "companion-keys.json";
inline constexpr std::string_view signature_file_name = "companion-keys.sig";
// The file in the user's data folder that holds the highest serial seen.
inline constexpr std::string_view seen_file_name = "companion-keys-seen.json";

// The formats this version reads and writes. A larger number is a file made for a newer version.
inline constexpr int list_format = 1;
inline constexpr int payload_format = 1;
inline constexpr int seen_format = 1;

// Limits. The list is at most the size of any signed file, 64 KiB.
inline constexpr std::size_t max_list_size = signed_file::max_file_size;
inline constexpr std::size_t max_keys = 16;
inline constexpr std::size_t max_note_length = 200;
inline constexpr std::size_t max_critical = 16;
// A serial is a whole number from 1 to this.
inline constexpr std::int64_t max_serial = 1'000'000'000;

// Why a list was not used. These are the reasons that a window turns into a sentence.
enum class Reason
{
    list_missing,       // there is no companion-keys.json
    signature_missing,  // there is companion-keys.json and no companion-keys.sig
    unreadable,         // a file could not be read: not a verdict on the list
    needs_newer_window, // a format, a critical name or a root key that this version does not know
    signature_invalid,  // the envelope is damaged, is for another purpose, does not verify, or names another list
    root_key_withdrawn, // the root key was withdrawn, or the list was signed outside the key's dates
    list_invalid,       // the list is not one this version writes: too large, bad JSON, a wrong type, a key that
                        // is not for the purpose `companion`, a test key in a list that a real root signed
    rolled_back,        // the serial is lower than one that was seen before
};

[[nodiscard]] constexpr std::string_view reason_name(Reason reason) noexcept
{
    switch (reason)
    {
    case Reason::list_missing:
        return "list_missing";
    case Reason::signature_missing:
        return "signature_missing";
    case Reason::unreadable:
        return "unreadable";
    case Reason::needs_newer_window:
        return "needs_newer_window";
    case Reason::signature_invalid:
        return "signature_invalid";
    case Reason::root_key_withdrawn:
        return "root_key_withdrawn";
    case Reason::list_invalid:
        return "list_invalid";
    case Reason::rolled_back:
        return "rolled_back";
    }
    return "unknown";
}

struct Failure
{
    Reason reason = Reason::list_invalid;
    // What was compared, in English, for a person. It may name a path or a key id, and it holds no text of the list
    // beyond that.
    std::string detail;
};

template <typename T>
using Outcome = std::expected<T, Failure>;

// One signing key of a list.
struct ListedKey
{
    // Lower-case letters, digits and hyphens, at most 64: the id that a manifest's signature names.
    std::string id;
    signed_file::PublicKey key{};
    // The window of signing times (`issued_at`) the key may sign for, and the time from which it is withdrawn.
    std::optional<signed_file::TimePoint> not_before;
    std::optional<signed_file::TimePoint> not_after;
    std::optional<signed_file::TimePoint> revoked_from;
    // Plain text for a person, such as who holds the key. Never shown as the window's own words.
    std::string note;

    friend bool operator==(const ListedKey&, const ListedKey&) = default;
};

struct KeyList
{
    int format = list_format;
    // A number that only grows: a window uses the highest it has seen.
    std::int64_t serial = 1;
    signed_file::TimePoint issued_at{};
    std::vector<ListedKey> keys;

    friend bool operator==(const KeyList&, const KeyList&) = default;
};

// The payload of companion-keys.sig. `list_sha512` is the SHA-512 of the exact bytes of companion-keys.json, 128
// lower-case hexadecimal characters.
struct Payload
{
    int format = payload_format;
    std::int64_t serial = 1;
    signed_file::TimePoint issued_at{};
    std::string list_sha512;

    friend bool operator==(const Payload&, const Payload&) = default;
};

// Reads companion-keys.json. The strict JSON reader at its depth of eight; `format` and `critical` are looked at
// first, so that a list made for a newer window is `needs_newer_window` whatever else it holds. Keys it does not know
// are ignored unless `critical` names them. Everything else that is wrong is `list_invalid`: a key whose purpose is
// not `companion` (a root key does not belong in the list), an id twice, `not_before` after `not_after`, a public key
// that is not 32 bytes of base64url.
[[nodiscard]] Outcome<KeyList> parse_key_list(std::string_view text);

// The text of a list, as `parse_key_list` reads it: indented, members in a fixed order, a line end at the end. A list
// that this version would refuse (see `parse_key_list`) is `list_invalid`.
[[nodiscard]] Outcome<std::string> write_key_list(const KeyList& list);

// Reads the payload of a signature. Unknown fields are ignored. `Error::newer_version` for a format that this version
// does not know, `Error::malformed` for anything else that is wrong.
[[nodiscard]] Result<Payload> parse_payload(std::span<const std::uint8_t> payload);

// The payload text, as `parse_payload` reads it (compact JSON, the keys in the order of the Payload).
[[nodiscard]] Result<std::string> write_payload(const Payload& value);

// For the owner's tool: the payload that signs `list_text`. The list must read (`parse_key_list`).
[[nodiscard]] Outcome<std::string> make_payload(std::string_view list_text);

// What a successful check found.
struct Verified
{
    KeyList list;
    Payload payload;
    // The root key that signed it.
    std::string root_key_id;
};

// Checks the two files over bytes, in this order, stopping at the first failure: the size of the list; the envelope;
// its signature against `root_keys` for the purpose `companion-keys` (the keys must be of the purpose
// `companion-root`), then the payload and the root key's dates against the payload's `issued_at`; the payload against
// the list's bytes (their SHA-512); the list, and its `serial` and `issued_at` against the payload's; and last the
// rule for test keys: a list that a root key whose id does not start with "test-" signed may not name a key whose id
// does, so that a published test key can never sign a companion in a release.
[[nodiscard]] Outcome<Verified> check_key_list(std::string_view list_text, std::string_view signature_text,
                                               std::span<const signed_file::TrustedKey> root_keys);

// The signing keys of a list as trusted keys of the purpose `companion`, with the dates of each entry, ready for
// `companion::Expect::keys`. `revoked_from` and the window of dates are the licence library's rule.
[[nodiscard]] std::vector<signed_file::TrustedKey> signing_keys(const KeyList& list);

// Whether `candidate` is to be used in place of `current`: a higher serial, or the same serial and a later
// `issued_at`. The same serial and the same time is not better, so the list found first stays.
[[nodiscard]] bool supersedes(const Verified& candidate, const Verified& current) noexcept;

// The file that holds the highest serial seen: `{"format": 1, "highest_serial": <number>}`. A window writes it and
// no command does. It is plain data that can be deleted: a missing, unreadable or damaged file is the state of
// nothing seen (serial 0), as with the licence clock.
struct SeenState
{
    std::int64_t highest_serial = 0;

    friend bool operator==(const SeenState&, const SeenState&) = default;
};

[[nodiscard]] Result<SeenState> parse_seen(std::string_view text);
[[nodiscard]] std::string write_seen(const SeenState& state);

} // namespace adl::licence::companion_keys
