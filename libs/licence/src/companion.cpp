// SPDX-License-Identifier: GPL-3.0-or-later OR BSD-2-Clause
#include "adl/licence/companion.hpp"

#include "adl/licence/licence.hpp"
#include "json.hpp"

#include <monocypher-ed25519.h>

#include <algorithm>
#include <array>
#include <set>
#include <utility>

namespace adl::licence::companion
{

struct Sha512::State
{
    crypto_sha512_ctx context{};
};

Sha512::Sha512() : state_(std::make_unique<State>())
{
    crypto_sha512_init(&state_->context);
}

Sha512::~Sha512() = default;
Sha512::Sha512(Sha512&&) noexcept = default;
Sha512& Sha512::operator=(Sha512&&) noexcept = default;

void Sha512::update(std::span<const std::uint8_t> data) noexcept
{
    if (!data.empty())
    {
        crypto_sha512_update(&state_->context, data.data(), data.size());
    }
}

Digest Sha512::finish() noexcept
{
    Digest digest{};
    crypto_sha512_final(&state_->context, digest.data());
    return digest;
}

Digest sha512(std::span<const std::uint8_t> data) noexcept
{
    Sha512 hash;
    hash.update(data);
    return hash.finish();
}

std::string to_hex(const Digest& digest)
{
    constexpr std::string_view digits = "0123456789abcdef";
    std::string text;
    text.reserve(digest.size() * 2);
    for (const std::uint8_t byte : digest)
    {
        text.push_back(digits[byte >> 4U]);
        text.push_back(digits[byte & 0x0FU]);
    }
    return text;
}

std::string sha512_hex(std::span<const std::uint8_t> data)
{
    return to_hex(sha512(data));
}

std::string sha512_hex(std::string_view text)
{
    return sha512_hex(std::span(reinterpret_cast<const std::uint8_t*>(text.data()), text.size()));
}

bool is_sha512_hex(std::string_view text) noexcept
{
    return text.size() == 128 &&
           std::ranges::all_of(text, [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

namespace
{

constexpr std::int64_t max_number = 1'000;
constexpr std::size_t max_feature_length = 64;
constexpr std::size_t max_role_length = 32;
constexpr std::size_t max_version_length = 64;
constexpr std::size_t max_id_length = 63;
constexpr std::size_t max_system_length = 32;
constexpr std::size_t max_critical_name_length = 64;
constexpr std::size_t time_text_length = 20;

// The keys of companion.json that this version understands. A name in `critical` that is not here makes the
// manifest one for a newer window.
constexpr std::array<std::string_view, 9> known_manifest_keys{
    "manifest_version", "id", "name", "version", "system", "seam", "critical", "tools", "files"};

constexpr std::array<std::string_view, 6> known_payload_keys{"format",          "id",      "version", "issued_at",
                                                             "manifest_sha512", "critical"};

[[nodiscard]] std::unexpected<Failure> fail(Reason reason, std::string detail)
{
    return std::unexpected(Failure{reason, std::move(detail)});
}

[[nodiscard]] std::unexpected<Error> malformed()
{
    return std::unexpected(Error::malformed);
}

[[nodiscard]] char ascii_lower(char c) noexcept
{
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
}

[[nodiscard]] std::string folded(std::string_view text)
{
    std::string out(text);
    std::ranges::transform(out, out.begin(), ascii_lower);
    return out;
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

[[nodiscard]] bool is_version_text(std::string_view text) noexcept
{
    return !text.empty() && text.size() <= max_version_length &&
           std::ranges::all_of(text,
                               [](char c)
                               {
                                   return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                                          c == '.' || c == '-' || c == '+' || c == '_';
                               });
}

[[nodiscard]] bool is_windows_device_name(std::string_view name) noexcept
{
    // The device names Windows reads in any name that begins with them, before the first dot.
    const std::string base = folded(name.substr(0, name.find('.')));
    if (base == "con" || base == "prn" || base == "aux" || base == "nul")
    {
        return true;
    }
    return base.size() == 4 && (base.starts_with("com") || base.starts_with("lpt")) && base[3] >= '1' && base[3] <= '9';
}

[[nodiscard]] bool is_listable_name(std::string_view name) noexcept
{
    if (name.empty() || name.size() > max_name_length || name == "." || name == ".." || name.back() == '.' ||
        name.back() == ' ' || is_windows_device_name(name))
    {
        return false;
    }
    return std::ranges::none_of(name,
                                [](char c)
                                {
                                    const auto byte = static_cast<unsigned char>(c);
                                    return byte < 0x20 || byte == 0x7f || c == '\\' || c == ':' || c == '<' ||
                                           c == '>' || c == '"' || c == '|' || c == '?' || c == '*';
                                });
}

[[nodiscard]] Result<std::int64_t> number_in(const detail::JsonObject& object, std::string_view key,
                                             std::int64_t minimum, std::int64_t maximum)
{
    return detail::required_integer(object, key, minimum, maximum);
}

// The object an array entry is, or null.
[[nodiscard]] const detail::JsonObject* object_of(const detail::JsonValue& value) noexcept
{
    return value.as_object();
}

[[nodiscard]] Outcome<std::vector<Tool>> read_tools(const detail::JsonObject& object)
{
    const detail::JsonValue* member = detail::find(object, "tools");
    const detail::JsonArray* list = member == nullptr ? nullptr : member->as_array();
    if (list == nullptr || list->size() > max_tools)
    {
        return fail(Reason::manifest_invalid, "tools is missing, is not a list, or lists more than 16 programs");
    }
    std::vector<Tool> tools;
    for (const detail::JsonValue& item : *list)
    {
        const detail::JsonObject* entry = object_of(item);
        if (entry == nullptr)
        {
            return fail(Reason::manifest_invalid, "an entry of tools is not an object");
        }
        const auto name = detail::required_string(*entry, "name", max_id_length);
        const auto file = detail::required_string(*entry, "file", max_path_length);
        const auto feature = detail::required_string(*entry, "feature", max_feature_length);
        const auto roles = detail::string_list(*entry, "roles", max_roles, max_role_length);
        if (!name || !file || !feature || !roles || !detail::is_token(*name, max_id_length, "_-") ||
            !detail::is_token(*feature, max_feature_length, "._-") ||
            !std::ranges::all_of(*roles,
                                 [](const std::string& role) { return detail::is_token(role, max_role_length, "_-"); }))
        {
            return fail(Reason::manifest_invalid,
                        "an entry of tools has a name, file, feature or roles that is not allowed");
        }
        tools.push_back(Tool{*name, *file, *feature, *roles});
    }
    return tools;
}

[[nodiscard]] Outcome<std::vector<FileEntry>> read_files(const detail::JsonObject& object)
{
    const detail::JsonValue* member = detail::find(object, "files");
    const detail::JsonArray* list = member == nullptr ? nullptr : member->as_array();
    if (list == nullptr || list->size() > max_files)
    {
        return fail(Reason::manifest_invalid, "files is missing, is not a list, or lists more than 64 files");
    }
    std::vector<FileEntry> files;
    for (const detail::JsonValue& item : *list)
    {
        const detail::JsonObject* entry = object_of(item);
        if (entry == nullptr)
        {
            return fail(Reason::manifest_invalid, "an entry of files is not an object");
        }
        const auto path = detail::required_string(*entry, "path", max_path_length);
        const auto size = detail::required_integer(*entry, "size", 0, static_cast<std::int64_t>(max_file_size));
        const auto hash = detail::required_string(*entry, "sha512", 128);
        if (!path || !size || !hash || !is_sha512_hex(*hash))
        {
            return fail(Reason::manifest_invalid, "an entry of files has a path, size or sha512 that is not allowed");
        }
        if (!is_listable_path(*path))
        {
            return fail(Reason::manifest_invalid, "the path " + *path + " is not one that a manifest may list");
        }
        files.push_back(FileEntry{*path, static_cast<std::uint64_t>(*size), *hash});
    }
    return files;
}

// No path twice, none that differs from another only in ASCII case, and none that is a folder of another.
[[nodiscard]] Outcome<void> check_file_list(const std::vector<FileEntry>& files, const std::vector<Tool>& tools)
{
    std::set<std::string> seen;
    for (const FileEntry& file : files)
    {
        if (!seen.insert(folded(file.path)).second)
        {
            return fail(Reason::manifest_invalid, "the path " + file.path + " is listed twice, or twice but for case");
        }
    }
    for (const std::string& path : seen)
    {
        for (auto slash = path.find('/'); slash != std::string::npos; slash = path.find('/', slash + 1))
        {
            if (seen.contains(path.substr(0, slash)))
            {
                return fail(Reason::manifest_invalid, "the path " + path.substr(0, slash) +
                                                          " is listed as a file and is a folder of another file");
            }
        }
    }
    std::set<std::string> names;
    for (const Tool& tool : tools)
    {
        if (!names.insert(tool.name).second)
        {
            return fail(Reason::manifest_invalid, "the program " + tool.name + " is listed twice");
        }
        if (std::ranges::none_of(files, [&](const FileEntry& file) { return file.path == tool.file; }))
        {
            return fail(Reason::manifest_invalid,
                        "the file " + tool.file + " of the program " + tool.name + " is not in the list of files");
        }
    }
    return {};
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

} // namespace

bool is_listable_path(std::string_view path) noexcept
{
    if (path.empty() || path.size() > max_path_length || path.front() == '/' || path.back() == '/')
    {
        return false;
    }
    std::size_t start = 0;
    while (start <= path.size())
    {
        const auto slash = path.find('/', start);
        const auto end = slash == std::string_view::npos ? path.size() : slash;
        if (!is_listable_name(path.substr(start, end - start)))
        {
            return false;
        }
        if (slash == std::string_view::npos)
        {
            break;
        }
        start = slash + 1;
    }
    const std::string whole = folded(path);
    return whole != manifest_file_name && whole != signature_file_name;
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
    const auto format = number_in(*object, "format", 1, max_number);
    if (!format)
    {
        return malformed();
    }
    if (*format != payload_format)
    {
        return std::unexpected(Error::newer_version);
    }
    const auto critical = detail::string_list(*object, "critical", max_critical, max_critical_name_length);
    if (!critical)
    {
        return malformed();
    }
    for (const std::string& name : *critical)
    {
        if (std::ranges::find(known_payload_keys, name) == known_payload_keys.end())
        {
            return std::unexpected(Error::newer_version);
        }
    }

    const auto id = detail::required_string(*object, "id", max_id_length);
    const auto version = detail::required_string(*object, "version", max_version_length);
    const auto hash = detail::required_string(*object, "manifest_sha512", 128);
    const auto issued = required_time(*object, "issued_at");
    if (!id || !version || !hash || !issued || !detail::is_token(*id, max_id_length, "-") ||
        !is_version_text(*version) || !is_sha512_hex(*hash))
    {
        return malformed();
    }
    Payload value;
    value.id = *id;
    value.version = *version;
    value.issued_at = *issued;
    value.manifest_sha512 = *hash;
    return value;
}

Result<std::string> write_payload(const Payload& value)
{
    if (value.format != payload_format || !detail::is_token(value.id, max_id_length, "-") ||
        !is_version_text(value.version) || !is_sha512_hex(value.manifest_sha512))
    {
        return malformed();
    }
    const std::string issued = format_time(value.issued_at);
    if (issued.size() != time_text_length || !parse_time(issued))
    {
        return malformed();
    }
    std::string text = "{\"format\":" + std::to_string(value.format);
    text += ",\"id\":" + detail::quote(value.id);
    text += ",\"version\":" + detail::quote(value.version);
    text += ",\"issued_at\":" + detail::quote(issued);
    text += ",\"manifest_sha512\":" + detail::quote(value.manifest_sha512);
    text += "}";
    return text;
}

Outcome<Manifest> parse_manifest(std::string_view text)
{
    if (text.size() > max_manifest_size)
    {
        return fail(Reason::manifest_invalid, "companion.json is larger than 64 KiB");
    }
    const auto document = detail::parse_strict(text);
    const detail::JsonObject* object = document ? document->as_object() : nullptr;
    if (object == nullptr)
    {
        return fail(Reason::manifest_invalid, "companion.json is not one JSON object that the strict reader accepts");
    }

    // What makes a manifest one for a newer window comes first, so that nothing else in it is judged by the rules of
    // this version.
    const auto format = number_in(*object, "manifest_version", 1, max_number);
    if (!format)
    {
        return fail(Reason::manifest_invalid, "manifest_version is missing or is not a whole number from 1");
    }
    if (*format > manifest_version)
    {
        return fail(Reason::needs_newer_window, "manifest_version " + std::to_string(*format));
    }
    const auto critical = detail::string_list(*object, "critical", max_critical, max_critical_name_length);
    if (!critical)
    {
        return fail(Reason::manifest_invalid, "critical is not a list of names");
    }
    for (const std::string& name : *critical)
    {
        if (!detail::is_token(name, max_critical_name_length, "_-"))
        {
            return fail(Reason::manifest_invalid, "critical holds a name that is not allowed");
        }
        if (std::ranges::find(known_manifest_keys, name) == known_manifest_keys.end())
        {
            return fail(Reason::needs_newer_window, "critical names " + name);
        }
    }
    const auto seam = number_in(*object, "seam", 1, max_number);
    if (!seam)
    {
        return fail(Reason::manifest_invalid, "seam is missing or is not a whole number from 1");
    }
    if (*seam > seam_version)
    {
        return fail(Reason::needs_newer_window, "seam " + std::to_string(*seam));
    }

    const auto id = detail::required_string(*object, "id", max_id_length);
    const auto name = detail::required_string(*object, "name", max_name_length);
    const auto version = detail::required_string(*object, "version", max_version_length);
    const auto system = detail::required_string(*object, "system", max_system_length);
    if (!id || !detail::is_token(*id, max_id_length, "-"))
    {
        return fail(Reason::manifest_invalid, "id is missing or is not lower-case letters, digits and hyphens");
    }
    if (!name || !is_display_text(*name))
    {
        return fail(Reason::manifest_invalid, "name is missing, too long, or holds a control character");
    }
    if (!version || !is_version_text(*version))
    {
        return fail(Reason::manifest_invalid, "version is missing or is not a version text");
    }
    if (!system || !detail::is_token(*system, max_system_length, "-"))
    {
        return fail(Reason::manifest_invalid, "system is missing or is not a system name");
    }

    auto tools = read_tools(*object);
    if (!tools)
    {
        return std::unexpected(tools.error());
    }
    auto files = read_files(*object);
    if (!files)
    {
        return std::unexpected(files.error());
    }
    if (const auto listed = check_file_list(*files, *tools); !listed)
    {
        return std::unexpected(listed.error());
    }

    Manifest manifest;
    manifest.manifest_version = static_cast<int>(*format);
    manifest.id = *id;
    manifest.name = *name;
    manifest.version = *version;
    manifest.system = *system;
    manifest.seam = static_cast<int>(*seam);
    manifest.critical = *critical;
    manifest.tools = std::move(*tools);
    manifest.files = std::move(*files);
    return manifest;
}

Outcome<Verified> check_signed_manifest(std::string_view manifest_text, std::string_view signature_text,
                                        const Expect& expect)
{
    // Step 1, the size. The manifest is not parsed yet.
    if (manifest_text.size() > max_manifest_size)
    {
        return fail(Reason::manifest_invalid, "companion.json is larger than 64 KiB");
    }

    // Step 2: the envelope, which nothing but its five fields is read from before the signature is checked.
    const auto envelope = signed_file::parse(signature_text);
    if (!envelope)
    {
        return fail(envelope.error() == Error::newer_version ? Reason::needs_newer_window : Reason::signature_invalid,
                    std::string("companion.sig: ") + std::string(to_string(envelope.error())));
    }

    // Step 3: the signature, against the keys of this window for this purpose and no others.
    const auto key = signed_file::verify(*envelope, purpose, expect.keys);
    if (!key)
    {
        Reason why = Reason::signature_invalid;
        if (key.error() == Error::unknown_key || key.error() == Error::newer_version)
        {
            why = Reason::needs_newer_window;
        }
        else if (key.error() == Error::key_not_valid)
        {
            why = Reason::key_withdrawn;
        }
        return fail(why, "key " + envelope->key_id + ": " + std::string(to_string(key.error())));
    }
    const auto payload = parse_payload(envelope->payload);
    if (!payload)
    {
        return fail(payload.error() == Error::newer_version ? Reason::needs_newer_window : Reason::signature_invalid,
                    std::string("the signed payload: ") + std::string(to_string(payload.error())));
    }
    if (!signed_file::check_key_window(**key, payload->issued_at))
    {
        return fail(Reason::key_withdrawn, "key " + envelope->key_id + " was withdrawn or was not valid at " +
                                               format_time(payload->issued_at));
    }

    // Step 4: the payload names these bytes.
    if (sha512_hex(manifest_text) != payload->manifest_sha512)
    {
        return fail(Reason::signature_invalid, "the signature names another companion.json (the SHA-512 differs)");
    }

    // Step 5: the manifest, and what it has to say that the payload also says.
    auto manifest = parse_manifest(manifest_text);
    if (!manifest)
    {
        return std::unexpected(manifest.error());
    }
    if (manifest->id != payload->id || manifest->version != payload->version)
    {
        return fail(Reason::signature_invalid, "the id or the version of companion.json is not the signed one");
    }
    if (manifest->system != expect.system)
    {
        return fail(Reason::wrong_system,
                    "the manifest is for " + manifest->system + ", this is " + std::string(expect.system));
    }
    return Verified{std::move(*manifest), *payload, envelope->key_id};
}

Outcome<std::string> make_payload(std::string_view manifest_text, signed_file::TimePoint issued_at)
{
    const auto manifest = parse_manifest(manifest_text);
    if (!manifest)
    {
        return std::unexpected(manifest.error());
    }
    Payload value;
    value.id = manifest->id;
    value.version = manifest->version;
    value.issued_at = issued_at;
    value.manifest_sha512 = sha512_hex(manifest_text);
    auto text = write_payload(value);
    if (!text)
    {
        return fail(Reason::manifest_invalid,
                    "the payload cannot be written (the time is outside the years 2000 to 9999)");
    }
    return *text;
}

} // namespace adl::licence::companion
