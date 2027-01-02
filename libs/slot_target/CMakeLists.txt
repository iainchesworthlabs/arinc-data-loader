# SPDX-License-Identifier: GPL-3.0-or-later
# A target whose software is one image in one flash slot: a microcontroller. The board project
# gives a Board (its rules) and an ImageSlot (its flash); esp-idf/adl has the one for ESP-IDF. It
# uses only the platform interfaces. Not part of the adl package and not installed: a board
# project builds it from source, with its own compiler.

add_library(adl_slot_target STATIC
    include/adl/slot_target/board.hpp
    include/adl/slot_target/esp_image.hpp
    include/adl/slot_target/image_slot.hpp
    include/adl/slot_target/loader_program.hpp
    include/adl/slot_target/slot_equipment.hpp
    include/adl/slot_target/slot_loader.hpp
    src/esp_image.cpp
    src/loader_program.cpp
    src/slot_equipment.cpp
    src/slot_loader.cpp)
add_library(adl::slot_target ALIAS adl_slot_target)

target_include_directories(adl_slot_target PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(adl_slot_target PUBLIC cxx_std_23)
target_link_libraries(adl_slot_target
    PUBLIC
        adl::arinc615a_target
        adl::arinc615a_runner
        adl::platform
    PRIVATE
        $<BUILD_LOCAL_INTERFACE:adl::warnings>
        $<BUILD_LOCAL_INTERFACE:adl::sanitizers>
        $<BUILD_LOCAL_INTERFACE:adl::coverage>)

if(ADL_ENABLE_FUZZING)
    add_subdirectory(fuzz)
endif()
