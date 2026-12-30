# SPDX-License-Identifier: GPL-3.0-or-later
# Writes the copy of CPack's NSIS template that the Windows installer is built from.
#
# CPack's template (Modules/Internal/CPack/NSIS.template.in in CMake) starts the uninstaller of the
# earlier version with `/S _?=<folder>`, which is also how a deployment tool makes an uninstall wait. The
# uninstaller cannot tell the two apart, and an upgrade must keep the PATH entry. The copy differs in two
# places, and each must match exactly once, or the configure step stops:
#
#   1. before the uninstaller starts, a program that runs from the folder stops the installer, and the
#      folder is remembered; the uninstaller then gets /ADLUPGRADE=1 (packaging/windows/installer.nsh);
#   2. a !define in front of CPACK_NSIS_DEFINES says that this is the changed copy. installer.nsh refuses
#      CPack's own template.
include_guard(GLOBAL)

function(_adl_replace_once variable old new)
    string(FIND "${${variable}}" "${old}" first)
    string(FIND "${${variable}}" "${old}" last REVERSE)
    if(first EQUAL -1 OR NOT first EQUAL last)
        message(FATAL_ERROR
            "CPack's NSIS template of CMake ${CMAKE_VERSION} does not hold this text exactly once:\n${old}\n"
            "packaging/windows/nsis-template.cmake has to be updated for this CMake.")
    endif()
    string(REPLACE "${old}" "${new}" changed "${${variable}}")
    set(${variable} "${changed}" PARENT_SCOPE)
endfunction()

# adl_write_nsis_template(<directory>): writes <directory>/NSIS.template.in. The directory belongs in
# CPACK_MODULE_PATH.
function(adl_write_nsis_template directory)
    file(READ "${CMAKE_ROOT}/Modules/Internal/CPack/NSIS.template.in" text)
    # NSIS wants _?= last on the command line.
    _adl_replace_once(text
        "  ExecWait '\"$0\" /S _?=$3' ;Do not copy the uninstaller to a temp file"
        "  Push $3\n  Call AdlRequireClosed\n  StrCpy $AdlUpgradeFolder $3\n  ExecWait '\"$0\" /S /ADLUPGRADE=1 _?=$3' ;Do not copy the uninstaller to a temp file")
    _adl_replace_once(text
        "\n@CPACK_NSIS_DEFINES@\n"
        "\n!define ADL_TEMPLATE_PASSES_UPGRADE_SWITCH\n@CPACK_NSIS_DEFINES@\n")
    file(WRITE "${directory}/NSIS.template.in" "${text}")
endfunction()
