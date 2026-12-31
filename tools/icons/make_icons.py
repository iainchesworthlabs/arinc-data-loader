#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Makes every icon file of the programs from the drawings in packaging/linux/icons.

    pip install cairosvg pillow
    python3 tools/icons/make_icons.py

The drawings (<program>.svg) are the masters: the Linux packages and the site use them as they are. This script
writes what the other systems need, and the results are committed, so a build needs neither Python package:

    packaging/windows/icons/<program>.ico    the icon in the Windows programs and the installer
    packaging/windows/icons/installer.bmp    the picture on the first and the last page of the installer
    packaging/windows/icons/header.bmp       the picture at the top of its other pages
    packaging/macos/icons/<program>.icns     the icon of the macOS bundles
    libs/ui/icons/<program>_<size>.png       the icon of a window that runs

At 32 pixels and below the lines are drawn thicker (SMALL_STROKE), because a line of the master is only 1 or 2 pixels
wide there.
"""

import io
import struct
from pathlib import Path

import cairosvg
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
MASTERS = ROOT / "packaging/linux/icons"
PROGRAMS = ("adl_app", "adl_media_gen", "adl_mock_target")

WINDOWS_SIZES = (16, 20, 24, 32, 40, 48, 64, 128, 256)
WINDOW_SIZES = (16, 24, 32, 48, 64, 128, 256)
# The type of an entry in an .icns file, and its size in pixels.
MAC_ENTRIES = ((b"icp4", 16), (b"icp5", 32), (b"ic11", 32), (b"ic12", 64), (b"ic07", 128), (b"ic13", 256),
               (b"ic08", 256), (b"ic14", 512), (b"ic09", 512), (b"ic10", 1024))

MASTER_STROKE = 'stroke-width="4"'
SMALL_STROKE = 'stroke-width="6"'
SMALL_LIMIT = 32

# Twice the 164 x 314 of the page, so that the picture is sharp on a display with a high density.
INSTALLER_SIZE = (328, 628)
INSTALLER_GLYPH = 232
# Twice the 150 x 57 at the top of the other pages, which are white there.
HEADER_SIZE = (300, 114)
HEADER_GLYPH = 90


def draw(program: str, size: int) -> Image.Image:
    text = (MASTERS / f"{program}.svg").read_text(encoding="utf-8")
    if text.count(MASTER_STROKE) != 1:
        raise SystemExit(f"{program}.svg must set {MASTER_STROKE} exactly once")
    if size <= SMALL_LIMIT:
        text = text.replace(MASTER_STROKE, SMALL_STROKE)
    png = cairosvg.svg2png(bytestring=text.encode("utf-8"), output_width=size, output_height=size)
    return Image.open(io.BytesIO(png)).convert("RGBA")


def png_bytes(image: Image.Image) -> bytes:
    out = io.BytesIO()
    image.save(out, "PNG", optimize=True)
    return out.getvalue()


def write_ico(program: str, path: Path) -> None:
    images = [draw(program, size) for size in WINDOWS_SIZES]
    # BMP entries up to 128 pixels: the resource compiler and NSIS take them all, and 256 is a PNG as Windows expects.
    entries = []
    for image in images:
        if image.width >= 256:
            entries.append(png_bytes(image))
            continue
        one = io.BytesIO()
        image.save(one, "ICO", sizes=[image.size], bitmap_format="bmp")
        offset = struct.unpack_from("<I", one.getvalue(), 18)[0]
        entries.append(one.getvalue()[offset:])
    header = struct.pack("<HHH", 0, 1, len(entries))
    offset = len(header) + 16 * len(entries)
    directory = b""
    for image, data in zip(images, entries):
        side = image.width % 256  # 0 stands for 256
        directory += struct.pack("<BBBBHHII", side, side, 0, 0, 1, 32, len(data), offset)
        offset += len(data)
    path.write_bytes(header + directory + b"".join(entries))


def write_icns(program: str, path: Path) -> None:
    body = b""
    for kind, size in MAC_ENTRIES:
        data = png_bytes(draw(program, size))
        body += kind + struct.pack(">I", len(data) + 8) + data
    path.write_bytes(b"icns" + struct.pack(">I", len(body) + 8) + body)


def write_installer_picture(program: str, path: Path) -> None:
    glyph = draw(program, INSTALLER_GLYPH)
    page = Image.new("RGB", INSTALLER_SIZE, glyph.convert("RGB").getpixel((0, 0)))
    page.paste(glyph, ((INSTALLER_SIZE[0] - INSTALLER_GLYPH) // 2, 60), glyph)
    page.quantize(64, dither=Image.Dither.NONE).save(path, "BMP")


def write_header_picture(program: str, path: Path) -> None:
    glyph = draw(program, HEADER_GLYPH)
    header = Image.new("RGB", HEADER_SIZE, "white")
    margin = (HEADER_SIZE[1] - HEADER_GLYPH) // 2
    header.paste(glyph, (margin, margin), glyph)
    header.quantize(64, dither=Image.Dither.NONE).save(path, "BMP")


def main() -> None:
    windows, mac, windowed = ROOT / "packaging/windows/icons", ROOT / "packaging/macos/icons", ROOT / "libs/ui/icons"
    for folder in (windows, mac, windowed):
        folder.mkdir(parents=True, exist_ok=True)
    for program in PROGRAMS:
        write_ico(program, windows / f"{program}.ico")
        write_icns(program, mac / f"{program}.icns")
        for size in WINDOW_SIZES:
            (windowed / f"{program}_{size}.png").write_bytes(png_bytes(draw(program, size)))
    write_installer_picture("adl_app", windows / "installer.bmp")
    write_header_picture("adl_app", windows / "header.bmp")


if __name__ == "__main__":
    main()
