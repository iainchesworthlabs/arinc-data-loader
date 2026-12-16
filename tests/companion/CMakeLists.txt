# SPDX-License-Identifier: GPL-3.0-or-later
# The tests of the companion manifest and of the check of a companion's folder (docs/plan/companion-seam.md,
# section 5): the manifest reader, the payload of companion.sig and the order of the checks over bytes (unit), and
# the folder through the platform's file system, in memory and on this computer (integration). They sign with the
# published test key `test-companion` of RFC 8032 (test vector 2) and nothing else: no real key exists in this
# repository.

add_executable(adl_companion_unit_tests companion_test.cpp)

target_include_directories(adl_companion_unit_tests PRIVATE
    "${PROJECT_SOURCE_DIR}/tests/licence"
    "${PROJECT_SOURCE_DIR}/tests/golden")

target_link_libraries(adl_companion_unit_tests
    PRIVATE
        adl::licence_test_keys
        adl::warnings
        adl::sanitizers
        adl::coverage
        Catch2::Catch2WithMain)

adl_deploy_sanitizer_runtime(adl_companion_unit_tests)

catch_discover_tests(adl_companion_unit_tests PROPERTIES LABELS "unit")

add_executable(adl_companion_integration_tests folder_test.cpp)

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

catch_discover_tests(adl_companion_integration_tests PROPERTIES LABELS "integration")
