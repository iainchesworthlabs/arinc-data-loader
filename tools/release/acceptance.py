#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Run the command-line programs of a downloaded runtime package the way a user does, and check what they do.

    python3 -I tools/release/acceptance.py --package <arinc-data-loader-VERSION-SYSTEM-ARCH.zip|.tar.gz|.dmg>
                                           [--sums SHA512SUMS] [--work <dir>] [--licences <dir>]
                                           [--address-a 127.0.0.2] [--address-b 127.0.0.3] [--keep]

The build's own tests run the programs from the build tree against simulated targets
(tests/loopback, tests/mock_cli, tests/load). tools/release/Test-Package.ps1 starts the windowed programs from
an unpacked package. This script is the third step: it takes the package that a user downloads, unpacks it into
a folder whose name has a space and letters outside ASCII, and drives adl_load, adl_mock, adl_make_set and
adl_licence over real sockets on the loopback interface, as docs/load-command.md and
docs/user-guide/command-line.md say they behave. .github/workflows/release-acceptance.yml runs it on the
three desktops for every published release.

What it checks:

  sums        The package's SHA-512 matches its line in SHA512SUMS (with --sums).
  versions    Each program answers --version with the version in the package's name.
  licence     With an empty ADL_SETTINGS_DIR the edition is Community and no file is found. A licence that
              the test key signed (tests/licence/data/licences) is refused by verify and by import, and import
              leaves the licence folder empty: a release accepts no test key.
  make_set    A description makes a media set, twice, with the same bytes. verify passes, inspect --json
              reads. An unknown option is wrong usage (2).
  operations  Against adl_mock: find runs; information with --record writes a record that names the edition;
              upload of every load; download of every file. Exit codes: a media set that is not there (3), a
              target that does not answer (4), a scenario file that cannot be read (5), wrong usage (2).
  scenario    A mock scenario that refuses with 0x1002 makes the operation fail (1) and writes its
              scenario_step, the same on two runs.
  serve       adl_load serve runs two operations on two targets at once, refuses a third on a busy address,
              and stops when asked.
  abandoned   A loader killed during an upload: the mock ends that operation with 0x1003 and serves the next.
  odd_names   A media set folder with a file named in Japanese ends with a documented exit code, not a crash.

The loader listens on UDP port 59 and FIND uses port 1001. On Linux an unprivileged user needs
`sysctl net.ipv4.ip_unprivileged_port_start=0`. Where that cannot be done, --high-ports gives the mocks and the loader
ports above 1024 (--tftp-port, --find-port, --target-port, --control-port), which the workflow uses on macOS. macOS also
needs `ifconfig lo0 alias 127.0.0.2` and `127.0.0.3`.

Exit status: 0 = every check passed, 1 = a check failed (each is printed), 2 = bad invocation or a package that
could not be unpacked.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import platform
import queue
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import threading
import time
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
TEST_LICENCES = ROOT / "tests" / "licence" / "data" / "licences"
CLI_PROGRAMS = ("adl_load", "adl_mock", "adl_make_set", "adl_licence")
POSITION = "HNPFMS_L"
# Long enough for a whole Information operation against the mock with its default pace, with room for a slow runner.
OPERATION_SECONDS = 60


class Report:
    """Collects the result of each check and prints it as it comes."""

    def __init__(self) -> None:
        self.failures: list[str] = []
        self.passes = 0

    def ok(self, text: str) -> None:
        self.passes += 1
        print(f"  ok    {text}", flush=True)

    def fail(self, text: str) -> None:
        self.failures.append(text)
        print(f"  FAIL  {text}", flush=True)

    def check(self, condition: bool, text: str, detail: str = "") -> bool:
        if condition:
            self.ok(text)
        else:
            self.fail(f"{text}{': ' + detail if detail else ''}")
        return condition

    def section(self, name: str) -> None:
        print(f"\n== {name}", flush=True)


# --- unpacking -------------------------------------------------------------------------------------------------


