// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// A list of companion signing keys made for a test (adl/licence/companion_keys.hpp): written as the owner's tool
// writes it and signed with the published test root key `test-companion-root`, and put into a file system. Nothing
// here is a golden file.

#include "adl/licence/companion.hpp"
#include "adl/licence/companion_keys.hpp"
#include "adl/licence/sign.hpp"
#include "adl/licence/test_keys.hpp"
#include "fake_storage.hpp"

#include <chrono>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace adl::test
{

namespace ck = licence::companion_keys;

struct BuiltKeyList
{
    std::string list;
    std::string signature;
};

// 2026-12-17 10:00 UTC plus `days`: the time a list was issued.
[[nodiscard]] inline licence::signed_file::TimePoint list_time(int days = 0)
{
    using namespace std::chrono;
    return licence::signed_file::TimePoint{sys_days{year{2026} / December / day{17}} + std::chrono::days{days}} +
           hours{10};
}

[[nodiscard]] inline ck::ListedKey listed(std::string id, const licence::signed_file::PublicKey& key)
{
    ck::ListedKey entry;
    entry.id = std::move(id);
    entry.key = key;
    return entry;
}

// The test signing key `test-companion` as a listed key.
[[nodiscard]] inline ck::ListedKey listed_test_companion()
{
    return listed(std::string(licence::test_keys::companion_key_id), licence::test_keys::companion_trusted()[0].key);
}

[[nodiscard]] inline std::string sign_with(std::string_view payload, std::string_view key_id,
                                           const licence::signing::Seed& seed, std::string_view purpose = ck::purpose)
{
    return licence::signed_file::write(licence::signing::sign(
        purpose, key_id,
        std::span<const std::uint8_t>(reinterpret_cast<const std::uint8_t*>(payload.data()), payload.size()), seed));
}

// A list as the owner's tool writes it, signed by the test root. A list that the writer refuses throws.
[[nodiscard]] inline BuiltKeyList build_key_list(std::int64_t serial, std::vector<ck::ListedKey> keys, int days = 0)
{
    ck::KeyList list;
    list.serial = serial;
    list.issued_at = list_time(days);
    list.keys = std::move(keys);
    const auto text = ck::write_key_list(list);
    if (!text)
    {
        throw std::runtime_error("the list of the test is not one the writer accepts: " + text.error().detail);
    }
    const auto payload = ck::make_payload(*text);
    if (!payload)
    {
        throw std::runtime_error("the payload of the test list cannot be made: " + payload.error().detail);
    }
    return {*text, sign_with(*payload, licence::test_keys::companion_root_key_id,
                             licence::test_keys::companion_root_private_key())};
}

// The two files in `folder`.
inline void put(fake::MemoryFileSystem& files, const BuiltKeyList& built, std::string_view folder)
{
    files.put(std::string(folder) + "/companion-keys.json", built.list);
    files.put(std::string(folder) + "/companion-keys.sig", built.signature);
}

[[nodiscard]] inline std::span<const licence::signed_file::TrustedKey> test_roots()
{
    return licence::test_keys::companion_root_trusted();
}

} // namespace adl::test
