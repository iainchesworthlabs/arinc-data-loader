# SPDX-License-Identifier: GPL-3.0-or-later
# The loader program of an ESP32 board: an ARINC 615A target that puts an application image into
# the `factory` partition. It runs from the `ota_0` partition. README.md says how to build it, try
# it in the emulator and move it to a board.
cmake_minimum_required(VERSION 3.22)

list(APPEND EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/../../../esp-idf/adl")
set(COMPONENTS main)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(adl_loader)

# `idf.py flash` writes a project's image to the first application partition, which here is the
# application's. This project has a target of its own, and the usual one stops.
partition_table_get_partition_info(_loader_offset "--partition-type app --partition-subtype ota_0" "offset")
partition_table_get_partition_info(_boot_data_offset "--partition-type data --partition-subtype ota" "offset")
idf_component_get_property(_main_args esptool_py FLASH_ARGS)
idf_component_get_property(_sub_args esptool_py FLASH_SUB_ARGS)

# The boot data that selects ota_0: sequence number 1 and its check value.
set(_select_loader "${CMAKE_BINARY_DIR}/select_loader.bin")
idf_build_get_property(_python PYTHON)
execute_process(COMMAND "${_python}" "${CMAKE_CURRENT_LIST_DIR}/select_loader.py" "${_select_loader}"
    COMMAND_ERROR_IS_FATAL ANY)

idf_build_get_property(_bootloader_dir BUILD_DIR)
esptool_py_flash_target(loader-flash "${_main_args}" "${_sub_args}")
esptool_py_flash_target_image(loader-flash bootloader "${CONFIG_BOOTLOADER_OFFSET_IN_FLASH}"
    "${CMAKE_BINARY_DIR}/bootloader/bootloader.bin")
esptool_py_flash_target_image(loader-flash partition-table "${CONFIG_PARTITION_TABLE_OFFSET}"
    "${CMAKE_BINARY_DIR}/partition_table/partition-table.bin")
esptool_py_flash_target_image(loader-flash boot-data "${_boot_data_offset}" "${_select_loader}")
esptool_py_flash_target_image(loader-flash loader "${_loader_offset}" "${CMAKE_BINARY_DIR}/adl_loader.bin")
add_dependencies(loader-flash gen_project_binary bootloader partition-table)

add_custom_target(adl_no_flash
    COMMAND "${CMAKE_COMMAND}" -E echo "This would write the loader over the application. Use: idf.py loader-flash"
    COMMAND "${CMAKE_COMMAND}" -E false
    VERBATIM)
add_dependencies(flash adl_no_flash)
add_dependencies(app-flash adl_no_flash)
