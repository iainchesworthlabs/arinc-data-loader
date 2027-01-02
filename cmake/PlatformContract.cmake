# SPDX-License-Identifier: GPL-3.0-or-later
# ---------------------------------------------------------------------------
# PlatformContract.cmake - what a platform fragment
# (libs/platform/<name>/platform.cmake) has to declare, and the check that it
# did. The contract itself is described at the top of cmake/Platform.cmake.
#
# Shared by the selector (which checks the one fragment it includes, at
# configure time, so a platform that forgets part of the contract fails by
# name) and by tests/platform/check_fragments.cmake (which checks every
# fragment in the tree on every host, so the platforms a leg does not build
# are still held to it).
# ---------------------------------------------------------------------------
include_guard(GLOBAL)

set(ADL_PLATFORM_CONTRACT_VARIABLES
    ADL_PLATFORM_DISPLAY_NAME
    ADL_PLATFORM_STATUS
    ADL_PLATFORM_DESKTOP
    ADL_PLATFORM_QT_SEARCH_ROOTS
    ADL_PLATFORM_QT_ARCH_DIRS
    ADL_PLATFORM_SOURCES
    ADL_PLATFORM_LINK_LIBRARIES
    ADL_PLATFORM_COMPILE_DEFINITIONS)

# What a desktop platform (ADL_PLATFORM_DESKTOP ON) adds, because the applications and their
# third-party notices exist only there. An empty string is a definition.
set(ADL_PLATFORM_DESKTOP_CONTRACT_VARIABLES
    ADL_PLATFORM_NOTICE_FRAGMENTS
    ADL_PLATFORM_NOTICE_QT_DEPLOYMENT
    ADL_PLATFORM_NOTICE_EXPECTED
    ADL_PLATFORM_INSTALL_BINDIR
    ADL_PLATFORM_INSTALL_DOCDIR
    ADL_PLATFORM_PACKAGE_RUNTIME_GENERATORS
    ADL_PLATFORM_PACKAGE_DEVELOPMENT_GENERATORS)

set(ADL_PLATFORM_CONTRACT_HOOKS
    adl_platform_configure_app
    adl_platform_deploy_qt_runtime)

# What a desktop platform adds to the hooks: how its applications are installed and packaged.
set(ADL_PLATFORM_DESKTOP_CONTRACT_HOOKS
    adl_platform_identify_program
    adl_platform_install_app
    adl_platform_configure_packaging)

# Checks the fragment that was just included (in the caller's scope):
#   - every contract variable is defined (an empty string is a definition);
#   - every hook exists (a desktop platform's own too);
#   - ADL_PLATFORM_DESKTOP is ON or OFF;
#   - ADL_PLATFORM_STATUS is supported, experimental, unbuilt or design-only,
#     and a platform that says design-only compiles nothing;
#   - every file the fragment compiles exists: a relative path under <platforms_dir>, an
#     absolute one (a platform outside the repository) where it says.
# `fragment` only names it in the message.
function(adl_platform_check_contract fragment platforms_dir)
    foreach(_variable IN LISTS ADL_PLATFORM_CONTRACT_VARIABLES)
        if(NOT DEFINED ${_variable})
            message(FATAL_ERROR
                "${fragment} does not set ${_variable}. Set it to an empty "
                "string if the platform has nothing to say (the contract is "
                "described at the top of cmake/Platform.cmake).")
        endif()
    endforeach()

    foreach(_hook IN LISTS ADL_PLATFORM_CONTRACT_HOOKS)
        if(NOT COMMAND ${_hook})
            message(FATAL_ERROR
                "${fragment} does not define ${_hook}(). Define it as a "
                "no-op if the platform has nothing to do.")
        endif()
    endforeach()

    if(NOT ADL_PLATFORM_DESKTOP STREQUAL "ON" AND NOT ADL_PLATFORM_DESKTOP STREQUAL "OFF")
        message(FATAL_ERROR
            "${fragment}: ADL_PLATFORM_DESKTOP must be ON or OFF, not "
            "'${ADL_PLATFORM_DESKTOP}'.")
    endif()

    if(ADL_PLATFORM_DESKTOP STREQUAL "ON")
        foreach(_variable IN LISTS ADL_PLATFORM_DESKTOP_CONTRACT_VARIABLES)
            if(NOT DEFINED ${_variable})
                message(FATAL_ERROR
                    "${fragment} is a desktop platform and does not set ${_variable} (the "
                    "contract is described at the top of cmake/Platform.cmake).")
            endif()
        endforeach()
        foreach(_hook IN LISTS ADL_PLATFORM_DESKTOP_CONTRACT_HOOKS)
            if(NOT COMMAND ${_hook})
                message(FATAL_ERROR
                    "${fragment} is a desktop platform and does not define ${_hook}() (the "
                    "contract is described at the top of cmake/Platform.cmake).")
            endif()
        endforeach()
    endif()

    if(NOT ADL_PLATFORM_STATUS STREQUAL "supported" AND
       NOT ADL_PLATFORM_STATUS STREQUAL "experimental" AND
       NOT ADL_PLATFORM_STATUS STREQUAL "unbuilt" AND
       NOT ADL_PLATFORM_STATUS STREQUAL "design-only")
        message(FATAL_ERROR
            "${fragment}: ADL_PLATFORM_STATUS must be supported, experimental, unbuilt or "
            "design-only, not '${ADL_PLATFORM_STATUS}'.")
    endif()
    if(ADL_PLATFORM_STATUS STREQUAL "design-only" AND NOT "${ADL_PLATFORM_SOURCES}" STREQUAL "")
        message(FATAL_ERROR
            "${fragment}: a design-only platform compiles nothing, but ADL_PLATFORM_SOURCES "
            "is '${ADL_PLATFORM_SOURCES}'. Say unbuilt if there is code.")
    endif()
    if(NOT ADL_PLATFORM_STATUS STREQUAL "design-only" AND "${ADL_PLATFORM_SOURCES}" STREQUAL "")
        message(FATAL_ERROR
            "${fragment}: ADL_PLATFORM_SOURCES is empty, so the platform is design-only, "
            "not '${ADL_PLATFORM_STATUS}'.")
    endif()

    # A relative path is under <platforms_dir>; an absolute one is a file of a platform kept outside
    # the repository (ADL_PLATFORM_DIR) and is taken as it is.
    foreach(_file IN LISTS ADL_PLATFORM_SOURCES)
        if(IS_ABSOLUTE "${_file}")
            if(NOT EXISTS "${_file}")
                message(FATAL_ERROR "${fragment} lists ${_file}, which does not exist.")
            endif()
        elseif(NOT EXISTS "${platforms_dir}/${_file}")
            message(FATAL_ERROR
                "${fragment} lists ${_file}, which does not exist under "
                "${platforms_dir}.")
        endif()
    endforeach()
endfunction()
