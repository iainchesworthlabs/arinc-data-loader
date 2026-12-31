#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Write the boot data (the `otadata` partition) that makes ESP-IDF's bootloader start ota_0.

    python3 select_loader.py <output file>

Two sectors, of which the first holds an esp_ota_select_entry_t: the sequence number 1, a label and
a state that are not set, and the CRC of the sequence number.
"""

import struct
import sys
import zlib
from pathlib import Path

SECTOR = 4096


def boot_data() -> bytes:
    sequence = struct.pack("<I", 1)
    entry = sequence + b"\xff" * 24 + struct.pack("<I", zlib.crc32(sequence, 0xFFFFFFFF))
    return entry.ljust(2 * SECTOR, b"\xff")


if __name__ == "__main__":
    Path(sys.argv[1]).write_bytes(boot_data())
