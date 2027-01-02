# SPDX-License-Identifier: GPL-3.0-or-later
# The third-party components of the FreeRTOS builds on the POSIX simulator port: the kernel,
# lwIP and littlefs, at the versions below, as the targets adl_freertos_kernel, adl_lwip and
# adl_littlefs. The test program (this directory) and the target example (examples/freertos)
# both include it, after config.cmake, which they may adjust first.
#
# They are C. The loader's own source is C++ only; these are third-party sources, fetched at
# these versions and hashes and built as they come. A source tree can be named instead of
# fetched, for a build without network access:
# -DFETCHCONTENT_SOURCE_DIR_FREERTOS_KERNEL=<dir> (and _LWIP, _LITTLEFS).
include(FetchContent)
FetchContent_Declare(freertos_kernel
    URL https://github.com/FreeRTOS/FreeRTOS-Kernel/archive/refs/tags/V11.2.0.tar.gz
    URL_HASH SHA256=e148d3a442ac7652c998e0a932c4cc2a3c6abff66a3a0a96a7678c0cd092d41c
    SOURCE_SUBDIR no-cmake-here
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_Declare(lwip
    URL https://github.com/lwip-tcpip/lwip/archive/refs/tags/STABLE-2_2_1_RELEASE.tar.gz
    URL_HASH SHA256=ce0b7461c0ad9602c376f0bf07c5eb7253b48c7bf66f011c6bf3e2a96731c539
    SOURCE_SUBDIR no-cmake-here
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_Declare(littlefs
    URL https://github.com/littlefs-project/littlefs/archive/refs/tags/v2.11.3.tar.gz
    URL_HASH SHA256=15521be8aaed133c453e7337714e029a9f62480ab41f59c4ba5d18297a076207
    SOURCE_SUBDIR no-cmake-here
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(freertos_kernel lwip littlefs)

set(_generated "${CMAKE_BINARY_DIR}/generated")
adl_generate_header("${_generated}/FreeRTOSConfig.h" "${ADL_FREERTOS_CONFIG_TEXT}")
adl_generate_header("${_generated}/lwipopts.h" "${ADL_LWIP_OPTIONS_TEXT}")
adl_generate_header("${_generated}/arch/cc.h" "${ADL_LWIP_CC_TEXT}")

# ---- FreeRTOS, with its POSIX simulator port and the malloc-backed heap ----------------------
set(_posix "${freertos_kernel_SOURCE_DIR}/portable/ThirdParty/GCC/Posix")
add_library(adl_freertos_kernel STATIC
    "${freertos_kernel_SOURCE_DIR}/tasks.c"
    "${freertos_kernel_SOURCE_DIR}/list.c"
    "${freertos_kernel_SOURCE_DIR}/queue.c"
    "${freertos_kernel_SOURCE_DIR}/event_groups.c"
    "${freertos_kernel_SOURCE_DIR}/stream_buffer.c"
    "${freertos_kernel_SOURCE_DIR}/timers.c"
    "${freertos_kernel_SOURCE_DIR}/portable/MemMang/heap_3.c"
    "${_posix}/port.c"
    "${_posix}/utils/wait_for_event.c")
target_include_directories(adl_freertos_kernel SYSTEM PUBLIC
    "${freertos_kernel_SOURCE_DIR}/include"
    "${_posix}"
    "${_posix}/utils"
    "${_generated}")
set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)
target_link_libraries(adl_freertos_kernel PUBLIC Threads::Threads)
target_compile_options(adl_freertos_kernel PRIVATE -w)

# ---- littlefs, thread-safe through the configuration's lock and unlock -----------------------
add_library(adl_littlefs STATIC
    "${littlefs_SOURCE_DIR}/lfs.c"
    "${littlefs_SOURCE_DIR}/lfs_util.c")
target_include_directories(adl_littlefs SYSTEM PUBLIC "${littlefs_SOURCE_DIR}")
target_compile_definitions(adl_littlefs PUBLIC LFS_THREADSAFE LFS_NO_DEBUG LFS_NO_WARN)
target_compile_options(adl_littlefs PRIVATE -w)

# ---- lwIP: the core, IPv4 and the sockets API; its system layer is sim/sys_arch_freertos.cpp, in the program ----
set(LWIP_DIR "${lwip_SOURCE_DIR}")
include("${lwip_SOURCE_DIR}/src/Filelists.cmake")
add_library(adl_lwip STATIC
    ${lwipcore_SRCS}
    ${lwipcore4_SRCS}
    ${lwipapi_SRCS}
    # Compiles to nothing unless the options ask for Ethernet (the target example does).
    "${lwip_SOURCE_DIR}/src/netif/ethernet.c")
target_include_directories(adl_lwip SYSTEM PUBLIC
    "${lwip_SOURCE_DIR}/src/include"
    "${CMAKE_CURRENT_LIST_DIR}/sim"
    "${_generated}")
target_link_libraries(adl_lwip PUBLIC adl_freertos_kernel)
target_compile_options(adl_lwip PRIVATE -w)
