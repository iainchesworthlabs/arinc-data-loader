# SPDX-License-Identifier: GPL-3.0-or-later
# Windows. Included by cmake/Platform.cmake; the contract it fills in is
# described at the top of that file.

set(ADL_PLATFORM_DISPLAY_NAME "Windows")
set(ADL_PLATFORM_DESKTOP ON)
set(ADL_PLATFORM_STATUS supported)

# The third-party notices (notices/README.md): Qt's deployment tool places the Qt DLLs beside the
# executables, with the runtime files that came with the kit.
set(ADL_PLATFORM_NOTICE_FRAGMENTS windows-runtime)
set(ADL_PLATFORM_NOTICE_QT_DEPLOYMENT
    "Qt's deployment tool places the Qt6*.dll libraries, the plugins and the QML modules they load beside the executables.")
set(ADL_PLATFORM_NOTICE_EXPECTED "opengl32sw.dll|University of Illinois/NCSA|vc_redist.x64.exe")

# C:/Repos/common/qt is the labs' shared toolchain tree (the same kit the sibling projects'
# env.ps1 points QT_ROOT_DIR at); it lets an IDE that does not run that script - Visual Studio's
# CMake integration, for one - find the kit without the environment variable.
set(ADL_PLATFORM_QT_SEARCH_ROOTS "C:/Qt" "$ENV{USERPROFILE}/Qt" "C:/Repos/common/qt")
set(ADL_PLATFORM_QT_ARCH_DIRS msvc2022_64 msvc2019_64)

set(ADL_PLATFORM_SOURCES
    windows/paths_windows.cpp
    windows/arguments_windows.cpp
    windows/windows_common.cpp
    windows/clock_windows.cpp
    windows/memory_windows.cpp
    windows/files_windows.cpp
    windows/threads_windows.cpp
    windows/network_windows.cpp
    windows/process_windows.cpp
    windows/host_windows.cpp
    detail/ring_queue.cpp)

# Winsock, and the shell's known folders (shell32, with ole32 for freeing what it returns).
# Everything else the platform uses is in kernel32.
set(ADL_PLATFORM_LINK_LIBRARIES ws2_32 shell32 ole32)

# <windows.h> without the parts and macros nobody asked for (min/max, the
# rarely used APIs) and with the wide-character API as the default. Passed by
# the build, so no source file declares them.
#
# _WIN32_WINNT names the oldest Windows the platform layer runs on, Windows 10
# (SetThreadDescription, GetSystemTimePreciseAsFileTime, WSAPoll).
set(ADL_PLATFORM_COMPILE_DEFINITIONS
    WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE _WIN32_WINNT=0x0A00)

# A graphical program starts without a console window.
function(adl_platform_configure_app target)
    set_target_properties(${target} PROPERTIES WIN32_EXECUTABLE ON)
endfunction()

# The icon and the version information of the program's file: what Explorer, the Start menu, the taskbar
# and Installed apps show. The resource compiler (RC) is part of the MSVC toolchain in CMake.
function(adl_platform_identify_program target icon description)
    get_target_property(_name ${target} OUTPUT_NAME)
    if(NOT _name)
        set(_name "${target}")
    endif()
    set(ADL_RC_ICON "${CMAKE_SOURCE_DIR}/packaging/windows/icons/${icon}.ico")
    set(ADL_RC_PROGRAM "${_name}")
    set(ADL_RC_DESCRIPTION "${description}")
    string(REPLACE "." "," ADL_RC_VERSION_NUMBERS "${PROJECT_VERSION}.0")
    set(_resource "${CMAKE_CURRENT_BINARY_DIR}/${target}.rc")
    configure_file("${CMAKE_SOURCE_DIR}/packaging/windows/program.rc.in" "${_resource}" @ONLY)
    set_source_files_properties("${_resource}" PROPERTIES OBJECT_DEPENDS "${ADL_RC_ICON}")
    target_sources(${target} PRIVATE "${_resource}")
endfunction()

# Qt's DLLs are not next to the executable or on PATH by default, so it fails
# to start (STATUS_DLL_NOT_FOUND) unless launched from a shell that already has
# Qt's bin directory on PATH. windeployqt copies what the executable needs (Qt
# DLLs, platform and style plugins) next to it after every build, so it runs
# standalone however it is launched.
#
# <qml_dir> is the directory of the program's QML sources ("" for a program
# with none): windeployqt reads the imports in it to find which QML modules the
# program needs, and without it the window fails with "module QtQuick is not
# installed".
function(adl_platform_deploy_qt_runtime target qml_dir)
    find_program(ADL_WINDEPLOYQT_EXECUTABLE
        NAMES windeployqt6 windeployqt
        HINTS "${Qt6_DIR}/../../../bin")
    if(NOT ADL_WINDEPLOYQT_EXECUTABLE)
        message(WARNING
            "windeployqt was not found; ${target} will only start from a shell "
            "that has Qt's bin directory on PATH.")
        return()
    endif()

    set(_arguments --no-translations)
    if(NOT "${qml_dir}" STREQUAL "")
        list(APPEND _arguments --qmldir "${qml_dir}")
    endif()
    # The applications deploy into one bin directory, and two windeployqt runs at once
    # write the same QML modules and plugins over each other (the likely cause of a clean
    # build failing on CI). Their link steps, which carry this command, share a pool of one.
    get_property(_pools GLOBAL PROPERTY JOB_POOLS)
    if(NOT "adl_qt_deploy=1" IN_LIST _pools)
        set_property(GLOBAL APPEND PROPERTY JOB_POOLS adl_qt_deploy=1)
    endif()
    set_property(TARGET ${target} PROPERTY JOB_POOL_LINK adl_qt_deploy)

    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND "${ADL_WINDEPLOYQT_EXECUTABLE}" ${_arguments} "$<TARGET_FILE:${target}>"
        COMMENT "Deploying the Qt runtime beside ${target}")
endfunction()

# ---- packaging (cmake/AdlInstall.cmake, cmake/AdlPackage.cmake) ----------------------------------
# Where the install tree puts things: the programs and the Qt files beside them in the top directory,
# so the unpacked archive is a portable folder that writes nothing outside itself.
set(ADL_PLATFORM_INSTALL_BINDIR ".")
set(ADL_PLATFORM_INSTALL_DOCDIR ".")

# What CPack makes: a zip of the runtime component and a zip of the development component, and an
# installer of the runtime component for all users of the machine (packaging/windows/installer.cmake).
set(ADL_PLATFORM_PACKAGE_RUNTIME_GENERATORS ZIP)
set(ADL_PLATFORM_PACKAGE_DEVELOPMENT_GENERATORS ZIP)
set(ADL_PLATFORM_PACKAGE_INSTALLER_GENERATORS NSIS)
set(ADL_PLATFORM_PACKAGE_INSTALLER_COMPONENTS runtime)
set(ADL_PLATFORM_PACKAGE_INSTALLER_PREFIX "/")

# Qt's own deployment tool (windeployqt, driven by Qt's install-time deploy script) puts the Qt DLLs,
# the platform and style plugins, the QML modules the program imports and the compiler runtime beside
# the installed executable, so the folder runs on a machine with no Qt.
function(adl_platform_install_app target qml_dir)
    adl_qt_deploy_script(${target} deploy_script)
    install(SCRIPT "${deploy_script}" COMPONENT runtime)
endfunction()

# CPack settings only this platform has: the installer's.
macro(adl_platform_configure_packaging)
    include("${CMAKE_SOURCE_DIR}/packaging/windows/installer.cmake")
endmacro()
