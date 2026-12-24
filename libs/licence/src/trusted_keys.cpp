// SPDX-License-Identifier: GPL-3.0-or-later OR BSD-2-Clause
#include "adl/licence/signed_file.hpp"

#include <array>
#include <optional>

// The public keys this program trusts for a licence and for a revocation list. Public halves only: a
// private key is never in this repository.
//
// ARINC Data Loader has two signing keys and two standbys, made by the owner with `adl_licence_owner keygen`
// (docs/licence-owner-tool.md): `lic-2026-a` signs licences and `rev-2026-a` signs revocation lists, and
// `lic-2026-b` and `rev-2026-b` are the standbys, in the list from the start so that a leak of the first
// pair can be answered with a release that marks it `revoked_from`, at once and without a new key having to
// reach every program first.
//
// The shop has a key and a standby of its own, `adl-shop-2026-a` and `adl-shop-2026-b`. They sign licences and not
// revocation lists, so a fault in the shop cannot withdraw a licence, and a release can withdraw them without a change to
// the owner's keys. The private halves are in AWS KMS and cannot be exported.
//
// There is no key of the purpose `companion` here, and there will be none: the keys that sign companions are not
// compiled in one by one. They are in a signed list (`companion-keys.json` and `companion-keys.sig`,
// libs/licence/include/adl/licence/companion_keys.hpp) that a window finds beside a companion or in the user's data
// folder, so that a signing key can be added, rotated and withdrawn without a new release of the programs. What is
// compiled in is the trust anchor of that list: the public keys of the purpose `companion-root`, in `builtin_root_keys`
// below. A key of that purpose signs the list and nothing else. See docs/plan/companion-seam.md, sections 5.4 and 5.6,
// and docs/licence-owner-tool.md.
//
// When a key is rotated out the entry gets a `not_after`, and when one leaks it gets a `revoked_from`
// (signed_file.hpp). The keys of another product that shares this library are not here: each product
// has keys of its own, so that a leak of one cannot touch the other.

