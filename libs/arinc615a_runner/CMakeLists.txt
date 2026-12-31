# SPDX-License-Identifier: GPL-3.0-or-later
# The 615A runner: the one piece of the 615A library that calls the platform. It opens the
# sockets an engine asks for, waits on them from one thread, and hands the datagrams and the
# time to the state machines (the DataLoader and the FindClient of adl::arinc615a, and the
# Target of adl::arinc615a_target) and carries out what they answer. It also has the FileSource
# and FileSink that put a load's files on, and the target's files in, the platform's file
# system. Nothing else in the 615A libraries includes a platform header.

add_library(adl_arinc615a_runner STATIC
    src/clock.cpp
    src/directory_files.cpp
    src/runner.cpp
    src/target_runner.cpp)
add_library(adl::arinc615a_runner ALIAS adl_arinc615a_runner)

target_include_directories(adl_arinc615a_runner
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
target_compile_features(adl_arinc615a_runner PUBLIC cxx_std_23)
target_link_libraries(adl_arinc615a_runner
    PUBLIC
        adl::arinc615a
        adl::arinc615a_target
        adl::platform
    PRIVATE
        $<BUILD_LOCAL_INTERFACE:adl::tracy>
        $<BUILD_LOCAL_INTERFACE:adl::warnings>
        $<BUILD_LOCAL_INTERFACE:adl::sanitizers>
        $<BUILD_LOCAL_INTERFACE:adl::coverage>)

# Only the top-level project installs (cmake/AdlInstall.cmake); a project of its own that builds this
# library for a target (tests/platform/freertos) has no install rules to add it to.
if(COMMAND adl_install_library)
    adl_install_library(adl_arinc615a_runner INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include")
endif()
