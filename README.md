# ARINC Data Loader

An ARINC 615A and 665 data loader, written from the standards, in C++23, built with CMake for
Windows, macOS and Linux.

[![CI](https://github.com/iainchesworthlabs/arinc-data-loader/actions/workflows/ci.yml/badge.svg?branch=develop)](https://github.com/iainchesworthlabs/arinc-data-loader/actions/workflows/ci.yml)
[![CodeQL](https://github.com/iainchesworthlabs/arinc-data-loader/actions/workflows/codeql.yml/badge.svg)](https://github.com/iainchesworthlabs/arinc-data-loader/actions/workflows/codeql.yml)
[![Static analysis](https://github.com/iainchesworthlabs/arinc-data-loader/actions/workflows/static-analysis.yml/badge.svg)](https://github.com/iainchesworthlabs/arinc-data-loader/actions/workflows/static-analysis.yml)
[![OpenSSF Scorecard](https://api.securityscorecards.dev/projects/github.com/iainchesworthlabs/arinc-data-loader/badge)](https://securityscorecards.dev/viewer/?uri=github.com/iainchesworthlabs/arinc-data-loader)
[![Documentation](https://img.shields.io/badge/docs-site-blue)](https://iainchesworthlabs.com/adl/)
[![C++23](https://img.shields.io/badge/C%2B%2B-23-blue)](docs/building.md)
[![Licence: GPL-3.0-or-later](https://img.shields.io/badge/licence-GPL--3.0--or--later-blue)](LICENSE)
[![Platforms: Windows, Linux, macOS](https://img.shields.io/badge/platforms-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey)](docs/building.md)

ARINC 665 describes how loadable software is packaged: the header file, the data
and support files, their check values, and the media set they travel on. ARINC
615A describes how a data loader moves a load to (and from) a target over a
network. The two standards are not in the repository (see
[docs/specs](docs/specs/README.md)); the code cites them by section.

The documentation, with a [user's guide](docs/user-guide/index.md), is published at
<https://iainchesworthlabs.com/adl/> from the first release on. The same pages are in
[`docs/`](docs/README.md). The addresses of the first site, on GitHub Pages, forward to the new one.

## Status

Version 1.0.0-alpha.1, a preliminary release. The libraries, the data loader and its two companion
applications work end to end against each other on one machine, and the libraries are tested
against simulated targets and over loopback sockets. They have been checked against one other
implementation of both standards, in both directions ([what that covered](docs/status.md#checked-against-another-implementation)).
**Nothing has been checked against real equipment.** There is no installer: each
[release](https://github.com/iainchesworthlabs/arinc-data-loader/releases) carries a portable
package for Windows (x86-64), Linux (x86-64) and macOS (Apple silicon), signed with the project's
release key and listed with its checksums and bill of materials
([Verifying a release](docs/verifying-releases.md)), or the programs can be built from source. What exists:

- **`adl::arinc665`**, a library with no GUI and no operating system code, that
  writes and reads everything ARINC 665-3 defines: loads (header, data and
  support files), batch files, media sets with their `LOADS.LUM`, `FILES.LUM` and
  `BATCHES.LUM`, media labels, part numbers and the CRCs and check values (CRC-8,
  -16, -32, MD5, SHA-1) that protect them. It checks a load or a media set end to
  end and reports where it departs from the standard's recommendations.
  [docs/arinc665-coverage.md](docs/arinc665-coverage.md) goes through the
  standard section by section, with the tests that hold each part down and the
  places where the standard is unclear.
- **`adl::media_tree`**, which writes the members of a media set to a directory
  tree (one directory per member) and reads one back, and
  **`adl_write_payloads`**, a command-line program that writes sample media sets
  (including the ARINC 615 and Boeing 777 layouts of Appendix F) to a directory,
  for trying other loaders.
- **`adl_licence`**, a command-line program that shows the licence on a computer and
  imports or removes a licence file (`apps/licence`, over `libs/licence_cli`).
- **`adl::platform`**, the one place that knows which operating system this is:
  files, memory, threads and priorities, a clock, UDP sockets and message queues,
  as interfaces with an implementation each for Windows, Linux and macOS, and a
  fake that runs the whole engine without a socket or a real second. FreeRTOS and
  Zephyr are experimental: their platform conformance suite and the 615A engine tests
  run in CI on simulators (the FreeRTOS POSIX port, Zephyr's native_sim). QNX and
  VxWorks have ports that the Enterprise target examples build. The QNX example ran in a
  virtual machine, and the VxWorks example has never run. The two Green Hills INTEGRITY ports
  (5.0.8 and 178B) have code that has never been compiled.
  [docs/platform-abstraction.md](docs/platform-abstraction.md) has the design and
  says what has been verified; [docs/platform-ghs.md](docs/platform-ghs.md) is the
  review behind the INTEGRITY ports.
- **`adl::arinc615a`**, the data loader's side of ARINC 615A-3. The codec: the TFTP
  packets with their options (and the WAIT and ABORT messages), the FIND packets and
  the twelve protocol files (`.LCI`, `.LCL`, `.LCS`, `.LUI`, `.LUR`, `.LUS`, `.LND`,
  `.LNO`, `.LNR`, `.LNS`, `.LNL`, `.LNA`), written into caller-supplied buffers and
  read back as checked views. The engine: a TFTP client and server and the
  Information, Upload and Download operations, with the time-outs and retries of
  Attachment 4, the abort paths and FIND, as state machines that are told the time
  and the bytes that arrived and answer with the bytes to send. They hold no socket,
  thread or clock, allocate nothing and throw nothing, so they can run on an embedded
  target and be tested without a network. **`adl::arinc615a_runner`** drives them over
  `adl::platform`. A full load of a media set built with `adl::arinc665` is tested
  against a simulated target on the fake platform, and files are downloaded back.
  [docs/arinc615a-codec.md](docs/arinc615a-codec.md) has the layouts,
  [docs/arinc615a-engine.md](docs/arinc615a-engine.md) the design and
  [docs/arinc615a-coverage.md](docs/arinc615a-coverage.md) the standard section by
  section, with the places it is unclear. The loopback integration test runs whole
  operations over real sockets, and the loader and the mock target have run against
  [one other implementation](docs/status.md#checked-against-another-implementation).
- **`adl::arinc615a_target`**, the other side of ARINC 615A: a target. It answers FIND, serves the
  three operations and checks each load against its header file and Load CRC as it arrives; your
  equipment says what it holds and installs the load. `adl_target` is a target whose flash is a
  folder, and `examples/zephyr` and `examples/freertos` are the same target on those two systems,
  which CI loads with `adl_load` across a virtual Ethernet link, in their simulators.
  [docs/arinc615a-target.md](docs/arinc615a-target.md) has the design.
- **The three Qt 6.12 applications** (Windows, macOS and Linux, behind `ADL_BUILD_APP`):
  - **`adl_app`**, the data loader ([docs/app.md](docs/app.md)): a media set chosen as a
    directory and checked before anything is uploaded (reading it is the check; an
    unreadable set cannot be uploaded, and the standard's findings are shown as
    warnings), FIND, the Information, Upload and Download operations with progress and an abort,
    preferences that persist, properties for the media set and the target, and failures
    that say what went wrong and, where it is known, what to do about it. The window is in
    eight languages (Hebrew and Yiddish mirror the whole window; the translations are machine-drafted and not yet reviewed by speakers, see [docs/translations.md](docs/translations.md)), and a profiling
    build instruments the libraries, the engine and the window's frame loop with Tracy
    0.13.1 ([docs/profiling.md](docs/profiling.md)).
  - **`adl_media_gen`**, the media set generator ([docs/media-gen.md](docs/media-gen.md)):
    files chosen from disk are turned into a valid ARINC 665 load and media set, written
    as the directory tree the loader opens, and verified by reading it back.
  - **`adl_mock_target`**, a 615A target over real sockets
    ([docs/mock-target.md](docs/mock-target.md)): it answers FIND, runs the Information,
    Upload and Download dialogues and stores what an upload left in it, so the loader can
    be demonstrated end to end without an embedded box — and it can be made to misbehave
    (WAIT, refuse, drop status files, a wrong checksum, an abort, silence) to watch the
    loader cope. Its TFTP is `adl::arinc615a_mini` (`libs/arinc615a_mini`), the second,
    independent TFTP implementation the tests were written around, shared now with the
    mock target so the two ends of a dialogue share no transfer code.
  - **`adl_mock`**, the same mock target as a command with no window and no Qt
    ([docs/mock-target.md](docs/mock-target.md#the-command)), for test rigs and CI jobs: it
    takes the target's identity, folders, ports and faults as options and writes one line, or
    one JSON object, for each event.
  - **`adl_load`**, a command-line program that runs one operation on one target, or looks
    for targets, with no window ([docs/load-command.md](docs/load-command.md)): JSON lines on
    standard output, the operation record in a file, and an exit code that says how it ended,
    for scripts and other programs. `adl_load serve` runs operations on several targets at once
    from one loader port, for a program that drives it.
  - **One design system** (`libs/ui`) for all three windows, in the ICL Forge Modernist
    language: the Signal palette, Archivo, zero radius, the 4/8/12/16/24/32 rhythm, and one
    set of controls. The human-factors analysis behind it, with before/after screenshots, is
    in [docs/design-overhaul.md](docs/design-overhaul.md); the token and component reference
    is [docs/design-system.md](docs/design-system.md).
- The build, the tests, the CI and the repository rules. The tests are labelled
  `unit`, `integration` and `system`; a Qt Quick Test suite drives the loader
  window through its real buttons and fields, and coverage of the portable code
  is gated at 90% of lines and 80% of branches
  ([docs/testing.md](docs/testing.md)). A nightly
  static-analysis suite (clang-tidy, MSVC Code Analysis, CodeQL and Clang's
  sanitizers) is described in
  [docs/static-analysis.md](docs/static-analysis.md).

What is planned is in [docs/roadmap.md](docs/roadmap.md): testing against real equipment, review of the
machine-drafted translations by speakers, profiling a large upload over a real network, and a build of
the loader library for an embedded target (the Green Hills INTEGRITY ports are written and
unbuilt; the QNX and VxWorks ports build, and only QNX has run, in a virtual machine).

## Using it

[The user's guide](docs/user-guide/index.md) explains the two standards in a paragraph each, how to
start the three programs, and a complete demonstration on one machine: generate a media set,
start the mock target, then find it, read its information, upload the set and download files
from it, with a picture of every screen.

![The loader after an upload to the mock target](docs/images/app-upload-complete.png)

## Build

```sh
git clone https://github.com/iainchesworthlabs/arinc-data-loader
cd arinc-data-loader
cmake --preset windows-msvc-debug      # or linux-gcc-debug, macos-clang-debug
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug
```

[docs/building.md](docs/building.md) has the requirements and the options.

## Layout

```text
libs/arinc665/          the ARINC 665 library (platform-free, GUI-free)
libs/arinc615a/         the ARINC 615A codec and engine: TFTP, FIND, the operations (platform-free)
libs/arinc615a_mini/    the second, independent TFTP implementation, shared by the tests' simulated
                        target and the mock target application
libs/arinc615a_runner/  the runner that drives the engines over adl::platform
libs/arinc615a_target/  the target's side of ARINC 615A (platform-free)
libs/target_reference/  an example equipment for the target, whose flash is a folder
libs/media_tree/        media sets on a disk: a directory per member
libs/samples/           the sample loads and media sets
libs/platform/          everything that differs between operating systems
libs/ui/                the shared design system and window chrome for the three applications
apps/app/               adl_app: the data loader window (Qt Quick), preferences, validation, FIND,
                        Information, Upload and Download
apps/media_gen/         adl_media_gen: the media set generator window (Qt Quick)
apps/mock_target/       adl_mock_target: a 615A target over real sockets, for demonstrations
apps/mock/              adl_mock: the same target as a command with no window
libs/mock_target_core/  the mock target's engine, without Qt (shared by the two programs)
apps/write_payloads/    adl_write_payloads, which writes the samples to a directory
apps/licence/           adl_licence, which shows, imports and removes the licence on a computer
apps/load/              adl_load, one operation on one target with no window and no Qt
apps/target/            adl_target, a target with no window
examples/               the target on Zephyr
apps/*/tests/           each application's own tests
tests/                  unit, integration and system tests that span libraries; the fake platform;
                        the Qt Quick Test UI suite
cmake/                  the platform selector, warnings, static analysis, sanitizers, coverage, Tracy, Qt
tools/                  repository checks, commit policy, git hooks, release and repository-setup
                        scripts, the simulator jobs' scripts, the documentation build and screenshots,
                        firewall and AppArmor helpers
docs/                   the user's guide, architecture, roadmap, CI, static analysis, coverage of 665 and 615A,
                        the three applications, the 615A codec and engine, docs/specs
```

The operating system is chosen by CMake, never by the source: there is no `#ifdef`
for a platform anywhere. [docs/platform-isolation.md](docs/platform-isolation.md)
explains how, and [docs/architecture.md](docs/architecture.md) the rest.

## Documentation

The full index is [docs/README.md](docs/README.md).

| Page | What it is |
| --- | --- |
| [User's guide](docs/user-guide/index.md) | Installing, the demonstration, every screen and setting of the three programs, troubleshooting |
| [Building](docs/building.md), [Testing](docs/testing.md), [CI](docs/ci.md), [Static analysis](docs/static-analysis.md), [Profiling](docs/profiling.md) | Build, test, continuous integration and analysis |
| [Releasing](docs/releasing.md), [Verifying a release](docs/verifying-releases.md) | For the maintainer: how a release is cut, built and signed. For downloaders: how to check one |
| [Screenshots](docs/screenshots.md) | How the pictures in the documentation are regenerated |
| [Architecture](docs/architecture.md), [Platform abstraction](docs/platform-abstraction.md), [Platform isolation](docs/platform-isolation.md), [Green Hills INTEGRITY](docs/platform-ghs.md) | How the code is arranged and how it stays portable |
| [ARINC 665 coverage](docs/arinc665-coverage.md), [615A codec](docs/arinc615a-codec.md), [615A engine](docs/arinc615a-engine.md), [615A coverage](docs/arinc615a-coverage.md) | The libraries, section by section |
| [The application](docs/app.md), [the generator](docs/media-gen.md), [the mock target](docs/mock-target.md) | The three programs, for developers |
| [The command adl_load](docs/load-command.md) | One operation on one target with no window: options, events, exit codes |
| [Design overhaul](docs/design-overhaul.md), [design system](docs/design-system.md) | The human-factors analysis and the shared look |
| [Translations](docs/translations.md), [translation glossaries](docs/translation-glossaries.md) | The eight languages, how a language is switched and the window mirrored, and the glossaries the drafts chose |
| [Roadmap](docs/roadmap.md), [licensing](docs/licensing.md), [repository settings](docs/repository-settings.md), [specs](docs/specs/README.md) | What is planned, licences, repository rules, the standards |

## Contributing

Pull requests from outside the project are not accepted for now; reports in an
issue are welcome. See [CONTRIBUTING.md](CONTRIBUTING.md). Commit messages and
pull requests carry no attribution of any kind; [docs/ci.md](docs/ci.md) says
how that is checked.

## Licence

GPL-3.0-or-later. See [LICENSE](LICENSE) and [docs/licensing.md](docs/licensing.md).
