# SPDX-License-Identifier: GPL-3.0-or-later
# ARINC Data Loader as an ESP-IDF component: a 615A target that loads one application image into
# one flash partition. A project adds it with
#
#   list(APPEND EXTRA_COMPONENT_DIRS "<this repository>/esp-idf/adl")
#
# before it includes project.cmake; docs/esp32.md has the details. The component is the ImageSlot
# for ESP-IDF's partitions (src/ota_slot.cpp) and builds the libraries it needs from libs/, with
# ESP-IDF's compiler and flags.
#
# STATUS: experimental. Built for the ESP32-S3 and the ESP32-P4, and run on an emulated ESP32-S3
# (tools/ci/esp32_target.sh). What was done on a board: docs/esp32.md.

idf_component_register(
    SRCS src/host.cpp src/ota_slot.cpp
    INCLUDE_DIRS include
    REQUIRES esp_partition freertos lwip
    PRIV_REQUIRES app_update bootloader_support esp_hw_support)

get_filename_component(_adl_root "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
list(PREPEND CMAKE_MODULE_PATH "${_adl_root}/cmake")
include(CompilerWarnings)
include(Sanitizers)
include(Coverage)
include(Tracy)

# ---- the platform layer: FreeRTOS and lwIP, with no file system ----------------------------------
set(ADL_PLATFORM freertos)
set(ADL_FREERTOS_FILES none)
include("${_adl_root}/libs/platform/freertos/platform.cmake")
include(PlatformContract)
adl_platform_check_contract("${_adl_root}/libs/platform/freertos/platform.cmake" "${_adl_root}/libs/platform")
add_subdirectory("${_adl_root}/libs/platform" adl_platforms)
target_link_libraries(adl_platform PRIVATE idf::freertos idf::lwip)
# The platform layer includes <FreeRTOS.h>, as the kernel's own examples do; ESP-IDF's components
# include <freertos/FreeRTOS.h>.
idf_component_get_property(_freertos_dir freertos COMPONENT_DIR)
target_include_directories(adl_platform PRIVATE "${_freertos_dir}/FreeRTOS-Kernel/include/freertos")

# ---- the libraries -------------------------------------------------------------------------------
foreach(_library IN ITEMS arinc665 arinc615a arinc615a_target arinc615a_runner slot_target)
    add_subdirectory("${_adl_root}/libs/${_library}" adl_${_library})
endforeach()
target_link_libraries(${COMPONENT_LIB} PUBLIC adl::slot_target adl::platform PRIVATE adl::warnings)
target_include_directories(${COMPONENT_LIB} PRIVATE "${_adl_root}/libs/platform") # freertos/environment.hpp

# Warnings stop the build only where CONFIG_ADL_WARNINGS_AS_ERRORS says so: this library is linked
# after adl::warnings, so its -Wno-error comes after that one's -Werror. ESP-IDF's own headers are
# not ours to fix, so the two libraries that include them never stop on a warning, and go without the
# two that those headers are full of.
add_library(adl_esp_idf_tolerant INTERFACE)
target_compile_options(adl_esp_idf_tolerant INTERFACE -Wno-error)
add_library(adl_esp_idf_headers INTERFACE)
target_compile_options(adl_esp_idf_headers INTERFACE -Wno-error -Wno-old-style-cast -Wno-pedantic)
target_link_libraries(adl_platform PRIVATE adl_esp_idf_headers)
target_link_libraries(${COMPONENT_LIB} PRIVATE adl_esp_idf_headers)
if(NOT CONFIG_ADL_WARNINGS_AS_ERRORS)
    foreach(_library IN ITEMS arinc665 arinc615a arinc615a_target arinc615a_runner slot_target)
        target_link_libraries(adl_${_library} PRIVATE adl_esp_idf_tolerant)
    endforeach()
endif()
