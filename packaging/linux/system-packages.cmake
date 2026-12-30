# SPDX-License-Identifier: GPL-3.0-or-later
# CPack settings of the Linux system packages: a .deb for Debian and Ubuntu and an .rpm for Fedora and Red Hat.
# Included by adl_platform_configure_packaging() of libs/platform/linux/platform.cmake. The packages have the
# same shape as those of Virtual Serial Studio:
#
#   cpack --config build/<preset>/CPackConfig.cmake -G "DEB;RPM" -B build/<preset>/packages
#
# What is in them. The runtime component, unchanged, in /opt/arinc-data-loader: the tree of the tar.gz, which
# the programs find their Qt in ($ORIGIN/../lib). And the integration component below, in /usr: links to the
# programs, the launcher entries, the icons and the licence texts.
#
# The packages hold the Qt that the programs are built and tested with, which is newer than the one of these
# distributions. In /usr/lib it would clash with the distribution's own, so the tree is in /opt. The fixes of
# that Qt come with this package and not with the distribution.

set(_adl_programs adl_app adl_media_gen adl_mock_target adl_mock adl_write_payloads adl_make_set adl_load adl_licence)

# CPack installs these below its own staging directory (DESTDIR). EXCLUDE_FROM_ALL: a plain `cmake --install`
# must not write to /usr.
install(CODE "
  file(MAKE_DIRECTORY \"\$ENV{DESTDIR}/usr/bin\")
  foreach(program ${_adl_programs})
    file(CREATE_LINK \"/opt/arinc-data-loader/bin/\${program}\" \"\$ENV{DESTDIR}/usr/bin/\${program}\" SYMBOLIC)
  endforeach()
" COMPONENT integration EXCLUDE_FROM_ALL)
foreach(_adl_program adl_app adl_media_gen adl_mock_target)
    install(FILES "${CMAKE_CURRENT_LIST_DIR}/${_adl_program}.desktop"
        DESTINATION "/usr/share/applications" COMPONENT integration EXCLUDE_FROM_ALL)
    install(FILES "${CMAKE_CURRENT_LIST_DIR}/icons/${_adl_program}.svg"
        DESTINATION "/usr/share/icons/hicolor/scalable/apps" COMPONENT integration EXCLUDE_FROM_ALL)
endforeach()
install(FILES "${CMAKE_CURRENT_LIST_DIR}/copyright"
    DESTINATION "/usr/share/doc/arinc-data-loader" COMPONENT integration EXCLUDE_FROM_ALL)
install(FILES "${CMAKE_SOURCE_DIR}/LICENSE" RENAME LICENSE.txt
    DESTINATION "/usr/share/doc/arinc-data-loader" COMPONENT integration EXCLUDE_FROM_ALL)
install(FILES "${ADL_UI_NOTICES_FILE}" RENAME NOTICES.txt
    DESTINATION "/usr/share/doc/arinc-data-loader" COMPONENT integration EXCLUDE_FROM_ALL)
unset(_adl_programs)
unset(_adl_program)

set(CPACK_PACKAGE_CONTACT "Iain Chesworth Labs <iainchesworth@users.noreply.github.com>")
set(CPACK_PACKAGE_DESCRIPTION
    "ARINC Data Loader loads ARINC 665 media sets to a target over ARINC 615A. The package has the loader, a media set generator and a mock target, each with a window, and command-line programs for scripts and test rigs.")

# The version. 1.0.0-rc.1 is 1.0.0~rc.1-1 in the .deb and 1.0.0-0.rc.1 in the .rpm, and both sort before 1.0.0-1.
string(REGEX REPLACE "^[0-9.]+-?" "" _adl_prerelease "${ADL_RELEASE_VERSION}")
string(REGEX REPLACE "[^A-Za-z0-9.]" "." _adl_prerelease "${_adl_prerelease}")
set(CPACK_DEBIAN_PACKAGE_RELEASE "1")
if(_adl_prerelease STREQUAL "")
    set(CPACK_DEBIAN_PACKAGE_VERSION "${PROJECT_VERSION}")
    set(_adl_deb_file_version "${PROJECT_VERSION}")
    set(CPACK_RPM_PACKAGE_RELEASE "1")
else()
    set(CPACK_DEBIAN_PACKAGE_VERSION "${PROJECT_VERSION}~${_adl_prerelease}")
    # GitHub changes a "~" in the name of a release file to a ".", and SHA512SUMS must name the file as it is.
    set(_adl_deb_file_version "${PROJECT_VERSION}.${_adl_prerelease}")
    set(CPACK_RPM_PACKAGE_RELEASE "0.${_adl_prerelease}")
endif()

if(ADL_PACKAGE_ARCH STREQUAL "arm64")
    set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "arm64")
    set(CPACK_RPM_PACKAGE_ARCHITECTURE "aarch64")
else()
    set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")
    set(CPACK_RPM_PACKAGE_ARCHITECTURE "x86_64")
endif()

set(CPACK_DEBIAN_FILE_NAME
    "arinc-data-loader_${_adl_deb_file_version}-1_${CPACK_DEBIAN_PACKAGE_ARCHITECTURE}.deb")
set(CPACK_DEBIAN_PACKAGE_SECTION "electronics")
set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
set(CPACK_DEBIAN_PACKAGE_HOMEPAGE "${PROJECT_HOMEPAGE_URL}")
unset(_adl_prerelease)
unset(_adl_deb_file_version)

# What the package needs from the system: the libraries that the programs, the Qt libraries and the plug-ins of
# an X11 desktop are linked to and that the package does not hold (readelf -d lists them). dpkg-shlibdeps cannot
# follow the private run path, so the list is written out. tools/release/test_linux_packages.sh runs ldd on the
# installed programs in clean containers, so a package that is missing here fails the release. The versions of
# the C and the C++ library are the ones the programs need (docs/user-guide/installing.md).
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS OFF)
set(_adl_depends
    "libc6 (>= 2.38)" "libstdc++6 (>= 13.2)" "libgcc-s1 (>= 13)" "libbrotli1" "libdbus-1-3" "libegl1"
    "libfontconfig1" "libfreetype6" "libgl1" "libglib2.0-0t64 | libglib2.0-0" "libglx0" "libgssapi-krb5-2"
    "libopengl0" "libwayland-client0" "libwayland-cursor0" "libx11-6" "libx11-xcb1" "libxcb-cursor0" "libxcb-glx0"
    "libxcb-icccm4" "libxcb-image0" "libxcb-keysyms1" "libxcb-randr0" "libxcb-render-util0" "libxcb-render0"
    "libxcb-shape0" "libxcb-shm0" "libxcb-sync1" "libxcb-util1" "libxcb-xfixes0" "libxcb-xkb1" "libxcb1"
    "libxkbcommon-x11-0" "libxkbcommon0" "zlib1g" "libzstd1")
list(JOIN _adl_depends ", " CPACK_DEBIAN_PACKAGE_DEPENDS)
unset(_adl_depends)
# Fonts for Chinese and Japanese: Windows and macOS have their own, and none is in the package.
set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "fonts-noto-cjk")