def unpack(package: Path, into: Path) -> Path:
    """Unpack a .zip, .tar.gz or .dmg into `into` and return the folder that holds the programs."""
    into.mkdir(parents=True, exist_ok=True)
    name = package.name
    if name.endswith(".zip"):
        with zipfile.ZipFile(package) as archive:
            archive.extractall(into)
        # zipfile drops the permission bits; a zip is for Windows, but keep it usable elsewhere.
        if os.name != "nt":
            for path in into.rglob("*"):
                if path.is_file():
                    path.chmod(0o755)
    elif name.endswith(".tar.gz"):
        with tarfile.open(package, "r:gz") as archive:
            archive.extractall(into, filter="tar")
    elif name.endswith(".dmg"):
        mount = Path(tempfile.mkdtemp(prefix="adl-dmg-"))
        subprocess.run(["hdiutil", "attach", "-readonly", "-nobrowse", "-noverify", "-mountpoint", str(mount),
                        str(package)], check=True, stdout=subprocess.DEVNULL)
        try:
            subprocess.run(["ditto", str(mount), str(into)], check=True)
        finally:
            subprocess.run(["hdiutil", "detach", str(mount), "-force"], stdout=subprocess.DEVNULL,
                           stderr=subprocess.DEVNULL)
    else:
        raise ValueError(f"do not know how to unpack {name}")
    entries = [entry for entry in into.iterdir() if not entry.name.startswith(".")]
    if len(entries) == 1 and entries[0].is_dir() and not entries[0].name.endswith(".app"):
        return entries[0]
    return into


def find_program(root: Path, name: str) -> Path | None:
    """The same places tools/release/Test-Package.ps1 looks in."""
    candidates = [root / f"{name}.exe", root / "bin" / f"{name}.exe", root / "bin" / name, root / name,
                  root / f"{name}.app" / "Contents" / "MacOS" / name, root / "tools" / name]
    for candidate in candidates:
        if candidate.is_file():
            return candidate
    for candidate in root.rglob(f"{name}.exe" if os.name == "nt" else name):
        if candidate.is_file() and os.access(candidate, os.X_OK):
            return candidate
    return None


def version_of(package: Path) -> str:
    """arinc-data-loader-1.0.0-rc.1-linux-x86_64.tar.gz -> 1.0.0-rc.1"""
    match = re.match(r"arinc-data-loader-(\d+\.\d+\.\d+(?:-[0-9A-Za-z.]+?)?)-(?:linux|macos|windows)-", package.name)
    if not match:
        raise ValueError(f"cannot read a version from {package.name}")
    return match.group(1)


# --- running programs -----------------------------------------------------------------------------------------


class Runner:
    """Starts the programs of the package with an environment of their own."""

    def __init__(self, programs: dict[str, Path], settings: Path, work: Path) -> None:
        self.programs = programs
        self.work = work
        self.env = {key: value for key, value in os.environ.items()
                    if not re.match(r"^(QT_|QML|LD_LIBRARY_PATH|DYLD_|ADL_|ADLPRO_)", key)}
        self.env["ADL_SETTINGS_DIR"] = str(settings)
        # With --high-ports: what adl_mock and adl_load get so that neither needs a port below 1024.
        self.mock_ports: list[str] = []
        self.target_ports: list[str] = []
        self.control_ports: list[str] = []

    def use_high_ports(self) -> None:
        self.mock_ports = ["--tftp-port", "5959", "--find-port", "5960"]
        self.target_ports = ["--target-port", "5959"]
        self.control_ports = ["--control-port", "5961"]

    def load(self, command: str, *args: str, timeout: float = OPERATION_SECONDS) -> subprocess.CompletedProcess[str]:
        """adl_load <command> with the ports of this run."""
        return self.run("adl_load", command, *args, *self.target_ports, *self.control_ports, timeout=timeout)

    def start_load(self, command: str, *args: str) -> subprocess.Popen[str]:
        return self.start("adl_load", command, *args, *self.target_ports, *self.control_ports)

    def run(self, name: str, *args: str, timeout: float = OPERATION_SECONDS, env: dict[str, str] | None = None,
            stdin: str | None = None) -> subprocess.CompletedProcess[str]:
        return subprocess.run([str(self.programs[name]), *args], cwd=self.work, env=env or self.env,
                              input=stdin, capture_output=True, text=True, encoding="utf-8", errors="replace",
                              timeout=timeout)

    def start(self, name: str, *args: str, stdin: bool = False) -> subprocess.Popen[str]:
        return subprocess.Popen([str(self.programs[name]), *args], cwd=self.work, env=self.env,
                                stdin=subprocess.PIPE if stdin else subprocess.DEVNULL, stdout=subprocess.PIPE,
                                stderr=subprocess.PIPE, text=True, encoding="utf-8", errors="replace", bufsize=1)


