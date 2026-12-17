#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later OR BSD-2-Clause
"""An independent writer for lists of companion signing keys, used to make the golden data the C++ tests compare
against.

It shares no code with the library. The JSON is Python's, the hash is `hashlib`'s, the base64url is Python's and the
Ed25519 signatures are made by the `cryptography` package (OpenSSL), not by Monocypher. A mistake in the library has to
be matched by the same mistake here to go unseen. The format it writes is the one in
libs/licence/include/adl/licence/companion_keys.hpp and docs/plan/companion-seam.md, section 5.4: a list
(`companion-keys.json`) of the public keys that sign companions, and an envelope (`companion-keys.sig`) of five fields
whose payload is signed as the exact bytes it travels in, behind the message "ICL-SIGNED-FILE-1", a zero byte, the
purpose `companion-keys`, a zero byte and the payload.

The lists are signed with the key of test vector 3 of RFC 8032, whose private half is printed in the RFC and protects
nothing. The key id is `test-companion-root`. The keys that the lists name are the test key `test-companion` (test
vector 2 of the RFC) and keys made here from fixed text, whose private halves are never used. One list is signed by a
key that is not a test key (`root-golden`, made from fixed text too), to show that a list it signs may not name a test
key. No real key is used or needed.

Run it to rewrite tests/golden/golden_companion_keys.hpp (needs `pip install cryptography`):

    python tests/golden/make_golden_companion_keys.py

The scenarios below are mirrored, input for input, by tests/companion/companion_keys_test.cpp.
"""

import base64
import hashlib
import json
import pathlib

from cryptography.hazmat.primitives import serialization
from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey

# RFC 8032, section 7.1, test 3.
ROOT_SEED = bytes.fromhex("c5aa8df43f9f837bedb7442f31dcb7b166d38535076f094b85ce3a2e0b4458f7")
ROOT_ID = "test-companion-root"
# RFC 8032, section 7.1, test 2: the key of `test-companion`.
COMPANION_PUBLIC = bytes.fromhex("3d4017c3e843895a92b70aa74d1b7ebc9c982ccf2ec4968cc0cd55f12af4660c")
TAG = b"ICL-SIGNED-FILE-1"
PURPOSE = "companion-keys"


def b64url(data):
    return base64.urlsafe_b64encode(data).rstrip(b"=").decode("ascii")


def compact(value):
    """The JSON the library writes for a payload: no white space, members in the order given."""
    return json.dumps(value, separators=(",", ":"), ensure_ascii=True).encode("ascii")


def public_of(seed):
    return Ed25519PrivateKey.from_private_bytes(seed).public_key().public_bytes(
        serialization.Encoding.Raw, serialization.PublicFormat.Raw)


def made_from(text):
    """A public key made from fixed text: the private half is a hash that nothing uses."""
    return public_of(hashlib.sha256(text.encode("ascii")).digest())


def sign(payload, seed=ROOT_SEED, key_id=ROOT_ID):
    message = TAG + b"\x00" + PURPOSE.encode("ascii") + b"\x00" + payload
    signature = Ed25519PrivateKey.from_private_bytes(seed).sign(message)
    envelope = {
        "format": 1,
        "purpose": PURPOSE,
        "key_id": key_id,
        "payload": b64url(payload),
        "signature": b64url(signature),
    }
    return compact(envelope) + b"\n"


def entry(key_id, public, **times):
    out = {"id": key_id, "purpose": "companion", "public_key": b64url(public)}
    for name in ("not_before", "not_after", "revoked_from", "note"):
        if name in times:
            out[name] = times[name]
    return out


def list_text(serial, issued_at, keys):
    """The list as the library writes it: indented by two, members in a fixed order, a line end at the end."""
    document = {"format": 1, "serial": serial, "issued_at": issued_at, "critical": [], "keys": keys}
    text = json.dumps(document, indent=2, ensure_ascii=False)
    # json.dumps writes an empty list as `[]`, as the library does.
    return (text + "\n").encode("utf-8")


def payload_for(serial, issued_at, text):
    return compact({
        "format": 1,
        "serial": serial,
        "issued_at": issued_at,
        "list_sha512": hashlib.sha512(text).hexdigest(),
    })


