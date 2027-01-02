#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Starts a target program and runs the data loader's command against it across a TAP interface:
# FIND, three uploads, Information and both kinds of download, on the standard's ports. The
# scripts of the platform examples use it (tools/ci/zephyr_target.sh, freertos_target.sh).
#
#   tools/ci/load_a_target.sh <run directory> <folder with adl_load and adl_write_payloads> <target program> [its arguments]
#
# The target program must use the TAP interface zeth, take the address 192.0.2.1 and print a line
# that starts with "serving" when it is ready. It is the reference equipment of
# libs/target_reference, named HNPFMS_L.
#
# The test runs in a network namespace of its own, so it touches no interface of the machine. It
# takes an unprivileged one where the system allows it, and uses sudo where it does not. The
# console of the target, the loader's output and, if tcpdump is there, a capture of every packet
# are left in the run directory.

set -euo pipefail

if [ "${1:-}" != "--inside" ]; then
    if [ "$#" -lt 3 ]; then
        echo "usage: load_a_target.sh <run directory> <tools directory> <target program> [arguments]" >&2
        exit 2
    fi
    if unshare --user --map-root-user --net true 2>/dev/null; then
        exec unshare --user --map-root-user --net bash "$0" --inside "$@"
    fi
    exec sudo unshare --net bash "$0" --inside "$@"
fi

# ---- inside the namespace --------------------------------------------------------------------
run=$2
tools=$3
shift 3
rm -rf "$run"
mkdir -p "$run"
cd "$run"

ip link set lo up
ip tuntap add dev zeth mode tap
ip addr add 192.0.2.2/24 broadcast 192.0.2.255 dev zeth
ip link set zeth up
ip route add default dev zeth # FIND is a broadcast: it needs a way out

capture=
if command -v tcpdump >/dev/null; then
    tcpdump -Z root -i zeth -U -w capture.pcap >tcpdump.log 2>&1 &
    capture=$!
fi

"$tools/adl_write_payloads" sets >/dev/null
stdbuf -oL "$@" >target.log 2>&1 &
target=$!

finish() {
    status=$?
    kill "$target" 2>/dev/null || true
    if [ -n "$capture" ]; then
        sleep 1
        kill "$capture" 2>/dev/null || true
        wait "$capture" 2>/dev/null || true
    fi
    echo "--- the target's console"
    cat target.log
    chmod -R a+rX "$run"
    exit "$status"
}
trap finish EXIT

for _ in $(seq 1 100); do
    grep -q "^serving" target.log && break
    sleep 0.1
done
grep -q "^serving" target.log
sleep 1

loader() {
    echo "=== adl_load $*"
    timeout 120 "$tools/adl_load" "$@" | tee last.log
}
common=(--target 192.0.2.1 --position HNPFMS_L)

loader find --seconds 3
grep -q "Found 192.0.2.1" last.log
for media in arinc615 arinc615-boeing777 two-member; do
    loader upload "${common[@]}" --media-set "sets/$media" --all-loads
done
loader information "${common[@]}"
for part in ACM60-1234-5678 ACM62-1234-5678 ACM47-1234-5678; do
    grep -q "$part" last.log
done
loader download "${common[@]}" --into downloads --pick-all
loader download "${common[@]}" --into downloads --file TARGET.LOG
grep -q "reference target" downloads/DNLD_DATA_HNPFMS_L_2/TARGET.LOG

# A transfer that had to be tried again passes, and is still a fault to look at.
if grep -E "failed" target.log; then
    echo "load_a_target: the target reported a failure" >&2
    exit 1
fi
echo "load_a_target: the data loader and the target did every operation"
