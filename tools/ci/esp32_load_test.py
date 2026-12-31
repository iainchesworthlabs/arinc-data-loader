#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Load an application into an emulated ESP32-S3 with adl_load, the good way and the bad ones.

tools/ci/esp32_target.sh builds what this needs and runs it in a network namespace of its own, where
it makes a TAP interface and gives itself 192.0.2.2. Espressif's QEMU has to be on the PATH. Each
step starts the emulator on one flash file, which keeps what the step before left in it. The flash
file, the board's console and the media sets are left in the run directory.
"""

from __future__ import annotations

import argparse
import contextlib
import json
import shutil
import subprocess
import sys
import time
from pathlib import Path

TARGET = "192.0.2.1"
FLASH_SIZE = 4 * 1024 * 1024
APPLICATION = 0x10000
APPLICATION_SIZE = 0x200000
BOOT_DATA = 0x214000
BOOT_DATA_SIZE = 0x2000
LOADER = 0x220000
SECTOR = 4096


class Failure(Exception):
    """A step did not do what it should."""


def check(condition: bool, what: str) -> None:
    if not condition:
        raise Failure(what)
    print(f"  ok: {what}", flush=True)


def wait_for(condition, seconds: float, what: str) -> None:
    end = time.monotonic() + seconds
    while time.monotonic() < end:
        if condition():
            return
        time.sleep(0.05)
    raise Failure(f"waited {seconds:.0f} s for: {what}")


class Board:
    """The flash file and the console of an emulated ESP32-S3."""

    def __init__(self, run: Path) -> None:
        self.flash = run / "flash.bin"
        self.console = run / "console.log"
        self.console.touch()
        self.console_start = 0
        found = shutil.which("qemu-system-xtensa")
        if found is None:
            raise Failure("qemu-system-xtensa is on the PATH (idf_tools.py install qemu-xtensa)")
        self.qemu = found

    @contextlib.contextmanager
    def power(self):
        """The board runs inside this, and leaving it is a power cut."""
        self.console_start = self.console.stat().st_size
        with self.console.open("ab") as console:
            process = subprocess.Popen(
                [self.qemu, "-machine", "esp32s3", "-nographic",
                 "-drive", f"file={self.flash},if=mtd,format=raw",
                 # The emulated watchdog of the timer group fires on a slow computer.
                 "-global", "driver=timer.esp32c3.timg,property=wdt_disable,value=true",
                 "-nic", "tap,ifname=zeth,script=no,downscript=no,model=open_eth"],
                stdin=subprocess.DEVNULL, stdout=console, stderr=subprocess.STDOUT)
            try:
                yield
            finally:
                process.kill()
                process.wait()

    def said(self, text: str) -> bool:
        """Since the power came on."""
        return text in self.console.read_bytes()[self.console_start:].decode(errors="replace")

    def wait_until_said(self, text: str, seconds: float = 40) -> None:
        wait_for(lambda: self.said(text), seconds, f"the board says '{text}'")

    def read(self, at: int, size: int) -> bytes:
        with self.flash.open("rb") as flash:
            flash.seek(at)
            return flash.read(size)

    def write(self, at: int, data: bytes) -> None:
        with self.flash.open("r+b") as flash:
            flash.seek(at)
            flash.write(data)


class Tools:
    def __init__(self, tools: Path, run: Path) -> None:
        self.tools = tools
        self.run = run

    def media_set(self, name: str, image: bytes) -> Path:
        source = self.run / f"{name}.bin"
        source.write_bytes(image)
        description = self.run / f"{name}.json"
        description.write_text(json.dumps({
            "format": 1,
            "kind": "adl-media-set-description",
            "media_set": {"part_number": "ADL-ESP32-SET", "files_check": "crc32"},
            "loads": [{
                "part_number": "ADL49-0001-0001",
                "type": "OPS",
                "target_hardware_ids": ["ESPS3"],
                "check": "sha1",
                "files": [{"source": source.name, "name": "APP.BIN", "check": "sha1"}],
            }],
        }), encoding="utf-8")
        made = self.run / f"set-{name}"
        subprocess.run([self.tools / "adl_make_set", "make", description, "--output", made], check=True,
                       stdout=subprocess.DEVNULL)
        return made

    def load(self, *arguments) -> subprocess.CompletedProcess[str]:
        command = [str(self.tools / "adl_load"), *map(str, arguments)]
        result = subprocess.run(command, capture_output=True, text=True, timeout=120, check=False)
        print("  $ " + " ".join(["adl_load", *command[1:]]))
        print("".join(f"  | {line}\n" for line in (result.stdout + result.stderr).splitlines()), end="", flush=True)
        return result

    def upload(self, media_set: Path) -> subprocess.CompletedProcess[str]:
        return self.load("upload", "--target", TARGET, "--position", "ESPS3_1", "--media-set", media_set,
                         "--all-loads")


def refused(result: subprocess.CompletedProcess[str], reason: str) -> None:
    check(result.returncode != 0 and reason in result.stdout + result.stderr, f"refused: {reason}")


def run_steps(board: Board, tools: Tools, loader: Path, application: bytes) -> None:
    select_loader = (loader / "select_loader.bin").read_bytes()

    def boot_data() -> bytes:
        return board.read(BOOT_DATA, BOOT_DATA_SIZE)

    def application_in_flash() -> bytes:
        return board.read(APPLICATION, len(application))

    # What `idf.py loader-flash` writes.
    board.flash.write_bytes(b"\xff" * FLASH_SIZE)
    board.write(0, (loader / "bootloader/bootloader.bin").read_bytes())
    board.write(0x8000, (loader / "partition_table/partition-table.bin").read_bytes())
    board.write(BOOT_DATA, select_loader)
    board.write(LOADER, (loader / "adl_loader.bin").read_bytes())

    other_chip = bytearray(application)
    other_chip[12] = 18  # an ESP32-P4
    other_project = bytearray(application)
    other_project[80:84] = b"some"
    damaged = bytearray(application)
    damaged[len(damaged) // 2] ^= 1
    # Long enough that the power can be cut in the middle of it.
    long_image = application + bytes(range(256)) * 4096

    good_set = tools.media_set("good", application)

    print("=== a new board: find it, ask what it holds, load it")
    with board.power():
        board.wait_until_said(f"serving at {TARGET}")
        check(TARGET in tools.load("find", "--seconds", "3").stdout, "FIND finds the board")
        information = tools.load("information", "--target", TARGET, "--position", "ESPS3_1")
        check(information.returncode == 0 and "NONE" in information.stdout, "it holds no load")
        refused(tools.upload(tools.media_set("other-chip", bytes(other_chip))), "the image is for another chip")
        check(application_in_flash() == b"\xff" * len(application), "nothing was written")
        check(tools.upload(good_set).returncode == 0, "the load is installed")
        board.wait_until_said("runs from app")
        check(application_in_flash() == application, "the flash holds the image")
        check(boot_data() == b"\xff" * BOOT_DATA_SIZE, "the boot data is blank")
    with board.power():
        board.wait_until_said("runs from app")
        check(not board.said("serving"), "after a power cycle the application starts, not the loader")

    print("=== the loader is selected, as a tool on USB does it: wrong images")
    board.write(BOOT_DATA, select_loader)
    with board.power():
        board.wait_until_said("serving")
        information = tools.load("information", "--target", TARGET, "--position", "ESPS3_1")
        check("ADL49-0001-0001" in information.stdout, "it says which load it holds")
        refused(tools.upload(tools.media_set("other-project", bytes(other_project))), "the image is of another project")
        check(application_in_flash() == application, "the installed image is in place")
        refused(tools.upload(tools.media_set("damaged", bytes(damaged))), "the image is damaged")
        check(board.read(APPLICATION, SECTOR) == b"\xff" * SECTOR, "the damaged image cannot start")

    print("=== a power cut in the middle of a load")
    with board.power():
        board.wait_until_said("serving")
        with subprocess.Popen([tools.tools / "adl_load", "upload", "--target", TARGET, "--position", "ESPS3_1",
                               "--media-set", tools.media_set("long", long_image), "--all-loads"],
                              stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL) as loading:
            half = len(long_image) // 2 // SECTOR * SECTOR
            sector = long_image[half:half + SECTOR]
            wait_for(lambda: board.read(APPLICATION + half, SECTOR) == sector, 60, "half of the image is in flash")
            loading.kill()
    check(board.read(APPLICATION, SECTOR) == b"\xff" * SECTOR, "half an image cannot start")
    # Even with the boot data lost as well.
    board.write(BOOT_DATA, b"\x00" * BOOT_DATA_SIZE)
    with board.power():
        board.wait_until_said("serving")
        check(tools.upload(good_set).returncode == 0, "the next load is installed")
        board.wait_until_said("runs from app")
        check(application_in_flash() == application, "the flash holds the image")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--loader", type=Path, required=True, help="the build directory of the loader")
    parser.add_argument("--application", type=Path, required=True, help="the build directory of the application")
    parser.add_argument("--tools", type=Path, required=True, help="the folder with adl_load and adl_make_set")
    parser.add_argument("--run", type=Path, required=True, help="made anew: what the run leaves")
    options = parser.parse_args()

    shutil.rmtree(options.run, ignore_errors=True)
    options.run.mkdir(parents=True)
    for command in ("ip link set lo up", "ip tuntap add dev zeth mode tap",
                    "ip addr add 192.0.2.2/24 broadcast 192.0.2.255 dev zeth", "ip link set zeth up",
                    "ip route add default dev zeth"):  # FIND is a broadcast: it needs a way out
        subprocess.run(command.split(), check=True)

    application = (options.application / "adl_example_application.bin").read_bytes()
    failure = None
    console = options.run / "console.log"
    try:
        run_steps(Board(options.run), Tools(options.tools, options.run), options.loader, application)
    except (Failure, subprocess.SubprocessError) as error:
        failure = error
    if console.exists():
        print("--- the board's console\n" + console.read_text(encoding="utf-8", errors="replace"))
    for path in options.run.rglob("*"):
        path.chmod(0o755 if path.is_dir() else 0o644)
    if failure is not None:
        print(f"esp32_load_test: failed: {failure}", file=sys.stderr)
        return 1
    print("esp32_load_test: every step did what it should")
    return 0


if __name__ == "__main__":
    sys.exit(main())
