# SPDX-License-Identifier: GPL-3.0-or-later
# Lets the release workflow sign the parts of the Windows installer that NSIS makes or adds itself: the
# uninstaller, and the helper DLLs (System.dll, nsDialogs.dll and others) that the installer and the
# uninstaller run. CPack reads this file when it runs (CPACK_ADL_INSTALLER_OPTIONS in installer.cmake).
# Without one of these variables, given to cpack with -D, it changes nothing.
#
#   ADL_NSIS_PLUGINS          a copy of the Plugins folder of NSIS, with signed DLLs in x86-unicode and x86-ansi
#   ADL_UNINSTALLER_OUT       a file to write the uninstaller to, so that it can be signed
#   ADL_UNINSTALLER_SIGNED    the signed uninstaller, which goes in the installer
#
# NSIS makes the uninstaller while it makes the installer, so cpack runs two times: the first run writes the
# uninstaller, and the second run packs the signed one. The two runs need the signed DLLs, because the uninstaller
# has DLLs in it too. makensis never has the certificate.
if(NOT CPACK_GENERATOR STREQUAL "NSIS")
    return()
endif()
if(ADL_UNINSTALLER_OUT AND ADL_UNINSTALLER_SIGNED)
    message(FATAL_ERROR "Give ADL_UNINSTALLER_OUT or ADL_UNINSTALLER_SIGNED, not both.")
endif()

if(CMAKE_HOST_WIN32)
    set(_adl_copy "copy /b /y")
else()
    set(_adl_copy "cp")
endif()

# In front of installer.nsh: NSIS selects the DLL where a call to it is compiled.
if(ADL_NSIS_PLUGINS)
    foreach(_adl_kind x86-unicode x86-ansi)
        if(NOT EXISTS "${ADL_NSIS_PLUGINS}/${_adl_kind}/System.dll")
            message(FATAL_ERROR "ADL_NSIS_PLUGINS has no ${_adl_kind}/System.dll: ${ADL_NSIS_PLUGINS}")
        endif()
        file(TO_NATIVE_PATH "${ADL_NSIS_PLUGINS}/${_adl_kind}" _adl_path)
        string(PREPEND CPACK_NSIS_DEFINES "!addplugindir /${_adl_kind} '${_adl_path}'\n")
    endforeach()
endif()

# "= 0" stops the build when the copy fails.
if(ADL_UNINSTALLER_OUT)
    file(TO_NATIVE_PATH "${ADL_UNINSTALLER_OUT}" _adl_path)
    string(APPEND CPACK_NSIS_DEFINES "\n!uninstfinalize '${_adl_copy} \"%1\" \"${_adl_path}\"' = 0")
elseif(ADL_UNINSTALLER_SIGNED)
    if(NOT EXISTS "${ADL_UNINSTALLER_SIGNED}")
        message(FATAL_ERROR "ADL_UNINSTALLER_SIGNED is not there: ${ADL_UNINSTALLER_SIGNED}")
    endif()
    file(TO_NATIVE_PATH "${ADL_UNINSTALLER_SIGNED}" _adl_path)
    string(APPEND CPACK_NSIS_DEFINES "\n!uninstfinalize '${_adl_copy} \"${_adl_path}\" \"%1\"' = 0")
endif()
