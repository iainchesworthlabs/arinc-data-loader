// SPDX-License-Identifier: GPL-3.0-or-later OR BSD-2-Clause
// The fuzz harness for the manifest of a companion and for the file that signs it (adl/licence/companion.hpp). Both
// are files that anyone can put in a folder, so the readers must refuse bad input with a reason and never crash. The
// signature keeps a fuzzer away from the manifest reader and from the payload reader, so the same bytes are also
// signed with the published test key and given to them behind it. What a reader accepts must have the shape the
// format allows, and a manifest that it accepts must pass the check when it is signed for its own system and fail
// for another.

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
namespace cmp = adl::licence::companion;
namespace sf = adl::licence::signed_file;

// A manifest that is right, for the signature file and the payload to be given to.
constexpr std::string_view fixed_manifest =
    R"({"manifest_version":1,"id":"adl-pro","name":"Fuzz","version":"0.1.0","system":"linux-x64","seam":1,"critical":[],)"
    R"("tools":[{"name":"adl_rig","file":"bin/adl_rig","feature":"pro.automation","roles":["run_plan"]}],)"
    R"("files":[{"path":"bin/adl_rig","size":4,"sha512":")"
    "000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000"
    "00000000000000"
    R"("}]})";

[[nodiscard]] std::span<const std::uint8_t> as_bytes(std::string_view text) noexcept
{
    return {reinterpret_cast<const std::uint8_t*>(text.data()), text.size()};
}

[[nodiscard]] std::string signed_text(std::string_view payload)
{
    return sf::write(lic::signing::sign(cmp::purpose, lic::test_keys::companion_key_id, as_bytes(payload),
                                        lic::test_keys::companion_private_key()));
}

[[nodiscard]] std::string folded(std::string_view text)
{
    std::string out(text);
    std::ranges::transform(out, out.begin(),
                           [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; });
    return out;
}

void require(bool condition)
{
    if (!condition)
    {
        std::abort();
    }
}

// What a manifest that the reader accepted has to look like.
void require_well_formed(const cmp::Manifest& manifest)
{
    require(manifest.manifest_version == cmp::manifest_version && manifest.seam >= 1 &&
            manifest.seam <= cmp::seam_version);
    require(!manifest.id.empty() && manifest.id.size() <= 63 && !manifest.name.empty() && !manifest.version.empty() &&
            !manifest.system.empty());
    require(manifest.files.size() <= cmp::max_files && manifest.tools.size() <= cmp::max_tools);
    std::set<std::string> paths;
    for (const cmp::FileEntry& file : manifest.files)
    {
        require(cmp::is_listable_path(file.path) && cmp::is_sha512_hex(file.sha512) && file.size <= cmp::max_file_size);
        require(file.path.find('\\') == std::string::npos && file.path.find(':') == std::string::npos &&
                !file.path.starts_with('/') && file.path.find("..") == std::string::npos);
        require(paths.insert(folded(file.path)).second);
    }
    for (const cmp::Tool& tool : manifest.tools)
    {
        require(
            std::ranges::any_of(manifest.files, [&](const cmp::FileEntry& file) { return file.path == tool.file; }));
        require(tool.roles.size() <= cmp::max_roles);
    }
}

} // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    const std::string_view text(reinterpret_cast<const char*>(data), size);
    const std::span<const std::uint8_t> bytes(data, size);
    const lic::TimePoint when{std::chrono::sys_days{std::chrono::year{2026} / std::chrono::December / 17}};
    const auto trusted = lic::test_keys::companion_trusted();
    const auto release = sf::product_trust_list();

    // The hash of any bytes is the hash of the same bytes in two pieces.
    {
        cmp::Sha512 pieces;
        pieces.update(bytes.first(size / 3));
        pieces.update(bytes.subspan(size / 3));
        require(cmp::to_hex(pieces.finish()) == cmp::sha512_hex(bytes));
    }

    static_cast<void>(cmp::is_listable_path(text));

    // As companion.json.
    const auto manifest = cmp::parse_manifest(text);
    const auto payload_text = cmp::make_payload(text, when);
    if (manifest)
    {
        require_well_formed(*manifest);
        require(payload_text.has_value());
        const std::string signature = signed_text(*payload_text);
        const auto passed = cmp::check_signed_manifest(text, signature, {trusted, manifest->system});
        require(passed.has_value());
        require(passed->manifest == *manifest && passed->payload.id == manifest->id &&
                passed->payload.version == manifest->version && passed->key_id == lic::test_keys::companion_key_id);
        const auto elsewhere = cmp::check_signed_manifest(text, signature, {trusted, manifest->system + "x"});
        require(!elsewhere && elsewhere.error().reason == cmp::Reason::wrong_system);
        const auto unknown = cmp::check_signed_manifest(text, signature, {release, manifest->system});
        require(!unknown && unknown.error().reason == cmp::Reason::needs_newer_window);
    }
    else
    {
        require(!payload_text);
        const cmp::Reason why = manifest.error().reason;
        require(why == cmp::Reason::manifest_invalid || why == cmp::Reason::needs_newer_window);
        require(payload_text.error().reason == why);
        // Signed, it is refused for the same reason, and not before the signature has been read.
        const auto signed_hash =
            cmp::write_payload({cmp::payload_format, "adl-pro", "0.1.0", when, cmp::sha512_hex(text)});
        require(signed_hash.has_value());
        const auto refused = cmp::check_signed_manifest(text, signed_text(*signed_hash), {trusted, "linux-x64"});
        require(!refused);
        require(refused.error().reason == why);
    }

    // As companion.sig of a manifest that is right.
    static_cast<void>(cmp::check_signed_manifest(fixed_manifest, text, {trusted, "linux-x64"}));

    // As the payload of the signature, read directly and behind a signature that holds.
    if (const auto payload = cmp::parse_payload(bytes))
    {
        const auto written = cmp::write_payload(*payload);
        require(written.has_value());
        const auto again = cmp::parse_payload(as_bytes(*written));
        require(again.has_value() && *again == *payload);

        // The same payload made to name the right manifest is accepted, whatever else it said.
        cmp::Payload right = *payload;
        right.id = "adl-pro";
        right.version = "0.1.0";
        right.manifest_sha512 = cmp::sha512_hex(fixed_manifest);
        const auto right_text = cmp::write_payload(right);
        require(right_text.has_value());
        const auto passed =
            cmp::check_signed_manifest(fixed_manifest, signed_text(*right_text), {trusted, "linux-x64"});
        require(passed.has_value());
    }
    const auto behind = cmp::check_signed_manifest(fixed_manifest, signed_text(text), {trusted, "linux-x64"});
    require(!behind.has_value() || cmp::parse_payload(bytes).has_value());
    return 0;
}