def minimal():
    """One key and no dates."""
    issued = "2026-12-17T10:00:00Z"
    keys = [entry("test-companion", COMPANION_PUBLIC)]
    return 1, issued, keys


def full():
    """Three keys: one with every date and a note outside ASCII, a rotation that is in force from the end of 2026, and a
    key that was withdrawn; and a serial that is not 1."""
    issued = "2027-01-05T08:30:00Z"
    keys = [
        entry("test-companion", COMPANION_PUBLIC, not_before="2026-12-01T00:00:00Z", not_after="2027-06-30T23:59:59Z",
              note="Signs the Pro package until the middle of 2027. é"),
        entry("companion-2027-a", made_from("golden companion-2027-a"), not_before="2027-01-01T00:00:00Z",
              note="The key that takes over."),
        entry("companion-2026-old", made_from("golden companion-2026-old"), revoked_from="2026-12-20T00:00:00Z"),
    ]
    return 12, issued, keys


def empty():
    """No key: a list that withdraws every key by leaving it out."""
    return 3, "2027-02-01T00:00:00Z", []


def test_key_by_real_root():
    """A list signed by a key that is not a test key, that names a test key: a window refuses it."""
    return 2, "2026-12-18T10:00:00Z", [entry("test-companion", COMPANION_PUBLIC)]


def scenarios():
    out = {}
    for label, make in (("minimal", minimal), ("full", full), ("empty", empty)):
        serial, issued, keys = make()
        text = list_text(serial, issued, keys)
        payload = payload_for(serial, issued, text)
        out[f"keys_{label}_list"] = text
        out[f"keys_{label}_payload"] = payload
        out[f"keys_{label}_signature"] = sign(payload)
    serial, issued, keys = test_key_by_real_root()
    text = list_text(serial, issued, keys)
    payload = payload_for(serial, issued, text)
    real_seed = hashlib.sha256(b"golden root-golden").digest()
    out["keys_real_root_test_key_list"] = text
    out["keys_real_root_test_key_signature"] = sign(payload, real_seed, "root-golden")
    out["keys_real_root_public"] = public_of(real_seed)
    out["keys_golden_key_2027_a_public"] = made_from("golden companion-2027-a")
    return out


def cpp_literal(name, data):
    """`inline constexpr std::string_view <name>_hex = "...";`, wrapped at 100 columns."""
    hex_text = data.hex()
    one_line = f'inline constexpr std::string_view {name}_hex = "{hex_text}";'
    if len(one_line) <= 120:  # clang-format joins a constant that fits, so the file is written that way
        return one_line + "\n"
    indent = "    "
    width = 100 - len(indent) - 2
    lines = [hex_text[i:i + width] for i in range(0, len(hex_text), width)] or [""]
    body = "\n".join(indent + '"' + line + '"' for line in lines)
    return f"inline constexpr std::string_view {name}_hex =\n{body};\n"


def main():
    out = pathlib.Path(__file__).resolve().parent / "golden_companion_keys.hpp"
    # The header's own licence line is written in two pieces, so that the licence checker, which reads a
    # line like it in any file, does not take the text of this script for the licence of the script.
    spdx = "// SPDX-" + "License-Identifier: GPL-3.0-or-later OR BSD-2-Clause\n"
    parts = [
        spdx + "#pragma once\n\n"
        "// Generated by tests/golden/make_golden_companion_keys.py. Do not edit by hand.\n\n"
        "// Each is the hexadecimal of a list of companion signing keys (companion-keys.json), of its signed envelope\n"
        "// (companion-keys.sig), of the payload of that envelope, or of a public key, written independently of the\n"
        "// library. The signed ones are signed with the published test key of RFC 8032 (test vector 3), as\n"
        "// `test-companion-root`, except `real_root_test_key`, which a key made from fixed text signs as `root-golden`.\n\n"
        "#include <string_view>\n\n"
        "namespace adl::test::golden\n{\n"
    ]
    for name, data in scenarios().items():
        parts.append(cpp_literal(name, data))
    parts.append("} // namespace adl::test::golden\n")
    out.write_text("\n".join(parts), encoding="utf-8", newline="\n")
    print(f"wrote {out}")


if __name__ == "__main__":
    main()
