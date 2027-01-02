#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Builds the FreeRTOS target example (examples/freertos) for the kernel's POSIX simulator port
# and runs the data loader's command against it across a TAP interface
# (tools/ci/load_a_target.sh). The CI job freertos-posix-sim runs exactly this; so can you, on
# any Linux with cmake, ninja and a C++23 compiler.
#
#   ADL_TOOLS_DIR=<folder with adl_load> tools/ci/freertos_target.sh
#
# Environment:
#   ADL_TOOLS_DIR    required: the folder that holds adl_load and adl_write_payloads
#   ADL_BUILD_DIR    default <repo>/build/freertos-target; the run is left in <build>/run
#   CMAKE_BUILD_TYPE   default Debug

set -euo pipefail

here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
repo=$(CDPATH='' cd -- "$here/../.." && pwd)
tools=${ADL_TOOLS_DIR:-}
if [ ! -x "$tools/adl_load" ] || [ ! -x "$tools/adl_write_payloads" ]; then
    echo "freertos_target: set ADL_TOOLS_DIR to the folder that holds adl_load and adl_write_payloads." >&2
    exit 2
fi
tools=$(CDPATH='' cd -- "$tools" && pwd)
build="${ADL_BUILD_DIR:-$repo/build/freertos-target}"
cmake -S "$repo/examples/freertos" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE:-Debug}"
cmake --build "$build"
exec bash "$here/load_a_target.sh" "$build/run" "$tools" "$build/bin/adl_freertos_target" zeth
