#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later OR BSD-2-Clause
"""An independent writer for companion manifests, used to make the golden data the C++ tests compare against.

It shares no code with the library. The JSON is Python's, the hashes are `hashlib`'s, the base64url is Python's
and the Ed25519 signatures are made by the `cryptography` package (OpenSSL), not by Monocypher. A mistake in the
library has to be matched by the same mistake here to go unseen. The format it writes is the one in
libs/licence/include/adl/licence/companion.hpp and docs/plan/companion-seam.md, section 5: a manifest
(`companion.json`) that lists every file with its size and SHA-512, and an envelope (`companion.sig`) of five
fields whose payload is signed as the exact bytes it travels in, behind the message "ICL-SIGNED-FILE-1", a zero
byte, the purpose `companion`, a zero byte and the payload.

Every file is signed with the key of test vector 2 of RFC 8032, whose private half is printed in the RFC and
protects nothing. The key id is `test-companion`. No real key is used or needed.

Run it to rewrite tests/golden/golden_companion.hpp (needs `pip install cryptography`):

    python tests/golden/make_golden_companion.py

The scenarios below are mirrored, input for input, by tests/companion/companion_test.cpp and folder_test.cpp.
"""

import base64
import hashlib
import json
import pathlib

from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey

# RFC 8032, section 7.1, test 2.
SEED = bytes.fromhex("4ccd089b28ff96da9db6c346ec114e0f5b8a319f35aba624da8cf6ed4fb8a6fb")
KEY_ID = "test-companion"
TAG = b"ICL-SIGNED-FILE-1"
PURPOSE = "companion"


def b64url(data):
    return base64.urlsafe_b64encode(data).rstrip(b"=").decode("ascii")


def compact(value):
    """The JSON the library writes for a payload: no white space, members in the order given."""
    return json.dumps(value, separators=(",", ":"), ensure_ascii=True).encode("ascii")


def sign(payload, key_id=KEY_ID):
    message = TAG + b"\x00" + PURPOSE.encode("ascii") + b"\x00" + payload
    signature = Ed25519PrivateKey.from_private_bytes(SEED).sign(message)
    envelope = {
        "format": 1,
        "purpose": PURPOSE,
        "key_id": key_id,
        "payload": b64url(payload),
        "signature": b64url(signature),
    }
    return compact(envelope) + b"\n"


def pattern(size):
    """The bytes of the big file: tests/companion/folder_test.cpp makes the same ones."""
    return bytes((i * 7 + 3) % 251 for i in range(size))


BIG = 600_000  # more than two blocks of 256 KiB


def minimal():
    """One program and one text file."""
    files = {
        "bin/adl_rig": b"golden adl_rig: a program that does nothing\n",
        "README.txt": b"Golden companion, minimal.\n",
    }
    manifest = {
        "manifest_version": 1,
        "id": "adl-pro-golden",
        "name": "ARINC Data Loader golden tools",
        "version": "0.1.0",
        "system": "linux-x64",
        "seam": 1,
        "critical": [],
        "tools": [
            {"name": "adl_rig", "file": "bin/adl_rig", "feature": "pro.automation", "roles": ["run_plan"]},
        ],
        "files": [file_entry(path, data) for path, data in files.items()],
    }
    return manifest, files, "2026-12-17T10:00:00Z"


def full():
    """Three programs, a role and a key this version does not know, a name outside ASCII, an empty file, a file of
    several blocks and a file in a folder two deep."""
    files = {
        "bin/adl_rig": b"golden adl_rig, full\n",
        "bin/adl_records": b"golden adl_records, full\n",
        "bin/adl_lab": pattern(BIG),
        "doc/guide.html": "<!doctype html><title>Golden guide é</title>\n".encode("utf-8"),
        "doc/img/logo.txt": b"logo\n",
        "empty.txt": b"",
    }
    manifest = {
        "manifest_version": 1,
        "id": "adl-pro-golden-full",
        "name": "ARINC Data Loader Pro – golden tools é",
        "version": "1.0.0-rc.1+build.5",
        "system": "windows-x64",
        "seam": 1,
        "critical": [],
        "future_note": "a key that this version ignores",
        "tools": [
            {"name": "adl_rig", "file": "bin/adl_rig", "feature": "pro.automation", "roles": ["run_plan"]},
            {"name": "adl_records", "file": "bin/adl_records", "feature": "pro.records",
             "roles": ["keep_record", "audit_record", "a_role_of_a_later_window"]},
            {"name": "adl_lab", "file": "bin/adl_lab", "feature": "pro.lab", "roles": []},
        ],
        "files": [file_entry(path, data) for path, data in files.items()],
    }
    return manifest, files, "2026-12-17T10:00:05Z"


def file_entry(path, data):
    return {"path": path, "size": len(data), "sha512": hashlib.sha512(data).hexdigest()}


def manifest_text(manifest):
    """The manifest as a person would write it: indented, UTF-8, a line end at the end."""
    return (json.dumps(manifest, indent=2, ensure_ascii=False) + "\n").encode("utf-8")


def payload_for(manifest, text, issued_at):
    return compact({
        "format": 1,
        "id": manifest["id"],
        "version": manifest["version"],
        "issued_at": issued_at,
        "manifest_sha512": hashlib.sha512(text).hexdigest(),
    })


def name_of(path):
    return "".join(c if c.isalnum() else "_" for c in path).lower()


def scenarios():
    out = {}
    for label, make in (("minimal", minimal), ("full", full)):
        manifest, files, issued_at = make()
        text = manifest_text(manifest)
        payload = payload_for(manifest, text, issued_at)
        out[f"companion_{label}_manifest"] = text
        out[f"companion_{label}_payload"] = payload
        out[f"companion_{label}_signature"] = sign(payload)
        for path, data in files.items():
            if label == "full" and path == "bin/adl_lab":
                continue  # made by the test from `pattern`, so that the header stays small
            out[f"companion_{label}_file_{name_of(path)}"] = data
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
    out = pathlib.Path(__file__).resolve().parent / "golden_companion.hpp"
    # The header's own licence line is written in two pieces, so that the licence checker, which reads a
    # line like it in any file, does not take the text of this script for the licence of the script.
    spdx = "// SPDX-" + "License-Identifier: GPL-3.0-or-later OR BSD-2-Clause\n"
    parts = [
        spdx + "#pragma once\n\n"
        "// Generated by tests/golden/make_golden_companion.py. Do not edit by hand.\n\n"
        "// Each is the hexadecimal of a companion's manifest (companion.json), of its signed envelope\n"
        "// (companion.sig), of the payload of that envelope, or of a file the manifest lists, written independently\n"
        "// of the library. The signed ones are signed with the published test key of RFC 8032 (test vector 2),\n"
        "// as `test-companion`. The `full` companion also lists bin/adl_lab, which is not here: the test makes\n"
        "// its 600000 bytes.\n\n"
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
