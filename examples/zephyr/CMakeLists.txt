# SPDX-License-Identifier: GPL-3.0-or-later
# An ARINC 615A target on Zephyr: the reference equipment (libs/target_reference) with its
# flash on littlefs, serving a data loader over Ethernet. examples/zephyr/README.md says how
# to build it and try it.
#
#   west build -b native_sim/native/64 examples/zephyr
#
# The repository is a Zephyr module (zephyr/module.yml) that builds the platform layer and the
# libraries; this application adds the reference equipment and a main.
cmake_minimum_required(VERSION 3.20.0)

get_filename_component(ADL_REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
list(APPEND ZEPHYR_EXTRA_MODULES "${ADL_REPO_ROOT}")

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(adl_zephyr_target LANGUAGES C CXX)

list(PREPEND CMAKE_MODULE_PATH "${ADL_REPO_ROOT}/cmake")
add_subdirectory("${ADL_REPO_ROOT}/libs/target_reference" adl_target_reference)

# Zephyr's flags for it, as the module gives its libraries (-std=c++23 in particular).
target_link_libraries(adl_target_reference PRIVATE zephyr_interface)
if(NOT CONFIG_ADL_WARNINGS_AS_ERRORS)
    target_link_libraries(adl_target_reference PRIVATE adl_zephyr_tolerant)
endif()

target_sources(app PRIVATE src/main.cpp)
target_link_libraries(app PRIVATE
    adl::target_reference
    adl::arinc615a_runner
    adl::arinc615a_target
    adl::arinc615a
    adl::arinc665
    adl::platform)
