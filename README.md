# ARINC Data Loader

An ARINC 615A and ARINC 665 data loader in C++23, for Windows, Linux and macOS. The project wrote the code from the
standards and builds it with CMake. This repository is the Community edition. It has the programs, the libraries and
the source, and it is free under the GPL. [Pricing](docs/pricing.md) compares it with the Pro and Enterprise editions.

[![CI](https://github.com/iainchesworthlabs/arinc-data-loader/actions/workflows/ci.yml/badge.svg?branch=develop)](https://github.com/iainchesworthlabs/arinc-data-loader/actions/workflows/ci.yml)
[![CodeQL](https://github.com/iainchesworthlabs/arinc-data-loader/actions/workflows/codeql.yml/badge.svg)](https://github.com/iainchesworthlabs/arinc-data-loader/actions/workflows/codeql.yml)
[![Static analysis](https://github.com/iainchesworthlabs/arinc-data-loader/actions/workflows/static-analysis.yml/badge.svg)](https://github.com/iainchesworthlabs/arinc-data-loader/actions/workflows/static-analysis.yml)
[![OpenSSF Scorecard](https://api.securityscorecards.dev/projects/github.com/iainchesworthlabs/arinc-data-loader/badge)](https://securityscorecards.dev/viewer/?uri=github.com/iainchesworthlabs/arinc-data-loader)
[![Documentation](https://img.shields.io/badge/docs-site-blue)](https://iainchesworthlabs.com/adl/)
[![C++23](https://img.shields.io/badge/C%2B%2B-23-blue)](docs/building.md)
[![Licence: GPL-3.0-or-later](https://img.shields.io/badge/licence-GPL--3.0--or--later-blue)](LICENSE)
[![Platforms: Windows, Linux, macOS](https://img.shields.io/badge/platforms-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey)](docs/building.md)

ARINC 665 tells you how to package loadable software. It defines the header file, the data files, the support files, their
check values and the media set that holds them. ARINC 615A tells you how a data loader moves a load to and from a target
through a network. The two standards are not in the repository ([docs/specs](docs/specs/README.md)). The code cites them by
section.

The documentation is at <https://iainchesworthlabs.com/adl/>. It includes a [user's guide](docs/user-guide/index.md). The same
pages are in [`docs/`](docs/README.md).

## Status

Version 1.0.0 is the latest release. It is preliminary, because nothing was checked against real equipment.

- The libraries, the data loader and the other programs operate together on one computer. The tests use simulated targets and
  loopback sockets.
- The project ran the programs against one other implementation of the two standards, in the two
  directions ([what that covered](docs/status.md#checked-against-another-implementation)).
- **The project did not test anything against real equipment.**

Each [release](https://github.com/iainchesworthlabs/arinc-data-loader/releases) has a portable package for Windows
(x86-64), Linux (x86-64, glibc 2.38 or newer) and macOS (Apple silicon, 14.4 or newer). There is also
an installer for Windows, and a `.deb` and an `.rpm` for Linux ([Installing](docs/user-guide/installing.md)). The
project signs each file with its release key. Each release also has checksums and a software bill of materials
([Verifying a release](docs/verifying-releases.md)). You can also build the programs from the source.

## What is in the repository

### Programs with a window

These programs use Qt 6.12. They have eight languages. Seven of the languages are machine drafts, and no speaker reviewed them
([Translations](docs/translations.md)).

| Program | What it does |
| --- | --- |
| `adl_app` | The data loader. It checks a media set, finds a target, reads its information, uploads loads and downloads files ([for developers](docs/app.md)) |
| `adl_media_gen` | The media set generator. It makes an ARINC 665 load and media set from your files, and reads the set back to verify it ([for developers](docs/media-gen.md)) |
| `adl_mock_target` | A software target that uses real sockets. It can also fail on purpose, so that you can see what a loader does ([for developers](docs/mock-target.md)) |

### Command-line programs

| Program | What it does |
| --- | --- |
| `adl_load` | Runs one operation on one target, or finds targets. `adl_load serve` runs operations on some targets at the same time ([the command](docs/load-command.md)) |
| `adl_mock` | The mock target with no window, for test rigs and CI jobs ([the command](docs/mock-target.md#the-command)) |
| `adl_make_set` | Makes a media set from a description file, and verifies a media set ([the command](docs/user-guide/command-line.md#adl_make_set)) |
| `adl_licence` | Shows, imports and removes the licence on a computer ([the command](docs/user-guide/command-line.md#adl_licence)) |
| `adl_write_payloads` | Writes sample media sets, which include the ARINC 615 and Boeing 777 layouts of Appendix F |
| `adl_target` | An example target. It is not in the release packages ([the command](docs/target-command.md)) |

### Libraries

The development package of a release has these libraries. [How to use the libraries](docs/libraries.md) tells you how to link them.

| Library | What it does |
| --- | --- |
| `adl::arinc665` | Reads, writes and checks the loads, batch files, media sets and check values of ARINC 665-3 ([coverage](docs/arinc665-coverage.md)) |
| `adl::arinc615a` | The data loader's side of ARINC 615A-3: the [codec](docs/arinc615a-codec.md) and the [engine](docs/arinc615a-engine.md). The engine has no socket, thread or clock ([coverage](docs/arinc615a-coverage.md)) |
| `adl::arinc615a_target` | The target's side of ARINC 615A-3, for your equipment ([the target](docs/arinc615a-target.md)) |
| `adl::arinc615a_runner` | Runs either engine through the sockets and the clock of the platform layer |
| `adl::media_tree` | Reads and writes a media set as a folder tree |
| `adl::loader_core` | What the data loader does without its window |
| `adl::platform` | The interfaces to the operating system ([Platform abstraction](docs/platform-abstraction.md)) |

### Platforms

| Platform | State |
| --- | --- |
| Windows, Linux, macOS | Supported. CI builds and tests each change |
| FreeRTOS, Zephyr | Experimental. CI runs the tests and an example target in simulators |
| ESP32-S3, ESP32-P4 (ESP-IDF) | Experimental. CI builds [an example target](docs/esp32.md) and loads an emulated ESP32-S3 |
| QNX | Port written. The Enterprise target example ran in a virtual machine |
| VxWorks | The port is in the Enterprise target example. The example builds, and it did not run |
| Green Hills INTEGRITY (5.0.8 and 178B) | Port written. The code was not compiled ([the review](docs/platform-ghs.md)) |

[The roadmap](docs/roadmap.md) tells you what the project plans to do next.

## Use the programs

[The user's guide](docs/user-guide/index.md) has [a demonstration](docs/user-guide/demonstration.md) on one computer. You make a
media set, start the mock target, upload the set and download files. The demonstration has a picture of each screen.

![The loader after an upload to the mock target](docs/images/app-upload-complete.png)

## Build

```sh
git clone https://github.com/iainchesworthlabs/arinc-data-loader
cd arinc-data-loader
cmake --preset windows-msvc-debug      # or linux-gcc-debug, macos-clang-debug
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug
```

[Building](docs/building.md) has the requirements and the options.

## Layout

```text
libs/arinc665/          the ARINC 665 library
libs/arinc615a/         the ARINC 615A codec and the data loader's engine
libs/arinc615a_target/  the target's side of ARINC 615A
libs/arinc615a_runner/  runs the engines over adl::platform
libs/arinc615a_mini/    a second, independent TFTP implementation, for the simulated target and the mock target
libs/media_tree/        media sets on a disk
libs/loader_core/       what the loader does without its window
libs/companion/         finds, checks and starts the Pro tools
libs/licence*/          the licence file: the format, the store and the command line
libs/*scenario*/        the scenario files of adl_load and adl_mock
libs/set_maker/         makes a media set, for adl_media_gen and adl_make_set
libs/mock_target_core/  the engine of the mock target, without Qt
libs/target_reference/  an example equipment for the target
libs/slot_target/       the loader of a microcontroller with one image in flash
libs/samples/           the sample loads and media sets
libs/platform/          all the code that is different between operating systems
libs/ui/                the design system and the window frame of the three applications
apps/                   the programs, one folder for each, with their tests
esp-idf/                the ESP-IDF component for ESP32 boards
examples/               the example targets for FreeRTOS, Zephyr and the ESP32
tests/                  the unit, integration, system and UI tests
cmake/                  the platform selector, the warnings, the sanitizers, the coverage, Tracy and Qt
tools/                  repository checks, git hooks, release scripts, the site build
docs/                   the documentation
```

CMake selects the operating system. The source has no `#ifdef` for a platform ([Platform isolation](docs/platform-isolation.md)).
[Architecture](docs/architecture.md) tells you how the parts fit together.

## Tests

The tests have the labels `unit`, `integration`, `system` and `ui`. The build fails if the portable code has less than 90% line
coverage or less than 80% branch coverage ([Testing](docs/testing.md)). Each night, CI runs clang-tidy, MSVC Code Analysis,
CodeQL and the sanitizers of Clang ([Static analysis](docs/static-analysis.md)).

## Documentation

[docs/README.md](docs/README.md) is the full index.

## Contributing

The project does not accept pull requests from external sources at this time. You can open an issue to report a
problem. See [CONTRIBUTING.md](CONTRIBUTING.md) and the [security policy](SECURITY.md).

## Licence

GPL-3.0-or-later. See [LICENSE](LICENSE) and [docs/licensing.md](docs/licensing.md). The paid tools of Pro and Enterprise are not in
this repository. They have licence terms of their own ([Licensing](docs/editions.md)).
