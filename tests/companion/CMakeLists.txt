# SPDX-License-Identifier: GPL-3.0-or-later
# The tests of the companion manifest and of the check of a companion's folder (docs/plan/companion-seam.md,
# section 5): the manifest reader, the payload of companion.sig and the order of the checks over bytes (unit), and
# the folder through the platform's file system, in memory and on this computer (integration). The list of the keys
# that sign companions (companion_keys_test.cpp over bytes, key_list_test.cpp for finding and choosing a list) is the
# same. They sign with the published test keys `test-companion` and `test-companion-root` of RFC 8032 (test vectors 2
# and 3) and nothing else: no real key exists in this repository.

add_executable(adl_companion_unit_tests
    commands_test.cpp
    companion_keys_test.cpp
    companion_test.cpp
    events_test.cpp
    fuzz_seeds_test.cpp
    lines_test.cpp)

target_include_directories(adl_companion_unit_tests PRIVATE
    "${PROJECT_SOURCE_DIR}/tests/licence"
    "${PROJECT_SOURCE_DIR}/tests/golden"
    "${PROJECT_SOURCE_DIR}/libs/companion/fuzz")
# Where the seeds of the events harness are, which the tests replay.
target_compile_definitions(adl_companion_unit_tests PRIVATE
    ADL_COMPANION_FUZZ_DIR="${PROJECT_SOURCE_DIR}/libs/companion/fuzz")

target_link_libraries(adl_companion_unit_tests
    PRIVATE
        adl::companion
        adl::licence_test_keys
        adl::warnings
        adl::sanitizers
        adl::coverage
        Catch2::Catch2WithMain)

adl_deploy_sanitizer_runtime(adl_companion_unit_tests)

# A test that does not end fails after 30 seconds (the unit tests start no program).
catch_discover_tests(adl_companion_unit_tests PROPERTIES LABELS "unit" TIMEOUT 30)

# The test program that stands in for a Pro tool, for the runner's tests on the real host. Tests only: it has no
# install rule.
add_executable(adl_fake_companion fake_companion/main.cpp)
target_link_libraries(adl_fake_companion
    PRIVATE
        adl::licence_platform
        adl::platform
        adl::warnings
        adl::sanitizers
        adl::coverage)
adl_deploy_sanitizer_runtime(adl_fake_companion)

add_executable(adl_companion_integration_tests
    folder_test.cpp
    key_list_test.cpp
    runner_fake_test.cpp
    runner_real_test.cpp
    search_test.cpp)
add_dependencies(adl_companion_integration_tests adl_fake_companion)
target_compile_definitions(adl_companion_integration_tests PRIVATE
    ADL_FAKE_COMPANION_PROGRAM="$<TARGET_FILE:adl_fake_companion>")

target_include_directories(adl_companion_integration_tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${PROJECT_SOURCE_DIR}/tests/licence"
    "${PROJECT_SOURCE_DIR}/tests/golden"
    "${PROJECT_SOURCE_DIR}/tests/support")

target_link_libraries(adl_companion_integration_tests
    PRIVATE
        adl_fake_platform
        adl::companion
        adl::licence_test_keys
        adl::platform
        adl::warnings
        adl::sanitizers
        adl::coverage
        Catch2::Catch2WithMain)

adl_deploy_sanitizer_runtime(adl_companion_integration_tests)

# The tests of the runner on the real host start programs: one that does not end fails after a minute (the test itself
# ends a call that lasts 40 seconds), and never holds a run for an hour.
catch_discover_tests(adl_companion_integration_tests PROPERTIES LABELS "integration" TIMEOUT 60)