def json_lines(text: str) -> list[dict]:
    events = []
    for line in text.splitlines():
        line = line.strip()
        if not line.startswith("{"):
            continue
        try:
            events.append(json.loads(line))
        except json.JSONDecodeError:
            pass
    return events


def last_finished(text: str) -> dict | None:
    finished = [event for event in json_lines(text) if event.get("event") == "finished"]
    return finished[-1] if finished else None


class Mock:
    """An adl_mock in the background whose JSON events are read as they come."""

    def __init__(self, runner: Runner, address: str, *extra: str, seconds: int = 300) -> None:
        self.process = runner.start("adl_mock", "--address", address, "--think-time-ms", "100", "--status-period",
                                    "1", "--seconds", str(seconds), "--json", *runner.mock_ports, *extra)
        self.events: queue.Queue[dict] = queue.Queue()
        self.all: list[dict] = []
        self.stderr = ""
        self._reader = threading.Thread(target=self._read, daemon=True)
        self._reader.start()
        self.started = self.wait_for(lambda event: event.get("event") == "started", 15)
        if self.started is None:
            # Say why: what the program wrote on standard error, and its exit code.
            self.stop()
            self.stderr = f"exit {self.process.returncode}: {self.stderr.strip()}"

    def _read(self) -> None:
        assert self.process.stdout is not None
        for line in self.process.stdout:
            line = line.strip()
            if line.startswith("{"):
                try:
                    event = json.loads(line)
                except json.JSONDecodeError:
                    continue
                self.all.append(event)
                self.events.put(event)

    def wait_for(self, predicate, seconds: float) -> dict | None:
        deadline = time.monotonic() + seconds
        while time.monotonic() < deadline:
            try:
                event = self.events.get(timeout=max(0.05, deadline - time.monotonic()))
            except queue.Empty:
                break
            if predicate(event):
                return event
        return None

    def stop(self) -> None:
        if self.process.poll() is None:
            self.process.kill()
        self.process.wait(timeout=10)
        if self.process.stderr is not None:
            self.stderr = self.process.stderr.read()
        self._reader.join(timeout=5)


# --- the checks ---------------------------------------------------------------------------------------------


def check_sums(report: Report, package: Path, sums: Path) -> None:
    report.section("sums")
    lines = {}
    for line in sums.read_text(encoding="utf-8").splitlines():
        parts = line.split()
        if len(parts) == 2:
            lines[parts[1].lstrip("*")] = parts[0].lower()
    expected = lines.get(package.name)
    if not report.check(expected is not None, f"{package.name} has a line in {sums.name}"):
        return
    digest = hashlib.sha512()
    with package.open("rb") as stream:
        for block in iter(lambda: stream.read(1 << 20), b""):
            digest.update(block)
    report.check(digest.hexdigest() == expected, f"the SHA-512 of {package.name} matches {sums.name}")


def check_versions(report: Report, runner: Runner, version: str) -> None:
    report.section("versions")
    numeric = version.split("-")[0]
    for name in ("adl_load", "adl_mock", "adl_make_set"):
        result = runner.run(name, "--version", timeout=20)
        report.check(result.returncode == 0 and result.stdout.strip() == f"{name} {numeric} events 1",
                     f"{name} --version says '{name} {numeric} events 1'", f"exit {result.returncode}: {result.stdout.strip()!r}")
    result = runner.run("adl_licence", "--version", timeout=20)
    report.check(result.returncode == 0 and result.stdout.strip() == f"adl_licence v{version}",
                 f"adl_licence --version says 'adl_licence v{version}'", f"exit {result.returncode}: {result.stdout.strip()!r}")


