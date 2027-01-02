# SPDX-License-Identifier: GPL-3.0-or-later
# The program that the platform's process tests start (main.cpp): it writes to both streams, ends with a chosen
# code, waits until it is asked to stop and handles or ignores the request. Tests only: it is not installed, and
# tools/release/check_package_contents.py fails a package that holds it.
add_executable(adl_process_child main.cpp)
target_include_directories(adl_process_child PRIVATE "${PROJECT_SOURCE_DIR}/tests/support")
# adl::licence_platform reads the environment as the product does (UTF-8 on every system).
target_link_libraries(adl_process_child
    PRIVATE
        adl::licence_platform
        adl::platform
        adl::warnings
        adl::sanitizers
        adl::coverage)
adl_deploy_sanitizer_runtime(adl_process_child)

# The caller that has no console, which is what a window is on Windows: the program starts a copy of itself, asks it
# to stop, and says how it ended (test_no_console.py starts it detached from any console, and with a console of its
# own that has no window).
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
    add_test(NAME platform.process.no_console
        COMMAND "${Python3_EXECUTABLE}" -X utf8 -I "${CMAKE_CURRENT_SOURCE_DIR}/test_no_console.py"
            "$<TARGET_FILE:adl_process_child>")
    set_tests_properties(platform.process.no_console PROPERTIES LABELS "integration" TIMEOUT 120)
endif()
