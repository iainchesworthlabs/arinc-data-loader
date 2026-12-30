#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Checks the .deb and the .rpm of a release the way a user meets them: each is installed in clean containers of
# the systems it is for, its programs run, and it is removed again.
#
#   tools/release/test_linux_packages.sh <directory that holds one .deb and one .rpm> [<version, such as 1.0.0-rc.1>]
#   tools/release/test_linux_packages.sh --here <directory>
#
# The first form needs docker, dpkg-deb, rpm, cpio and python3. It runs the second form in each container. The
# second form installs on the system it runs on and must be root. The images are the oldest systems the packages
# are for, Ubuntu 24.04 and Debian 13 (glibc 2.38 or newer), a current Fedora and the newest Ubuntu LTS.

set -euo pipefail

root=/opt/arinc-data-loader
programs=(adl_app adl_media_gen adl_mock_target adl_mock adl_write_payloads adl_make_set adl_load adl_licence)
windows=(adl_app adl_media_gen adl_mock_target)

fail() {
    echo "FAIL: $*" >&2
    exit 1
}

# ---- on the system that installs the package ---------------------------------------------------------------
check_here() {
    local directory=$1 work program missing
    work=$(mktemp -d)

    if command -v apt-get >/dev/null; then
        export DEBIAN_FRONTEND=noninteractive
        # A container image leaves out /usr/share/doc, where the licence texts are.
        rm -f /etc/dpkg/dpkg.cfg.d/excludes
        apt-get update -qq
        apt-get install -y -qq --no-install-recommends desktop-file-utils xauth xvfb >/dev/null
        apt-get install -y -qq --no-install-recommends "$directory"/*.deb >/dev/null
    else
        dnf install -y -q --setopt=install_weak_deps=False desktop-file-utils xorg-x11-server-Xvfb xauth
        dnf install -y -q --setopt=install_weak_deps=False --setopt=tsflags= "$directory"/*.rpm
    fi

    for program in "${programs[@]}"; do
        [ "$(readlink -f "$(command -v "$program")")" = "$root/bin/$program" ] || fail "$program is not on the PATH"
    done

    # A library that the system lacks is a package that the list of dependencies lacks. The other plug-ins (the GTK
    # theme, Wayland, EGLFS) are optional, and Qt goes on without them.
    missing=$(cd "$root" && ldd bin/adl_* lib/libQt6{Core,DBus,Gui,Network,OpenGL,Qml,Quick,QuickControls2,Svg,XcbQpa}.so.6 \
        plugins/platforms/*.so plugins/xcbglintegrations/*.so plugins/imageformats/*.so plugins/iconengines/*.so 2>&1 |
        grep 'not found' || true)
    [ -z "$missing" ] || fail "the system does not have: $missing"

    for program in adl_mock adl_make_set adl_load; do
        "$program" --version | grep -Eq "^$program [^ ]+ events 1$" || fail "$program --version"
    done
    adl_write_payloads "$work/payloads" >/dev/null
    [ -n "$(find "$work/payloads" -type f)" ] || fail "adl_write_payloads wrote nothing"
    ADL_SETTINGS_DIR="$work/settings" adl_licence show | grep -q '^Edition: community$' || fail "adl_licence show"

    # Each window draws its first frame: with no display, and on an X server, which is what uses the xcb libraries.
    export QT_QUICK_BACKEND=software XDG_RUNTIME_DIR=$work ADL_SETTINGS_DIR="$work/settings"
    for program in "${windows[@]}"; do
        QT_QPA_PLATFORM=offscreen timeout 60 "$program" --smoke-test || fail "$program with no display"
        QT_QPA_PLATFORM=xcb timeout 60 xvfb-run -a "$program" --smoke-test || fail "$program on an X server"
        desktop-file-validate "/usr/share/applications/$program.desktop"
        [ -s "/usr/share/icons/hicolor/scalable/apps/$program.svg" ] || fail "the icon of $program is missing"
    done
    for file in copyright LICENSE.txt NOTICES.txt; do
        [ -s "/usr/share/doc/arinc-data-loader/$file" ] || fail "$file is missing"
    done

    if command -v apt-get >/dev/null; then
        apt-get remove -y -qq arinc-data-loader >/dev/null
    else
        dnf remove -y -q arinc-data-loader
    fi
    if [ -e "$root" ] || [ -L /usr/bin/adl_app ]; then fail "the package left files behind"; fi
    rm -rf "$work"
    echo "installed, ran and removed"
}

if [ "${1:-}" = "--here" ]; then
    check_here "${2:?usage: test_linux_packages.sh --here <directory>}"
    exit 0
fi

# ---- what the packages say, and the containers ---------------------------------------------------------------
directory=$(cd "${1:?usage: test_linux_packages.sh <directory> [<version>]}" && pwd)
version=${2:-}
here=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
shopt -s nullglob
debs=("$directory"/*.deb)
rpms=("$directory"/*.rpm)
if [ "${#debs[@]}" -ne 1 ] || [ "${#rpms[@]}" -ne 1 ]; then fail "$directory does not hold one .deb and one .rpm"; fi

for file in "${debs[@]}" "${rpms[@]}"; do
    # GitHub changes other characters in the name of a release file, and SHA512SUMS would then name no file.
    [[ ${file##*/} =~ ^[A-Za-z0-9._-]+$ ]] || fail "GitHub changes the name ${file##*/}"
done

if [ -n "$version" ]; then
    base=${version%%-*}
    want_deb="$base-1"
    want_rpm="$base-1"
    if [ "$base" != "$version" ]; then
        want_deb="$base~${version#*-}-1"
        want_rpm="$base-0.${version#*-}"
    fi
    got_deb=$(dpkg-deb --field "${debs[0]}" Version)
    got_rpm=$(rpm -qp --qf '%{VERSION}-%{RELEASE}' "${rpms[0]}")
    [ "$got_deb" = "$want_deb" ] || fail "the .deb is version $got_deb, not $want_deb"
    [ "$got_rpm" = "$want_rpm" ] || fail "the .rpm is version $got_rpm, not $want_rpm"
fi

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir "$work/deb" "$work/rpm" "$work/packages"
dpkg-deb -x "${debs[0]}" "$work/deb"
(cd "$work/rpm" && rpm2cpio "${rpms[0]}" | cpio --quiet -idm)
diff -r --no-dereference "$work/deb" "$work/rpm" || fail "the .deb and the .rpm hold different files"
python3 -I "$here/check_package_contents.py" --directory "$work/deb"
cp "${debs[0]}" "${rpms[0]}" "$work/packages/"
cp "${BASH_SOURCE[0]}" "$work/packages/check.sh"
chmod -R a+rX "$work"

read -ra images <<<"${ADL_PACKAGE_IMAGES:-ubuntu:24.04 debian:13 ubuntu:26.04 fedora:44}"
for image in "${images[@]}"; do
    echo "== $image"
    docker run --rm -v "$work/packages:/packages:ro" "$image" bash /packages/check.sh --here /packages
done
echo "The .deb and the .rpm install, run and remove cleanly."
