# SPDX-License-Identifier: GPL-3.0-or-later
# The libFuzzer harness for what a companion writes (docs/fuzzing.md). Built only with ADL_ENABLE_FUZZING
# (cmake/Fuzzing.cmake); it has a seed corpus and a directory of past crashes.
#
#   events  the line reader and the reader of a companion's --json lines, with the contract they keep
adl_add_fuzz_target(events adl::companion)
target_include_directories(adl_fuzz_events PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
