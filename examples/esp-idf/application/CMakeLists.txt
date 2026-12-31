# SPDX-License-Identifier: GPL-3.0-or-later
# An application to load, in place of a real one: it says that it runs. It has the loader's
# partition table, which is the board's.
cmake_minimum_required(VERSION 3.22)

set(COMPONENTS main)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(adl_example_application)