def check_licence(report: Report, runner: Runner, settings: Path, licences: Path) -> None:
    report.section("licence")
    result = runner.run("adl_licence", "show", timeout=20)
    report.check(result.returncode == 0, "adl_licence show ends with 0", f"exit {result.returncode}: {result.stderr.strip()}")
    report.check(re.search(r"^Edition: community$", result.stdout, re.MULTILINE) is not None,
                 "with no licence the edition is Community", result.stdout.strip())
    report.check(re.search(r"^Files: none$", result.stdout, re.MULTILINE) is not None,
                 "with an empty ADL_SETTINGS_DIR no licence file is found", result.stdout.strip())

    if not licences.is_dir():
        report.fail(f"the test licences are not at {licences}")
        return
    for name in ("valid.adllic", "enterprise.adllic", "bad_signature.adllic", "malformed.adllic", "newer_version.adllic"):
        path = licences / name
        if not path.is_file():
            report.fail(f"{name} is not among the test licences")
            continue
        result = runner.run("adl_licence", "verify", str(path), timeout=20)
        report.check(result.returncode == 1, f"verify refuses the test licence {name} (exit 1)",
                     f"exit {result.returncode}: {(result.stdout + result.stderr).strip()}")
    result = runner.run("adl_licence", "import", str(licences / "valid.adllic"), timeout=20)
    report.check(result.returncode == 1, "import refuses a licence signed with the test key (exit 1)",
                 f"exit {result.returncode}: {(result.stdout + result.stderr).strip()}")
    folder = settings / "licences"
    left = sorted(path.name for path in folder.iterdir()) if folder.is_dir() else []
    report.check(not left, "a refused import writes nothing into the licence folder", ", ".join(left))
    result = runner.run("adl_licence", "verify", str(runner.work / "no such file.adllic"), timeout=20)
    report.check(result.returncode == 1, "verify of a file that is not there ends with 1", f"exit {result.returncode}")
    result = runner.run("adl_licence", "frobnicate", timeout=20)
    report.check(result.returncode == 2, "an unknown command is wrong usage (exit 2)", f"exit {result.returncode}")


