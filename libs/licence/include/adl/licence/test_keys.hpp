// SPDX-License-Identifier: GPL-3.0-or-later OR BSD-2-Clause
#pragma once

// Throwaway key pairs for the tests and for the owner's tool in its test mode. The first is the key of test
// vector 1 of RFC 8032, whose private half is printed in the RFC, so it protects nothing. Its key id
// starts with "test-", which `signed_file::product_trust_list` never returns. The second, for the companion
// manifests, is the key of test vector 2, and the third, for the list of companion signing keys, is the key of test
// vector
// 3. No program links this part (adl_licence_test_keys).

#include "adl/licence/sign.hpp"
#include "adl/licence/signed_file.hpp"

#include <span>
#include <string_view>

namespace adl::licence::test_keys
{

inline constexpr std::string_view key_id = "test-rfc8032-1";

// THROWAWAY TEST KEY. The private key of RFC 8032, section 7.1, test 1.
[[nodiscard]] signing::Seed private_key();

// The test key as a trusted key for the `licence` and `revocations` purposes.
[[nodiscard]] std::span<const signed_file::TrustedKey> trusted();

// The test key for the `companion` purpose, apart from the one above, as a companion key is apart from the licence
// key: the key of test vector 2 of RFC 8032, whose private half is printed in the RFC too. Its key id starts with
// "test-", so `signed_file::product_trust_list` never returns it, and a window of a release refuses a manifest it
// signs. `trusted()` does not hold it: a test that wants it asks for it.
inline constexpr std::string_view companion_key_id = "test-companion";

// THROWAWAY TEST KEY. The private key of RFC 8032, section 7.1, test 2.
[[nodiscard]] signing::Seed companion_private_key();

// The companion test key as a trusted key for the `companion` purpose only.
[[nodiscard]] std::span<const signed_file::TrustedKey> companion_trusted();

// The test key for the `companion-root` purpose, which signs the list of the keys that sign companions
// (companion_keys.hpp): the key of test vector 3 of RFC 8032, whose private half is printed in the RFC too. Its key
// id starts with "test-", so `signed_file::product_root_keys` never returns it, and a window of a release refuses a
// list it signs. A list that it signs may name test keys, as `test-companion`; a list that a real root key signs
// may not.
inline constexpr std::string_view companion_root_key_id = "test-companion-root";

// THROWAWAY TEST KEY. The private key of RFC 8032, section 7.1, test 3.
[[nodiscard]] signing::Seed companion_root_private_key();

// The companion-root test key as a trusted key for the `companion-root` purpose only.
[[nodiscard]] std::span<const signed_file::TrustedKey> companion_root_trusted();

} // namespace adl::licence::test_keys
