# SPDX-License-Identifier: GPL-3.0-or-later
# CPack settings of the Windows installer, one NSIS program. Included by adl_platform_configure_packaging()
# of libs/platform/windows/platform.cmake. The installer has the same shape as the one of Virtual Serial Studio:
#
#   - for all users, in %ProgramFiles%\ARINC Data Loader, so it asks for administrator rights. The zip is the
#     way to use the programs without them;
#   - Start menu entries for the three programs with a window, and an entry in Installed apps;
#   - an upgrade removes the earlier version first. The folder and the registry key have no version in
#     them, so the installer finds it;
#   - an optional PATH entry and the C++ runtime (installer.nsh).
#
#   cpack --config build/<preset>/CPackConfig.cmake -G NSIS -B build/<preset>/packages
#
# makensis must be installed. The release workflow installs the version in .github/toolchain-versions.json.
include("${CMAKE_CURRENT_LIST_DIR}/nsis-template.cmake")

set(CPACK_PACKAGE_INSTALL_REGISTRY_KEY "ARINCDataLoader")
set(CPACK_NSIS_PACKAGE_NAME "ARINC Data Loader")
set(CPACK_NSIS_DISPLAY_NAME "ARINC Data Loader")
set(CPACK_NSIS_INSTALL_ROOT "$PROGRAMFILES64")
set(CPACK_NSIS_INSTALLED_ICON_NAME "adl_app.exe")
# The icon of the setup program and of the uninstaller, the picture on the first and the last page, and the
# picture at the top of the other pages (tools/icons/make_icons.py).
file(TO_NATIVE_PATH "${CMAKE_CURRENT_LIST_DIR}/icons/adl_app.ico" CPACK_NSIS_MUI_ICON)
set(CPACK_NSIS_MUI_UNIICON "${CPACK_NSIS_MUI_ICON}")
file(TO_NATIVE_PATH "${CMAKE_CURRENT_LIST_DIR}/icons/installer.bmp" CPACK_NSIS_MUI_WELCOMEFINISHPAGE_BITMAP)
set(CPACK_NSIS_MUI_UNWELCOMEFINISHPAGE_BITMAP "${CPACK_NSIS_MUI_WELCOMEFINISHPAGE_BITMAP}")
file(TO_NATIVE_PATH "${CMAKE_CURRENT_LIST_DIR}/icons/header.bmp" CPACK_NSIS_MUI_HEADERIMAGE)
set(CPACK_NSIS_URL_INFO_ABOUT "${PROJECT_HOMEPAGE_URL}")
set(CPACK_NSIS_HELP_LINK "${PROJECT_HOMEPAGE_URL}")
set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
set(CPACK_NSIS_MODIFY_PATH OFF)
set(CPACK_NSIS_COMPRESSOR "/SOLID lzma")

adl_write_nsis_template("${CMAKE_BINARY_DIR}/nsis-template")
list(APPEND CPACK_MODULE_PATH "${CMAKE_BINARY_DIR}/nsis-template")
# Read when cpack runs (cmake/AdlCPackOptions.cmake.in): the signed uninstaller and helper DLLs of a release.
set(CPACK_ADL_INSTALLER_OPTIONS "${CMAKE_CURRENT_LIST_DIR}/installer-signing.cmake")

file(TO_NATIVE_PATH "${CMAKE_CURRENT_LIST_DIR}/installer.nsh" _adl_installer_nsh)
set(CPACK_NSIS_DEFINES
"!define ADL_REGISTRY_KEY '${CPACK_PACKAGE_INSTALL_REGISTRY_KEY}'
!define MUI_CUSTOMFUNCTION_ABORT AdlOnUserAbort
!include '${_adl_installer_nsh}'")
unset(_adl_installer_nsh)

set(CPACK_NSIS_PAGE_COMPONENTS "Page custom AdlPathPageCreate AdlPathPageLeave")
set(CPACK_NSIS_EXTRA_PREINSTALL_COMMANDS
"  Push $INSTDIR
  Call AdlRequireClosed")
set(CPACK_NSIS_EXTRA_INSTALL_COMMANDS
"  Call AdlInstallRuntime
  Call AdlInstallPath
  Call AdlUpgradeDone
  Call AdlRefreshIcons")
set(CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS
"  Push $INSTDIR
  Call un.AdlRequireClosed
  Call un.AdlReadUpgrade
  Call un.AdlRemovePath")

# The programs are beside the Qt libraries and not in a bin folder, so the entries are written here and not
# with CPACK_PACKAGE_EXECUTABLES.
set(CPACK_NSIS_CREATE_ICONS_EXTRA "")
set(CPACK_NSIS_DELETE_ICONS_EXTRA "")
foreach(_adl_entry "adl_app|ARINC Data Loader" "adl_media_gen|ARINC Media Set Generator" "adl_mock_target|ARINC Mock Target")
    string(REPLACE "|" ";" _adl_entry "${_adl_entry}")
    list(GET _adl_entry 0 _adl_program)
    list(GET _adl_entry 1 _adl_name)
    string(APPEND CPACK_NSIS_CREATE_ICONS_EXTRA
        "  CreateShortCut '$SMPROGRAMS\\$STARTMENU_FOLDER\\${_adl_name}.lnk' '$INSTDIR\\${_adl_program}.exe'\n")
    string(APPEND CPACK_NSIS_DELETE_ICONS_EXTRA
        "  Delete '$SMPROGRAMS\\$MUI_TEMP\\${_adl_name}.lnk'\n")
endforeach()
unset(_adl_entry)
unset(_adl_program)
unset(_adl_name)
