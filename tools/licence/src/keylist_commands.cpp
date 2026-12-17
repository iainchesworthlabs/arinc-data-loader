// SPDX-License-Identifier: GPL-3.0-or-later OR BSD-2-Clause
#include "adl/licence/companion.hpp"
#include "adl/licence/companion_keys.hpp"
#include "adl/licence/licence.hpp"
#include "adl/licence/sign.hpp"
#include "adl/licence/signed_file.hpp"
#include "adl/licence/test_keys.hpp"
#include "commands.hpp"
#include "files.hpp"
#include "messages.hpp"
#include "options.hpp"
#include "public_key.hpp"
#include "report.hpp"
#include "signing.hpp"
#include "utf8.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <optional>
#include <ostream>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// The commands for the list of the keys that sign companions (adl/licence/companion_keys.hpp): write a list, add a key
// to it, withdraw one, check it, and sign it with a key of the purpose `companion-root`. A list is plain JSON that a
// person can also write by hand; `check-keylist` is what holds a hand-written list to what a window reads.

namespace adl::licence_owner
{

namespace lic = adl::licence;
namespace kl = adl::licence::companion_keys;
namespace sf = adl::licence::signed_file;
namespace fs = std::filesystem;

namespace
{

// A public key file is one line of about 150 characters.
constexpr std::size_t max_public_key_file_size = 4096;

[[nodiscard]] std::span<const std::uint8_t> as_bytes(std::string_view text) noexcept
{
    return {reinterpret_cast<const std::uint8_t*>(text.data()), text.size()};
}

[[nodiscard]] std::string refusal_text(const kl::Failure& failure)
{
    std::string text(kl::reason_name(failure.reason));
    if (!failure.detail.empty())
    {
        text += ": " + failure.detail;
    }
    return text;
}

// The time an option holds, nothing when it was not given, or the sentence for a usage error.
[[nodiscard]] std::expected<std::optional<lic::TimePoint>, std::string> time_option(const Options& options,
                                                                                    std::string_view name)
{
    if (!options.has(name))
    {
        return std::optional<lic::TimePoint>{};
    }
    const auto parsed = lic::parse_time(options.value(name));
    if (!parsed)
    {
        return std::unexpected(format(message::bad_time, {name}));
    }
    return std::optional<lic::TimePoint>{*parsed};
}

[[nodiscard]] lic::TimePoint now_time()
{
    return std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
}

// The list in the file the option names, as a window reads it, or the sentence to print.
[[nodiscard]] std::expected<kl::KeyList, std::string> read_list(const Options& options, std::string_view option,
                                                                std::string* text_out = nullptr)
{
    const std::string name = options.value(option);
    const auto text = read_file(path_from_utf8(name), kl::max_list_size);
    if (!text)
    {
        return std::unexpected(format(message::cannot_read, {name, text.error()}));
    }
    auto list = kl::parse_key_list(*text);
    if (!list)
    {
        return std::unexpected(format(message::list_refused, {name, refusal_text(list.error())}));
    }
    if (text_out != nullptr)
    {
        *text_out = *text;
    }
    return std::move(*list);
}

// Writes `list` to the new file `out_name` and reads it back as a window does. If anything fails the file is removed.
// Prints what was written, and returns the exit code.
[[nodiscard]] int write_list(const Console& console, const std::string& out_name, const kl::KeyList& list)
{
    const auto text = kl::write_key_list(list);
    if (!text)
    {
        return fail(console, format(message::list_refused, {out_name, refusal_text(text.error())}));
    }
    const fs::path out = path_from_utf8(out_name);
    if (const auto written = write_new_file(out, *text, false); !written)
    {
        return fail(console, format(message::cannot_write, {out_name, written.error()}));
    }
    const auto back = read_file(out, kl::max_list_size);
    std::optional<std::string> problem;
    if (!back)
    {
        problem = back.error();
    }
    else if (const auto again = kl::parse_key_list(*back); !again)
    {
        problem = refusal_text(again.error());
    }
    else if (*again != list || *back != *text)
    {
        problem = std::string(message::read_back_differs);
    }
    if (problem)
    {
        remove_file(out);
        return fail(console, format(message::read_back_failed, {out_name, *problem}));
    }
    console.out << format(message::wrote_file, {out_name}) << '\n';
    console.out << "Bytes: " << text->size() << '\n';
    print_key_list(console.out, list);
    return exit_ok;
}

// The public key file an option names: a key of the purpose `companion`, or the sentence to print.
[[nodiscard]] std::expected<sf::TrustedKey, std::string> read_signing_key_file(const std::string& name)
{
    const auto text = read_file(path_from_utf8(name), max_public_key_file_size);
    if (!text)
    {
        return std::unexpected(format(message::trust_refused, {name, text.error()}));
    }
    auto key = parse_public_key(*text);
    if (!key)
    {
        return std::unexpected(format(message::trust_refused, {name, key.error()}));
    }
    if (key->purpose != lic::companion::purpose)
    {
        return std::unexpected(format(message::key_not_for_list, {key->key_id, key->purpose}));
    }
    return std::move(*key);
}

// The next list after `list`: the serial one higher and the time of `options` (`--issued-at`) or the clock's. Or the
// sentence to print.
[[nodiscard]] std::expected<kl::KeyList, std::string> next_list(const kl::KeyList& list, const Options& options)
{
    if (list.serial >= kl::max_serial)
    {
        return std::unexpected(format(message::serial_at_limit, {std::to_string(list.serial)}));
    }
    kl::KeyList next = list;
    ++next.serial;
    const auto issued = time_option(options, "--issued-at");
    if (!issued)
    {
        return std::unexpected(issued.error());
    }
    next.issued_at = issued->value_or(now_time());
    return next;
}

} // namespace

int new_keylist_command(std::span<const std::string> arguments, const Console& console)
{
    static constexpr std::array<OptionSpec, 2> specs{{{"--out", true, false}, {"--issued-at", true, false}}};
    const auto options = parse_options("new-keylist", arguments, specs, 0);
    if (!options)
    {
        return usage_error(console, options.error());
    }
    if (!options->has("--out"))
    {
        return usage_error(console, format(message::needs_option, {"new-keylist", "--out"}));
    }
    const auto issued = time_option(*options, "--issued-at");
    if (!issued)
    {
        return usage_error(console, issued.error());
    }
    kl::KeyList list;
    list.serial = 1;
    list.issued_at = issued->value_or(now_time());
    return write_list(console, options->value("--out"), list);
}

int add_key_command(std::span<const std::string> arguments, const Console& console)
{
    static constexpr std::array<OptionSpec, 7> specs{{{"--list", true, false},
                                                      {"--out", true, false},
                                                      {"--public-key", true, false},
                                                      {"--not-before", true, false},
                                                      {"--not-after", true, false},
                                                      {"--note", true, false},
                                                      {"--issued-at", true, false}}};
    const auto options = parse_options("add-key", arguments, specs, 0);
    if (!options)
    {
        return usage_error(console, options.error());
    }
    for (const std::string_view name : {"--list", "--out", "--public-key"})
    {
        if (!options->has(name))
        {
            return usage_error(console, format(message::needs_option, {"add-key", name}));
        }
    }
    const auto not_before = time_option(*options, "--not-before");
    const auto not_after = time_option(*options, "--not-after");
    for (const auto* given : {&not_before, &not_after})
    {
        if (!*given)
        {
            return usage_error(console, given->error());
        }
    }
    const auto list = read_list(*options, "--list");
    if (!list)
    {
        return fail(console, list.error());
    }
    const auto key = read_signing_key_file(options->value("--public-key"));
    if (!key)
    {
        return fail(console, key.error());
    }
    if (std::ranges::any_of(list->keys, [&](const kl::ListedKey& listed) { return listed.id == key->key_id; }))
    {
        return fail(console, format(message::key_in_list_already, {key->key_id}));
    }
    if (list->keys.size() >= kl::max_keys)
    {
        return fail(console, format(message::list_is_full, {std::to_string(kl::max_keys)}));
    }
    auto next = next_list(*list, *options);
    if (!next)
    {
        return fail(console, next.error());
    }
    kl::ListedKey added;
    added.id = key->key_id;
    added.key = key->key;
    added.not_before = *not_before;
    added.not_after = *not_after;
    added.note = options->value("--note");
    next->keys.push_back(std::move(added));
    return write_list(console, options->value("--out"), *next);
}

int revoke_key_command(std::span<const std::string> arguments, const Console& console)
{
    static constexpr std::array<OptionSpec, 5> specs{{{"--list", true, false},
                                                      {"--out", true, false},
                                                      {"--key-id", true, false},
                                                      {"--from", true, false},
                                                      {"--issued-at", true, false}}};
    const auto options = parse_options("revoke-key", arguments, specs, 0);
    if (!options)
    {
        return usage_error(console, options.error());
    }
    for (const std::string_view name : {"--list", "--out", "--key-id"})
    {
        if (!options->has(name))
        {
            return usage_error(console, format(message::needs_option, {"revoke-key", name}));
        }
    }
    if (!options->has("--from"))
    {
        return usage_error(console, std::string(message::revoke_needs_from));
    }
    const auto from = time_option(*options, "--from");
    if (!from)
    {
        return usage_error(console, from.error());
    }
    const auto list = read_list(*options, "--list");
    if (!list)
    {
        return fail(console, list.error());
    }
    auto next = next_list(*list, *options);
    if (!next)
    {
        return fail(console, next.error());
    }
    const std::string id = options->value("--key-id");
    const auto at = std::ranges::find_if(next->keys, [&](const kl::ListedKey& listed) { return listed.id == id; });
    if (at == next->keys.end())
    {
        return fail(console, format(message::key_not_in_list, {id}));
    }
    at->revoked_from = *from;
    return write_list(console, options->value("--out"), *next);
}

int check_keylist_command(std::span<const std::string> arguments, const Console& console)
{
    static constexpr std::array<OptionSpec, 4> specs{
        {{"--list", true, false}, {"--signature", true, false}, {"--test", false, false}, {"--trust", true, true}}};
    const auto options = parse_options("check-keylist", arguments, specs, 0);
    if (!options)
    {
        return usage_error(console, options.error());
    }
    if (!options->has("--list"))
    {
        return usage_error(console, format(message::needs_option, {"check-keylist", "--list"}));
    }
    if (options->has("--signature") && !options->has("--test") && !options->has("--trust"))
    {
        return usage_error(console, std::string(message::check_needs_roots));
    }
    if (options->has("--test"))
    {
        console.out << message::root_test_note << '\n';
    }

    std::vector<sf::TrustedKey> roots = sf::product_root_keys();
    if (options->has("--test"))
    {
        const auto test = lic::test_keys::companion_root_trusted();
        roots.insert(roots.end(), test.begin(), test.end());
    }
    for (const std::string& name : options->values("--trust"))
    {
        const auto text = read_file(path_from_utf8(name), max_public_key_file_size);
        if (!text)
        {
            return fail(console, format(message::trust_refused, {name, text.error()}));
        }
        auto key = parse_public_key(*text);
        if (!key)
        {
            return fail(console, format(message::trust_refused, {name, key.error()}));
        }
        roots.push_back(std::move(*key));
    }

    std::string list_text;
    const auto list = read_list(*options, "--list", &list_text);
    if (!list)
    {
        return fail(console, list.error());
    }
    console.out << format(message::list_checked, {options->value("--list")}) << '\n';
    print_key_list(console.out, *list);
    if (!options->has("--signature"))
    {
        console.out << "Signature: " << message::signature_not_given << '\n';
        return exit_ok;
    }

    const std::string signature_name = options->value("--signature");
    console.out << format(message::signature_checked_with_list, {signature_name}) << '\n';
    const auto signature_text = read_file(path_from_utf8(signature_name), sf::max_file_size);
    if (!signature_text)
    {
        return fail(console, format(message::cannot_read, {signature_name, signature_text.error()}));
    }
    const auto verified = kl::check_key_list(list_text, *signature_text, roots);
    if (!verified)
    {
        console.out << "Signature: " << format(message::signature_fails, {refusal_text(verified.error())}) << '\n';
        return exit_failed;
    }
    sf::TrustedKey signer;
    for (const sf::TrustedKey& root : roots)
    {
        if (root.key_id == verified->root_key_id && root.purpose == kl::root_purpose)
        {
            signer = root;
        }
    }
    console.out << "Key: " << verified->root_key_id << '\n';
    if (verified->root_key_id.starts_with(sf::test_key_prefix))
    {
        console.out << "Test key: yes\n";
    }
    console.out << "Signature: " << message::signature_verifies << '\n';
    console.out << "Key trusted by this build: " << (trusted_by_this_build(signer) ? "yes" : "no") << '\n';
    console.out << "List SHA-512: " << verified->payload.list_sha512 << '\n';
    return exit_ok;
}

int sign_keylist_command(std::span<const std::string> arguments, const Console& console)
{
    static constexpr std::array<OptionSpec, 7> specs{{{"--list", true, false},
                                                      {"--out", true, false},
                                                      {"--key-id", true, false},
                                                      {"--key-file", true, false},
                                                      {"--public-key", true, false},
                                                      {"--test", false, false},
                                                      {"--dry-run", false, false}}};
    const auto options = parse_options("sign-keylist", arguments, specs, 0);
    if (!options)
    {
        return usage_error(console, options.error());
    }
    if (!options->has("--list"))
    {
        return usage_error(console, format(message::needs_option, {"sign-keylist", "--list"}));
    }
    if (!options->has("--dry-run"))
    {
        if (!options->has("--out"))
        {
            return usage_error(console, format(message::needs_option, {"sign-keylist", "--out"}));
        }
        if (options->has("--test"))
        {
            if (options->has("--key-id") || options->has("--key-file") || options->has("--public-key"))
            {
                return usage_error(console, std::string(message::test_or_public_key));
            }
        }
        else
        {
            if (!options->has("--key-id") || !options->has("--key-file") || !options->has("--public-key"))
            {
                return usage_error(console, format(message::needs_public_key, {"sign-keylist"}));
            }
            const std::string id = options->value("--key-id");
            if (!is_key_id(id))
            {
                return usage_error(console, format(message::bad_key_id, {id}));
            }
            if (id.starts_with(sf::test_key_prefix))
            {
                return usage_error(console, format(message::key_not_for_test, {id}));
            }
        }
    }
    if (options->has("--test"))
    {
        console.out << message::root_test_note << '\n';
    }

    std::string list_text;
    const auto list = read_list(*options, "--list", &list_text);
    if (!list)
    {
        return fail(console, list.error());
    }
    const auto payload_text = kl::make_payload(list_text);
    if (!payload_text)
    {
        return fail(console,
                    format(message::list_refused, {options->value("--list"), refusal_text(payload_text.error())}));
    }
    const auto payload = kl::parse_payload(as_bytes(*payload_text));
    if (!payload)
    {
        return fail(console, format(message::cannot_sign, {"the payload does not read back"}));
    }

    if (options->has("--dry-run"))
    {
        print_key_list(console.out, *list);
        print_key_list_payload(console.out, *payload);
        console.out << message::dry_run_done << '\n';
        return exit_ok;
    }

    // The key is loaded, which refuses a key that is not for `companion-root` before its private half is read.
    SigningKey key;
    if (const auto loaded = key.load_root(*options); !loaded)
    {
        return fail(console, loaded.error());
    }
    const std::string out_name = options->value("--out");
    const fs::path out_path = path_from_utf8(out_name);
    const auto written = sign_and_write(kl::purpose, key, *payload_text, out_path,
                                        [&payload](const std::string& read_back) -> std::optional<std::string>
                                        {
                                            const auto again = kl::parse_payload(as_bytes(read_back));
                                            if (!again || *again != *payload)
                                            {
                                                return std::string(message::read_back_differs);
                                            }
                                            return std::nullopt;
                                        });
    if (!written)
    {
        return fail(console, written.error());
    }

    // Read the file back as a window reads it: the list and the signature against this key alone.
    sf::TrustedKey own;
    own.key_id = key.id();
    own.purpose = std::string(kl::root_purpose);
    own.key = lic::signing::public_key_of(key.seed());
    std::optional<std::string> refusal;
    if (const auto signature_text = read_file(out_path, sf::max_file_size); !signature_text)
    {
        refusal = signature_text.error();
    }
    else if (const auto checked =
                 kl::check_key_list(list_text, *signature_text, std::span<const sf::TrustedKey>(&own, 1));
             !checked)
    {
        refusal = format(message::manifest_not_accepted, {refusal_text(checked.error())});
    }
    if (refusal)
    {
        remove_file(out_path);
        return fail(console, format(message::read_back_failed, {out_name, *refusal}));
    }

    console.out << format(message::wrote_file, {out_name}) << '\n';
    console.out << "Bytes: " << written->bytes << '\n';
    console.out << "Key: " << key.id() << '\n';
    if (key.is_test())
    {
        console.out << "Test key: yes\n";
    }
    console.out << "Signature: " << message::signature_verifies << '\n';
    console.out << "Key trusted by this build: " << (trusted_by_this_build(own) ? "yes" : "no") << '\n';
    print_key_list(console.out, *list);
    print_key_list_payload(console.out, *payload);
    return exit_ok;
}

} // namespace adl::licence_owner
