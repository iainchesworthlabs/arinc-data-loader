# SPDX-License-Identifier: GPL-3.0-or-later
# The target's side of ARINC 615A: the equipment that is loaded. Like the data loader's engine
# (libs/arinc615a) it is GUI-free and platform-free: it is given the time and the datagrams
# that arrive and answers with what to send. adl::arinc615a_runner drives it over the
# platform's sockets. It uses adl::arinc665 to read a load's header file and to check the load
# as it arrives.

add_library(adl_arinc615a_target STATIC
    src/target.cpp
    src/target_operations.cpp)
add_library(adl::arinc615a_target ALIAS adl_arinc615a_target)

target_include_directories(adl_arinc615a_target
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
target_compile_features(adl_arinc615a_target PUBLIC cxx_std_23)
target_link_libraries(adl_arinc615a_target
    PUBLIC
        adl::arinc615a
        adl::arinc665
    PRIVATE
        $<BUILD_LOCAL_INTERFACE:adl::warnings>
        $<BUILD_LOCAL_INTERFACE:adl::sanitizers>
        $<BUILD_LOCAL_INTERFACE:adl::coverage>)

# The libFuzzer harness for what arrives from a data loader, when fuzzing is on (cmake/Fuzzing.cmake).
if(ADL_ENABLE_FUZZING)
    add_subdirectory(fuzz)
endif()

# Only the top-level project installs (cmake/AdlInstall.cmake); a project of its own that builds this
# library for a target (examples/freertos) has no install rules to add it to.
if(COMMAND adl_install_library)
    adl_install_library(adl_arinc615a_target INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include")
endif()
