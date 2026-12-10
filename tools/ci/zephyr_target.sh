#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Builds the Zephyr target example (examples/zephyr) for native_sim and runs the data loader's
# command against it across a TAP interface (tools/ci/load_a_target.sh). The CI job
# zephyr-native-sim runs exactly this; so can you, anywhere Zephyr's host build works (Linux,
# WSL).
#
#   ZEPHYR_BASE=<zephyr of a west workspace> ADL_TOOLS_DIR=<folder with adl_load> tools/ci/zephyr_target.sh
#
# Environment:
#   ZEPHYR_BASE      required: the Zephyr checkout (west init / west update made it)
#   ADL_TOOLS_DIR    required: the folder that holds adl_load and adl_write_payloads
#   ADL_BUILD_DIR    default <repo>/build/zephyr-target; the run is left in <build>/run

set -euo pipefail

here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
repo=$(CDPATH='' cd -- "$here/../.." && pwd)
if [ -z "${ZEPHYR_BASE:-}" ] || [ ! -d "$ZEPHYR_BASE" ]; then
    echo "zephyr_target: set ZEPHYR_BASE to the zephyr directory of a west workspace." >&2
    exit 2
fi
tools=${ADL_TOOLS_DIR:-}
if [ ! -x "$tools/adl_load" ] || [ ! -x "$tools/adl_write_payloads" ]; then
    echo "zephyr_target: set ADL_TOOLS_DIR to the folder that holds adl_load and adl_write_payloads." >&2
    exit 2
fi
tools=$(CDPATH='' cd -- "$tools" && pwd)
export ZEPHYR_TOOLCHAIN_VARIANT="${ZEPHYR_TOOLCHAIN_VARIANT:-host}"
build="${ADL_BUILD_DIR:-$repo/build/zephyr-target}"
west build -p always -b native_sim/native/64 -d "$build" "$repo/examples/zephyr"
exec bash "$here/load_a_target.sh" "$build/run" "$tools" "$build/zephyr/zephyr.exe"
