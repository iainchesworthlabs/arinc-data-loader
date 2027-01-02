// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// A companion made for a test: a manifest that lists the files it is given, signed with the published test key
// `test-companion` as the owner's tool signs one, and written into a file system or onto the disk. Nothing here is
// a golden file: the programs of the runner's tests are built by the tests themselves, so their hashes are made at
// run time.

#include "adl/licence/companion.hpp"
#include "adl/licence/sign.hpp"
#include "adl/licence/test_keys.hpp"
#include "fake_storage.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace adl::test
{

struct ToolSpec
{
    std::string name;
    std::string file;
    std::string feature = "pro.records";
    std::vector<std::string> roles;
};

struct BuiltCompanion
{
    std::string id = "adl-pro";
    std::string manifest;
    std::string signature;
    std::vector<std::pair<std::string, std::string>> files; // path -> bytes
};

[[nodiscard]] inline std::string json_list(const std::vector<std::string>& words)
{
    std::string out = "[";
    for (std::size_t i = 0; i < words.size(); ++i)
    {
        out += (i == 0 ? "\"" : ",\"") + words[i] + "\"";
    }
    return out + "]";
}

[[nodiscard]] inline std::string manifest_text(std::string_view id, std::string_view system, std::string_view version,
                                               const std::vector<ToolSpec>& tools,
                                               const std::vector<std::pair<std::string, std::string>>& files)
{
    namespace cmp = adl::licence::companion;
    std::string text = R"({"manifest_version":1,"id":")" + std::string(id) + R"(","name":"Test tools","version":")" +
                       std::string(version) + R"(","system":")" + std::string(system) +
                       R"(","seam":1,"critical":[],"tools":[)";
    for (std::size_t i = 0; i < tools.size(); ++i)
    {
        text += (i == 0 ? "" : ",");
        text += R"({"name":")" + tools[i].name + R"(","file":")" + tools[i].file + R"(","feature":")" +
                tools[i].feature + R"(","roles":)" + json_list(tools[i].roles) + "}";
    }
    text += R"(],"files":[)";
    for (std::size_t i = 0; i < files.size(); ++i)
    {
        text += (i == 0 ? "" : ",");
        text += R"({"path":")" + files[i].first + R"(","size":)" + std::to_string(files[i].second.size()) +
                R"(,"sha512":")" + cmp::sha512_hex(files[i].second) + "\"}";
    }
    return text + "]}";
}

// 2026-12-17 10:00 UTC, when the test companions were signed.
[[nodiscard]] inline licence::signed_file::TimePoint signing_time()
{
    using namespace std::chrono;
    return licence::signed_file::TimePoint{sys_days{year{2026} / December / day{17}}} + hours{10};
}

// companion.sig for a manifest, as the owner's tool writes it. A manifest that the reader refuses throws.
[[nodiscard]] inline std::string sign_manifest(std::string_view manifest)
{
    namespace cmp = adl::licence::companion;
    const auto payload = cmp::make_payload(manifest, signing_time());
    if (!payload)
    {
        throw std::runtime_error("the manifest of the test companion is not one the reader accepts: " +
                                 payload.error().detail);
    }
    const auto* bytes = reinterpret_cast<const std::uint8_t*>(payload->data());
    return licence::signed_file::write(licence::signing::sign(cmp::purpose, licence::test_keys::companion_key_id,
                                                              std::span<const std::uint8_t>(bytes, payload->size()),
                                                              licence::test_keys::companion_private_key()));
}

[[nodiscard]] inline BuiltCompanion build_companion(std::string_view id, std::string_view system,
                                                    const std::vector<ToolSpec>& tools,
                                                    std::vector<std::pair<std::string, std::string>> files,
                                                    std::string_view version = "0.1.0")
{
    BuiltCompanion built;
    built.id = std::string(id);
    built.files = std::move(files);
    built.manifest = manifest_text(id, system, version, tools, built.files);
    built.signature = sign_manifest(built.manifest);
    return built;
}

inline void put(fake::MemoryFileSystem& files, const BuiltCompanion& built, std::string_view folder)
{
    files.put(std::string(folder) + "/companion.json", built.manifest);
    files.put(std::string(folder) + "/companion.sig", built.signature);
    for (const auto& [path, bytes] : built.files)
    {
        files.put(std::string(folder) + "/" + path, bytes);
    }
}

inline void write_file(const std::filesystem::path& path, std::string_view bytes)
{
    std::filesystem::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

inline void write_to_disk(const BuiltCompanion& built, const std::filesystem::path& folder)
{
    write_file(folder / "companion.json", built.manifest);
    write_file(folder / "companion.sig", built.signature);
    for (const auto& [path, bytes] : built.files)
    {
        write_file(folder / std::filesystem::path(std::u8string(path.begin(), path.end())), bytes);
    }
}

} // namespace adl::test
