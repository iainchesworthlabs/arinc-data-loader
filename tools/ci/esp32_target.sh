#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Builds the ESP-IDF example (examples/esp-idf): the loader for the ESP32-S3 and the ESP32-P4 and
# an application for the ESP32-S3. Then it loads the application with the data loader's command into
# an ESP32-S3 in Espressif's emulator (tools/ci/esp32_load_test.py). The CI job esp32 runs exactly
# this; so can you, on any Linux with an ESP-IDF environment.
#
#   . <esp-idf>/export.sh
#   ADL_TOOLS_DIR=<folder with adl_load and adl_make_set> tools/ci/esp32_target.sh
#
# Environment:
#   ADL_TOOLS_DIR   required: the folder that holds adl_load and adl_make_set
#   ADL_BUILD_DIR   default <repo>/build/esp32; the run is left in <build>/run
#   ADL_CHIPS       default "esp32s3 esp32p4"; without esp32s3 nothing is run

set -euo pipefail

here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
repo=$(CDPATH='' cd -- "$here/../.." && pwd)
tools=${ADL_TOOLS_DIR:-}
if [ ! -x "$tools/adl_load" ] || [ ! -x "$tools/adl_make_set" ]; then
    echo "esp32_target: set ADL_TOOLS_DIR to the folder that holds adl_load and adl_make_set." >&2
    exit 2
fi
if ! command -v idf.py >/dev/null; then
    echo "esp32_target: there is no ESP-IDF environment. Run its export.sh first." >&2
    exit 2
fi
tools=$(CDPATH='' cd -- "$tools" && pwd)
build=${ADL_BUILD_DIR:-$repo/build/esp32}
mkdir -p "$build"
build=$(CDPATH='' cd -- "$build" && pwd)
chips=${ADL_CHIPS:-esp32s3 esp32p4}
echo "CONFIG_ADL_WARNINGS_AS_ERRORS=y" >"$build/strict.defaults"

# <project> <chip> <build directory>
build_project() {
    echo "=== $1 for $2"
    idf.py -C "$repo/examples/esp-idf/$1" -B "$3" -DSDKCONFIG="$3/sdkconfig" -DIDF_TARGET="$2" \
        "-DSDKCONFIG_DEFAULTS=sdkconfig.defaults;$build/strict.defaults" build
}

for chip in $chips; do
    build_project loader "$chip" "$build/loader-$chip"
done
case " $chips " in
    *" esp32s3 "*) ;;
    *) exit 0 ;;
esac
build_project application esp32s3 "$build/application"

# A network namespace of its own, so that no interface of the machine is touched. An unprivileged
# one where the system allows it.
test=(python3 "$here/esp32_load_test.py" --loader "$build/loader-esp32s3" --application "$build/application"
    --tools "$tools" --run "$build/run")
if unshare --user --map-root-user --net true 2>/dev/null; then
    exec unshare --user --map-root-user --net "${test[@]}"
fi
exec sudo env "PATH=$PATH" unshare --net "${test[@]}"
