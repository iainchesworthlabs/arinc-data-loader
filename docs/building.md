# Building

This page shows how to build ARINC Data Loader from source. The page [CI](ci.md) says what CI runs.

CI builds and tests Windows, Linux and macOS. By hand, the maintainer built and tested Windows with MSVC 19.51
(Visual Studio 2026) and Linux with GCC 15 in a container. Nobody tried macOS by hand.

## Requirements

| What | Version | Notes |
| --- | --- | --- |
| CMake | 4.0 or newer | It is necessary for the presets. CI uses 4.4.4 |
| Ninja | a recent version | The presets use the Ninja generator |
| A C++23 compiler | MSVC from Visual Studio 2022 17.x or Visual Studio 2026, GCC 14 or newer, or AppleClang 16 or newer | The code uses `std::expected` and `<span>`. The `linux-gcc-*` presets set the compiler to `g++`, so the build uses `g++`. If an older `g++` is on the path, configure with `-DCMAKE_CXX_COMPILER=<path to a newer g++>` |
| Git | a recent version | At configure time, CMake clones vcpkg from the fork |
| PowerShell 7 (`pwsh`) | 7.0 or newer | For the [platform-isolation check](platform-isolation.md#enforcement). Optional. Without it, CMake does not register the `platform.isolation` test |
| Python 3 | | The project's own CMake does not use Python. Python installs the pinned tools with `pip` (clang-format, clang-tidy, gcovr, MkDocs: the files in `.github/requirements`). When someone regenerates the golden payloads by hand, Python runs `tests/golden/make_golden.py` and `make_golden_615a.py` |
| clang-tidy | 23.1.4 | Only for the `linux-gcc-tidy` preset. The PyPI wheel pinned in `.github/requirements/static-analysis.txt` has this version ([nightly analysis](static-analysis.md)) |
| Network access | | The first configure step bootstraps vcpkg and builds Catch2 |
| Qt | 6.12 | Only for the applications (`-DADL_BUILD_APP=ON`). The prebuilt desktop kit, with the modules and system libraries that [Building the application](#building-the-application) lists |

The macOS presets set the vcpkg triplet `arm64-osx` and a deployment target of macOS 14.4. Because of this, they are
for Apple silicon. The presets do not cover an Intel Mac.

## Clone

```sh
git clone https://github.com/iainchesworthlabs/arinc-data-loader
cd arinc-data-loader
```

Dependencies come from vcpkg in manifest mode. The `builtin-baseline` of the manifest (`vcpkg.json`) names a commit of
the organisation's vcpkg fork (`iainchesworthlabs/vcpkg`). The tool vcpkg reads the ports of that commit from a checkout
that has the commit in its history. At configure time, `cmake/icl/IclVcpkgRoot.cmake` finds or makes that checkout. Because
of this, it is not necessary to install anything machine-wide. The file uses the first of these that applies:

1. `-DCMAKE_TOOLCHAIN_FILE=...` (or an IDE that sets it). CMake uses the file as it is.
2. `ADL_VCPKG_ROOT`, a vcpkg checkout that you manage. If the commit is not the baseline, CMake
   gives a warning. A baseline that is newer than the scripts that build it can fail.
3. `ADL_VCPKG_STORE`, or if it is not set, `ICL_VCPKG_STORE`: a shared store (below).
4. `VCPKG_ROOT`, which CI sets.

If you set none of them, a configure that uses vcpkg stops and lists these options. A libraries-only
build (`cmake --preset <name> -DADL_BUILD_APP=OFF`) does not use Qt. It must have vcpkg for Catch2,
unless you set `-DADL_BUILD_TESTS=OFF`.

## Sharing vcpkg between checkouts

Set a shared **store** one time for each machine, in your environment:

```sh
# Windows (new terminals and Visual Studio pick it up after a restart)
setx ICL_VCPKG_STORE C:\icl\vcpkg
# Linux/macOS: put this in your shell profile
export ICL_VCPKG_STORE=$HOME/.cache/icl/vcpkg
```

Each Iain Chesworth Labs repository that vendors `cmake/icl` reads `ICL_VCPKG_STORE`, so they all share the one
directory. `ADL_VCPKG_STORE` overrides it for ARINC Data Loader alone.

The first configure step clones the fork into `<store>/mirror`. It checks out the baseline commit into
`<store>/<first 12 characters of the commit>`. Each checkout (of this repository or a different one) that pins the same
commit uses that directory. When the baseline changes, the new commit gets a directory of its own.

The configure step does not change anything that is there. Each commit has its own directory, and there is no
shared checkout. For this reason, vcpkg does not change during a checkout of a different branch or during a build.

You can delete the directories of old commits when they are not necessary
(`git -C <store>/mirror worktree remove <dir>`).

If you have a full clone of the fork, set `ICL_VCPKG_MIRROR` (or `ADL_VCPKG_MIRROR`) to it. The store then makes
its checkouts from that clone and does not clone again.

A build directory keeps the vcpkg that it was first configured with. Because of this, after the baseline changes,
configure the build directory again with `cmake --fresh --preset <name>` (CMake says so). Build artifacts are
separate from all this. To share the downloads, the binary cache and the installed tree, use `VCPKG_DOWNLOADS`,
`VCPKG_BINARY_SOURCES` and `VCPKG_INSTALLED_DIR`, as vcpkg documents.

## First build

Run these commands from a shell where the compiler is available. On Windows, use a Developer PowerShell for
Visual Studio (the Ninja generator does not find MSVC by itself).

```sh
# Windows
cmake --preset windows-msvc-debug
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug

# Linux
cmake --preset linux-gcc-debug
cmake --build --preset linux-gcc-debug
ctest --preset linux-gcc-debug

# macOS
cmake --preset macos-clang-debug
cmake --build --preset macos-clang-debug
ctest --preset macos-clang-debug
```

The build tree for a preset is `build/<preset>`. The programs are in `build/<preset>/bin`.

## What CMake builds

The build has a source side and a target side. The libraries are on the two sides.

| What | Targets | Added by | Runs on |
| --- | --- | --- | --- |
| Portable libraries | `adl::platform`, `adl::arinc665`, `adl::arinc615a`, `adl::arinc615a_mini`, `adl::arinc615a_target`, `adl::arinc615a_runner`, `adl::media_tree`, `adl::loader_core`, `adl::set_maker`, `adl::samples`, `adl::mock_target_core`, `adl::target_reference` | always | source and target |
| Payload writer | `adl_write_payloads` | always | source (desktop) |
| Target as a command | `adl_target` (an example target, [the command](target-command.md)). The install and the packages do not include it | always, on a desktop | source (desktop) |
| Media set maker as a command | `adl_make_set` (the generator with no window) | always, on a desktop | source (desktop) |
| Licence command | `adl_licence` (`apps/licence`, on `libs/licence_cli`) and, for its tests, `adl_licence_test_program`, which is not installed ([the command](user-guide/command-line.md#adl_licence)) | always, on a desktop | source (desktop) |
| Licence library and the owner's licence tool | `adl::licence` (with `adl::licence_sign` and `adl::licence_test_keys`) and the program `adl_licence_owner` ([the tool](licence-owner-tool.md)). The build makes them, but the install and the packages do not include them | always, on a desktop | source (desktop) |
| Mock target as a command | `adl_mock` (the mock target with no window and no Qt, [described here](mock-target.md#the-command)) | always, on a desktop | source (desktop) |
| Scenario files, the part they share | `adl::scenario_base` (the random numbers and the shared reader of the scenario files of [the mock target](mock-target.md) and the loader). The build makes it, but the install and the packages do not include it | always, on a desktop | source (desktop) |
| The mock target's scenarios | `adl::mock_scenario` (the file, and the player that gives it to the engine, [described here](mock-target.md#scenarios)). The build makes it, but the install and the packages do not include it | always, on a desktop | source (desktop) |
| The loader's scenarios | `adl::loader_scenario` (the faults that `adl_load --scenario` does). The build makes it, but the install and the packages do not include it | always, on a desktop | source (desktop) |
| Command-line loader | `adl_load` (no Qt, [the command](load-command.md)) | always | source (desktop) |
| Source-side applications (Qt) | `adl_app` (the data loader), `adl_media_gen` (the media set generator), `adl_mock_target` (a 615A target, for demonstrations) | `ADL_BUILD_APP`, on by default on a desktop | source (desktop) |
| Test programs | `adl_unit_tests`, `adl_platform_tests`, `adl_engine_tests`, `adl_target_tests`, `adl_load_tests`, `adl_mock_tests`, `adl_mock_core_tests`, `adl_mock_cli_tests`, `adl_mock_command_test`, `adl_loopback_test`, `adl_licence_tests`, `adl_licence_owner_tests`, `adl_scenario_base_tests`, `adl_mock_scenario_tests`, `adl_mock_scenario_engine_tests` and others ([Testing](testing.md)). With the applications, also `adl_app_tests`, `adl_app_qml_test`, `adl_ui_tests`, `adl_window_state_tests`, `adl_gen_tests`, `adl_gen_qml_test`, `adl_mock_model_test`, `adl_mock_qml_test` | `ADL_BUILD_TESTS=ON` | source (desktop) |
| Target side | the libraries above, for the target's platform | `ADL_TARGET_PLATFORM` (or a toolchain that sets it) | target (embedded) |

The **source side** is the operator's machine. It has the loader, the generator and the payload writer. The
**target side** is the aircraft equipment. The libraries build for the target side: the 615A engine is sans-I/O,
and the platform layer has a fragment for each platform.

For the target side, the repository has a library, `adl::arinc615a_target`
([the ARINC 615A target](arinc615a-target.md)), and three example programs on it. They are `adl_target` on a desktop,
`examples/zephyr` and `examples/freertos`. The two RTOS examples are projects of their own
([below](#zephyr-and-freertos)).

## Building the application

`ADL_BUILD_APP` builds all three Qt applications, not only the loader. They are **`adl_app`** (the data loader,
[described here](app.md)), **`adl_media_gen`** (the media set generator, [described here](media-gen.md)) and
**`adl_mock_target`** (a 615A target through real sockets, [described here](mock-target.md)). They are the programs of
the source side. Because of this, they build **by default on Windows, Linux and macOS**, if the build can find the
Qt 6.12 kit. The desktops are the only place where Qt is there.

A target build (`ADL_TARGET_PLATFORM` names an RTOS) has no Qt and does not build the applications. If a desktop does
not have the kit where CMake looks, the configure step builds the libraries alone and says so in the status block.
In that case, `-DADL_BUILD_APP=ON` makes this an error. `-DADL_BUILD_APP=OFF` is the deliberate
libraries-only build.

The applications use the prebuilt kit, not vcpkg. `find_package(Qt6 6.12 ...)` must succeed. The programs use the
modules Core, Gui, Qml, Quick, Quick Controls 2 and Linguist Tools (`lupdate` and `lrelease`). Their tests use the
modules Test and Quick Test. For each system, CI installs the desktop kit with
`.github/actions/install-qt/install_qt.py`. The script checks each archive against a SHA-256 that this repository
pins ([CI](ci.md#toolchain-choices)).

`cmake/FindQt6.cmake` looks in `QT_ROOT_DIR` first. Set it to the directory of the kit, the one that holds
`lib/cmake/Qt6`. Then the file looks in the places that the platform's fragment lists
(`libs/platform/<name>/platform.cmake`) for a kit with the layout `<root>/6.x/<kit directory>`:

| System | Usual roots | Kit directories |
| --- | --- | --- |
| Windows | `C:/Qt`, `%USERPROFILE%/Qt` | `msvc2022_64`, `msvc2019_64` |
| Linux | `~/Qt`, `/opt/Qt`, `/usr/lib/qt6`, `/usr/lib/x86_64-linux-gnu/qt6` | `gcc_64` |
| macOS | `~/Qt`, `/opt/Qt`, `/usr/local/opt/qt6`, `/opt/homebrew/opt/qt6` | `macos`, `clang_64` |

`cmake/FindQt6.cmake` also finds a Qt that is directly in a root (`<root>/lib/cmake/Qt6`). A system package
such as `qt6-base-dev` uses this layout. A kit in one of the roots above is found without `QT_ROOT_DIR`. Because of
this, an IDE that does not pass `QT_ROOT_DIR` (for example Visual Studio's CMake integration) continues to find the
kit. An explicit `-DCMAKE_PREFIX_PATH=...` always has priority.

On Linux, the prebuilt kit also must have some of the system's libraries. The configure step against the kit
requests OpenGL's headers and `libGL.so`. The xkbcommon, EGL and fontconfig development packages give the libraries
that the kit links to. CI installs `libgl-dev`, `libegl-dev`, `libxkbcommon-dev`, `libfontconfig-dev`,
`libdbus-1-3` and `libglib2.0-0t64` with apt (`.github/actions/install-qt/action.yml`).

The ordinary desktop presets include the applications and their tests. An IDE that reads `CMakePresets.json`
(Visual Studio, VS Code, CLion) lists them:

```sh
cmake --preset windows-msvc-debug
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug
build/windows-msvc-debug/bin/adl_app
build/windows-msvc-debug/bin/adl_media_gen
build/windows-msvc-debug/bin/adl_mock_target
```

The same without a preset:

```sh
cmake --preset windows-msvc-debug -DADL_BUILD_APP=OFF   # libraries only
cmake --preset windows-msvc-debug                       # applications and their tests
```

On Windows, the build runs windeployqt after linking. Because of this, the programs start from anywhere. windeployqt
copies Qt's DLLs, its plugins and the QML modules that the windows import. It puts them adjacent to the programs.

On Linux, the programs find Qt in the same way as the build did. On macOS, the programs are application bundles
that run against the Qt installation of the build. `cmake --install` runs `macdeployqt` on each bundle
to copy Qt's frameworks, plugins and QML modules into it. This is how the build makes the disk image in
[Packages](#packages).

The tests that use Qt are `app.tests` and `app.qml`, `media_gen.tests` and `media_gen.qml`, `mock.model` and
`mock.qml`, and the `ui.*` tests. When `ADL_BUILD_APP` is on, they run in the same `ctest` as the other tests. They look for the offscreen
platform plugin in the `plugins` directory of the kit.

The engine of the mock target has no Qt. Its tests (`mock.engine`) and the `loopback.integration` test run with
`ADL_BUILD_APP` off too. The `loopback.integration` test runs the loader's runner through real sockets on 127.0.0.1
against the engine of the mock target. It uses nothing below port 1024. Each operation takes some seconds. It has the
label `integration`.

### The demonstration

The mock target and the loader are two programs. They can run on one machine or on two. On one machine, the
target's transfer ports start at 40000 and go up, and the target uses the loader's `port` option.
[The user's guide](user-guide/demonstration.md) has the demonstration step by step, and the generator makes the
media set in it. In short, on one machine:

1. Start `adl_mock_target`. Select a storage directory. Press **Start**.
2. Generate a media set with `adl_media_gen`. Or write the samples with `adl_write_payloads`.
3. Start `adl_app`. Press **Find**, or type the target's address `127.0.0.1` and the `<THW_ID_POS>` `HNPFMS_L`.
   Select the media set directory. Tick a load. Press **Upload**.
4. To see how the loader reacts to a fault, start a fault injection in the mock target. Stop the mock target.
   Set the fault. Start the mock target again. Then run the operation again.

On Linux and macOS, privileges can be necessary to bind to ports 59 and 1001. You can edit the mock target's ports. The
loader gets the target's port from Preferences (the loader sends all ports but not 59 to the target as the `port`
option).

## Writing sample payloads

`adl_write_payloads` writes the sample media sets to a directory. The sets are the scenario of the golden tests and
the ARINC 615 and Boeing 777 layouts of Appendix F. They are for trying other loaders. There is one directory for
each scenario and one for each media set member:

```sh
build/windows-msvc-debug/bin/adl_write_payloads --list
build/windows-msvc-debug/bin/adl_write_payloads out/payloads
build/windows-msvc-debug/bin/adl_write_payloads --scenario arinc615 out/payloads
```

It reads each set back from the disk and verifies the set before it reports it. It does not overwrite a directory
that has files in it.

## Running one operation without a window

`adl_load` runs one operation on one target, or looks for targets. It writes what occurs as JSON lines (`--json`) and,
with `--record`, as a record file. The build makes it with the libraries. It does not use Qt, and the packages include
it adjacent to the other programs. [The command](load-command.md) has the options, the events and the exit codes:

```sh
build/windows-msvc-debug/bin/adl_load --version
build/windows-msvc-debug/bin/adl_load information --target 10.0.0.2 --position HNPFMS_L --json
build/windows-msvc-debug/bin/adl_load upload --target 10.0.0.2 --position HNPFMS_L --media-set out/payloads/two-member --all-loads
```

## Presets

| Preset | Compiler | Notes |
| --- | --- | --- |
| `windows-msvc-debug`, `windows-msvc-release` | MSVC | triplet `x64-windows`. The applications are on |
| `windows-msvc-analyze` | MSVC | Debug with `/analyze` (MSVC Code Analysis). Tests and applications on. Nightly |
| `linux-gcc-debug`, `linux-gcc-release` | GCC | triplet `x64-linux`. The applications are on |
| `linux-gcc-coverage` | GCC | Debug with `--coverage`. Sanitizers off. The `coverage` target runs the tests and makes sure of 90% lines / 80% branches ([Testing](testing.md#coverage)) |
| `linux-gcc-tidy` | GCC + clang-tidy | clang-tidy is the compiler launcher. Warnings are errors. Tests and applications off. Nightly |
| `linux-gcc-sonar` | GCC | Configure only, to write the `compile_commands.json` that the optional SonarQube scan reads |
| `linux-clang-debug` | Clang | Debug ASan/UBSan. Tests on, applications off. Nightly |
| `macos-clang-debug`, `macos-clang-release` | AppleClang | triplet `arm64-osx`. The applications are on |
| `ghs508-ghs-debug`, `ghs508-ghs-release` | GHS `cxppc` | INTEGRITY 5.0.8 cross build. `ADL_ACCEPT_UNBUILT_PLATFORM=ON`, tests and the applications off (a target build). It uses `INTEGRITY_ROOT`/`INTEGRITY_BSP_ROOT`/`INTEGRITY_TOOLCHAIN_ROOT` (or the compilers on PATH) |
| `ghs178b-ghs-debug`, `ghs178b-ghs-release` | GHS `cxppc` | INTEGRITY-178B cross build. As above, with `INTEGRITY178_ROOT` |

On Windows, you cannot use a Debug build of the applications to open the system's own file dialogs. With
AddressSanitizer, the dialog code (`ntshrui.dll`, which the file dialog of the system calls) causes a heap-buffer-overflow
report. The program then exits with status 1 when you press "Choose...". Use a Release build
(`windows-msvc-release`) to operate the windows by hand or to [regenerate the screenshots](screenshots.md).

The Windows, Linux and macOS presets are available only on their own host. The `ghs*` presets have no such
condition, so each host lists them. They must have the INTEGRITY toolchain. The desktop Debug presets use
AddressSanitizer (and UndefinedBehaviorSanitizer where the compiler has it). The analysis presets
(`windows-msvc-analyze`, `linux-gcc-coverage`, `linux-gcc-tidy`, `linux-gcc-sonar`) are an exception: they turn the
sanitizers off on purpose. The build compiles each first-party target with warnings as errors.

### The standard presets

CI builds with these preset names. The names are the same in each repository of the organisation. On Linux, the
presets get the compiler from `CC` and `CXX`, so the same preset works with GCC and Clang.

| Preset | Host | Builds |
| --- | --- | --- |
| `linux-debug` | Linux | Debug, sanitizers off |
| `linux-release` | Linux | Release |
| `linux-asan-ubsan` | Linux | RelWithDebInfo at `-O1` with AddressSanitizer and UndefinedBehaviorSanitizer (`ICL_SANITIZERS=address,undefined`) |
| `linux-tsan` | Linux | The same with ThreadSanitizer (`ICL_SANITIZERS=thread`). Use Clang |
| `linux-coverage` | Linux | Debug with gcov instrumentation, sanitizers off |
| `linux-fuzz` | Linux | The libraries and the libFuzzer harnesses only. Use Clang ([Fuzzing](fuzzing.md)) |
| `linux-perf` | Linux | Release, the libraries and the benchmarks only ([Performance](performance.md)) |
| `linux-codeql` | Linux | The Debug build that CodeQL reads: no tests, no applications, no sanitizers |
| `macos-release` | macOS | Release |
| `windows-msvc-release` | Windows | Release |
| `windows-msvc-asan` | Windows | RelWithDebInfo with AddressSanitizer |

The sanitizer presets set `ICL_SANITIZERS` (vendored `cmake/icl/IclSanitizers.cmake`). It applies to each
configuration. You cannot combine it with Tracy or coverage.

`ctest --preset linux-tsan` does not include the tests that run Qt's event loop and threads (names that start
with `app.`, `mock.`, `media_gen.`, `ui.`, `loopback.` and `system.adl_`). Qt and glib are not built with
ThreadSanitizer. Because of this, ThreadSanitizer reports their hand-off between threads as races. The platform,
engine and library tests run under it.

The build also compiles each first-party target with the hardening options of `cmake/icl/IclHardening.cmake`. On
Linux, these are stack protector, `_FORTIFY_SOURCE=3` in optimised builds, control-flow protection, RELRO and
position independent code. On MSVC, they are `/GS /guard:cf /sdl`. They are build options of the targets. They are
not part of the installed `adl` package.

## Options

| Option | Default | Does |
| --- | --- | --- |
| `ADL_BUILD_TESTS` | `ON` | Builds the unit, integration and system suites and gets Catch2 from vcpkg |
| `ADL_BUILD_APP` | ON on a desktop when Qt is found, OFF otherwise | Builds the three Qt applications and their tests. `-DADL_BUILD_APP=OFF` on a desktop is the libraries-only build. `ON` with no kit is an error |
| `ADL_ENABLE_SANITIZERS` | `ON` | ASan (and UBSan) in Debug |
| `ADL_ENABLE_COVERAGE` | `OFF` | gcov-style instrumentation and the `coverage` target (the coverage preset sets it) |
| `ADL_COVERAGE_LINE_THRESHOLD` | `90` | The line coverage that is the minimum for the `coverage` target (in percent) |
| `ADL_COVERAGE_BRANCH_THRESHOLD` | `80` | The branch coverage that is the minimum for the `coverage` target (in percent) |
| `ADL_ENABLE_CLANG_TIDY` | `OFF` | Runs clang-tidy as the compiler launcher for the first-party targets in `libs/` and `apps/`, with `.clang-tidy` and warnings as errors. The tests clear the launcher. The `linux-gcc-tidy` preset sets the option |
| `ADL_ENABLE_MSVC_ANALYSIS` | `OFF` | Adds MSVC Code Analysis (`/analyze /analyze:external-`) to each first-party target. MSVC only. The `windows-msvc-analyze` preset sets the option |
| `ADL_ENABLE_TRACY` | `OFF` | Links Tracy and gets it from vcpkg. Use a Release build to get useful numbers |
| `ADL_ENABLE_FUZZING` | `OFF` | Builds the libFuzzer harnesses. It must have Clang. The `linux-fuzz` preset sets the option |
| `ADL_FUZZING_SANITIZERS` | `address,undefined` | The sanitizers of the harnesses. An empty value adds none |
| `ADL_BUILD_BENCHMARKS` | `OFF` | Builds the micro-benchmarks. The `linux-perf` preset sets the option |
| `ICL_SANITIZERS` | empty | A set of sanitizers for each configuration (`address,undefined`, `thread` or `address`). The sanitizer presets set it |
| `ADL_TARGET_PLATFORM` | empty | Names the platform for a cross build, if the toolchain does not name it (`windows`, `linux`, `macos`, `qnx`, `ghs508`, `ghs178b`, `vxworks`, `freertos`, `zephyr`). A desktop build keeps it empty. `freertos` and `zephyr` are accepted and refused: projects of their own build their images ([below](#zephyr-and-freertos)). See [platform isolation](platform-isolation.md#how-cmake-selects) |
| `ADL_PLATFORM_DIR` | empty | A directory not in this repository that holds the platform that `ADL_TARGET_PLATFORM` names: its `platform.cmake` and its sources. If you set it, `ADL_TARGET_PLATFORM` is necessary and can be a name of your selection. If it is empty, the platform is the one in `libs/platform/<name>` ([below](#a-platform-from-another-directory)) |
| `ADL_ACCEPT_UNBUILT_PLATFORM` | `OFF` | Lets you build a platform that has the status `unbuilt` (QNX and the two INTEGRITY ports). The build refuses a platform with no code at all, whatever this option says |

The page [docs/platform-ghs.md](platform-ghs.md) reviews the Green Hills INTEGRITY platforms. It says what the two
source trees give, how `cmake/FindIntegrity.cmake` and `cmake/FindIntegrity178.cmake` find them, and what continues
to be open before a first compile. The platforms were not compiled, and their code says so.

### A platform from another directory

A port to a different operating system can be out of the directories of this repository. Set
`ADL_TARGET_PLATFORM` to a name for it. The name has lower-case letters, digits and underscores. Set
`ADL_PLATFORM_DIR` to the directory that holds its `platform.cmake` and its sources. Then the build
gets the platform from there.

You can keep the port in a repository of its own and try it without a
fork. Without `ADL_PLATFORM_DIR` nothing is different.

The example starts from a copy of the Linux platform and builds it as `myos`. Then it runs the platform
layer's tests against it:

```sh
cp -r libs/platform/linux ../myos-port
sed -i 's|^    linux/|    ${ADL_PLATFORM_DIR}/|' ../myos-port/platform.cmake
cmake --preset linux-debug -DADL_BUILD_APP=OFF -DADL_TARGET_PLATFORM=myos -DADL_PLATFORM_DIR="$PWD/../myos-port"
cmake --build --preset linux-debug --target adl_platform_tests
ctest --preset linux-debug -L unit
```

The `sed` line is the only necessary change to the copy. A relative path in `ADL_PLATFORM_SOURCES` starts at
`libs/platform`. The shared sources are there (`posix/...`, `detail/...`), and they stay the repository's.
The fragment names the port's own files from `${ADL_PLATFORM_DIR}`, the directory that the option
gave.

[Platform abstraction](platform-abstraction.md#a-platform-kept-outside-the-repository) has the others. It says
which variables a fragment can read and which headers its sources can include. It also says what the checks
cover, and what they do not cover, for a platform that is not in the repository.

A configure stops and says which fault it found in these cases. You set `ADL_PLATFORM_DIR` without
`ADL_TARGET_PLATFORM`. Or the directory is not there, or it has no `platform.cmake`.

The platform layer's suite is the tests of the program `adl_platform_tests`. They contain the labels `unit` and
`integration`, so `ctest -L unit` runs each unit test of the project, not only the suite. To run the suite
alone, run the program, or select its tests by name. A cross build lists the tests of a program when it runs
the program, if the build makes the program. If you set `CMAKE_CROSSCOMPILING_EMULATOR`, that run starts the
program on the board or in the simulator during the build.

## Packages

`cmake --install` and CPack make the packages that a release ships ([Releasing](releasing.md) says what is in them
and why). To make the packages, use a Release build of the applications:

```sh
cmake --preset linux-gcc-release            # or windows-msvc-release, macos-clang-release
cmake --build --preset linux-gcc-release
cd build/linux-gcc-release && cpack -B packages
pwsh ../../tools/release/Test-Package.ps1 -Package packages/arinc-data-loader-1.0.0-linux-x86_64.tar.gz
```

`cpack` writes 2 packages for this system. The runtime package has the three applications, `adl_load`, `adl_mock`,
`adl_make_set`, `adl_write_payloads`, `adl_licence`, Qt's runtime files, `README.txt`, `LICENSE.txt` and
`NOTICES.txt`. The development package has the libraries, the headers and the `adl` CMake package.
`-DADL_RELEASE_VERSION=1.0.0-rc.2` names the packages for a pre-release. To use the development package, call `find_package(adl 1.0 REQUIRED)` with its
directory on `CMAKE_PREFIX_PATH`.

The installers must be asked for by name, because each needs a tool that a build does not need:

```sh
cpack -G "DEB;RPM" -B packages    # Linux. The .rpm must have rpmbuild
cpack -G NSIS -B packages         # Windows. It must have NSIS 3
```

`tools/release/test_linux_packages.sh packages` installs, runs and removes the two Linux packages in containers.
`tools/release/Test-Installer.ps1` does the same with the Windows installer, on the computer that it runs on. Use it on
a test machine only.

The macOS presets set `CMAKE_OSX_DEPLOYMENT_TARGET` to 14.4, the oldest macOS that Qt 6.12 supports. A build for an
older macOS fails Qt's own check. For this reason, the presets set it on purpose and do not let the SDK set it. A
Debug build installs libraries that have the sanitizers compiled in. Only a program that you build with the
sanitizers can link them. Package from a Release build.

## Zephyr and FreeRTOS

The two are *experimental*. CI builds them and runs their tests on a simulator, and nowhere else ([what that
means](platform-abstraction.md#the-freertos-and-zephyr-ports)). The product's kernel configuration decides how to
build an RTOS image. Because of this, the two ports are not configurations of this project's own CMake. Each port has
a program of its own that tests it. A product does what that program does with its own board.

### Zephyr

The platform layer is a Zephyr module. `zephyr/module.yml` names `libs/platform/zephyr` as its CMake directory and
its Kconfig. To use the module, add this repository to the application's west manifest (or name it in
`ZEPHYR_EXTRA_MODULES`). Then set these options in `prj.conf`:

```text
CONFIG_CPP=y
CONFIG_STD_CPP23=y
CONFIG_ADL_PLATFORM=y
```

`CONFIG_ADL_PLATFORM` must have the network stack (`CONFIG_NETWORKING`, `CONFIG_NET_IPV4`, `CONFIG_NET_UDP`,
`CONFIG_NET_SOCKETS`) and `CONFIG_FILE_SYSTEM`. It does not select them. The reason is that a selection of
`NETWORKING` from a module makes a dependency loop through C++ and OpenThread. `CONFIG_ADL_PLATFORM` selects the
full C++ library (`CONFIG_REQUIRES_FULL_LIBCPP`), dynamic threads and the socket options that the port sets.

The application mounts the file system that the loader writes to before it requests a `Host`. It does this in the same
way as for anything else. The application also sizes the pools. A TFTP block can be 65 464 bytes. Because of this, a
stack that must contain one must have `CONFIG_NET_BUF_*` and an interface MTU that agree with that size.
`tests/platform/zephyr/prj.conf` is a working set for native_sim, with the loopback interface's MTU at 65 535.

The module's own options are `CONFIG_ADL_HEAP_BYTES`, `CONFIG_ADL_THREAD_STACK_BYTES`,
`CONFIG_ADL_FS_COHERENT_HANDLES`, `CONFIG_ADL_WARNINGS_AS_ERRORS` and `CONFIG_ADL_LIBRARIES`. Only where
`CONFIG_ADL_WARNINGS_AS_ERRORS` is on, the build compiles the loader's sources with `-Werror` and the remaining
part of the project's warning set. CI's configurations turn it on. Do not set it in a product, because a different
compiler or optimisation level can warn about correct code. `CONFIG_ADL_LIBRARIES` builds the ARINC 665 and 615A
libraries into the image. The default is on.

Build the test program as you build each Zephyr application, for native_sim:

```sh
# once: a west workspace with Zephyr at the version tests/platform/zephyr/west.yml pins
#   (the repository is the manifest repository, so put it in a directory of its own)
west init -l --mf tests/platform/zephyr/west.yml <the repository directory>
west update --narrow --fetch-opt=--depth=1
pip install -r <workspace>/zephyr/scripts/requirements-base.txt

# each time
ZEPHYR_BASE=<workspace>/zephyr tools/ci/zephyr_native_sim.sh
```

CI runs that script. A build for `native_sim` also adds the program to CTest, so `ctest --test-dir <build>` runs it. The
script is for Linux or WSL. It must have `west` (pinned in `.github/requirements/zephyr.txt`), CMake, Ninja, a C++23
`g++` (the host compiler is the toolchain: `ZEPHYR_TOOLCHAIN_VARIANT=host`), the device tree compiler (`dtc`) and
`gperf`. It builds the program for `native_sim/native/64`, runs the program in a directory of its own, and exits with
Catch2's status. Pass Catch2's arguments in `ADL_CATCH_ARGS` (`ADL_CATCH_ARGS="[conformance] --durations yes"`).
`zephyr.exe --rt` runs the clock in real time, not at the maximum speed of the host.

`tools/ci/zephyr_qemu_smoke.sh` is a smoke test of the platform layer on a Cortex-M3 on QEMU. The script builds the
smoke test with the Zephyr SDK's own toolchain (GCC, picolibc, no exceptions). The script must have the SDK and
`ZEPHYR_BASE`. To get the SDK, run `tools/ci/install_zephyr_sdk.sh <directory>`, which downloads and checks the pinned
release files. Then point `ZEPHYR_SDK_INSTALL_DIR` at the directory.

The script builds `tests/platform/zephyr_smoke` for `mps2/an385`. It runs the program in `qemu-system-arm` (the SDK's
or the machine's). It exits 0 only if the program reported no failure.

`tools/ci/zephyr_qemu_suite.sh` runs the full test program on a board. It builds `tests/platform/zephyr` for
`qemu_cortex_a9` with the same SDK (GCC 14.3, picolibc, the SDK's libstdc++ with exceptions and RTTI). It runs the
program in the SDK's `qemu-system-xilinx-aarch64`, because a distribution's QEMU has no machine for this board. It
exits 0 only if Catch2 reported that each test passed. It must have the same setup as the smoke test. A run takes
some minutes to build and about 5 seconds in QEMU.

The settings of the board are in `tests/platform/zephyr/boards/qemu_cortex_a9.conf` and `.overlay`:

- picolibc with a 32 MB malloc arena
- a larger kernel address space for the MMU
- Zephyr's POSIX layer for what libstdc++ asks of the C library
- a simulated flash for littlefs, because the board has none

`examples/zephyr` is an ARINC 615A target as a Zephyr application. Its
[README](https://github.com/iainchesworthlabs/arinc-data-loader/tree/develop/examples/zephyr) says how to run it and
what to change for a board. CI builds it for `native_sim` and loads it with `adl_load`
(`tools/ci/zephyr_target.sh`).

### FreeRTOS

`tests/platform/freertos` is a CMake project that does what a product's CMake does, on a host. It fetches
FreeRTOS-Kernel, lwIP and littlefs at pinned versions and hashes. It builds them with the configuration in
`tests/platform/freertos/config.cmake`. The configuration has FreeRTOSConfig.h, lwipopts.h and lwIP's `cc.h`. It
writes them as text, because this repository's source has no `#define`.

The project builds the platform layer from
the same fragment that the other platforms use. It links the results with a `main` that starts the scheduler and
runs Catch2 in a task:

```sh
tools/ci/freertos_posix_sim.sh          # Linux; needs CMake 4, Ninja and a C++23 g++
```

A product does the same with its own kernel port and its own configuration. The platform layer must have this
from them:

- **FreeRTOS**: `INCLUDE_vTaskDelete`, `INCLUDE_vTaskDelay`, mutexes, counting semaphores, queues and dynamic
  allocation. Dynamic allocation is a heap: `pvPortMalloc` serves the memory provider. A thread on storage that the
  caller supplies must have static allocation. Task functions must not be `noexcept` frames that a cancellation can
  unwind through. Only the POSIX simulator port does that.
- **lwIP**: the sockets API (`LWIP_SOCKET`), `LWIP_SOCKET_POLL`, UDP and IPv4, `SO_REUSE`, `LWIP_SO_RCVBUF` and
  `LWIP_TCPIP_CORE_LOCKING`. Also mailboxes and pools that are sufficiently large for the datagrams in transit. A 65
  507 byte datagram is one pbuf. `sys_arch` is the product's own (`tests/platform/freertos/sim` has the simulator's).
- **littlefs**: littlefs built with `LFS_THREADSAFE` and a lock and unlock in its configuration, and mounted before
  the loader requests a `Host`.

The product tells the platform layer about the file system and the priority of the network task with
`adl::platform::freertos::set_environment` (`libs/platform/freertos/environment.hpp`). It does this one time,
before `make_host()`. The simulator's `main` is `tests/platform/freertos/sim/main.cpp`.

`examples/freertos` is a full program that does this: an ARINC 615A target with lwIP on a virtual Ethernet
interface. Its [README](https://github.com/iainchesworthlabs/arinc-data-loader/tree/develop/examples/freertos)
says how to run it and what to change for a board. CI builds it and loads it with `adl_load`
(`tools/ci/freertos_target.sh`).

A product with no file system sets `ADL_FREERTOS_FILES` to `none` before it includes
`libs/platform/freertos/platform.cmake`. Then littlefs is not necessary, and each call of the file system fails with
`unsupported`. The default is `littlefs`.

### ESP-IDF

`esp-idf/adl` is an ESP-IDF component. It uses the FreeRTOS port with the kernel and lwIP of ESP-IDF, and no file system.
[An ESP32 board as a target](esp32.md) says how to add it to a project. `tools/ci/esp32_target.sh` builds the example and
loads an emulated ESP32-S3.

## The documentation site

MkDocs builds the pages in `docs/` into a website. Install MkDocs from the hash-locked requirements and build with
`--strict`. CI does the same ([Documentation site](ci.md#documentation-site)):

```sh
python -m pip install --require-hashes -r .github/requirements/docs.txt
mkdocs serve                                   # open http://127.0.0.1:8000 while you edit
mkdocs build --strict                          # writes ./site
cmake --build build/<preset> --target docs     # the same, into build/<preset>/site
```

## Formatting

Apply the repository's `.clang-format` with one pinned release:

```sh
pip install -r .github/requirements/lint.txt
clang-format -i $(git ls-files 'libs/*.cpp' 'libs/*.hpp' 'libs/*.h' 'apps/*.cpp' 'apps/*.hpp' 'tests/*.cpp' 'tests/*.hpp' 'tests/*.h')
```

The CI job checks each file in `libs/`, `apps/` and `tests/`. It checks the extensions `.cpp`, `.hpp`, `.h`,
`.cc`, `.hh`, `.cxx`, `.hxx`, `.inl` and `.ipp` ([CI](ci.md#the-jobs-in-ciyml)). The command above names the three
extensions that the files in git use.

## Static analysis

The presets that CI's nightly analysers use also run locally. The pinned clang-tidy is the one from
`.github/requirements/static-analysis.txt`:

```sh
pip install -r .github/requirements/static-analysis.txt
cmake --preset linux-gcc-tidy
cmake --build --preset linux-gcc-tidy

cmake --preset linux-clang-debug
cmake --build --preset linux-clang-debug
ctest --preset linux-clang-debug
```

On Windows, use a Developer PowerShell:

```sh
cmake --preset windows-msvc-analyze
cmake --build --preset windows-msvc-analyze
```

[Nightly static and dynamic analysis](static-analysis.md) has the jobs, the suppression rules and the SonarQube
setup. Compiler warnings are errors in each build, whatever these switches set.