set(CPACK_RPM_FILE_NAME "RPM-DEFAULT")
set(CPACK_RPM_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_RPM_PACKAGE_LICENSE "GPL-3.0-or-later")
set(CPACK_RPM_PACKAGE_URL "${PROJECT_HOMEPAGE_URL}")
set(CPACK_RPM_PACKAGE_DESCRIPTION "${CPACK_PACKAGE_DESCRIPTION}")
set(CPACK_RPM_PACKAGE_RELOCATABLE OFF)
set(CPACK_RPM_PACKAGE_SUGGESTS "google-noto-sans-cjk-fonts")
# rpmbuild finds what the programs need from the C and the C++ library. The rest of the list above is given by
# library name, which each distribution answers with its own package.
set(CPACK_RPM_PACKAGE_AUTOREQ ON)
set(_adl_requires "")
foreach(_adl_library
        brotlidec.so.1 dbus-1.so.3 EGL.so.1 fontconfig.so.1 freetype.so.6 GL.so.1 glib-2.0.so.0 gthread-2.0.so.0
        gssapi_krb5.so.2 OpenGL.so.0 wayland-client.so.0 wayland-cursor.so.0 X11.so.6 X11-xcb.so.1 xcb-cursor.so.0
        xcb-glx.so.0 xcb-icccm.so.4 xcb-image.so.0 xcb-keysyms.so.1 xcb-randr.so.0 xcb-render-util.so.0
        xcb-render.so.0 xcb-shape.so.0 xcb-shm.so.0 xcb-sync.so.1 xcb-util.so.1 xcb-xfixes.so.0 xcb-xkb.so.1
        xcb.so.1 xkbcommon-x11.so.0 xkbcommon.so.0 z.so.1 zstd.so.1)
    list(APPEND _adl_requires "lib${_adl_library}()(64bit)")
endforeach()
list(JOIN _adl_requires ", " CPACK_RPM_PACKAGE_REQUIRES)
unset(_adl_requires)
unset(_adl_library)
# These folders belong to the system.
set(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION
    /opt /usr /usr/bin /usr/share /usr/share/applications /usr/share/doc /usr/share/icons /usr/share/icons/hicolor
    /usr/share/icons/hicolor/scalable /usr/share/icons/hicolor/scalable/apps)
# The package must not offer its private Qt and ICU to other programs, nor ask the system for them. It does not
# ask for GTK and DRM either: only optional plug-ins use them, and Qt goes on without a plug-in it cannot load.
# rpmbuild leaves every file as it was built and tested: no strip, no debug package, no build id links.
set(CPACK_RPM_SPEC_MORE_DEFINE "
%global __provides_exclude_from ^/opt/arinc-data-loader/.*$
%global __requires_exclude ^lib(Qt6.*|icu.*|gtk-3|gdk-3|gdk_pixbuf-2.0|atk-1.0|cairo|cairo-gobject|pango-1.0|pangocairo-1.0|harfbuzz|drm|gbm)[.]so.*$
%global __os_install_post %{nil}
%global debug_package %{nil}
%global _build_id_links none")
