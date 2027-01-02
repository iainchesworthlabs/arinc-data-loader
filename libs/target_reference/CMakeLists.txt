# SPDX-License-Identifier: GPL-3.0-or-later
# The reference equipment: a TargetApplication whose flash is a directory. The adl_target
# command and the platform examples (examples/) are built on it, and it is the place to start
# from for real equipment. It uses only the platform interfaces, so it builds wherever the
# platform layer does. Not part of the adl package and not installed: it is an example.

add_library(adl_target_reference STATIC
    include/adl/target_reference/reference_equipment.hpp
    src/reference_equipment.cpp)
add_library(adl::target_reference ALIAS adl_target_reference)

target_include_directories(adl_target_reference PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(adl_target_reference PUBLIC cxx_std_23)
target_link_libraries(adl_target_reference
    PUBLIC
        adl::arinc615a_target
        adl::arinc615a_runner
        adl::platform
    PRIVATE
        $<BUILD_LOCAL_INTERFACE:adl::warnings>
        $<BUILD_LOCAL_INTERFACE:adl::sanitizers>
        $<BUILD_LOCAL_INTERFACE:adl::coverage>)
