# SPDX-License-Identifier: GPL-3.0-or-later
# An ARINC 615A target on FreeRTOS: the reference equipment (libs/target_reference) with its
# flash on littlefs, serving a data loader through lwIP. It runs on the kernel's POSIX simulator
# port, a Linux process with the real kernel, with a Linux TAP device as its Ethernet.
# examples/freertos/README.md says how to build it, try it and move it to a board.
#
#   cmake -S examples/freertos -B build/freertos-target -G Ninja
#   cmake --build build/freertos-target
#
# A FreeRTOS image is built around the product's kernel configuration, port and main, so this
# is a project of its own and not a configuration of the top-level one. The kernel, lwIP,
# littlefs and their configuration are the ones the FreeRTOS tests use.
cmake_minimum_required(VERSION 3.28)

get_filename_component(ADL_REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(_freertos "${ADL_REPO_ROOT}/tests/platform/freertos")
project(AdlFreeRtosTarget LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# The simulator port multiplexes tasks over host threads with signals, which the address
# sanitizer does not follow.
set(ADL_ENABLE_SANITIZERS OFF CACHE BOOL "" FORCE)
list(APPEND CMAKE_MODULE_PATH "${ADL_REPO_ROOT}/cmake")
include(CompilerWarnings)
include(Sanitizers)
include(Coverage)
include(Tracy)

# ---- the third-party components --------------------------------------------------------------
include("${_freertos}/config.cmake")
# The tests talk to 127.0.0.1 only. This program has an Ethernet interface.
set(_without_ethernet "#define LWIP_ARP 0\n#define LWIP_ETHERNET 0\n")
string(FIND "${ADL_LWIP_OPTIONS_TEXT}" "${_without_ethernet}" _found)
if(_found EQUAL -1)
    message(FATAL_ERROR "tests/platform/freertos/config.cmake no longer turns Ethernet off as this file expects")
endif()
string(REPLACE "${_without_ethernet}" "#define LWIP_ARP 1\n#define LWIP_ETHERNET 1\n"
    ADL_LWIP_OPTIONS_TEXT "${ADL_LWIP_OPTIONS_TEXT}")
include("${_freertos}/components.cmake")

# ---- the platform layer and the libraries ----------------------------------------------------
set(ADL_PLATFORM freertos)
include("${ADL_REPO_ROOT}/libs/platform/freertos/platform.cmake")
include(PlatformContract)
adl_platform_check_contract("${ADL_REPO_ROOT}/libs/platform/freertos/platform.cmake"
    "${ADL_REPO_ROOT}/libs/platform")
add_subdirectory("${ADL_REPO_ROOT}/libs/platform" adl_platforms)
target_link_libraries(adl_platform PRIVATE adl_freertos_kernel adl_lwip adl_littlefs)

add_subdirectory("${ADL_REPO_ROOT}/libs/arinc665" adl_arinc665)
add_subdirectory("${ADL_REPO_ROOT}/libs/arinc615a" adl_arinc615a)
add_subdirectory("${ADL_REPO_ROOT}/libs/arinc615a_target" adl_arinc615a_target)
add_subdirectory("${ADL_REPO_ROOT}/libs/arinc615a_runner" adl_arinc615a_runner)
add_subdirectory("${ADL_REPO_ROOT}/libs/target_reference" adl_target_reference)

# ---- the program -----------------------------------------------------------------------------
add_executable(adl_freertos_target
    src/main.cpp
    src/tap_interface.cpp
    src/tap_interface.hpp
    # The simulator's side of the FreeRTOS tests: lwIP's system layer, and littlefs in RAM.
    "${_freertos}/sim/sys_arch_freertos.cpp"
    "${_freertos}/sim/ram_file_system.cpp")
target_include_directories(adl_freertos_target PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/src"
    "${_freertos}/sim"
    "${ADL_REPO_ROOT}/libs/platform")
target_link_libraries(adl_freertos_target PRIVATE
    adl::target_reference
    adl::arinc615a_runner
    adl::arinc615a_target
    adl::arinc615a
    adl::arinc665
    adl::platform
    adl_lwip
    adl_littlefs
    adl_freertos_kernel
    adl::warnings)
