# SPDX-License-Identifier: GPL-3.0-or-later
# adl_target: an ARINC 615A target as a command (docs/target-command.md). It is the target
# engine (libs/arinc615a_target) with the reference equipment (libs/target_reference), whose
# flash is a folder. The program is a function in a library of its own (adl_target_cli, not
# installed) so that a test can run it in a thread and put the data loader against it.

configure_file("${CMAKE_CURRENT_SOURCE_DIR}/version.hpp.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/adl/target_cli/version.hpp" @ONLY)

add_library(adl_target_cli STATIC
    include/adl/target_cli/command.hpp
    src/command.cpp)
add_library(adl::target_cli ALIAS adl_target_cli)

target_include_directories(adl_target_cli PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_compile_features(adl_target_cli PUBLIC cxx_std_23)
target_link_libraries(adl_target_cli
    PUBLIC
        adl::target_reference
        adl::platform
    PRIVATE
        adl::warnings
        adl::sanitizers
        adl::coverage)

add_executable(adl_target main.cpp)
target_link_libraries(adl_target
    PRIVATE
        adl_target_cli
        adl::warnings
        adl::sanitizers
        adl::coverage)

adl_deploy_sanitizer_runtime(adl_target)

# Not installed: it is the reference for a target, built from source, not one of the programs of
# a release.
