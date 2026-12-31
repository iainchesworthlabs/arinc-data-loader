#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Installs ESP-IDF, its compilers for the ESP32-S3 and the ESP32-P4, and Espressif's QEMU, for Linux,
# at the version pinned here. The source is fetched by commit. ESP-IDF's own installer checks each
# tool against the SHA-256 in tools/tools.json of that commit.
#
#   tools/ci/install_esp_idf.sh <install directory>
#   . <install directory>/export-adl.sh
#   ADL_TOOLS_DIR=<folder with adl_load> tools/ci/esp32_target.sh
#
# Exits 0 when the directory holds this version (it is left alone if it already does), 2 on a bad
# invocation, and with the error of the step that failed otherwise. To change the version, change the
# two lines below, and the version in docs/esp32.md.

set -euo pipefail

version=v6.1
commit=fff9895c82d744c7237be8847347bdd1b07c6643

if [ $# -ne 1 ]; then
    echo "usage: install_esp_idf.sh <install directory>" >&2
    exit 2
fi
mkdir -p "$1"
dir=$(CDPATH='' cd -- "$1" && pwd)
if [ "$(cat "$dir/installed" 2>/dev/null || true)" = "$commit" ]; then
    echo "install_esp_idf: ESP-IDF $version is already in $dir"
    exit 0
fi

rm -rf "$dir/esp-idf" "$dir/tools" "$dir/installed"
git init --quiet "$dir/esp-idf"
git -C "$dir/esp-idf" remote add origin https://github.com/espressif/esp-idf.git
git -C "$dir/esp-idf" fetch --quiet --depth 1 origin "$commit"
git -C "$dir/esp-idf" checkout --quiet --detach FETCH_HEAD
git -C "$dir/esp-idf" submodule --quiet update --init --recursive --depth 1 --jobs 4

export IDF_TOOLS_PATH="$dir/tools"
"$dir/esp-idf/install.sh" esp32s3,esp32p4
python3 "$dir/esp-idf/tools/idf_tools.py" --non-interactive install qemu-xtensa
rm -rf "$dir/tools/dist" # the archives, which are not needed again

cat >"$dir/export-adl.sh" <<END
export IDF_TOOLS_PATH="$dir/tools"
. "$dir/esp-idf/export.sh"
END
printf '%s\n' "$commit" >"$dir/installed"
echo "install_esp_idf: ESP-IDF $version is in $dir"
