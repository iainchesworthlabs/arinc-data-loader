# SPDX-License-Identifier: GPL-3.0-or-later
# The check of a companion's folder (docs/plan/companion-seam.md, section 5.3): the two files are read through the
# platform's FileSystem, the signature and the manifest are checked by adl::licence (companion.hpp), and every
# listed file is compared with its size and SHA-512 while the folder is walked for a file the list does not hold.
# No Qt and no operating system call of its own: every file is reached through adl::platform::FileSystem, so the
# fake file system tries every case. This is the part of the work that is this product's, and it is under the GPL
# alone, as libs/licence_platform is; the part over bytes is in libs/licence, which is offered under the BSD
# 2-Clause licence as well (docs/licensing.md).
#
# Not part of the installed adl package: nothing outside this repository builds on it.

add_library(adl_companion STATIC src/folder.cpp)
add_library(adl::companion ALIAS adl_companion)

target_include_directories(adl_companion PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
target_compile_features(adl_companion PUBLIC cxx_std_23)
target_link_libraries(adl_companion
    PUBLIC
        adl::licence
        adl::platform
    PRIVATE
        $<BUILD_LOCAL_INTERFACE:adl::warnings>
        $<BUILD_LOCAL_INTERFACE:adl::sanitizers>
        $<BUILD_LOCAL_INTERFACE:adl::coverage>)
