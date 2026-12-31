# SPDX-License-Identifier: GPL-3.0-or-later
# The Ethernet controller is a source file of its own for each chip.
set(_ethernet_esp32s3 ethernet_open_eth.cpp)
set(_ethernet_esp32p4 ethernet_esp32p4.cpp)
idf_build_get_property(_chip IDF_TARGET)
if(NOT DEFINED _ethernet_${_chip})
    message(FATAL_ERROR "examples/esp-idf/loader has no Ethernet for ${_chip}: add a file like ethernet_esp32p4.cpp.")
endif()

idf_component_register(
    SRCS main.cpp example_board.cpp ethernet.cpp ${_ethernet_${_chip}}
    REQUIRES adl esp_eth esp_event esp_netif esp_partition nvs_flash)
