# Platform isolation

> **Principle.** The operating system is a CMake decision and not a source-code decision. Everything that is
> different between platforms is in `libs/platform/<name>/`, behind a header in `libs/platform/interfaces/`. The
> `platform.cmake` of each platform says which of those files CMake compiles and what they link against. Shared code
> (everything else) does not know which platforms there are. It has no `#ifdef`, no OS header and no run-time check of
> which OS the program runs on.

Adding a platform must have two edits: a new `libs/platform/<name>/` directory, and one branch in
the selector, `cmake/Platform.cmake`. Nothing in `libs/arinc665`, the application, the tests or
other CMake files must have the name of the platform.

This is a rule for each contributor. A check enforces the rule (see
[Enforcement](#enforcement)). If a contributor adds a new `#ifdef` in shared code, the
`platform.isolation` test fails.

## The layout

```text
libs/platform/
  interfaces/adl/platform/   what the program needs from a platform: one header each
    paths.hpp, arguments.hpp, host.hpp, files.hpp, memory.hpp, threads.hpp, time.hpp,
    network.hpp, ipc.hpp, process.hpp, error.hpp, owned.hpp, ring_ipc.hpp, unsupported_processes.hpp
  windows/ linux/ macos/     the platform's own files and its platform.cmake (Linux and macOS
                             take the rest of their implementations from posix/)
  qnx/                       QNX Neutrino, on the shared posix/ sources
  ghs508/ ghs178b/           Green Hills INTEGRITY 5.0.8 and INTEGRITY-178B (unbuilt)
  freertos/ zephyr/          experimental: built and tested on a simulator (docs/platform-abstraction.md)
  vxworks/                   a platform.cmake only, no code (the port is in the Enterprise examples)
  posix/                     the implementations the POSIX systems share
  ghs/                       the INTEGRITY-178B native helpers, and the standard-header shims (ghs/std/)
  detail/                    portable helpers every platform links
  fuzz/                      the libFuzzer harness for detail/command_line.hpp (docs/fuzzing.md)
  CMakeLists.txt             builds adl_platform from what the fragment names
tests/platform/              the fragment and selector checks, and test cases only one platform can run;
                             the programs that test freertos/ and zephyr/ (zephyr/, zephyr_smoke/, freertos/, rtos_support/)
tests/conformance/           the same checks against the real host and the fake
tests/fake/                  the fake platform
```

If two platforms use the same implementation, put the implementation in the `posix/` directory adjacent to them
(the INTEGRITY 5.0.8 port reuses it). Then let the `platform.cmake` of each platform name the file. `posix/` and `ghs/` are not platforms. A `platform.cmake` is not necessary for these two.

The POSIX systems are different in some places: a condition variable's clock, thread priorities, flushing a file to
disk and a thread's name. The code for these places is a set of functions. `posix/posix_os.hpp` declares the
functions, and each system defines them one time (`linux/os_linux.cpp`, `macos/os_macos.cpp`). So the shared code
has no `#ifdef`.

`detail/` holds code that has no operating system code in it. Each platform compiles this code. Use the directory
of a platform only when the implementations really are different.

## How CMake selects

`cmake/Platform.cmake` is the **only** CMake file that tests `WIN32`, `APPLE`, `UNIX`, `ANDROID`, `IOS`,
`EMSCRIPTEN` or `CMAKE_SYSTEM_NAME`. It turns `ANDROID`, `IOS` and `EMSCRIPTEN` into an error that says which
platforms are targets. It maps these names to a platform name, includes `libs/platform/<name>/platform.cmake`, and
then checks that the fragment fills in the full contract (`cmake/PlatformContract.cmake`). All other CMake files
read what the fragment declares.

**How the selector knows the target.** No setting is necessary for a desktop build. `WIN32`, `APPLE` and `UNIX` say which desktop
it is, and the selector recognises QNX from `CMAKE_SYSTEM_NAME`. An RTOS build is a cross build. CMake has no system
name for FreeRTOS, Zephyr (their toolchains say "Generic") or VxWorks. So you name the target with one cache
variable that only the selector reads:

```sh
cmake -DADL_TARGET_PLATFORM=freertos --toolchain <toolchain file> ...
```

If you set `ADL_TARGET_PLATFORM`, it has priority over detection. If the selector does not know the name, the result
is an error that lists the names that the selector knows. The remaining part of the build does not see the variable,
so the isolation check has nothing to find.

Then the selector reads `ADL_PLATFORM_STATUS` of the fragment. It refuses a platform that is only a design. It also
refuses a platform with the status `unbuilt`, unless you give `-DADL_ACCEPT_UNBUILT_PLATFORM=ON`.

A platform can have an image that a project of its own builds. An RTOS is such a platform (Zephyr's
`find_package(Zephyr)`, a FreeRTOS kernel port and `main`). The fragment of such a platform gives the place of the
image in `ADL_PLATFORM_PROJECT`, and the selector refuses the platform with that pointer. That project includes the
fragment of the platform itself for the source list. The fragment is the one place that names the sources of the
platform.

The contract:

| What | Declared as | Read by |
| --- | --- | --- |
| Source files compiled into `adl_platform` (relative to `libs/platform`) | `ADL_PLATFORM_SOURCES` | `libs/platform/CMakeLists.txt` |
| System libraries that `adl_platform` links | `ADL_PLATFORM_LINK_LIBRARIES` | `libs/platform/CMakeLists.txt` |
| Compile definitions, for `adl_platform` only (Windows: `WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE _WIN32_WINNT=0x0A00`) | `ADL_PLATFORM_COMPILE_DEFINITIONS` | `libs/platform/CMakeLists.txt` |
| The name in the version block (`Windows`, `Linux`, `macOS`) | `ADL_PLATFORM_DISPLAY_NAME` | The configure summary, the applications' version block (`cmake/AdlUi.cmake`) |
| If this is a desktop (there are installers, Qt applications and notices) | `ADL_PLATFORM_DESKTOP` | `CMakeLists.txt`, which looks for Qt and builds the applications by default only on a desktop. The contract checks it |
| For a desktop only: the notice fragments that the platform adds. Also one sentence on where the programs get Qt, and the strings that the generated notices must contain | `ADL_PLATFORM_NOTICE_FRAGMENTS`, `ADL_PLATFORM_NOTICE_QT_DEPLOYMENT`, `ADL_PLATFORM_NOTICE_EXPECTED` | `cmake/AdlUi.cmake`, `tests/system/check_notices.cmake` |
| Optional: a vendor package that the platform uses, if it was found, its name and a hint | `ADL_PLATFORM_PACKAGE_FOUND`, `ADL_PLATFORM_PACKAGE_NAME`, `ADL_PLATFORM_PACKAGE_HINT` | `cmake/Platform.cmake`, which fails the configure by name when the package is missing (the INTEGRITY platforms) |
| The status of the platform. `supported`: there is code to build and CI runs it. `experimental`: CI runs it on a simulator only. `unbuilt`: there is code, and CI does not build it. `design-only`: there is only a design | `ADL_PLATFORM_STATUS` | `cmake/Platform.cmake`, which refuses a build for `design-only`, and for `unbuilt` unless `ADL_ACCEPT_UNBUILT_PLATFORM` is on |
| Optional: where the platform's image is built, for a platform that the top-level project does not build | `ADL_PLATFORM_PROJECT` | `cmake/Platform.cmake`, which refuses to configure and says where to go |
| Where an installed Qt is | `ADL_PLATFORM_QT_SEARCH_ROOTS`, `ADL_PLATFORM_QT_ARCH_DIRS` | `cmake/FindQt6.cmake` |
| For a desktop only: where the programs and the documents go, and which CPack generators make the runtime and the development package. Also the hooks that install a program and configure packaging | `ADL_PLATFORM_INSTALL_BINDIR`, `ADL_PLATFORM_INSTALL_DOCDIR`, `ADL_PLATFORM_PACKAGE_RUNTIME_GENERATORS`, `ADL_PLATFORM_PACKAGE_DEVELOPMENT_GENERATORS`, `adl_platform_install_app(<target> <qml_dir>)`, `adl_platform_configure_packaging()` | `cmake/AdlInstall.cmake` and `cmake/AdlPackage.cmake`. `cmake/PlatformContract.cmake` checks them |
| The icon, the description and the version that the system shows for a program's file (desktop only) | `adl_platform_identify_program(<target> <icon> <description>)` | The `CMakeLists.txt` of each program that ships |
| What makes a Qt application a program of this desktop (no console window on Windows, a bundle on macOS) | `adl_platform_configure_app(<target>)` | `apps/app`, `apps/media_gen` and `apps/mock_target` `CMakeLists.txt` |
| Qt's runtime adjacent to a program, and also the QML modules in `<qml_dir>` (`windeployqt` on Windows) | `adl_platform_deploy_qt_runtime(<target> <qml_dir>)` | the same three, and the `CMakeLists.txt` of `apps/app/tests`, `apps/media_gen/tests`, `apps/mock_target/tests` and `tests/ui` |

The header comment of `cmake/Platform.cmake` has the full contract. If a fragment does not include part of the
contract, the configure fails and gives the name of the missing part. The error does not occur in a different
file. Each platform defines each hook, as a no-op where there is nothing to do.

Compiler options (`/W4` against `-Wall`, sanitizer flags) are a different subject. They stay in
`cmake/CompilerWarnings.cmake`, `Sanitizers.cmake` and `Coverage.cmake`. CMake selects them by the compiler, not by
the operating system.

## Adding a platform

1. Make `libs/platform/<name>/`. Put in it one implementation of each interface (`paths_<name>.cpp` and the files
   named in [platform abstraction](platform-abstraction.md)). If the implementation is the same as the
   implementation in `posix/`, use the `posix/` file. Add a `platform.cmake` that fills in the contract.

   Set `ADL_PLATFORM_STATUS` to `unbuilt` until CI builds the platform and runs the platform suite. Then set it to
   `experimental` if CI runs the suite on a simulator, or to `supported` if CI runs it on the target. Copy the
   `platform.cmake` of the most equivalent platform and change what is different.
2. Add a branch for the platform in `cmake/Platform.cmake`. If the platform is a cross build, also add its name to
   the selections of `ADL_TARGET_PLATFORM`.
3. If the platform has a test case that only this platform can run, add `tests/platform/<name>/` for it. This step is
   optional. `freertos`, `zephyr` and `zephyr_smoke` are examples. The other checks in `tests/platform/` are CMake
   scripts that apply to each platform.

That is the source tree. Three things that are not in the source tree continue to have platform names, because their formats
cannot read a CMake variable:

- the configure, build and test presets in `CMakePresets.json` (names, the `hostSystemName` condition and the vcpkg
  triplet)
- each `platform` expression in `vcpkg.json` (there are none at this time)
- the legs of the CI workflows

Add the platform to these things in the same way as for a new build target.

These tests check the new platform:

- The `platform.isolation` test reports a source file in the new directory that no `platform.cmake` names.
- The `platform.fragments` test reports a fragment that does not obey the contract.
- The `platform.selector` test configures the project for the platforms that have no code. It checks that the
  selector understands an explicit target and refuses the targets that it must refuse.

## What to do instead of an `#ifdef`

Ask this question: can a source file for each platform, or a value that CMake passes in, do this?
The tree has these cases:

| Need | Done as |
| --- | --- |
| `<windows.h>` without the `min`/`max` macros, and with the wide-character API | The Windows `platform.cmake` has `WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE` (and `_WIN32_WINNT`), and CMake passes them to `adl_platform`. No source file defines them |
| The path of the running executable | `interfaces/adl/platform/paths.hpp`, with `windows/paths_windows.cpp`, `linux/paths_linux.cpp` and `macos/paths_macos.cpp` |
| The computer's name, the folder for a user's data, the folder for an administrator's files | The same `paths.hpp` and `paths_<name>.cpp` files. Windows requests its known folders. Linux and macOS share `posix/locations_posix.cpp` (the host name and the home directory). They apply the rules in `detail/data_locations.hpp`, which read no environment and are tested on each host |
| The arguments of a command-line program as UTF-8, and a path made from UTF-8 text. On Windows, `main` gets the arguments in the system's code page, which loses a character that it has no letter for | `interfaces/adl/platform/arguments.hpp` (`arguments`, `path_from_utf8`). Windows reads the wide command line in `windows/arguments_windows.cpp`. All other platforms name `detail/arguments_passthrough.cpp`, which returns `argv` as it is. `detail/command_line.hpp` has the split of a command line and the conversions between UTF-8 and UTF-16. It reads no system state and is tested on each host. A program's `main` gets its arguments from `arguments` ([architecture](architecture.md#command-line-programs)) |
| Sockets, files, threads, a clock, memory, queues, other programs | The interfaces in `interfaces/adl/platform/`, one implementation for each platform ([platform abstraction](platform-abstraction.md)) |
| `MSG_NOSIGNAL` on one system, a different condition-variable wait on a different one | A function in `posix/posix_os.hpp`, defined one time for each system in `linux/os_linux.cpp` or `macos/os_macos.cpp` |
| An RTOS target that CMake has no name for | `-DADL_TARGET_PLATFORM=<name>`, read only by `cmake/Platform.cmake` |
| A program with no console window on Windows, a bundle on macOS | The `adl_platform_configure_app` hook in each fragment |
| Where to find Qt on each system | `ADL_PLATFORM_QT_SEARCH_ROOTS` in each fragment, read by `cmake/FindQt6.cmake` |
| Copying Qt's DLLs adjacent to the program on Windows | The `adl_platform_deploy_qt_runtime` hook. Linux and macOS define it as a no-op |

## Rules

**Do**

- Declare what the program must have from the OS in `libs/platform/interfaces/`,
  in `namespace adl::platform`, with a comment saying that there is one
  definition for each platform.
- Implement the interface one time for each platform. List each file in the `platform.cmake` of each platform
  that compiles the file.
- Put defines and link libraries that are different for each operating system in the fragment. Do not put them in a shared
  `CMakeLists.txt`.
- If a constant is the only difference, pass the value in with `target_compile_definitions`. You can also generate
  it into a header with `configure_file`.

**Do not**

- Add `#if`, `#ifdef`, `#ifndef`, `#elif`, `#else` or `#endif` anywhere in first-party
  C++ (`libs/`, `apps/`, `tests/`, `tools/`), platform directories included. CMake
  selects the platform directories.
- Add `#define` or `#undef` in that code. Use `constexpr`, an inline function or a template. A value that the build
  gives to the program comes as a compile definition or a generated header. You can use `#include` and
  `#pragma once`.
- Include an OS header (`<windows.h>`, `<unistd.h>`, `<sys/...>`, the Apple
  frameworks, `<mach-o/dyld.h>`, `<emscripten.h>`) in a file that is not in `libs/platform/` or
  `tests/platform/`.
- Read `argv` in the `main` of a command-line program. Get the arguments from `adl::platform::arguments`.
- Construct a `std::filesystem::path` from the `std::string` of an argument. As an alternative, make the path with
  `adl::platform::path_from_utf8` ([architecture](architecture.md#command-line-programs) says why).
- Ask the OS at run time which OS it is (`QSysInfo`, `QOperatingSystemVersion`,
  `Q_OS_*`, `platformName()`, QML's `Qt.platform`) in code that is not in the platform section.
- Test `WIN32`, `APPLE`, `UNIX`, `LINUX`, `ANDROID`, `IOS`, `EMSCRIPTEN`,
  `CMAKE_SYSTEM_NAME` or `$<PLATFORM_ID:...>` in a CMake file other than
  `cmake/Platform.cmake` and the platform fragments.

## Enforcement

The project registers `tools/checks/check_platform_isolation.ps1` as the `platform.isolation` test when it finds
`pwsh`. CI also runs it as a job of its own, so a violation shows also when the build of a platform fails. The
check fails, with a `file:line` for each finding, on:

1. a preprocessor conditional in first-party C++ (`libs/`, `apps/`, `tests/`, `tools/`). The rule is broader than
   "no OS macros" on purpose: an `#if 0` or a feature `#ifdef` also counts. The platform directories are not exempt.
2. an OS header, or an API that asks about the OS, in a file that is not in `libs/platform/` or `tests/platform/`. Examples of
   such an API are `QSysInfo`, `Q_OS_*`, `platformName()` and `Qt.platform`. The check scans QML and JavaScript
   files for the APIs too. The conformance tests and the fake use only the platform interfaces and the standard
   library. So they are not in the exemption, and they pass the check in the same way as all shared code.
3. a platform directory without a `platform.cmake`. Also a translation unit in a platform directory that no
   `platform.cmake` names not in a comment. A translation unit is a `.cpp`, `.cc`, `.cxx` or `.mm` file. `detail/`,
   `interfaces/`, `posix/`, `ghs/` and `fuzz/` are not platforms, and a `platform.cmake` is not necessary for them. Some fragment
   must name the translation units in `posix/` and `ghs/`. The check does not look for the translation units in
   `detail/`, `interfaces/` and `fuzz/` in the fragments.
4. a test of the operating system in a CMake file other than `cmake/Platform.cmake` and the platform fragments. The
   toolchain files in `cmake/toolchains/` and each vcpkg triplet in `cmake/triplets/` are also exempt. There are no
   triplets. The tests are `WIN32`, `APPLE`, `UNIX`, `LINUX`, `ANDROID`, `IOS`, `MINGW`, `CYGWIN`, `EMSCRIPTEN`,
   `CMAKE_SYSTEM_NAME` and `$<PLATFORM_ID:...>`.
5. a `#define` or `#undef` in first-party C++.

Run it from the repository root:

```sh
pwsh ./tools/checks/check_platform_isolation.ps1
```

It exits 0 when it finds no violation, 1 when it finds violations, and 2 when you start it where there is no
`libs/platform/`. It also prints each finding as a GitHub Actions annotation, so on a pull request the finding shows
on the line.

The check scans `libs`, `apps`, `tests`, `tools` and `cmake`, and the top-level `CMakeLists.txt`. It asks git which
files count. So it skips build output and anything that git ignores, but it continues to check a new file that is
not committed. If there is no git work tree, it scans everything and says how many files it skipped. It does not scan
`cmake/icl/`, because the files in it come from icl-common-infra.

The check is a pattern scan, not a parser. It cannot tell that a call that looks portable behaves differently on two
systems. It does not find compiler tests in CMake (`if(MSVC)`, `CXX_COMPILER_ID`), because they are a different
matter. Review enforces the rule as much as the check does.

The check looks at the files of this repository, and so does the count of preprocessor conditionals and definitions in
`tools/preprocessor-baseline.json`. A build can get a platform from a directory not in the repository
(`ADL_PLATFORM_DIR`). The check and the count do not include such a platform, and the rules above do not apply to it.
[Platform abstraction](platform-abstraction.md#what-is-checked-and-what-is-not) says what the checks cover for it and
what they do not cover.

The CMake side has its own check: the `platform.fragments` test (`tests/platform/check_fragments.cmake`). A build
includes only the `platform.cmake` of the platform that it targets. So without this test, each of the other fragments
runs only on its own machine. The test includes each fragment that it finds, each in a process of its own. It holds
each fragment to the contract:

- each variable and hook has a definition
- each file that the fragment compiles is there
- the selector has a branch for the fragment, and each branch in the selector has a fragment

The test runs wherever the tests run. So a typo in the macOS fragment fails a Windows build in seconds. The failure
does not wait for a subsequent macOS build.
