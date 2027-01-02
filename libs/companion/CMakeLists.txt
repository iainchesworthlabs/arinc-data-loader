# SPDX-License-Identifier: GPL-3.0-or-later
# The companion seam without Qt (docs/plan/companion-seam.md): the check of a companion's folder, the search of the
# roots, the command lines of the roles, and the starting of a companion's program with the reading of its output
# and its exit code.
#
#   folder    the manifest and its signature by adl::licence, every listed file through the platform's FileSystem
#   keylist   the list of the keys that sign companions: where a window finds it, which list it uses, and the highest
#             serial it has seen (adl/licence/companion_keys.hpp)
#   search    the two roots, the sixteen folders, shadowing by id
#   runner    the checks at a start, `<tool> --version`, the program through adl::platform::Processes, its lines
#             (lines.hpp), its events and the contract they keep (events.hpp), asking it to stop
#
# No Qt and no operating system call of its own: files and programs are reached through adl::platform, so the fake
# platform tries every case. This is the part of the work that is this product's, and it is under the GPL alone, as
# libs/licence_platform is; the part over bytes is in libs/licence, which is offered under the BSD 2-Clause licence
# as well (docs/licensing.md).
#
# Not part of the installed adl package: nothing outside this repository builds on it.

# The system a manifest has to name to be for this build: the platform's name and the processor, written as the
# Pro package's VERSION.json writes them (windows-x64, linux-x64, macos-arm64).
string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" _adl_companion_processor)
if(_adl_companion_processor MATCHES "^(amd64|x86_64|x64)$")
    set(_adl_companion_processor "x64")
elseif(_adl_companion_processor MATCHES "^(arm64|aarch64)$")
    set(_adl_companion_processor "arm64")
endif()
# The platform names itself (ADL_PLATFORM, declared by cmake/Platform.cmake) and the processor is the build's. A build for
# a system that no Pro package is made for gets a name that no manifest has.
set(ADL_COMPANION_SYSTEM "${ADL_PLATFORM}-${_adl_companion_processor}")
unset(_adl_companion_processor)
configure_file(system.hpp.in "${CMAKE_CURRENT_BINARY_DIR}/include/adl/companion/system.hpp" @ONLY)

add_library(adl_companion STATIC
    src/commands.cpp
    src/events.cpp
    src/folder.cpp
    src/keylist.cpp
    src/lines.cpp
    src/runner.cpp
    src/search.cpp
    src/summary.cpp)
add_library(adl::companion ALIAS adl_companion)

target_include_directories(adl_companion PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>")
target_compile_features(adl_companion PUBLIC cxx_std_23)
target_link_libraries(adl_companion
    PUBLIC
        adl::licence
        adl::licence_platform
        adl::platform
    PRIVATE
        $<BUILD_LOCAL_INTERFACE:adl::warnings>
        $<BUILD_LOCAL_INTERFACE:adl::sanitizers>
        $<BUILD_LOCAL_INTERFACE:adl::coverage>)

# The libFuzzer harness for what this library parses, when fuzzing is on (cmake/Fuzzing.cmake).
if(ADL_ENABLE_FUZZING)
    add_subdirectory(fuzz)
endif()
