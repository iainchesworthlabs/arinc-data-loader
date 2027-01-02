// SPDX-License-Identifier: GPL-3.0-or-later OR BSD-2-Clause
#include "adl/licence/test_keys.hpp"

#include <array>
#include <string>

namespace adl::licence::test_keys
{

namespace
{

// THROWAWAY TEST KEY: RFC 8032, section 7.1, test 1. Published in the RFC.
constexpr signing::Seed rfc8032_test1_seed{0x9d, 0x61, 0xb1, 0x9d, 0xef, 0xfd, 0x5a, 0x60, 0xba, 0x84, 0x4a,
                                           0xf4, 0x92, 0xec, 0x2c, 0xc4, 0x44, 0x49, 0xc5, 0x69, 0x7b, 0x32,
                                           0x69, 0x19, 0x70, 0x3b, 0xac, 0x03, 0x1c, 0xae, 0x7f, 0x60};

constexpr signed_file::PublicKey rfc8032_test1_public{0xd7, 0x5a, 0x98, 0x01, 0x82, 0xb1, 0x0a, 0xb7, 0xd5, 0x4b, 0xfe,
                                                      0xd3, 0xc9, 0x64, 0x07, 0x3a, 0x0e, 0xe1, 0x72, 0xf3, 0xda, 0xa6,
                                                      0x23, 0x25, 0xaf, 0x02, 0x1a, 0x68, 0xf7, 0x07, 0x51, 0x1a};

// THROWAWAY TEST KEY: RFC 8032, section 7.1, test 2. Published in the RFC.
constexpr signing::Seed rfc8032_test2_seed{0x4c, 0xcd, 0x08, 0x9b, 0x28, 0xff, 0x96, 0xda, 0x9d, 0xb6, 0xc3,
                                           0x46, 0xec, 0x11, 0x4e, 0x0f, 0x5b, 0x8a, 0x31, 0x9f, 0x35, 0xab,
                                           0xa6, 0x24, 0xda, 0x8c, 0xf6, 0xed, 0x4f, 0xb8, 0xa6, 0xfb};

constexpr signed_file::PublicKey rfc8032_test2_public{0x3d, 0x40, 0x17, 0xc3, 0xe8, 0x43, 0x89, 0x5a, 0x92, 0xb7, 0x0a,
                                                      0xa7, 0x4d, 0x1b, 0x7e, 0xbc, 0x9c, 0x98, 0x2c, 0xcf, 0x2e, 0xc4,
                                                      0x96, 0x8c, 0xc0, 0xcd, 0x55, 0xf1, 0x2a, 0xf4, 0x66, 0x0c};

// THROWAWAY TEST KEY: RFC 8032, section 7.1, test 3. Published in the RFC.
constexpr signing::Seed rfc8032_test3_seed{0xc5, 0xaa, 0x8d, 0xf4, 0x3f, 0x9f, 0x83, 0x7b, 0xed, 0xb7, 0x44,
                                           0x2f, 0x31, 0xdc, 0xb7, 0xb1, 0x66, 0xd3, 0x85, 0x35, 0x07, 0x6f,
                                           0x09, 0x4b, 0x85, 0xce, 0x3a, 0x2e, 0x0b, 0x44, 0x58, 0xf7};

constexpr signed_file::PublicKey rfc8032_test3_public{0xfc, 0x51, 0xcd, 0x8e, 0x62, 0x18, 0xa1, 0xa3, 0x8d, 0xa4, 0x7e,
                                                      0xd0, 0x02, 0x30, 0xf0, 0x58, 0x08, 0x16, 0xed, 0x13, 0xba, 0x33,
                                                      0x03, 0xac, 0x5d, 0xeb, 0x91, 0x15, 0x48, 0x90, 0x80, 0x25};

signed_file::TrustedKey make(std::string_view purpose)
{
    signed_file::TrustedKey key;
    key.key_id = std::string(key_id);
    key.purpose = std::string(purpose);
    key.key = rfc8032_test1_public;
    return key;
}

signed_file::TrustedKey make_companion()
{
    signed_file::TrustedKey key;
    key.key_id = std::string(companion_key_id);
    key.purpose = "companion";
    key.key = rfc8032_test2_public;
    return key;
}

signed_file::TrustedKey make_companion_root()
{
    signed_file::TrustedKey key;
    key.key_id = std::string(companion_root_key_id);
    key.purpose = "companion-root";
    key.key = rfc8032_test3_public;
    return key;
}

} // namespace

signing::Seed private_key()
{
    return rfc8032_test1_seed;
}

std::span<const signed_file::TrustedKey> trusted()
{
    static const std::array<signed_file::TrustedKey, 2> keys{make("licence"), make("revocations")};
    return keys;
}

signing::Seed companion_private_key()
{
    return rfc8032_test2_seed;
}

std::span<const signed_file::TrustedKey> companion_trusted()
{
    static const std::array<signed_file::TrustedKey, 1> keys{make_companion()};
    return keys;
}

signing::Seed companion_root_private_key()
{
    return rfc8032_test3_seed;
}

std::span<const signed_file::TrustedKey> companion_root_trusted()
{
    static const std::array<signed_file::TrustedKey, 1> keys{make_companion_root()};
    return keys;
}

} // namespace adl::licence::test_keys