def write_description(folder: Path, size: int) -> Path:
    payloads = folder / "payloads"
    payloads.mkdir(parents=True, exist_ok=True)
    # Bytes that are the same on every run, so that two runs can be compared.
    seed = hashlib.sha512(b"adl acceptance").digest()
    data = bytearray()
    while len(data) < size:
        seed = hashlib.sha512(seed).digest()
        data += seed
    (payloads / "app.bin").write_bytes(bytes(data[:size]))
    (payloads / "nav.bin").write_bytes(bytes(data[: size // 3]))
    description = {
        "format": 1,
        "kind": "adl-media-set-description",
        "media_set": {"part_number": "ACM-SET-0001", "members": 1, "files_check": "sha1", "files_list_check": "crc32"},
        "loads": [
            {
                "part_number": "ACM47-1234-5678",
                "header_file": "ACM47.LUH",
                "type": "OPS",
                "target_hardware_ids": ["HNPFMS"],
                "check": "sha1",
                "files": [
                    {"source": "payloads/app.bin", "name": "APPCODE.LUP", "kind": "data", "check": "crc32"},
                    {"source": "payloads/nav.bin", "name": "NAVDATA.LUP", "kind": "data", "check": "md5"},
                ],
            }
        ],
    }
    path = folder / "description.json"
    path.write_text(json.dumps(description, indent=2), encoding="utf-8")
    return path


def tree_digest(folder: Path) -> dict[str, str]:
    return {path.relative_to(folder).as_posix(): hashlib.sha256(path.read_bytes()).hexdigest()
            for path in sorted(folder.rglob("*")) if path.is_file()}


def check_make_set(report: Report, runner: Runner) -> Path | None:
    report.section("make_set")
    source = runner.work / "set source"
    description = write_description(source, 300_000)
    first = runner.work / "set one"
    second = runner.work / "set two"
    result = runner.run("adl_make_set", "make", str(description), "--output", str(first))
    if not report.check(result.returncode == 0 and first.is_dir(), "adl_make_set make writes a media set (exit 0)",
                        f"exit {result.returncode}: {(result.stdout + result.stderr).strip()}"):
        return None
    result = runner.run("adl_make_set", "make", str(description), "--output", str(second))
    report.check(result.returncode == 0 and tree_digest(first) == tree_digest(second),
                 "the same description makes the same bytes twice")
    result = runner.run("adl_make_set", "verify", str(first))
    report.check(result.returncode == 0, "adl_make_set verify passes the set", f"exit {result.returncode}: {result.stdout.strip()}")
    result = runner.run("adl_make_set", "inspect", str(first), "--json")
    try:
        inspected = json.loads(result.stdout)
        readable = isinstance(inspected, dict)
    except json.JSONDecodeError:
        readable = False
    report.check(result.returncode == 0 and readable, "adl_make_set inspect --json writes one JSON document",
                 f"exit {result.returncode}")
    report.check("ACM47-1234-5678" in result.stdout, "inspect names the load's part number")
    result = runner.run("adl_make_set", "make", str(description), "--into", str(runner.work / "x"))
    report.check(result.returncode == 2, "an unknown option of adl_make_set is wrong usage (exit 2)", f"exit {result.returncode}")
    return first


def check_operations(report: Report, runner: Runner, address: str, media_set: Path | None) -> None:
    report.section("operations")
    mock = Mock(runner, address)
    try:
        if not report.check(mock.started is not None, f"adl_mock starts on {address}", mock.stderr):
            return
        # FIND is not checked: a loader and a target on one computer cannot both have port 1001 reliably, so the
        # loader names a target on this computer by its address (docs/mock-target.md). FIND stays a manual check.
        result = runner.run("adl_load", "find", "--seconds", "1", "--json", timeout=30)
        finished = last_finished(result.stdout)
        report.check(result.returncode == 0 and finished is not None and "count" in finished,
                     "adl_load find runs and reports a count (exit 0)", f"exit {result.returncode}: {result.stderr.strip()}")

        record = runner.work / "information record.json"
        result = runner.load("information", "--target", address, "--position", POSITION, "--json",
                            "--record", str(record))
        finished = last_finished(result.stdout)
        report.check(result.returncode == 0 and finished is not None and finished.get("result") == "completed",
                     "information completes (exit 0)", f"exit {result.returncode}: {finished}")
        configuration = [event for event in json_lines(result.stdout) if event.get("event") == "configuration"]
        report.check(bool(configuration), "information writes the target's configuration")
        try:
            content = json.loads(record.read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError) as error:
            content = {}
            report.fail(f"--record wrote a JSON file: {error}")
        licence = content.get("licence") if isinstance(content, dict) else None
        report.check(isinstance(licence, dict) and str(licence.get("edition", "")).lower() == "community",
                     "the record's licence key says the edition is Community", json.dumps(licence))

        if media_set is not None:
            result = runner.load("upload", "--target", address, "--position", POSITION, "--media-set",
                                str(media_set), "--all-loads", "--json")
            finished = last_finished(result.stdout)
            report.check(result.returncode == 0 and finished is not None and finished.get("result") == "completed",
                         "upload of every load completes (exit 0)", f"exit {result.returncode}: {finished}")
            received = mock.wait_for(lambda event: event.get("event") == "upload_received", 10)
            report.check(received is not None and received.get("part_number") == "ACM47-1234-5678",
                         "the mock received the load", json.dumps(received))

        into = runner.work / "downloads"
        result = runner.load("download", "--target", address, "--position", POSITION, "--into", str(into),
                            "--pick-all", "--json")
        finished = last_finished(result.stdout)
        folder = Path(finished["download_folder"]) if finished and finished.get("download_folder") else None
        if folder is not None and not folder.is_absolute():
            folder = runner.work / folder
        files = [path for path in folder.rglob("*") if path.is_file()] if folder and folder.is_dir() else []
        report.check(result.returncode == 0 and bool(files), "download of every file completes and writes the files",
                     f"exit {result.returncode}: {finished}")

        result = runner.load("upload", "--target", address, "--position", POSITION, "--media-set",
                            str(runner.work / "no such set"), "--all-loads", "--json")
        report.check(result.returncode == 3, "upload of a media set that is not there ends with 3", f"exit {result.returncode}")

        bad = runner.work / "bad scenario.json"
        bad.write_text('{"kind": "adl-load-scenario", "format": 1, "steps": [ {"when": ', encoding="utf-8")
        result = runner.load("information", "--target", address, "--position", POSITION, "--scenario",
                            str(bad), "--json")
        report.check(result.returncode == 5, "a scenario file that cannot be read ends with 5", f"exit {result.returncode}")

        result = runner.load("information", "--target", address, "--json")
        report.check(result.returncode == 2, "information with no --position is wrong usage (exit 2)", f"exit {result.returncode}")
    finally:
        mock.stop()

    # Nothing listens here: the operation times out by the standard's rules.
    result = runner.load("information", "--target", address, "--position", POSITION, "--json", timeout=120)
    report.check(result.returncode == 4, "a target that does not answer ends with 4", f"exit {result.returncode}")


def check_scenario(report: Report, runner: Runner, address: str) -> None:
    report.section("scenario")
    scenario = runner.work / "refuse scenario.json"
    scenario.write_text(json.dumps({
        "kind": "adl-mock-scenario",
        "format": 1,
        "name": "Refuse the first request with 0x1002",
        "seed": 20261218,
        "steps": [{"when": {"request": 1}, "do": {"action": "refuse", "code": "0x1002"}}],
    }, indent=2), encoding="utf-8")
    seen = []
    for attempt in (1, 2):
        mock = Mock(runner, address, "--scenario", str(scenario))
        try:
            if not report.check(mock.started is not None, f"adl_mock takes the scenario file (run {attempt})", mock.stderr):
                return
            result = runner.load("information", "--target", address, "--position", POSITION, "--json")
            report.check(result.returncode == 1, f"the refused operation fails with 1 (run {attempt})",
                         f"exit {result.returncode}: {last_finished(result.stdout)}")
            mock.wait_for(lambda event: event.get("event") == "operation_ended", 10)
        finally:
            mock.stop()
        steps = [{key: value for key, value in event.items() if key != "t"}
                 for event in mock.all if event.get("event") == "scenario_step"]
        report.check(len(steps) == 1 and steps[0].get("action") == "refuse",
                     f"the mock writes one scenario_step for the refusal (run {attempt})", json.dumps(steps))
        seen.append(steps)
    report.check(seen[0] == seen[1], "the two runs write the same scenario steps")

    result = runner.run("adl_mock", "--scenario", str(runner.work / "bad scenario.json"), "--seconds", "5", timeout=20)
    report.check(result.returncode == 5, "adl_mock with a scenario file that cannot be used ends with 5", f"exit {result.returncode}")


def check_serve(report: Report, runner: Runner, address_a: str, address_b: str) -> None:
    report.section("serve")
    mocks = [Mock(runner, address_a), Mock(runner, address_b)]
    serve = None
    try:
        if not all(mock.started for mock in mocks):
            report.fail(f"two mocks start on {address_a} and {address_b}: " + "; ".join(mock.stderr for mock in mocks if not mock.started))
            return
        # Listening on every interface fails while a mock holds port 59 on one of them (docs/load-command.md).
        serve = runner.start("adl_load", "serve", "--local-address", "127.0.0.1", *runner.control_ports, stdin=True)
        assert serve.stdin is not None and serve.stdout is not None
        lines: queue.Queue[dict] = queue.Queue()
        collected: list[dict] = []

        def read() -> None:
            for line in serve.stdout:
                if line.strip().startswith("{"):
                    try:
                        event = json.loads(line)
                    except json.JSONDecodeError:
                        continue
                    collected.append(event)
                    lines.put(event)

        threading.Thread(target=read, daemon=True).start()

        def wait(predicate, seconds: float) -> dict | None:
            deadline = time.monotonic() + seconds
            while time.monotonic() < deadline:
                try:
                    event = lines.get(timeout=max(0.05, deadline - time.monotonic()))
                except queue.Empty:
                    break
                if predicate(event):
                    return event
            return None

        if not report.check(wait(lambda event: event.get("event") == "started", 15) is not None, "adl_load serve starts"):
            return
        ports = "".join(f"\t{value}" for value in runner.target_ports)
        for request in (f"run\ta\tinformation\t--target\t{address_a}\t--position\t{POSITION}{ports}",
                        f"run\tb\tinformation\t--target\t{address_b}\t--position\t{POSITION}{ports}",
                        f"run\tc\tinformation\t--target\t{address_a}\t--position\t{POSITION}{ports}"):
            serve.stdin.write(request + "\n")
        serve.stdin.flush()
        refused = wait(lambda event: event.get("event") == "request_refused" and event.get("id") == "c", 15)
        report.check(refused is not None, "a second run on a busy address is refused")
        deadline = time.monotonic() + OPERATION_SECONDS
        while time.monotonic() < deadline:
            done = {event.get("id") for event in collected if event.get("event") == "finished"}
            if {"a", "b"} <= done:
                break
            time.sleep(0.2)
        for name in ("a", "b"):
            finished = [event for event in collected if event.get("event") == "finished" and event.get("id") == name]
            report.check(len(finished) == 1 and finished[0].get("result") == "completed",
                         f"operation {name} completes once", json.dumps(finished))
        serve.stdin.write("stop\n")
        serve.stdin.flush()
        stopped = wait(lambda event: event.get("event") == "stopped", 20)
        report.check(stopped is not None and stopped.get("reason") == "stop", "serve stops when asked", json.dumps(stopped))
        try:
            code = serve.wait(timeout=20)
        except subprocess.TimeoutExpired:
            code = None
        report.check(code == 0, "serve ends with 0 after stop", f"exit {code}")
    finally:
        if serve is not None and serve.poll() is None:
            serve.kill()
            serve.wait(timeout=10)
        for mock in mocks:
            mock.stop()


def check_abandoned(report: Report, runner: Runner, address: str) -> None:
    report.section("abandoned")
    source = runner.work / "big source"
    description = write_description(source, 48_000_000)
    big = runner.work / "big set"
    result = runner.run("adl_make_set", "make", str(description), "--output", str(big), timeout=300)
    if not report.check(result.returncode == 0, "a large media set is made", f"exit {result.returncode}"):
        return
    mock = Mock(runner, address)
    try:
        loader = runner.start_load("upload", "--target", address, "--position", POSITION, "--media-set",
                              str(big), "--all-loads", "--json")
        began = mock.wait_for(lambda event: event.get("event") == "operation_began" and event.get("operation") == "upload", 60)
        time.sleep(1.0)
        under_way = began is not None and loader.poll() is None and not any(
            event.get("event") == "upload_received" for event in mock.all)
        if not report.check(under_way, "the upload is under way after a second"):
            loader.kill()
            loader.wait(timeout=10)
            return
        loader.kill()
        loader.wait(timeout=10)
        ended = mock.wait_for(lambda event: event.get("event") == "operation_ended", 30)
        report.check(ended is not None and ended.get("status") == 0x1003,
                     "the mock ends the abandoned upload with 0x1003", json.dumps(ended))
        result = runner.load("information", "--target", address, "--position", POSITION, "--json")
        report.check(result.returncode == 0, "the mock serves the next operation", f"exit {result.returncode}")
    finally:
        mock.stop()


def check_odd_names(report: Report, runner: Runner, media_set: Path | None) -> None:
    report.section("odd_names")
    if media_set is None:
        report.fail("no media set to copy")
        return
    odd = runner.work / "odd set"
    shutil.copytree(media_set, odd)
    member = next(path for path in sorted(odd.iterdir()) if path.is_dir())
    (member / "データ.BIN").write_bytes(b"\0" * 16)
    result = runner.run("adl_make_set", "verify", str(odd))
    report.check(0 <= result.returncode <= 5, "verify of a set with a Japanese file name ends with a documented code",
                 f"exit {result.returncode}")
    report.check(result.returncode != 0, "the set with a file that its lists do not name does not pass", f"exit {result.returncode}")


# --- main ---------------------------------------------------------------------------------------------------


def main() -> int:
    # The paths have letters outside ASCII; a Windows console's code page cannot print them.
    for stream in (sys.stdout, sys.stderr):
        stream.reconfigure(encoding="utf-8", errors="replace")
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--package", required=True, type=Path)
    parser.add_argument("--sums", type=Path, help="the release's SHA512SUMS")
    parser.add_argument("--work", type=Path, help="a folder to work in (default: a new temporary folder)")
    parser.add_argument("--licences", type=Path, default=TEST_LICENCES, help="the test licences")
    parser.add_argument("--address-a", default="127.0.0.2")
    parser.add_argument("--address-b", default="127.0.0.3")
    parser.add_argument("--skip", action="append", default=[], help="a check to leave out, by its name")
    parser.add_argument("--high-ports", action="store_true",
                        help="give the mocks and the loader ports above 1024, for a system where an unprivileged program cannot open 59")
    parser.add_argument("--keep", action="store_true", help="keep the work folder")
    args = parser.parse_args()

    package = args.package.resolve()
    if not package.is_file():
        print(f"no such package: {package}", file=sys.stderr)
        return 2
    try:
        version = version_of(package)
    except ValueError as error:
        print(error, file=sys.stderr)
        return 2

    base = args.work.resolve() if args.work else Path(tempfile.mkdtemp(prefix="adl-acceptance-"))
    # A space and letters outside ASCII in every path the programs see.
    work = base / "Prüfung ü 試験"
    work.mkdir(parents=True, exist_ok=True)
    print(f"{package.name} {version} on {platform.system()} {platform.machine()}, in {work}")
    report = Report()
    try:
        if args.sums and "sums" not in args.skip:
            check_sums(report, package, args.sums.resolve())
        try:
            root = unpack(package, work / "package")
        except (OSError, ValueError, subprocess.CalledProcessError, tarfile.TarError, zipfile.BadZipFile) as error:
            print(f"cannot unpack {package.name}: {error}", file=sys.stderr)
            return 2
        programs = {}
        for name in CLI_PROGRAMS:
            path = find_program(root, name)
            if path is None:
                report.fail(f"{name} is not in the package")
            else:
                programs[name] = path
        if len(programs) != len(CLI_PROGRAMS):
            return 1
        settings = work / "settings"
        settings.mkdir(exist_ok=True)
        runner = Runner(programs, settings, work)
        if args.high_ports:
            runner.use_high_ports()

        checks = [
            ("versions", lambda: check_versions(report, runner, version)),
            ("licence", lambda: check_licence(report, runner, settings, args.licences)),
        ]
        media_set: list[Path | None] = [None]

        def make_set() -> None:
            media_set[0] = check_make_set(report, runner)

        checks += [
            ("make_set", make_set),
            ("operations", lambda: check_operations(report, runner, args.address_a, media_set[0])),
            ("scenario", lambda: check_scenario(report, runner, args.address_a)),
            ("serve", lambda: check_serve(report, runner, args.address_a, args.address_b)),
            ("abandoned", lambda: check_abandoned(report, runner, args.address_a)),
            ("odd_names", lambda: check_odd_names(report, runner, media_set[0])),
        ]
        for name, check in checks:
            if name in args.skip:
                print(f"\n== {name}: left out")
                continue
            try:
                check()
            except subprocess.TimeoutExpired as error:
                report.fail(f"{name}: a program did not end in time: {error.cmd[0]} ({error.timeout} s)")
            except Exception as error:  # A check that breaks is a failure of that check, not of the run.
                report.fail(f"{name}: the check itself failed: {type(error).__name__}: {error}")
    finally:
        if not args.keep:
            shutil.rmtree(base, ignore_errors=True)

    print()
    if report.failures:
        print(f"{len(report.failures)} of {len(report.failures) + report.passes} checks failed for {package.name}:")
        for failure in report.failures:
            print(f"  - {failure}")
        return 1
    print(f"{package.name}: all {report.passes} checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
