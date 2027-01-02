# SPDX-License-Identifier: GPL-3.0-or-later
add_executable(adl_write_payloads main.cpp)
target_link_libraries(adl_write_payloads
    PRIVATE
        adl::arinc665
        adl::media_tree
        adl::platform
        adl::samples
        adl::warnings
        adl::sanitizers
        adl::coverage)

adl_deploy_sanitizer_runtime(adl_write_payloads)

# A command-line tool for people who work with media sets: it ships with the programs.
if(ADL_PLATFORM_DESKTOP)
    adl_platform_identify_program(adl_write_payloads adl_media_gen "ARINC sample media sets (command)")
    install(TARGETS adl_write_payloads
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}" COMPONENT runtime)
endif()
