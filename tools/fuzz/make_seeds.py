#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Write the fuzzers' seed corpus from the golden data of the tests.

    python3 tools/fuzz/make_seeds.py

The golden headers (tests/golden/golden_payloads.hpp for ARINC 665, tests/golden/golden_615a.hpp for
ARINC 615A, tests/golden/golden_licence.hpp for licence files) hold the hexadecimal of valid files and
packets that were written independently of the library. Each becomes one binary file under
libs/<lib>/fuzz/corpus/<target>/ (tools/<tool>/fuzz/corpus/<target>/ for a tool), so the fuzzers start from
inputs that get past the first checks. Run it again after the golden data changes; the files it writes
are committed. The harness of libs/loader_core reads text and not a file, and so does the one of
apps/load (the arguments of a command line, each ended by a NUL), so their seeds are written
out below, and so are the scenario files that seed libs/loader_scenario/fuzz and the command lines that seed
libs/platform/fuzz. The description files that seed
libs/set_maker/fuzz are written out below too, and so is the golden media set as an archive of its files (the golden
set is made by tests/golden/make_golden.py, which this loads).
"""

from __future__ import annotations

import importlib.util
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent

# golden constant name pattern -> fuzz target
SEEDS_665 = [
    (r"header_file_hex", "header_file"),
    (r"batch_file_hex", "batch_file"),
    (r"loads_list_member_\d+_hex", "loads_list"),
    (r"batches_list_member_\d+_hex", "batches_list"),
    (r"files_list_member_\d+_hex", "files_list"),
]
SEEDS_615A = [
    (r"(rrq|wrq|oack|ack|data|error)_\w*hex", "tftp_packet"),
    (r"find_\w+_hex", "find"),
    (r"initialization_\w+_hex", "initialization_file"),
    (r"configuration_list_hex", "configuration_list"),
    (r"configuration_status\w*_hex", "configuration_status"),
    (r"upload_request_hex", "upload_request"),
    (r"upload_status\w*_hex", "upload_status"),
    (r"download_request_hex", "download_request"),
    (r"download_status_hex", "download_status"),
    (r"download_list_hex", "download_list"),
    (r"download_answer_hex", "download_answer"),
]
# Text for the harness of libs/loader_core: addresses as an operator types them, good and not.
SEEDS_IPV4 = {
    "typical": "10.0.0.2",
    "all-ones": "255.255.255.255",
    "zeros": "0.0.0.0",
    "leading-zeros": "010.001.000.002",
    "too-few-parts": "10.0.0",
    "too-many-parts": "10.0.0.2.3",
    "empty-part": "10..0.2",
    "trailing-dot": "10.0.0.",
    "out-of-range": "256.0.0.1",
    "four-digits": "1000.0.0.1",
    "space-after": "10.0.0.2 ",
    "not-a-number": "a.b.c.d",
}
# Command lines for the harness of apps/load: the commands with each of their options, and what is
# refused. The arguments are joined by NUL bytes, as the harness cuts them.
TARGET = ["--target", "10.0.0.2", "--position", "HNPFMS_L"]
SEEDS_LOAD = {
    "find": ["find"],
    "find-all-options": ["find", "--seconds", "10", "--local-address", "192.168.1.5", "--json"],
    "information": ["information", *TARGET],
    "information-all-options": ["information", *TARGET, "--control-port", "30901", "--target-port", "30959", "--local-address", "127.0.0.1",
                                "--json", "--record", "out/record.json"],
    "upload-loads": ["upload", *TARGET, "--media-set", "set", "--load", "PN-1", "--load", "PN-2"],
    "upload-all-loads": ["upload", *TARGET, "--media-set", "set", "--all-loads", "--json"],
    "download-files": ["download", *TARGET, "--into", "out", "--file", "A.BIN", "--file", "B.BIN"],
    "download-pick": ["download", *TARGET, "--into", "out", "--pick", "A.BIN"],
    "download-pick-all": ["download", *TARGET, "--into", "out", "--pick-all", "--record", "r.json"],
    "help": ["--help"],
    "version": ["--version"],
    "command-help": ["upload", "--help"],
    "empty": [],
    "no-command": ["--json"],
    "unknown-command": ["fetch"],
    "unknown-option": ["find", "--bogus"],
    "equals-form": ["information", "--target=10.0.0.2"],
    "stray-word": ["information", "10.0.0.2"],
    "missing-value": ["information", "--target"],
    "value-is-option": ["information", "--target", "--position", "HNPFMS_L"],
    "empty-value": ["information", "--target", ""],
    "duplicate-option": ["information", *TARGET, "--target", "10.0.0.3"],
    "wrong-command": ["find", "--target", "10.0.0.2"],
    "bad-address": ["information", "--target", "10.0.0", "--position", "HNPFMS_L"],
    "bad-port": ["information", *TARGET, "--control-port", "65536"],
    "target-port": ["information", *TARGET, "--target-port", "30959"],
    "bad-target-port-zero": ["information", *TARGET, "--target-port", "0"],
    "bad-target-port-too-big": ["upload", *TARGET, "--media-set", "set", "--all-loads", "--target-port", "65536"],
    "target-port-for-find": ["find", "--target-port", "59"],
    "bad-seconds": ["find", "--seconds", "0"],
    "bad-position": ["information", "--target", "10.0.0.2", "--position", "A/B"],
    "position-not-for-a-folder": ["download", "--target", "10.0.0.2", "--position", "A:B", "--into", "o", "--pick-all"],
    "no-loads": ["upload", *TARGET, "--media-set", "set"],
    "loads-and-all": ["upload", *TARGET, "--media-set", "set", "--load", "PN", "--all-loads"],
    "duplicate-load": ["upload", *TARGET, "--media-set", "set", "--load", "PN", "--load", "PN"],
    "file-and-pick": ["download", *TARGET, "--into", "out", "--file", "A", "--pick", "B"],
    "no-files": ["download", *TARGET, "--into", "out"],
    "serve": ["serve"],
    "serve-all-options": ["serve", "--local-address", "127.0.0.1", "--control-port", "30901", "--max-operations", "64", "--json"],
    "bad-max-operations-zero": ["serve", "--max-operations", "0"],
    "bad-max-operations-too-big": ["serve", "--max-operations", "65"],
    "max-operations-for-find": ["find", "--max-operations", "8"],
    "serve-with-target": ["serve", "--target", "10.0.0.2"],
    "information-scenario": ["information", *TARGET, "--scenario", "faults.json", "--json"],
    "upload-scenario-unicode": ["upload", *TARGET, "--media-set", "set", "--all-loads", "--scenario", "my dir/scénario-日本語.json"],
    "download-scenario": ["download", *TARGET, "--into", "out", "--pick-all", "--scenario", "./--faults", "--record", "r.json"],
    "scenario-for-find": ["find", "--scenario", "faults.json"],
    "scenario-for-serve": ["serve", "--scenario", "faults.json"],
    "scenario-needs-a-value": ["information", *TARGET, "--scenario"],
    "scenario-given-twice": ["information", *TARGET, "--scenario", "a.json", "--scenario", "b.json"],
}

# The standard input of `adl_load serve` for the harness of apps/load (serve_request): lines of requests, with
# a tab between the fields, and what is not a request. Bytes where the text is not UTF-8.
HERE = "run\tfms-left.1\tupload\t--target\t192.168.10.21\t--position\tHNPFMS_L\t--media-set\t"
SEEDS_SERVE = {
    "run-information": "run\ta1\tinformation\t--target\t10.0.0.2\t--position\tHNPFMS_L\n",
    "run-with-a-scenario": "run\ta1\tinformation\t--target\t10.0.0.2\t--position\tHNPFMS_L\t--scenario\tfaults.json\n",
    "run-upload": HERE + "E:\\sets\\FMS STD14\t--all-loads\t--record\tE:\\runs\\fms-left.1.json\n",
    "run-upload-loads": HERE + "sets/fms\t--load\tPN-1\t--load\tPN-2\t--target-port\t5059\n",
    "run-download-files": "run\td.2\tdownload\t--target\t10.0.0.3\t--position\tHNPFMS_R\t--into\tout\t--file\tA.BIN\t--file\tB.BIN\n",
    "run-download-pick-all": "run\td.3\tdownload\t--target\t10.0.0.4\t--position\tHNPFMS_C\t--into\tout\t--pick-all\n",
    "run-unicode-path": HERE + "wide-\u00e9-\u65e5\u672c\u8a9e-\U0001F600 and spaces\t--all-loads\n",
    "cancel": "cancel\tfms-left.1\n",
    "stop": "stop\n",
    "run-then-stop": "run\ta1\tinformation\t--target\t10.0.0.2\t--position\tHNPFMS_L\nstop\n",
    "two-runs-and-cancel": "run\ta\tinformation\t--target\t10.0.0.2\t--position\tP\nrun\tb\tinformation\t--target\t10.0.0.3\t--position\tP\ncancel\ta\n",
    "crlf-line-ends": "run\ta1\tinformation\t--target\t10.0.0.2\t--position\tHNPFMS_L\r\ncancel\ta1\r\nstop\r\n",
    "stop-with-a-field": "stop\tnow\n",
    "cancel-without-id": "cancel\n",
    "cancel-with-two-ids": "cancel\ta\tb\n",
    "run-without-id": "run\n",
    "run-without-command": "run\ta1\n",
    "run-empty-id": "run\t\tinformation\t--target\t10.0.0.2\t--position\tP\n",
    "run-id-with-a-space": "run\ta b\tinformation\t--target\t10.0.0.2\t--position\tP\n",
    "run-id-too-long": "run\t" + "x" * 65 + "\tinformation\t--target\t10.0.0.2\t--position\tP\n",
    "run-id-longest": "run\t" + "x" * 64 + "\tinformation\t--target\t10.0.0.2\t--position\tP\n",
    "run-find": "run\ta1\tfind\n",
    "run-serve": "run\ta1\tserve\n",
    "run-json": "run\ta1\tinformation\t--target\t10.0.0.2\t--position\tP\t--json\n",
    "run-local-address": "run\ta1\tinformation\t--target\t10.0.0.2\t--position\tP\t--local-address\t127.0.0.1\n",
    "run-control-port": "run\ta1\tinformation\t--target\t10.0.0.2\t--position\tP\t--control-port\t59\n",
    "run-help": "run\ta1\tinformation\t--help\n",
    "run-wrong-option": "run\ta1\tinformation\t--target\t10.0.0.2\t--position\tP\t--bogus\n",
    "run-empty-field": "run\ta1\tinformation\t\t10.0.0.2\n",
    "unknown-request": "pause\ta1\n",
    "empty-line": "\n",
    "empty-lines": "\n\n\n",
    "only-a-tab": "\t\n",
    "unfinished-last-line": "stop",
    "unfinished-after-a-line": "cancel\ta\nrun\tb\tinformation",
    "invalid-utf8": b"run\ta1\tinformation\t--target\t10.0.0.2\t--position\tP\xff\xfe\n",
    "overlong-utf8": b"run\ta1\tinformation\t--target\t10.0.0.2\t--position\t\xc0\x80\n",
    "surrogate-utf8": b"run\ta1\tinformation\t--target\t10.0.0.2\t--position\t\xed\xa0\x80\n",
    "cut-utf8": b"run\ta1\tinformation\t--target\t10.0.0.2\t--position\t\xe6\x97\n",
    "nul-in-a-line": b"run\ta1\tinformation\t--target\t10.0.0.2\t--position\tP\x00Q\n",
    "line-too-long": "run\ta1\tinformation\t--target\t10.0.0.2\t--position\t" + "P" * 600 + "\nstop\n",
    "line-at-the-limit": "x" * 512 + "\r\n",
    "line-over-the-limit-by-a-return": "x" * 513 + "\r\n",
    "stop-after-too-long": "y" * 2000 + "\nstop\n",
}

# Licence files, a revocation list, a clock file and the payloads behind the signature all go to the one harness.
SEEDS_LICENCE = [
    (r"(licence|revocations|clock)_\w+_hex", "licence"),
]


# Command lines for libs/platform/fuzz (target command_line), which reads its input as UTF-16, low byte first:
# the quoting examples of Microsoft's documentation, a quoted program name, empty arguments, text outside the
# Western code pages, and half of a surrogate pair.
COMMAND_LINES = {
    "documented_1": 'prog "abc" d e',
    "documented_2": r'prog a\\b d"e f"g h',
    "documented_3": r'prog a\\\"b c d',
    "documented_4": r'prog a\\\\"b c" d e',
    "documented_5": 'prog a"b"" c d',
    "quoted_name": r'"C:\Program Files\adl\prog.exe" "C:\folder with spaces\\" x',
    "empty_arguments": 'prog "" "" x',
    "unicode": "prog caf\u00e9 \u65e5\u672c\u8a9e \U0001F600",
    "half_a_pair": "prog a\ud83d x \ude00",
}


# The same target also reads its input as the arguments of a program, UTF-8 cut at the 0x1F bytes, made into the
# command line that CreateProcess is given and split again: spaces, quotes, backslashes before a quote and at the end,
# empty arguments, and text outside the Western code pages.
ARGUMENT_LISTS = {
    "arguments_plain": ["a", "b c", "d"],
    "arguments_quotes": ['say "hi"', '"', '\\"', '\\\\"x\\\\'],
    "arguments_empty": ["", "", "x", ""],
    "arguments_unicode": ["caf\u00e9 \u65e5\u672c\u8a9e", "\U0001F600"],
}


def write_command_lines() -> int:
    out = ROOT / "libs" / "platform" / "fuzz" / "corpus" / "command_line"
    out.mkdir(parents=True, exist_ok=True)
    for name, line in COMMAND_LINES.items():
        (out / f"{name}.bin").write_bytes(line.encode("utf-16-le", "surrogatepass"))
    for name, arguments in ARGUMENT_LISTS.items():
        (out / f"{name}.bin").write_bytes("\x1f".join(arguments).encode("utf-8"))
    return len(COMMAND_LINES) + len(ARGUMENT_LISTS)


def constants(path: Path) -> dict[str, bytes]:
    text = path.read_text(encoding="utf-8")
    found = {}
    for m in re.finditer(r"inline constexpr std::string_view (\w+)\s*=\s*((?:\"[0-9a-f]*\"\s*)+);", text):
        digits = "".join(re.findall(r"\"([0-9a-f]*)\"", m.group(2)))
        found[m.group(1)] = bytes.fromhex(digits)
    return found


def write(golden: Path, library: str, table) -> int:
    count = 0
    for name, data in constants(golden).items():
        for pattern, target in table:
            if re.fullmatch(pattern, name):
                out = ROOT / "libs" / library / "fuzz" / "corpus" / target
                out.mkdir(parents=True, exist_ok=True)
                (out / (name.removesuffix("_hex") + ".bin")).write_bytes(data)
                count += 1
                break
        else:
            print(f"{golden.name}: {name} matches no fuzz target", file=sys.stderr)
    return count


def write_text(library: str, target: str, seeds: dict[str, str | bytes], root: str = "libs") -> int:
    out = ROOT / root / library / "fuzz" / "corpus" / target
    out.mkdir(parents=True, exist_ok=True)
    for name, text in seeds.items():
        (out / f"{name}.bin").write_bytes(text if isinstance(text, bytes) else text.encode("utf-8"))
    return len(seeds)


# Scenario files for the harness of libs/loader_scenario: the guide's example (read from the test that holds it), a
# step for each action, and files that are refused.
_HEAD = '{ "kind": "adl-loader-scenario", "format": 1, "seed": 7, "steps": [ '
_REQUEST = '{ "when": { "request": 1 }, '
SEEDS_LOADER_SCENARIO = {
    "no_steps": '{ "kind": "adl-loader-scenario", "format": 1, "steps": [] }',
    "drop": _HEAD + _REQUEST + '"do": { "action": "drop" } } ] }',
    "duplicate": _HEAD + _REQUEST + '"do": { "action": "duplicate", "copies": 4 }, "count": "all" } ] }',
    "delay": _HEAD + _REQUEST + '"do": { "action": "delay", "ms": 3000 } } ] }',
    "delay_range": _HEAD + _REQUEST + '"do": { "action": "delay", "min_ms": 200, "max_ms": 900 }, "per_mille": 500 } ] }',
    "reorder": _HEAD + _REQUEST + '"do": { "action": "reorder", "within_ms": 300 } } ] }',
    "corrupt": _HEAD + _REQUEST + '"on": { "datagram": "data", "block": 1 }, "do": { "action": "corrupt", "offset": 9, "xor": 128 } } ] }',
    "check_value": _HEAD + _REQUEST + '"do": { "action": "check_value" } } ] }',
    "length": _HEAD + _REQUEST + '"do": { "action": "length", "delta": -3 } } ] }',
    "error": _HEAD + _REQUEST + '"do": { "action": "error", "code": 5, "text": "unknown transfer id" } } ] }',
    "wait": _HEAD + _REQUEST + '"do": { "action": "wait", "seconds": 12 }, "count": 3 } ] }',
    "abort_message": _HEAD + _REQUEST + '"on": { "file": ".LUS" }, "do": { "action": "abort_message", "status": "0x1004" } } ] }',
    "abort": '{ "kind": "adl-loader-scenario", "format": 1, "steps": [ { "when": { "status_file": 2, "operation": "upload" }, "do": { "action": "abort", "status": "0x1004" } } ] }',
    "silent": '{ "kind": "adl-loader-scenario", "format": 1, "steps": [ { "when": { "after_ms": 5000 }, "do": { "action": "silent" } } ] }',
    "every_times": '{ "kind": "adl-loader-scenario", "format": 1, "steps": [ { "when": { "request": 2, "every": 3, "times": 4 }, "do": { "action": "drop" } } ] }',
    "refused_unknown_key": '{ "kind": "adl-loader-scenario", "format": 1, "steps": [], "chanse": 1 }',
    "refused_mock_kind": '{ "kind": "adl-mock-scenario", "format": 1, "steps": [] }',
    "refused_format": '{ "kind": "adl-loader-scenario", "format": 2, "steps": [] }',
    "refused_status": _HEAD + _REQUEST + '"do": { "action": "abort_message", "status": "1004" } } ] }',
    "refused_two_triggers": '{ "kind": "adl-loader-scenario", "format": 1, "steps": [ { "when": { "request": 1, "after_ms": 5 }, "do": { "action": "drop" } } ] }',
    "refused_no_seed": '{ "kind": "adl-loader-scenario", "format": 1, "steps": [ { "when": { "request": 1 }, "do": { "action": "drop" }, "per_mille": 5 } ] }',
    "refused_repeated_key": '{ "kind": "adl-loader-scenario", "kind": "adl-loader-scenario", "format": 1, "steps": [] }',
    "refused_comment": '{ // no' + chr(10) + ' "kind": "adl-loader-scenario", "format": 1, "steps": [] }',
    "refused_trailing_comma": '{ "kind": "adl-loader-scenario", "format": 1, "steps": [], }',
    "refused_fraction": '{ "kind": "adl-loader-scenario", "format": 1, "seed": 1.5, "steps": [] }',
    "refused_too_deep": '{ "kind": "adl-loader-scenario", "format": 1, "steps": [[[[[[[[[[]]]]]]]]]] }',
    "refused_abort_with_on": '{ "kind": "adl-loader-scenario", "format": 1, "steps": [ { "when": { "request": 1 }, "on": {}, "do": { "action": "abort" } } ] }',
}


def write_loader_scenario() -> int:
    out = ROOT / "libs" / "loader_scenario" / "fuzz" / "corpus" / "loader_scenario"
    out.mkdir(parents=True, exist_ok=True)
    seeds: dict[str, bytes] = {name: text.encode("utf-8") for name, text in SEEDS_LOADER_SCENARIO.items()}
    test = (ROOT / "tests" / "loader_scenario" / "reader_test.cpp").read_text(encoding="utf-8")
    example = re.search(r'constexpr std::string_view example = R"\((.*?)\)";', test, re.DOTALL)
    if example is None:
        print("reader_test.cpp: the example of the guide was not found", file=sys.stderr)
        return 0
    seeds["example"] = example.group(1).encode("utf-8")
    seeds["refused_byte_order_mark"] = bytes.fromhex("efbbbf") + seeds["no_steps"]
    seeds["refused_not_utf8"] = b'{ "kind": "adl-loader-scenario", "format": 1, "name": "' + bytes.fromhex("ff") + b'", "steps": [] }'
    for name, data in seeds.items():
        (out / f"{name}.bin").write_bytes(data)
    return len(seeds)


# The owner's tool (tools/licence) reads a public key file, a command line and a UTF-16 command line, which have no
# golden data: their seeds are written here. The public key is the published test key's, from RFC 8032.
TEST_PUBLIC_KEY = "11qYAYKxCrfVS_7TyWQHOg7hcvPapiMlrwIaaPcHURo"
SEEDS_OWNER = {
    "public_key_licence": f'{{"key_id":"lic-2026-a","purpose":"licence","public_key":"{TEST_PUBLIC_KEY}"}}\n'.encode(),
    "public_key_revocations": f'{{"key_id":"rev-2026-a","purpose":"revocations","public_key":"{TEST_PUBLIC_KEY}"}}\n'.encode(),
    "public_key_no_line_end": f'{{"key_id":"lic-2026-b","purpose":"licence","public_key":"{TEST_PUBLIC_KEY}"}}'.encode(),
    "command_line": b"--trust\nkey.adlownerpub\n--now\n2026-11-13T02:10:00Z\n--test\nlicence.adllic\n",
    "licence_number": b"ADL-2026-000123",
    "format_text": b"%1 needs %2 and %3",
    # U+00FC, U+1F511 (a surrogate pair in UTF-16), U+822A and U+7A7A, as little-endian UTF-16.
    "utf16_text": "".join(map(chr, (0xFC, 0x1F511, 0x822A, 0x7A7A))).encode("utf-16-le"),
}


def write_owner() -> int:
    out = ROOT / "tools" / "licence" / "fuzz" / "corpus" / "owner"
    out.mkdir(parents=True, exist_ok=True)
    for name, data in SEEDS_OWNER.items():
        (out / (name + ".bin")).write_bytes(data)
    return len(SEEDS_OWNER)


# The commands of adl_licence (libs/licence_cli) read a command line and the file it names. A seed is a command
# line, one word to a tab, a line end, and then the bytes of a file: the licence, the list of withdrawn licences and
# the clock file of the golden data, with each command that can meet them.
def write_licence_cli() -> int:
    golden = constants(ROOT / "tests" / "golden" / "golden_licence.hpp")
    licence = golden["licence_annual_hex"]
    seeds = {
        "show_empty": b"show\n",
        "show_licence": b"show\n" + licence,
        "show_clock": b"show\n" + golden["clock_seen_hex"],
        "import_licence": b"import\tf\n" + licence,
        "import_signed": b"import\tg\n" + licence,
        "import_list": b"import\tf\n" + golden["revocations_list_hex"],
        "verify_licence": b"verify\tf\n" + licence,
        "remove_licence": b"remove\tin-folder.adllic\n" + licence,
        "remove_dot_dot": b"remove\t..\n",
        "remove_machine": b"remove\tin-machine.adllic\n" + licence,
        "usage_extra_word": b"show\tx\n",
        "unknown_command": b"frobnicate\n",
        "help": b"--help\n",
        "version": b"--version\n",
        "name_outside_ascii": "import\tcafé 日本語\n".encode("utf-8") + licence,
    }
    out = ROOT / "libs" / "licence_cli" / "fuzz" / "corpus" / "licence_cli"
    out.mkdir(parents=True, exist_ok=True)
    for name, data in seeds.items():
        (out / (name + ".bin")).write_bytes(data)
    return len(seeds)


# The manifest of a companion and the file that signs it (libs/licence/fuzz, target companion). The golden manifests,
# envelopes and payloads are the seeds that pass, and the rest are a manifest for a newer window and the manifests that are
# refused, each for one reason, and a few paths. The files that the golden manifests list are not seeds.
SEEDS_COMPANION_TEXT = {
    "refused_newer_format": '{"manifest_version":2,"id":"adl-pro","tools":[],"files":[]}',
    "refused_newer_seam": '{"manifest_version":1,"id":"x","name":"n","version":"1","system":"linux-x64","seam":2,"tools":[],"files":[]}',
    "refused_critical_name": '{"manifest_version":1,"id":"x","name":"n","version":"1","system":"linux-x64","seam":1,"critical":["sandbox"],"tools":[],"files":[]}',
    "refused_dot_dot": '{"manifest_version":1,"id":"x","name":"n","version":"1","system":"linux-x64","seam":1,"tools":[],"files":[{"path":"../x","size":0,"sha512":"' + "0" * 128 + '"}]}',
    "refused_drive_letter": '{"manifest_version":1,"id":"x","name":"n","version":"1","system":"linux-x64","seam":1,"tools":[],"files":[{"path":"C:/x","size":0,"sha512":"' + "0" * 128 + '"}]}',
    "refused_case_twice": '{"manifest_version":1,"id":"x","name":"n","version":"1","system":"linux-x64","seam":1,"tools":[],"files":[{"path":"a","size":0,"sha512":"' + "0" * 128 + '"},{"path":"A","size":0,"sha512":"' + "0" * 128 + '"}]}',
    "refused_tool_not_listed": '{"manifest_version":1,"id":"x","name":"n","version":"1","system":"linux-x64","seam":1,"tools":[{"name":"t","file":"b","feature":"f","roles":[]}],"files":[]}',
    "refused_repeated_key": '{"manifest_version":1,"manifest_version":1,"id":"x"}',
    "refused_comment": '{ // no\n "manifest_version":1}',
    "refused_too_deep": '{"manifest_version":1,"x":[[[[[[[[1]]]]]]]]}',
    "path_plain": "bin/adl_rig",
    "path_stream": "bin/adl_rig:stream",
    "path_device": "bin/NUL.txt",
    "empty": "",
}


def write_companion() -> int:
    golden = constants(ROOT / "tests" / "golden" / "golden_companion.hpp")
    out = ROOT / "libs" / "licence" / "fuzz" / "corpus" / "companion"
    out.mkdir(parents=True, exist_ok=True)
    count = 0
    for name, data in golden.items():
        if re.fullmatch(r"companion_\w+_(manifest|signature|payload)", name.removesuffix("_hex")):
            (out / (name.removesuffix("_hex") + ".bin")).write_bytes(data)
            count += 1
    for name, text in SEEDS_COMPANION_TEXT.items():
        (out / (name + ".bin")).write_bytes(text.encode("utf-8"))
        count += 1
    return count


# The list of the keys that sign companions and the file that signs it (libs/licence/fuzz, target companion_keys). The
# golden lists, envelopes and payloads are the seeds that pass, and the rest are lists that are refused, each for one
# reason, a list for a newer window, and two files of the highest serial seen.
_KEY = "PUAXw-hDiVqStwqnTRt-vJyYLM8uxJaMwM1V8Sr0Zgw"
_HEAD = '{"format":1,"serial":2,"issued_at":"2026-12-17T10:00:00Z","critical":[],"keys":['
SEEDS_COMPANION_KEYS_TEXT = {
    "list_one_key": _HEAD + '{"id":"companion-2026-a","purpose":"companion","public_key":"' + _KEY + '"}]}',
    "list_all_fields": _HEAD + '{"id":"companion-2026-a","purpose":"companion","public_key":"' + _KEY
    + '","not_before":"2026-12-01T00:00:00Z","not_after":"2027-06-30T23:59:59Z","revoked_from":"2027-03-01T00:00:00Z","note":"n"}]}',
    "list_test_key": _HEAD + '{"id":"test-companion","purpose":"companion","public_key":"' + _KEY + '"}]}',
    "list_empty": _HEAD + "]}",
    "refused_newer_format": '{"format":2,"serial":1,"keys":[]}',
    "refused_critical_name": '{"format":1,"serial":1,"issued_at":"2026-12-17T10:00:00Z","critical":["expiry"],"keys":[]}',
    "refused_root_purpose": _HEAD + '{"id":"root-a","purpose":"companion-root","public_key":"' + _KEY + '"}]}',
    "refused_licence_purpose": _HEAD + '{"id":"lic-2026-a","purpose":"licence","public_key":"' + _KEY + '"}]}',
    "refused_serial_zero": '{"format":1,"serial":0,"issued_at":"2026-12-17T10:00:00Z","keys":[]}',
    "refused_short_key": _HEAD + '{"id":"a","purpose":"companion","public_key":"PUAXw"}]}',
    "refused_hex_key": _HEAD + '{"id":"a","purpose":"companion","public_key":"' + "3d4017c3e843895a92b70aa74d1b7ebc9c982ccf2ec4968cc0cd55f12af4660c" + '"}]}',
    "refused_same_id_twice": _HEAD + '{"id":"a","purpose":"companion","public_key":"' + _KEY + '"},{"id":"a","purpose":"companion","public_key":"' + _KEY + '"}]}',
    "refused_ends_before_begins": _HEAD + '{"id":"a","purpose":"companion","public_key":"' + _KEY + '","not_before":"2027-01-01T00:00:00Z","not_after":"2026-01-01T00:00:00Z"}]}',
    "refused_repeated_key": '{"format":1,"format":1}',
    "refused_comment": '{ // no\n "format":1}',
    "refused_too_deep": '{"format":1,"x":[[[[[[[[1]]]]]]]]}',
    "seen_serial": '{"format": 1, "highest_serial": 12}\n',
    "seen_zero": '{"format": 1, "highest_serial": 0}\n',
    "empty": "",
}


def write_companion_keys() -> int:
    golden = constants(ROOT / "tests" / "golden" / "golden_companion_keys.hpp")
    out = ROOT / "libs" / "licence" / "fuzz" / "corpus" / "companion_keys"
    out.mkdir(parents=True, exist_ok=True)
    count = 0
    for name, data in golden.items():
        if re.fullmatch(r"keys_\w+_(list|signature|payload)", name.removesuffix("_hex")):
            (out / (name.removesuffix("_hex") + ".bin")).write_bytes(data)
            count += 1
    for name, text in SEEDS_COMPANION_KEYS_TEXT.items():
        (out / (name + ".bin")).write_bytes(text.encode("utf-8"))
        count += 1
    return count


# What a companion writes with --json (libs/companion/fuzz, target events): the lines of a whole run of each role, and the
# ways in which a program breaks its contract. The first byte of an input says how the harness gives the bytes to the
# line reader and what the exit code is; it is written here as a byte, then the text.
_KEEP_STARTED = '{"event":"started","t":"2026-12-17T10:00:00.000Z","program":"adl_records","version":"0.1.0","events":1,"command":"keep","archive":"/a","signed":false,"records":1,"from_run":null}'
_KEEP_KEPT = '{"event":"record_kept","t":"2026-12-17T10:00:00.100Z","file":"/r/1.json","path":"/a/x/1.json","relative":"x/1.json","already_kept":false,"signed":false}'
_KEEP_FINISHED = '{"event":"finished","t":"2026-12-17T10:00:00.200Z","result":"completed","reason":"completed","detail":null,"exit_code":0,"kept":1,"already_kept":0,"not_records":null,"archive":"/a"}'
_RIG_STEP = '{"event":"step_ended","t":"2026-12-17T10:00:01.000Z","target_id":"t1","step":1,"try":1,"result":"completed","reason":"completed","detail":null,"exit_code":0,"status_code":0,"retry":false,"record":null,"duration_ms":120}'
_AUDIT_TARGET = '{"event":"target_ended","t":"2026-12-17T10:00:01.000Z","target_id":"t1","result":"findings","findings":2,"reason":null,"detail":null,"record":null}'
SEEDS_COMPANION_EVENTS = {
    "keep_run": "\x03" + "\n".join([_KEEP_STARTED, _KEEP_KEPT, _KEEP_FINISHED]) + "\n",
    "keep_run_crlf_pieces": "\x01" + "\r\n".join([_KEEP_STARTED, _KEEP_KEPT, _KEEP_FINISHED]) + "\r\n",
    "audit_run": "\x00" + "\n".join([_KEEP_STARTED.replace("keep", "audit"), _AUDIT_TARGET, _KEEP_FINISHED.replace('"exit_code":0', '"exit_code":1')]) + "\n",
    "plan_run": "\x05" + "\n".join([_KEEP_STARTED.replace("adl_records", "adl_rig"), _RIG_STEP, _KEEP_FINISHED]) + "\n",
    "no_events_exit_5": "\x05",
    "no_finished": "\x00" + _KEEP_STARTED + "\n",
    "finished_first": "\x00" + _KEEP_FINISHED + "\n",
    "started_twice": "\x00" + "\n".join([_KEEP_STARTED, _KEEP_STARTED, _KEEP_FINISHED]) + "\n",
    "event_after_finished": "\x00" + "\n".join([_KEEP_STARTED, _KEEP_FINISHED, _KEEP_KEPT]) + "\n",
    "unknown_events_number": "\x00" + _KEEP_STARTED.replace('"events":1', '"events":2') + "\n" + _KEEP_FINISHED + "\n",
    "exit_code_text": "\x00" + _KEEP_STARTED + "\n" + _KEEP_FINISHED.replace('"exit_code":0', '"exit_code":"0"') + "\n",
    "event_not_first": '\x00{"t":"x","event":"started","events":1}\n',
    "event_not_a_word": '\x00{"event":"Started Now","events":1}\n{"event":3}\n{"event":null}\n',
    "not_an_object": '\x00[1,2,3]\n"text"\n42\nnull\n',
    "plain_text": "\x00kept: /a/x/1.json\nalready kept: /a/x/2.json\n",
    "repeated_key": '\x00{"event":"started","event":"finished"}\n',
    "too_deep": '\x00{"event":"started","x":[[[[[[[[1]]]]]]]]}\n',
    "fraction_number": '\x00{"event":"started","events":1.5}\n',
    "overlong_line": "\x00" + '{"event":"started","events":1,"x":"' + "a" * 700 + '"}\n' + _KEEP_FINISHED + "\n",
    "line_at_limit": "\x00" + "a" * 512 + "\n" + "b" * 513 + "\n" + "c" * 511 + "\r\n",
    "no_final_newline": "\x07" + _KEEP_STARTED + "\n" + _KEEP_FINISHED,
    "signalled": "\x80" + _KEEP_STARTED + "\n",
    "empty": "",
}


def write_companion_events() -> int:
    out = ROOT / "libs" / "companion" / "fuzz" / "corpus" / "events"
    out.mkdir(parents=True, exist_ok=True)
    for name, text in SEEDS_COMPANION_EVENTS.items():
        (out / (name + ".bin")).write_bytes(text.encode("latin-1"))
    return len(SEEDS_COMPANION_EVENTS)


# The description file of adl_make_set (libs/set_maker/fuzz, target description): a good one, the smallest one, and a
# refusal of each kind, so that the fuzzer starts on both sides of every check.
_DESCRIPTION_HEAD = '{"format":1,"kind":"adl-media-set-description",'
_ONE_LOAD = '"loads":[{"part_number":"ACM47-1234-5678","files":[{"source":"a/app.bin","name":"APP.LUP"}]}]'
SEEDS_DESCRIPTION = {
    "example": """{
  "format": 1,
  "kind": "adl-media-set-description",
  "media_set": { "part_number": "ACM-SET-0001", "members": 2, "files_check": "sha1", "files_list_check": "crc32" },
  "loads": [
    {
      "part_number": "ACM47-1234-5678",
      "header_file": "ACM47.LUH",
      "type": "OPS",
      "target_hardware_ids": ["ACME", "ACMEFMS"],
      "check": "sha1",
      "files": [
        { "source": "payloads/app.bin", "name": "APPCODE.LUP", "kind": "data", "check": "crc32" },
        { "source": "payloads/nav.bin", "name": "NAVDATA.LUP", "kind": "data", "check": "crc32" },
        { "source": "payloads/CONFIG.LDR", "kind": "support" }
      ]
    },
    {
      "part_number": "ACM4C-0100-0200",
      "type": { "description": "Test software", "id": 4 },
      "target_hardware_ids": ["ACME"],
      "files": [ { "source": "payloads/selftest.bin", "name": "SELFTEST.LUP" } ]
    }
  ],
  "batch": { "part_number": "ACM4D-0100-0300", "comment": "Both loads for the unit" }
}
""",
    "minimal": _DESCRIPTION_HEAD + '"media_set":{"part_number":"ACM-SET-0001"},' + _ONE_LOAD + "}",
    "batch-targets": _DESCRIPTION_HEAD + '"media_set":{"part_number":"ACM-SET-0001","members":3},'
    '"loads":[{"part_number":"ACM47-1234-5678","target_hardware_ids":["ACME_L"],"files":[{"source":"a/app.bin"}]}],'
    '"batch":{"part_number":"ACM4C-0100-0200","file_name":"BATCH.LUB","targets":'
    '[{"id":"ACME_L","loads":["ACM47-1234-5678"]}]}}',
    "type-object": _DESCRIPTION_HEAD + '"media_set":{"part_number":"ACM-SET-0001"},'
    '"loads":[{"part_number":"ACM47-1234-5678","type":{"description":"EEC Operational Software","id":65535},'
    '"files":[{"source":"a/app.bin","name":"APP.LUP","check":"md5"}]}]}',
    "unknown-key": _DESCRIPTION_HEAD + '"media_set":{"part_number":"ACM-SET-0001","member":2},' + _ONE_LOAD + "}",
    "format-2": '{"format":2,"kind":"adl-media-set-description"}',
    "duplicate-key": _DESCRIPTION_HEAD + '"media_set":{"part_number":"A","part_number":"B"},' + _ONE_LOAD + "}",
    "absolute-source": _DESCRIPTION_HEAD + '"media_set":{"part_number":"ACM-SET-0001"},'
    '"loads":[{"part_number":"ACM47-1234-5678","files":[{"source":"/etc/app.bin","name":"APP.LUP"}]}]}',
    "name-the-window-refuses": _DESCRIPTION_HEAD + '"media_set":{"part_number":"ACM-SET-0001"},'
    '"loads":[{"part_number":"ACM47-1234-5678","files":[{"source":"a/app.bin","name":"CON.LUP"}]}]}',
    "part-number-wrong": _DESCRIPTION_HEAD + '"media_set":{"part_number":"ACM SET"},'
    '"loads":[{"part_number":"nope","files":[{"source":"a/app.bin","name":"APP.LUP"}]}]}',
    "trailing-comma": _DESCRIPTION_HEAD + '"media_set":{"part_number":"ACM-SET-0001"},' + _ONE_LOAD + ",}",
    "not-an-object": "[]",
    "empty": "",
}


# The command line of adl_make_set, one argument to a line: each way it can be right and each way it can be wrong.
SEEDS_OPTIONS = {
    "make": "make\nset.json\n--output\nout\n",
    "make-all": "make\nset.json\n--output\nout\n--source-root\nsrc\n--json\n",
    "verify": "verify\nfolder\n",
    "inspect-json": "inspect\nfolder\n--json\n",
    "options-first": "--json\nmake\n--output\nout\nset.json\n",
    "help": "--help\n",
    "version": "make\n--version\n",
    "no-command": "",
    "unknown-command": "compare\na\n",
    "needs-output": "make\nset.json\n",
    "output-for-verify": "verify\nfolder\n--output\nout\n",
    "output-needs-a-value": "make\nset.json\n--output\n--json\n",
    "given-twice": "make\nset.json\n--output\nx\n--output\ny\n",
    "two-subjects": "inspect\na\nb\n",
    "empty-subject": "inspect\n\n",
    "unknown-option": "verify\nfolder\n--quiet\n",
}


def _golden_module():
    """tests/golden/make_golden.py, the independent writer of the golden media set, loaded as a module."""
    spec = importlib.util.spec_from_file_location("make_golden", ROOT / "tests" / "golden" / "make_golden.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def _set_archive(files) -> bytes:
    """The input of libs/set_maker/fuzz (target inspect_set): for each file, the member number as 16 bits, the
    length and the bytes of its pathname, of its name, and the 32-bit length and the bytes of its content."""
    out = b""
    for member, pathname, name, content in files:
        out += struct.pack(">H", member) + bytes([len(pathname)]) + pathname.encode("ascii")
        out += bytes([len(name)]) + name.encode("ascii") + struct.pack(">I", len(content)) + content
    return out


def write_set_maker() -> int:
    """The description seeds, and the golden media set (two members, a batch, a stray file) as an archive of its
    files, whole and in the ways it can be wrong."""
    base = ROOT / "libs" / "set_maker" / "fuzz" / "corpus"
    description = base / "description"
    description.mkdir(parents=True, exist_ok=True)
    for name, text in SEEDS_DESCRIPTION.items():
        (description / f"{name}.bin").write_bytes(text.encode("utf-8"))

    golden = _golden_module()
    built = golden.media_set()
    root = "\\" + golden.LOAD_PN.replace("-", "") + "\\"
    whole = [
        (1, "\\", "LOADS.LUM", built["loads"][0]),
        (1, "\\", "BATCHES.LUM", built["batches"][0]),
        (1, "\\", "FILES.LUM", built["files"][0]),
        (1, root, golden.HEADER_NAME, built["header"]),
        (1, root, "APP.LUP", golden.DATA1),
        (1, root, "CONFIG.LDR", golden.CONFIG),
        (1, "\\", "NON_LOAD.CRC", golden.NON_LOAD),
        (2, "\\", "LOADS.LUM", built["loads"][1]),
        (2, "\\", "BATCHES.LUM", built["batches"][1]),
        (2, "\\", "FILES.LUM", built["files"][1]),
        (2, "\\", "ACM47.LUB", built["batch"]),
        (2, root + "disk001\\", "DATA.LUP", golden.DATA2),
    ]
    changed = [(m, p, n, c if n != "APP.LUP" else bytes([c[0] ^ 1]) + c[1:]) for m, p, n, c in whole]
    seeds = {
        "two-member-set": _set_archive(whole),
        "member-2-missing": _set_archive([f for f in whole if f[0] == 1]),
        "lists-only": _set_archive([f for f in whole if f[2].endswith(".LUM")]),
        "one-byte-changed": _set_archive(changed),
        "no-files": b"",
    }
    options = base / "options"
    options.mkdir(parents=True, exist_ok=True)
    for name, text in SEEDS_OPTIONS.items():
        (options / f"{name}.bin").write_bytes(text.encode("utf-8"))
    out = base / "inspect_set"
    out.mkdir(parents=True, exist_ok=True)
    for name, data in seeds.items():
        (out / f"{name}.bin").write_bytes(data)
    return len(SEEDS_DESCRIPTION) + len(SEEDS_OPTIONS) + len(seeds)


# Scenario files for libs/scenario_base/fuzz (target envelope), which reads its input as the file: a good one for each
# trigger, the shapes of the two kinds, and the ways a file is refused (the strict JSON reader's and the reader's own).
SEEDS_SCENARIO = {
    "mock_full": """{
  "kind": "adl-mock-scenario",
  "format": 1,
  "name": "Slow start, lost status files, then an abort",
  "description": "The first request waits 2 s. Half the status files from the 2nd on are lost, 3 times at most.",
  "seed": 20261120,
  "steps": [
    { "when": { "request": 1 }, "do": { "action": "wait", "seconds": 2 } },
    { "comment": "only the second upload request", "when": { "request": 2, "operation": "upload" },
      "do": { "action": "delay", "min_ms": 200, "max_ms": 900 } },
    { "when": { "status_file": 2, "every": 1, "times": 3 }, "per_mille": 500, "do": { "action": "drop_status_file" } },
    { "when": { "after_ms": 20000, "every": 10 }, "do": { "action": "abort" } }
  ]
}
""",
    "empty_steps": '{"kind":"adl-mock-scenario","format":1,"steps":[]}',
    "loader_style": """{"kind":"adl-loader-scenario","format":1,"seed":7,"steps":[
  {"when":{"request":3},"on":{"datagram":"data"},"count":2,"do":{"action":"drop"}}]}""",
    "non_ascii_name": r'{"kind":"adl-mock-scenario","format":1,"name":"Abbruch nach fünf Sekunden – 😀","steps":[]}',
    # The same as JSON escapes (a surrogate pair among them) and not as the characters themselves.
    "escaped_name": '{"kind":"adl-mock-scenario","format":1,"name":"a' + chr(92) + 'u00fc ' + chr(92) + 'ud83d' + chr(92) + 'ude00","steps":[]}',
    "wrong_kind": '{"kind":"adl-loader-scenario","format":1,"steps":[]}',
    "unknown_kind": '{"kind":"adl-other","format":1,"steps":[]}',
    "newer_format": '{"kind":"adl-mock-scenario","format":2,"steps":[],"new_key":true}',
    "unknown_key": '{"kind":"adl-mock-scenario","format":1,"steps":[{"when":{"request":1},"chanse":5,"do":{"action":"wait"}}]}',
    "two_triggers": '{"kind":"adl-mock-scenario","format":1,"steps":[{"when":{"request":1,"after_ms":5},"do":{"action":"silent"}}]}',
    "no_trigger": '{"kind":"adl-mock-scenario","format":1,"steps":[{"when":{},"do":{"action":"silent"}}]}',
    "per_mille_without_seed": '{"kind":"adl-mock-scenario","format":1,"steps":[{"when":{"status_file":1},"per_mille":100,"do":{"action":"abort"}}]}',
    "fraction": '{"kind":"adl-mock-scenario","format":1,"seed":1.5,"steps":[]}',
    "repeated_key": '{"kind":"adl-mock-scenario","kind":"adl-mock-scenario","format":1,"steps":[]}',
    "too_deep": '{"kind":"adl-mock-scenario","format":1,"steps":[[[[[[[[[[1]]]]]]]]]]}',
    "comment_in_file": '{"kind":"adl-mock-scenario",/* no */"format":1,"steps":[]}',
    "limits": '{"kind":"adl-mock-scenario","format":1,"seed":9007199254740991,"steps":[{"when":{"after_ms":86400000,"every":86400000,"times":1000000},"per_mille":1000,"do":{"action":"silent"}}]}',
}


def write_scenarios() -> int:
    out = ROOT / "libs" / "scenario_base" / "fuzz" / "corpus" / "envelope"
    out.mkdir(parents=True, exist_ok=True)
    for name, text in SEEDS_SCENARIO.items():
        (out / (name + ".json")).write_bytes(text.encode("utf-8"))
    return len(SEEDS_SCENARIO)


# The mock target's scenario files for libs/mock_scenario/fuzz (target scenario): the example of the guide, every action
# with a trigger it goes with, the limits, and the ways a file is refused (the reader's own sentences).
SEEDS_MOCK_SCENARIO = {
    "guide_example": """{
  "kind": "adl-mock-scenario",
  "format": 1,
  "name": "Slow start, lost status files, then an abort",
  "description": "The first request waits 2 s. Uploads answer a little late. Half the status files from the 2nd on are lost, 3 times at most. 20 s into an operation the target gives up.",
  "seed": 20261120,
  "steps": [
    {
      "when": { "request": 1 },
      "do": { "action": "wait", "seconds": 2 }
    },
    {
      "comment": "only the second upload request, held back between 200 and 900 ms",
      "when": { "request": 2, "operation": "upload" },
      "do": { "action": "delay", "min_ms": 200, "max_ms": 900 }
    },
    {
      "when": { "status_file": 2, "every": 1, "times": 3 },
      "per_mille": 500,
      "do": { "action": "drop_status_file" }
    },
    {
      "when": { "after_ms": 20000 },
      "do": { "action": "abort" }
    }
  ]
}
""",
    "every_action": """{"kind":"adl-mock-scenario","format":1,"seed":3,"steps":[
  {"when":{"request":1},"do":{"action":"wait","seconds":5}},
  {"when":{"request":2},"do":{"action":"refuse","code":"0x1002"}},
  {"when":{"request":3},"do":{"action":"invalid_init_file"}},
  {"when":{"request":4},"do":{"action":"corrupt_served"}},
  {"when":{"request":5},"do":{"action":"delay","ms":250}},
  {"when":{"request":6},"do":{"action":"drop_datagram"}},
  {"when":{"request":7},"do":{"action":"duplicate_datagram"}},
  {"when":{"request":8},"do":{"action":"reorder_datagram"}},
  {"when":{"status_file":3},"do":{"action":"drop_status_file"}},
  {"when":{"status_file":4},"do":{"action":"abort"}},
  {"when":{"status_file":5},"do":{"action":"silent"}},
  {"when":{"status_file":6},"do":{"action":"wrong_checksum"}},
  {"when":{"after_ms":1500,"every":500,"times":2,"operation":"download_media_defined"},"per_mille":300,
   "do":{"action":"delay","min_ms":10,"max_ms":90}}]}""",
    "datagram_example": """{
  "kind": "adl-mock-scenario",
  "format": 1,
  "name": "A line that loses data",
  "description": "One in ten blocks of a status file is lost. The acknowledgement of block 3 of an upload is sent three times. After the first status file, the next two datagrams are held back until another has gone. From half a second into an operation, 20 datagrams of LOAD1.BIN are late by 100 to 300 ms.",
  "seed": 20261121,
  "steps": [
    {
      "when": { "request": 1, "every": 1 },
      "on": { "datagram": "data", "file": ".LUS" },
      "per_mille": 100,
      "count": 65535,
      "do": { "action": "drop_datagram" }
    },
    {
      "when": { "request": 1, "operation": "upload" },
      "on": { "datagram": "ack", "block": 3 },
      "do": { "action": "duplicate_datagram", "copies": 3 }
    },
    {
      "when": { "status_file": 1 },
      "on": {},
      "count": 2,
      "do": { "action": "reorder_datagram", "within_ms": 400 }
    },
    {
      "when": { "after_ms": 500 },
      "on": { "file": "LOAD1.BIN" },
      "count": 20,
      "do": { "action": "delay", "min_ms": 100, "max_ms": 300 }
    }
  ]
}
""",
    "datagram_limits": '{"kind":"adl-mock-scenario","format":1,"seed":9007199254740991,"steps":[{"when":{"request":1},"on":{"datagram":"data","file":"A","block":65535},"per_mille":1000,"count":65535,"do":{"action":"duplicate_datagram","copies":16}},{"when":{"request":1},"on":{"datagram":"any","block":0},"do":{"action":"reorder_datagram","within_ms":60000}},{"when":{"request":1},"on":{"datagram":"error"},"do":{"action":"drop_datagram"}}]}',
    "minimum": '{"kind":"adl-mock-scenario","format":1,"steps":[]}',
    "limits": '{"kind":"adl-mock-scenario","format":1,"seed":9007199254740991,"steps":[{"when":{"after_ms":86400000,"every":86400000,"times":1000000},"per_mille":1000,"do":{"action":"delay","min_ms":0,"max_ms":60000}}]}',
    "wrong_trigger_for_wait": '{"kind":"adl-mock-scenario","format":1,"steps":[{"when":{"status_file":2},"do":{"action":"wait","seconds":1}}]}',
    "wrong_trigger_for_abort": '{"kind":"adl-mock-scenario","format":1,"steps":[{"when":{"request":2},"do":{"action":"abort"}}]}',
    "unknown_action": '{"kind":"adl-mock-scenario","format":1,"steps":[{"when":{"request":1},"do":{"action":"explode"}}]}',
    "unknown_key_in_do": '{"kind":"adl-mock-scenario","format":1,"steps":[{"when":{"status_file":1},"do":{"action":"silent","for_ms":5}}]}',
    "delay_without_seed": '{"kind":"adl-mock-scenario","format":1,"steps":[{"when":{"request":1},"do":{"action":"delay","min_ms":1,"max_ms":9}}]}',
    "delay_both_forms": '{"kind":"adl-mock-scenario","format":1,"seed":1,"steps":[{"when":{"request":1},"do":{"action":"delay","ms":5,"max_ms":9}}]}',
    "refuse_code": '{"kind":"adl-mock-scenario","format":1,"steps":[{"when":{"request":1},"do":{"action":"refuse","code":"0x1001"}}]}',
    "operation_word": '{"kind":"adl-mock-scenario","format":1,"steps":[{"when":{"request":1,"operation":"download"},"do":{"action":"invalid_init_file"}}]}',
    "wait_zero": '{"kind":"adl-mock-scenario","format":1,"steps":[{"when":{"request":1},"do":{"action":"wait","seconds":0}}]}',
    "loader_kind": '{"kind":"adl-loader-scenario","format":1,"steps":[]}',
    "newer_format": '{"kind":"adl-mock-scenario","format":2,"steps":[],"new_key":true}',
    "not_json": '{"kind":"adl-mock-scenario","format":1,"steps":[],}',
    "copies_one": '{"kind":"adl-mock-scenario","format":1,"steps":[{"when":{"request":1},"do":{"action":"duplicate_datagram","copies":1}}]}',
    "within_zero": '{"kind":"adl-mock-scenario","format":1,"steps":[{"when":{"request":1},"do":{"action":"reorder_datagram","within_ms":0}}]}',
    "count_with_wait": '{"kind":"adl-mock-scenario","format":1,"steps":[{"when":{"request":1},"count":2,"do":{"action":"wait","seconds":1}}]}',
    "datagram_word": '{"kind":"adl-mock-scenario","format":1,"steps":[{"when":{"request":1},"on":{"datagram":"other"},"do":{"action":"drop_datagram"}}]}',
    "block_with_request": '{"kind":"adl-mock-scenario","format":1,"steps":[{"when":{"request":1},"on":{"datagram":"request","block":1},"do":{"action":"drop_datagram"}}]}',
    "on_not_object": '{"kind":"adl-mock-scenario","format":1,"steps":[{"when":{"request":1},"on":"data","do":{"action":"drop_datagram"}}]}',
    "count_zero": '{"kind":"adl-mock-scenario","format":1,"steps":[{"when":{"request":1},"count":0,"do":{"action":"drop_datagram"}}]}',
}


def write_mock_scenarios() -> int:
    out = ROOT / "libs" / "mock_scenario" / "fuzz" / "corpus" / "scenario"
    out.mkdir(parents=True, exist_ok=True)
    for name, text in SEEDS_MOCK_SCENARIO.items():
        (out / (name + ".json")).write_bytes(text.encode("utf-8"))
    return len(SEEDS_MOCK_SCENARIO)


def write_esp_images() -> int:
    """The start of an ESP-IDF image (libs/slot_target): esp_image_header_t, the first segment's header,
    esp_app_desc_t and the project's own description."""
    def image(chip: int = 9, magic: int = 0xE9, description: int = 0xABCD5432, segment: int = 4096,
              project: bytes = b"flight", custom: bytes = b"board-A") -> bytes:
        header = struct.pack("<BBBBIB3sHBHH4sB", magic, 5, 2, 0x2F, 0x40375000, 0xEE, bytes(3), chip, 0, 0, 99,
                             bytes(4), 1)
        text = struct.pack("<II8s32s32s16s16s32s", description, 3, bytes(8), b"1.2.3", project, b"10:00:00",
                           b"Jan  1 2027", b"v6.1")
        return header + struct.pack("<II", 0x3C020020, segment) + text.ljust(256, b"\0") + custom

    return write_text("slot_target", "esp_image", {
        "esp32s3": image(),
        "esp32p4": image(chip=18),
        "full-name": image(project=b"n" * 32),
        "short-segment": image(segment=260),
        "no-description": image(description=0),
        "not-an-image": image(magic=0x7F),
        "cut-short": image()[:200],
    })


def main() -> int:
    total = write(ROOT / "tests/golden/golden_payloads.hpp", "arinc665", SEEDS_665)
    total += write(ROOT / "tests/golden/golden_615a.hpp", "arinc615a", SEEDS_615A)
    total += write_text("loader_core", "ipv4_address", SEEDS_IPV4)
    total += write(ROOT / "tests/golden/golden_licence.hpp", "licence", SEEDS_LICENCE)
    total += write_loader_scenario()
    total += write_command_lines()
    total += write_owner()
    total += write_set_maker()
    total += write_scenarios()
    total += write_mock_scenarios()
    nul = chr(0)
    total += write_text("load", "load_options", {n: nul.join(a) for n, a in SEEDS_LOAD.items()}, root="apps")
    total += write_text("load", "serve_request", SEEDS_SERVE, root="apps")
    total += write_licence_cli()
    total += write_companion()
    total += write_companion_keys()
    total += write_companion_events()
    total += write_esp_images()
    print(f"{total} seed file(s) written")
    return 0


if __name__ == "__main__":
    sys.exit(main())