namespace adl::licence::signed_file
{

std::span<const TrustedKey> builtin_keys()
{
    // Every key is in force from the start, with no end and nothing withdrawn: the three fields after the key.
    // They are written out so that no field of a key is left to a default.
    constexpr TimePoint always = TimePoint::min();
    constexpr TimePoint never = TimePoint::max();
    static const std::array<TrustedKey, 6> keys{{
        // lic-2026-a: licence. Made on 2026-11-21 with adl_licence_owner keygen; the private half is the owner's alone.
        TrustedKey{"lic-2026-a",
                   "licence",
                   {0x8e, 0x4d, 0xa2, 0x74, 0xde, 0x8d, 0xbf, 0xa6, 0x2c, 0x64, 0xb6, 0x4a, 0x0b, 0x6a, 0x36, 0x9b,
                    0x1b, 0xf7, 0xf6, 0x60, 0xfc, 0x00, 0xf6, 0xaa, 0x1b, 0x63, 0x5a, 0xd1, 0x80, 0xea, 0x53, 0x55},
                   always,
                   never,
                   std::nullopt},
        // rev-2026-a: revocations. Made on 2026-11-21 with adl_licence_owner keygen; the private half is the owner's
        // alone.
        TrustedKey{"rev-2026-a",
                   "revocations",
                   {0xac, 0xe6, 0x66, 0x57, 0x83, 0x67, 0x05, 0x1b, 0x5e, 0xc7, 0x37, 0x90, 0x8e, 0xde, 0xa9, 0xb2,
                    0x41, 0xe4, 0x5a, 0x40, 0x31, 0xb4, 0x93, 0x44, 0xa7, 0x6a, 0x8a, 0xb2, 0x0a, 0xa3, 0x19, 0xf6},
                   always,
                   never,
                   std::nullopt},
        // lic-2026-b: licence. Made on 2026-11-21 with adl_licence_owner keygen; the private half is the owner's alone.
        TrustedKey{"lic-2026-b",
                   "licence",
                   {0x46, 0x9e, 0xc3, 0x9a, 0xd1, 0xf8, 0x90, 0x09, 0x42, 0xdc, 0x99, 0x64, 0x69, 0xbc, 0x9e, 0xff,
                    0xf5, 0x95, 0x11, 0x26, 0x3f, 0xb9, 0x32, 0x0b, 0x90, 0x70, 0x27, 0x82, 0x1d, 0xb2, 0x8c, 0x06},
                   always,
                   never,
                   std::nullopt},
        // rev-2026-b: revocations. Made on 2026-11-21 with adl_licence_owner keygen; the private half is the owner's
        // alone.
        TrustedKey{"rev-2026-b",
                   "revocations",
                   {0x07, 0x97, 0x72, 0x4f, 0xfe, 0xa1, 0xa5, 0x23, 0xd6, 0x4a, 0xb4, 0xc5, 0x0f, 0xe1, 0x00, 0x7b,
                    0x77, 0x2e, 0xf2, 0x9f, 0x6b, 0xa6, 0x51, 0x0d, 0x34, 0x50, 0x66, 0x81, 0xe2, 0x8d, 0x17, 0x37},
                   always,
                   never,
                   std::nullopt},
        // adl-shop-2026-a: licence, for the shop only. Made on 2026-12-24 in AWS KMS, which never gives out the private half.
        TrustedKey{"adl-shop-2026-a",
                   "licence",
                   {0xa7, 0x51, 0xb6, 0x40, 0x89, 0xa9, 0x0b, 0x5f, 0xd6, 0x4e, 0x43, 0x49, 0x2a, 0x31, 0x70, 0xe8,
                    0xd0, 0xfa, 0xd0, 0xc4, 0x91, 0xd1, 0xae, 0x7e, 0x86, 0xfd, 0xdb, 0xdc, 0xd6, 0x64, 0x00, 0x04},
                   always,
                   never,
                   std::nullopt},
        // adl-shop-2026-b: licence, for the shop only. Made on 2026-12-24 in AWS KMS, which never gives out the private half.
        TrustedKey{"adl-shop-2026-b",
                   "licence",
                   {0x94, 0xbb, 0xe9, 0x57, 0x54, 0x3a, 0xc6, 0xb6, 0x80, 0x14, 0x4e, 0xff, 0x42, 0xe6, 0x31, 0x04,
                    0x36, 0xce, 0xc3, 0xe5, 0xfe, 0x30, 0xa1, 0xf3, 0x29, 0x25, 0xd1, 0x23, 0x2b, 0xe5, 0x2a, 0xc4},
                   always,
                   never,
                   std::nullopt},
    }};
    return keys;
}

std::span<const TrustedKey> builtin_root_keys()
{
    // The two root keys of the purpose `companion-root`: `root-a` signs the list of the keys that sign companions, and
    // `root-b` is in reserve. Made on 2026-12-17 with `adl_licence_owner keygen --purpose companion-root`
    // (docs/licence-owner-tool.md); the private halves are the owner's alone. A root key that leaks gets a
    // `revoked_from` in a release (`TimePoint::min()` withdraws it outright), and `root-b` takes its place, so a
    // release is needed for that and for nothing else about the keys that sign companions. `always` and `never` are
    // `TimePoint::min()` and `TimePoint::max()`, as in `builtin_keys`.
    constexpr TimePoint always = TimePoint::min();
    constexpr TimePoint never = TimePoint::max();
    static const std::array<TrustedKey, 2> keys{{
        TrustedKey{"root-a",
                   "companion-root",
                   {0x8d, 0xb7, 0x00, 0x8a, 0xd8, 0xd8, 0x87, 0x13, 0x5a, 0x15, 0x4d, 0xcf, 0x36, 0xa9, 0xe2, 0xfe,
                    0x4b, 0xe5, 0x47, 0x7f, 0xcc, 0x73, 0x6a, 0xde, 0x7b, 0x1e, 0x98, 0x84, 0x0d, 0x2e, 0x1d, 0x09},
                   always,
                   never,
                   std::nullopt},
        TrustedKey{"root-b",
                   "companion-root",
                   {0xa5, 0x98, 0x39, 0xb9, 0xa0, 0xe5, 0x11, 0x33, 0x6e, 0xd5, 0x23, 0x90, 0xae, 0x5e, 0x8f, 0x15,
                    0xce, 0xd1, 0x87, 0x3c, 0x4c, 0x13, 0xe8, 0x7b, 0xdc, 0xeb, 0x50, 0xf5, 0x9b, 0xe7, 0x69, 0x21},
                   always,
                   never,
                   std::nullopt},
    }};
    return keys;
}

} // namespace adl::licence::signed_file
