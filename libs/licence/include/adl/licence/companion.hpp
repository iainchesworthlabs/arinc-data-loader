// SPDX-License-Identifier: GPL-3.0-or-later OR BSD-2-Clause
#pragma once

// The manifest of a companion and the checks that need no file system (docs/plan/companion-seam.md, section 5).
//
// A companion is a folder of programs with two files that describe it: `companion.json`, the manifest, which
// lists every file of the folder with its size and SHA-512, and `companion.sig`, a signed-file envelope
// (signed_file.hpp) of the purpose `companion` whose payload names the manifest by the SHA-512 of its exact
// bytes. A window that finds the folder checks it in the order of section 5.3 and stops at the first failure.
// This header holds steps 1 to 5 over bytes, and the SHA-512 that step 6 needs. Step 6, the files of the folder
// themselves, is adl::companion (libs/companion), which takes a file system.
//
// Every failure is a `Reason`, the one word that a window turns into a sentence, and a `detail` in English for a
// person who asks what was compared. The detail is never a promise: a program tests the reason.

#include "adl/licence/error.hpp"
#include "adl/licence/signed_file.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace adl::licence::companion
{

// The purpose of the envelope, which is inside what the signature covers: a licence never passes as a manifest.
inline constexpr std::string_view purpose = "companion";

// The two files that make a folder a companion, and the only files a manifest may leave out of its list.
inline constexpr std::string_view manifest_file_name = "companion.json";
inline constexpr std::string_view signature_file_name = "companion.sig";

// The format of companion.json that this version reads (`manifest_version`), the number of the seam it speaks
// (`seam`) and the format of the payload of companion.sig. A larger number is a file made for a newer window.
inline constexpr int manifest_version = 1;
inline constexpr int seam_version = 1;
inline constexpr int payload_format = 1;

// Limits. The manifest is at most the size of any signed file, 64 KiB.
inline constexpr std::size_t max_manifest_size = signed_file::max_file_size;
inline constexpr std::size_t max_files = 64;
inline constexpr std::size_t max_tools = 16;
inline constexpr std::size_t max_roles = 8;
inline constexpr std::size_t max_critical = 16;
// The longest path of a listed file, in bytes of UTF-8, and the longest name in it.
inline constexpr std::size_t max_path_length = 240;
inline constexpr std::size_t max_name_length = 128;
// The largest size a file may be listed with: 1 GiB.
inline constexpr std::uint64_t max_file_size = std::uint64_t{1} << 30;

// SHA-512 (FIPS 180-4), by Monocypher.
using Digest = std::array<std::uint8_t, 64>;

class Sha512
{
public:
    Sha512();
    ~Sha512();
    Sha512(Sha512&&) noexcept;
    Sha512& operator=(Sha512&&) noexcept;
    Sha512(const Sha512&) = delete;
    Sha512& operator=(const Sha512&) = delete;

    void update(std::span<const std::uint8_t> data) noexcept;
    // The hash of everything given. The object is not used after it.
    [[nodiscard]] Digest finish() noexcept;

private:
    struct State;
    std::unique_ptr<State> state_;
};

[[nodiscard]] Digest sha512(std::span<const std::uint8_t> data) noexcept;

// 128 lower-case hexadecimal characters, the only form a manifest or a payload writes or reads.
[[nodiscard]] std::string to_hex(const Digest& digest);
[[nodiscard]] std::string sha512_hex(std::span<const std::uint8_t> data);
[[nodiscard]] std::string sha512_hex(std::string_view text);
[[nodiscard]] bool is_sha512_hex(std::string_view text) noexcept;

// Why a companion was refused. These are the reasons of section 5.3 and of section 7 of the plan.
enum class Reason
{
    manifest_missing,   // there is no companion.json: the folder is not a companion
    signature_missing,  // there is no companion.sig
    unreadable,         // a file could not be read or a folder could not be listed: not a verdict on the files
    needs_newer_window, // a manifest format, a seam, a critical name, a signing key or a payload format that
                        // this version does not know
    signature_invalid,  // the envelope is damaged, is for another purpose, does not verify, or names another
                        // manifest
    key_withdrawn,      // the key was withdrawn, or the manifest was signed outside the key's dates
    manifest_invalid,   // the manifest is not one this version writes: too large, bad JSON, a wrong type, a
                        // path that is not allowed
    wrong_system,       // the manifest is for another system
    files_differ,       // a listed file is missing or changed, or the folder holds a file the list does not
    keys_unavailable,   // no list of signing keys was found, or none is valid (companion_keys.hpp): a window has no key
                        // to check the signature against. `check_signed_manifest` never says it: the window's search
                        // does, for a folder it did not check
};

[[nodiscard]] constexpr std::string_view reason_name(Reason reason) noexcept
{
    switch (reason)
    {
    case Reason::manifest_missing:
        return "manifest_missing";
    case Reason::signature_missing:
        return "signature_missing";
    case Reason::unreadable:
        return "unreadable";
    case Reason::needs_newer_window:
        return "needs_newer_window";
    case Reason::signature_invalid:
        return "signature_invalid";
    case Reason::key_withdrawn:
        return "key_withdrawn";
    case Reason::manifest_invalid:
        return "manifest_invalid";
    case Reason::wrong_system:
        return "wrong_system";
    case Reason::files_differ:
        return "files_differ";
    case Reason::keys_unavailable:
        return "keys_unavailable";
    }
    return "unknown";
}

struct Failure
{
    Reason reason = Reason::manifest_invalid;
    // What was compared, in English, for a person. It may name a path or a key id, and it holds no text of the
    // manifest beyond that.
    std::string detail;
};

template <typename T>
using Outcome = std::expected<T, Failure>;

// The payload of companion.sig. `manifest_sha512` is the SHA-512 of the exact bytes of companion.json.
struct Payload
{
    int format = payload_format;
    std::string id;
    std::string version;
    signed_file::TimePoint issued_at{};
    std::string manifest_sha512;

    friend bool operator==(const Payload&, const Payload&) = default;
};

// Reads a payload. Unknown fields are ignored. Error::newer_version for a format or a `critical` name that this
// version does not know, Error::malformed for anything else that is wrong.
[[nodiscard]] Result<Payload> parse_payload(std::span<const std::uint8_t> payload);

// The payload text, as `parse_payload` reads it (compact JSON, the keys in the order of the Payload).
[[nodiscard]] Result<std::string> write_payload(const Payload& value);

struct FileEntry
{
    // Relative to the companion's folder, '/' between names. See `is_listable_path`.
    std::string path;
    std::uint64_t size = 0;
    // The SHA-512 of the file, 128 lower-case hexadecimal characters.
    std::string sha512;

    friend bool operator==(const FileEntry&, const FileEntry&) = default;
};

struct Tool
{
    // The program's name, written without an extension: lower-case letters, digits, '_' and '-'.
    std::string name;
    // The path of the program, one of the listed files.
    std::string file;
    // The licence feature the program asks for. The window never tests it.
    std::string feature;
    // The roles of the window that the program fills. A role this version does not know is kept here, and the
    // caller ignores it.
    std::vector<std::string> roles;

    friend bool operator==(const Tool&, const Tool&) = default;
};

struct Manifest
{
    int manifest_version = companion::manifest_version;
    std::string id;
    std::string name;
    std::string version;
    std::string system;
    int seam = seam_version;
    std::vector<std::string> critical;
    std::vector<Tool> tools;
    std::vector<FileEntry> files;

    friend bool operator==(const Manifest&, const Manifest&) = default;
};

// Whether a text is a path that a manifest may list: relative, '/' between names, UTF-8, at most
// `max_path_length` bytes, no empty name, no "." or ".." and no name that Windows would read as another
// (a trailing dot or space, a device name such as `con` or `nul.txt`), no drive letter or alternate data stream
// (any ':'), no backslash, no control character and none of `<>"|?*`. The two files of the companion itself are
// not listable.
[[nodiscard]] bool is_listable_path(std::string_view path) noexcept;

// Reads companion.json (step 5, except that the system is not compared). The strict JSON reader at its depth of
// eight; `manifest_version`, `critical` and `seam` are looked at first, so that a manifest made for a newer window
// is `needs_newer_window` whatever else it holds. Keys it does not know are ignored unless `critical` names them.
// Everything else that is wrong is `manifest_invalid`. The file list is checked as section 5.3 step 6 says that a
// list is: listable paths, none twice, none only in case (ASCII letters), none inside another, and every tool's
// file in it.
[[nodiscard]] Outcome<Manifest> parse_manifest(std::string_view text);

// What a window knows, for the check.
struct Expect
{
    // The keys it trusts: the keys of the purpose `companion` of the list of signing keys that the window uses
    // (companion_keys.hpp, `signing_keys`); a test gives its test key directly.
    std::span<const signed_file::TrustedKey> keys;
    // The system this window runs on: `windows-x64`, `linux-x64` or `macos-arm64`.
    std::string_view system;
};

// What a successful check found.
struct Verified
{
    Manifest manifest;
    Payload payload;
    // The key that signed it (its id is for the window to say who signed).
    std::string key_id;
};

// Steps 1 to 5 of section 5.3 over the bytes of the two files, in this order, stopping at the first failure:
// the size of the manifest; the envelope; its signature against `expect.keys` for the purpose `companion`, then
// the payload and the key's dates against the payload's `issued_at`; the payload against the manifest bytes
// (their SHA-512) and its `id` and `version`; the manifest; and its system. The files of the folder are not
// looked at.
//
// A key id that no trusted key has, an envelope or payload format that is newer, and a bad signature are told
// apart as the plan says: `needs_newer_window`, `needs_newer_window` and `signature_invalid`.
[[nodiscard]] Outcome<Verified> check_signed_manifest(std::string_view manifest_text, std::string_view signature_text,
                                                      const Expect& expect);

// For the owner's tool: the payload text that signs `manifest_text`. The manifest must read (`parse_manifest`),
// so that nothing is signed that a window would refuse.
[[nodiscard]] Outcome<std::string> make_payload(std::string_view manifest_text, signed_file::TimePoint issued_at);

} // namespace adl::licence::companion
