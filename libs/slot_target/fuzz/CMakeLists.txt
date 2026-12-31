# SPDX-License-Identifier: GPL-3.0-or-later
# The libFuzzer harness for the start of an ESP-IDF image (docs/fuzzing.md). Built only with
# ADL_ENABLE_FUZZING (cmake/Fuzzing.cmake); it has a seed corpus and a directory of past crashes.
adl_add_fuzz_target(esp_image adl::slot_target)
