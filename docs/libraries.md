# How to use the libraries

*For a programmer who wants to use the ARINC 665 or ARINC 615A code in a program of their own. For persons
who only run the programs, see the [user's guide](user-guide/index.md).*

Each release has a **development package** adjacent to the programs. The package contains the headers, the static
libraries and a CMake package called `adl`. It contains the libraries that do not use Qt. A program that uses them
includes no header of the operating system:

| Target | What it is |
| --- | --- |
| `adl::arinc665` | ARINC 665 media sets, loads, batch files and check values |
| `adl::arinc615a` | The ARINC 615A codec and the data loader's state machines (no sockets, no threads) |
| `adl::arinc615a_target` | The target's side of ARINC 615A: the equipment that is loaded ([the target](arinc615a-target.md)) |
| `adl::arinc615a_runner` | The runner. It drives those state machines, and the target's, through the sockets of `adl::platform`. It also has a file source and a file sink for a directory |
| `adl::media_tree` | A media set as a directory tree on disk |
| `adl::loader_core` | What the loader does other than its window. It reads a media set on disk and checks it into a report. It also has the index of its files, the folder that a download goes into and a target's address. It makes one operation and runs it against a target. It has the record of an operation, with the recorder that fills it and the writer of the [file that holds it](file-reference.md#the-operation-record) |
| `adl::platform` | The platform interfaces (files, memory, threads, clock, UDP sockets, queues) and this host's implementation of them |

The package of release 1.0.0-alpha.1 does not have `adl::arinc615a_target`. The package of release 1.0.0-alpha.2 and newer has it.

[Releasing](releasing.md#the-development-package) lists what is not in the package, and why. The pages that
describe the design are [Architecture](architecture.md), [Platform abstraction](platform-abstraction.md),
[ARINC 665 coverage](arinc665-coverage.md) and [ARINC 615A engine](arinc615a-engine.md).

## Use it from CMake

The package is a zip (Windows) or a tar.gz (Linux, macOS) with the name
`arinc-data-loader-dev-<version>-<system>-<arch>`. It unpacks into a directory with the name
`arinc-data-loader-<version>-<system>-<arch>`. Give this directory to CMake:

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/arinc-data-loader-1.0.0-rc.2-linux-x86_64
```

```cmake
cmake_minimum_required(VERSION 3.28)
project(my_tool LANGUAGES CXX)

find_package(adl 1.0 REQUIRED)

add_executable(my_tool main.cpp)
target_compile_features(my_tool PRIVATE cxx_std_23)
target_link_libraries(my_tool PRIVATE adl::media_tree)    # brings adl::arinc665 with it
```

- The libraries are **static**, so the program uses no files from the package when it runs. The package does not use Qt.
- The code is C++23. It uses `std::expected` and `std::span`, so the compiler and its standard library must have
  them. [Building](building.md#requirements) lists the compilers that CI uses.
- **The interfaces are not stable at this time.** The version file of the package accepts the same minor version only.
  For example, `find_package(adl 1.0 ...)` finds 1.0.x and not 1.1.
- CI installs the development package into an empty folder and builds a program against it
  (`tests/packaging/consumer`, the test `system.install_consumer`). If a header or a library is missing from the
  package, the release fails.

## Example: check a media set folder

This program reads a media set from disk and prints what the library finds. It reads the media set in the same
way that the loader does when it checks one. The program is `tests/packaging/consumer/check_media_set.cpp`. CI
builds it against the installed package.

```cpp
#include <iostream>

#include "adl/arinc665/media_set.hpp"
#include "adl/media_tree/media_tree.hpp"

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "usage: check_media_set <folder that holds member_001, member_002, ...>\n";
        return 2;
    }

    // The members of the set, as they are on disk.
    const auto members = adl::media_tree::read_media_set_tree(argv[1]);
    if (!members) {
        std::cerr << "cannot read " << members.error().path.string() << ": "
                  << to_string(members.error().error) << '\n';
        return 1;
    }

    // The set the members describe: its loads and batches, and where it departs from the standard.
    const auto set = adl::arinc665::read_media_set(*members);
    if (!set) {
        std::cerr << "not a media set: " << to_string(set.error()) << '\n';
        return 1;
    }

    std::cout << members->size() << " member(s), " << set->loads.size() << " load(s), "
              << set->batches.size() << " batch(es)\n";
    for (const adl::arinc665::Finding& finding : set->findings) {
        std::cout << "  " << finding.clause << ": " << finding.message << '\n';
    }
    return 0;
}
```

The program shows two things:

- **Failure is a value.** Each call that can fail returns a `std::expected`. Nothing in the libraries throws.
  A *finding* is not a failure. The library continues to read a set that departs from what the standard
  recommends (a part number format, a file name). Each departure is a `Finding` that names the clause.
- **Reading is in two steps.** `adl::media_tree` reads the members from disk and does no ARINC 665 parsing.
  `adl::arinc665::read_media_set` parses and checks them and does no file input. A program that gets the members
  differently can use the second step alone. The split makes this possible.

To make a media set, use `adl::arinc665::build_media_set`. It accepts a description of the loads and returns the
members. Then use `adl::media_tree::write_media_set_tree`, which writes the members to a folder.
`apps/write_payloads/main.cpp` does the two and then reads the folder back. It is the shortest complete program of
that type in the repository.

## The ARINC 615A part

The codec and the engine are **sans-I/O**. They hold no socket, thread, clock or file system, and they work on
bytes. The program gives the engine the time and the bytes that arrived. The engine returns the bytes to send.

To run a full operation over UDP, a program uses `adl::arinc615a_runner`. The runner opens the sockets and drives
the engine through `adl::platform`. `adl::platform::make_host()` gives this machine's implementation. A program
for a different system, or a test, can drive the engine itself with no network. [ARINC 615A
engine](arinc615a-engine.md) describes the interfaces, the memory that the engine uses and the selections that
the project made where the standard is unclear.

`adl::arinc615a_target` is the other end of the link. It answers a data loader and checks each load as it arrives.
[The ARINC 615A target](arinc615a-target.md) says how to put it in your equipment.

The project checked the code against [one other implementation](status.md#checked-against-another-implementation) of
the standards, and against no real equipment.
[The user's guide](user-guide/files-and-limits.md#what-has-not-been-checked) says what the project checked and how.

## Zephyr and FreeRTOS

The development package is for the three desktops. It does not build the experimental Zephyr and FreeRTOS ports.
Projects of their own build them. [Building](building.md#zephyr-and-freertos) says how.

The folders `examples/zephyr` and `examples/freertos` each hold a complete ARINC 615A target that you can start from.
For an ESP32, `examples/esp-idf` holds a loader and an application ([an ESP32 board as a target](esp32.md)).
