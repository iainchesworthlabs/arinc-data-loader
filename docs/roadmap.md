# Roadmap

This page lists what the project built and what it plans, in the order that the project intends to do the work.

## 1. The foundation (done)

- A CMake build for Windows, macOS and Linux, with presets, vcpkg, Catch2,
  sanitizers, coverage and warnings as errors.
- The platform section: CMake selects the operating system, with no `#ifdef`
  anywhere ([platform isolation](platform-isolation.md)).
- CI and the repository rules: trunk-based development, no attribution in commits or PRs,
  formatting, platform isolation ([CI](ci.md)).

## 2. ARINC 665 (written, checked against one other tool)

The data format of `docs/specs/665-3.pdf`, all of it: loads, batch files, media
sets and their lists, labels, part numbers, CRCs and check values. The code writes,
reads and verifies this format. The project compared it byte for byte with a second
implementation that the project wrote from the standard's tables.
See [ARINC 665 coverage](arinc665-coverage.md).

A program can put a media set on a disk. `adl::media_tree` (`libs/media_tree`) writes the
members of a set to a directory tree, with one directory for each member. It also reads a set
back from a directory tree. It maps the standard's backslash pathnames to native paths. It uses
`std::filesystem` only, so it is not platform code. `adl::arinc665` stays free of file I/O.

`adl_write_payloads` (`apps/write_payloads`) writes the sample media sets of `adl::samples` to a
directory. The sets are the golden scenario and the ARINC 615 and Boeing 777 layouts of Appendix F.
They are for trials with other loaders and for the 615A work to load.

`adl_make_set` (`apps/make_set`) makes a media set from a description file. It also says what a media set
holds ([the command line](user-guide/command-line.md)).

These items are not done:

- **Check it against a tool in service.** The library reads the media sets of [one other implementation](status.md#checked-against-another-implementation),
  and that implementation reads ours. A tool that aircraft programmes use has not been tried.
- The Appendix L reference files that do not have a full description (T05 to T10).

## 3. ARINC 615A

`libs/arinc615a` is the protocol engine over TFTP and UDP, from `docs/specs/615A-3.pdf`. It has the Find,
Information, Upload and Download operations. It loads what `adl::arinc665` makes. The project built it
in three pull requests, all done:

1. **The platform abstraction (done).** Interfaces for files, memory, threads and priorities, a clock, UDP
   and message queues. The project implemented them for Windows, Linux and macOS, with a fake platform and a
   conformance suite. The project ported the platform layer to FreeRTOS and Zephyr and tested the ports on
   simulators. The project wrote or designed the platform layer for QNX, the INTEGRITY ports and VxWorks
   ([platform abstraction](platform-abstraction.md)). Section 6 says where each stands.

    Because the transport is an interface, the engine does not include a socket header. The project can test
    the engine against a simulated target on the fake network.
2. **The TFTP codec and the 615A messages (done).** `adl::arinc615a` has the packets of RFC 1350. These have
   the options of RFC 2347 to 2349. They also have the 615A options: the checksum and port options, and the WAIT
   and ABORT error texts. It also has the FIND packets and the protocol files. The files are `.LCI`, `.LCL`, `.LCS`,
   `.LUI`, `.LUR`, `.LUS`, `.LND`, `.LNR`, `.LNS`, `.LNO`, `.LNL` and `.LNA`.

    The codec writes the packets and files into caller-supplied buffers and reads them back as checked views. It does
    not allocate memory, throw exceptions or use RTTI. The project tested it in the same way as the 665 formats, against
    an independent writer. [The codec](arinc615a-codec.md) lists the places where the standard is unclear and what the
    project selected. It is checked against [one other
    implementation](status.md#checked-against-another-implementation).
3. **The engine, the runner and the coverage page (done).** This part has three things:

    - The sans-I/O core in `adl::arinc615a`. It has a TFTP client and server with the options, WAIT and ABORT,
      the Sorcerer's Apprentice fix and the time-out and retry of Attachment 4. It has the Information, Upload
      and Download operations with status files. It has the 13 second time-out, the exception timer, the abort
      paths and a protocol version check. It has FIND as a client.
    - `adl::arinc615a_runner` on `adl::platform`.
    - An end-to-end test against a simulated target on the fake platform. The test does a full load of a media
      set built with `build_media_set` and a download back. It uses loss, duplication, reordering, WAIT, ABORT
      and silence, with fixed seeds.

    [The engine](arinc615a-engine.md) and [the coverage page](arinc615a-coverage.md) describe this work. It is
    checked against [one other implementation](status.md#checked-against-another-implementation), and against no real equipment.

The 615A work continues to have these items:

- **Check it against a real target or loader.** [The coverage
  page](arinc615a-coverage.md#places-the-standard-is-unclear) and [the codec
  page](arinc615a-codec.md#places-the-standard-is-unclear) list the selections that are most likely to be
  different.
- **A CI job that builds the library with `-fno-exceptions -fno-rtti` on a desktop compiler.** The project wrote the
  library for these options. The `Zephyr (QEMU, SDK toolchain)` job builds it in this way for a Cortex-M3.
- **A target on a board.** The target side is built: `adl::arinc615a_target`, the command
  `adl_target` and examples for Zephyr and FreeRTOS ([the ARINC 615A target](arinc615a-target.md)). It has
  run on a desktop and in the two simulators, against this project's own data loader and
  [one other](status.md#checked-against-another-implementation).

Release 1.0.0-alpha.2 was the first release with the target side. `adl_target` is not in the release packages.
You build it from the source.

Stage 1 continues to have the ports for QNX, INTEGRITY and VxWorks (section 6).

## 4. The application

The Qt 6.12 application in `apps/app` (Qt Quick) is a thin layer on the libraries. Qt does not come from
vcpkg. It is the prebuilt kit that `cmake/FindQt6.cmake` finds through `QT_ROOT_DIR`. The platform fragments
declare where each system keeps Qt. They also declare the two hooks that the application uses
(`adl_platform_configure_app`, `adl_platform_deploy_qt_runtime`).

On the three desktop legs, CI installs the kit with a pinned install script. The script checks each archive
against a pinned SHA-256. CI builds the application with `-DADL_BUILD_APP=ON`. The project built the
application in slices. [The application](app.md) says what each slice does.

1. **The skeleton and the engine bridge (done).** The engine runs on a thread of its own. It has a queued signal
   route to the window and an atomic abort. The project tested it headless against the simulated target.

    The window reads a media set from a directory (shown, not used at that time). It runs FIND and gets a target from
    the list or from what you type. It runs an Information operation with an abort button. It shows the target's status
    files and notices in an activity log, and it shows the target's list of hardware and parts.

    The tests load the window offscreen.
2. **Upload (done).** The operator ticks the loads of the media set in the window, and the application loads
   them to the target. The slice has a `FileSource` on the media set's directory tree. The `FileSource` makes
   an index from `FILES.LUM`. It tells files apart by the CRC in the request. It reads the files through the
   platform's file system.

    The slice also has an `UploadOperation` for the ticked loads. It shows progress for the list and for each
    load from the upload status files. It has the abort button. It reports the outcome. A load that the target
    failed makes the operation a failure.

    The project tested the slice through `LoaderModel` and the window against the simulated target.
3. **The full job of the operator (done).** This slice is the window around the two operations. It has:

    - preferences that persist:
        - the last media set opened again at start-up
        - a default target
        - the loader's control port
        - if FIND runs before an operation with no selected target
        - if the loader checks a selected set at the same time
        - the log capacity
    - properties for the media set (identity, loads, each file of `FILES.LUM`, the findings) and for the
      selected target (its FIND answer)
    - a validation gate
    - error handling that says what failed and, if the cause is clear, what to do about it

    In the validation gate, reading the set is checking it. The operator cannot upload an unreadable set. Findings are
    warnings. A re-check finds files that changed on disk. The project tested the slice through `LoaderModel`
    and the window ([the application](app.md)).
4. **The media set generator (done).** `apps/media_gen` is a second Qt application. In it, the operator picks
   files from disk and describes the load and the media set. Then the operator generates the directory tree that the
   loader opens. The project built it with `adl::arinc665` and `adl::media_tree`. It verifies the result by reading
   it back. The tests read the result through the loader's own summary ([the generator](media-gen.md)).
5. **The mock target (done).** `apps/mock_target` is a third Qt application. It is a 615A target through real sockets.
   With it, a person can demonstrate the dialogues from end to end without an embedded box. The dialogues are FIND,
   Information, Upload, the two Download modes and aborts. In an Upload, the mock target checks the checksums and
   stores the files to disk.

    The mock target also has failure injections that show how the loader handles failures
    ([the mock target](mock-target.md)). Its engine runs in the tests against the loader's real engine on the
    fake platform. The loader's TFTP and the mock target's TFTP share no code. The mock target's TFTP is
    `adl::arinc615a_mini`, extracted from the tests.
6. **Download in the window, the loopback test, and the dark/keyboard pass (done).** This slice has three
   parts:

    - The Download operation in the two modes: media defined, and operator defined through the engine's
      deferred selection. "Choose none" cancels the operation as the standard says. The window writes the
      files to a fresh `DNLD_DATA_<THW_ID_POS>_<number>` directory ([the application](app.md)).
    - An integration test that runs the loader's runner through real sockets against the mock target's engine on
      127.0.0.1. The test does Information, Upload byte for byte, the two Download modes and an abort. The
      test is `loopback.integration` ([the mock target](mock-target.md)).
    - A dark-scheme and keyboard pass of the loader (shortcuts, initial focus, the focus ring), with automated
      tests. The offscreen tests render the two schemes for all three windows.

    The generator and the mock target use the same controls. The keyboard pass does not cover them. The
    windows have no menus. The project did not try a screen reader ([the keyboard page](user-guide/keyboard.md)).
7. **The window's minimum set (done).** The project brought the design layer that the sibling applications
   must the loader. The layer has these parts:

    - one design-token file (`Theme.qml`)
    - a small component library on it, in `libs/ui/qml` (for example `AppButton`, `SegmentedControl` and
      `FocusRing`)
    - a first-run screen that sets the essentials one time
    - the address and `<THW_ID_POS>` of the last operation, which the loader remembers across sessions
    - the language machinery, with `qt_add_translations` on an English catalogue
    - a `LanguageManager` that persists the selection, follows the system locale, sets the layout direction
      and retranslates the window while the loader runs

    The QML is a static module library. The application and the window's test link it, so the test
    runs what ships ([the application](app.md)).

The application continues to have these items:

- Review of the draft translations with speakers.

    The three programs have the eight languages (English, French, Spanish, German, Yiddish, Hebrew,
    Simplified Chinese and Japanese). They have the pipeline, a picker in each window and the retranslation
    of the window while the program runs. The right-to-left scripts mirror the window. Each message has a
    translation in each language.

    The seven translations are machine drafts. No speaker read them ([translations](translations.md)).
- FIND through real sockets in the loopback test. The standard fixes FIND to port 1001 on the two ends. Two
  sockets that share a port on one machine are not reliable on each platform. Because of this, the loopback
  test covers the operations and names the target by hand. A FIND case can join the test if the reuse
  behaviour proves portable.

## 5. Profiling

The project uses Tracy 0.15.1 as an opt-in build. `cmake/Tracy.cmake`, the `profiling` vcpkg feature
and `-DADL_ENABLE_TRACY=ON` are the switch. The zones are in the libraries, the
application's engine and window, and its frame loop. The frame loop has frame marks, the frame interval
and the render thread's time as plots.

The trace work itself is not done. The work is an
I/O-bound upload of a many-gigabyte media set, the target's transfer timing through a
real network, and the GPU zones. The graphics API's own
instrumentation is necessary for the GPU zones. [Profiling](profiling.md) says what the project instruments and how to record a trace
with the CLI tools and without the GUI profiler. Nothing that ships opens
Tracy's listener.

## 6. An embedded target

The goal of this stage is a build of the loader library for an embedded RTOS. The first concrete attempt
is the **Green Hills INTEGRITY support** ([the GHS review](platform-ghs.md)). It has two ports: `ghs508`
(INTEGRITY 5.0.8, on the shared POSIX sources) and `ghs178b` (INTEGRITY-178B, a native port). The two
are unbuilt. The support also has `cmake/FindIntegrity.cmake`, `cmake/FindIntegrity178.cmake`, the GHS
toolchain files and presets. VxWorks 178C stays the design target that it was.

The design of the platform layer fits all of them ([platform abstraction](platform-abstraction.md)).
The state of each is:

- a design for VxWorks
- code for QNX
- code for INTEGRITY that was not compiled
- **FreeRTOS and Zephyr (lwIP and littlefs for FreeRTOS, and Zephyr's own stack and `fs_*` for Zephyr),
  built and tested on simulators in CI**
- a selector that accepts `-DADL_TARGET_PLATFORM`

CI also builds the example targets in `examples/zephyr` and `examples/freertos`. `adl_load` loads each one on
its simulator.

The purpose of the structure is to make each of them a new platform and not a new codebase.

Tests on a board are not done for FreeRTOS and Zephyr. These are the steps:

- Run the suite on a board.
- Do a check of the priority plan with the threads of the network stack, and make it final.
- Put the loader and a target on a real link (FIND's broadcast, fragmentation of a 65 KB block).
- Run on real flash.
- For FreeRTOS, build the libraries with a cross toolchain (the Zephyr job builds them with the cross
  toolchain of its SDK).
- If the product has the alternatives, add FreeRTOS+TCP and a FAT file system as ports of
  `network_freertos.cpp` and `files_freertos.cpp`.

The remaining part of the work is:

- An implementation of each platform interface in `libs/platform/vxworks`, with a toolchain file for the
  cross compiler. The fragment and the branch in `cmake/Platform.cmake` are there. First, find out which
  APIs the 178C profile permits (sockets, a file system, `pthread`, dynamic allocation after start-up). Make
  the priority plan final. The two points are open.
- The libraries built to the rules of that target.

    That probably means no exceptions, no RTTI and no heap after start-up. Each of these is a
    constraint that `adl::arinc665` does not obey at this time. The model types hold
    `std::string` and `std::vector`. The library uses `std::expected` and `std::variant`,
    so the standard library must have them.

    The library returns errors as values, calculates its CRC tables at compile time, has no
    static initialisation and no `iostream`. These are steps in that direction.

    The project wrote the platform layer and the 615A engine for no exceptions, no RTTI, caller-supplied
    buffers and a sans-I/O core. The 615A codec obeys all four. It does no I/O, allocates nothing, throws
    nothing and does not use RTTI. The Zephyr job for a Cortex-M3 builds it with exceptions and RTTI off. No
    job builds it this way with a desktop compiler.
- A CI job that builds the library for the target with those constraints on. The job makes sure that the
  constraints hold.

This page does not decide what the code must have for the certification of the target.

## 7. Around the edges (done)

`release.yml` builds, tests and packages the Release presets on the three
desktops. It also writes the SBOM, signs, attests and drafts a release
([Releasing](releasing.md)).

On each pull request, CI builds the pages in `docs/` into a site in strict mode. CI publishes the site from
the branch `site` ([CI](ci.md#documentation-site)). A final release moves `site` to its tag. Between
releases, CI publishes each change of the site pages that merges into `develop`. CI enforces the coverage
minimum (90% lines, 80% branches). It also enforces the UI and system suites. clang-tidy runs nightly with
MSVC Code Analysis, CodeQL and Clang's sanitizers ([static-analysis.md](static-analysis.md)).
[Releasing](releasing.md#what-is-not-shipped-and-why) lists what a release does not contain: an AppImage, a
trusted Authenticode signature and a Developer ID signature.

## 8. Commands and editions (done)

The release 1.0.0-alpha.1 is a pre-release, published on 2026-12-09. It added four commands that have no window:

- `adl_load` runs one operation on one target ([the command](load-command.md)).
- `adl_mock` is the mock target.
- `adl_make_set` makes a media set.
- `adl_licence` shows and manages the licence on the computer ([your licence](user-guide/licence.md)).

The release also added scenario files, which make the loader or the mock target do something incorrect on
purpose. It added the licence and the editions too. The paid tools of Pro and Enterprise are not in this
repository ([Pricing](pricing.md)).

Release 1.0.0-alpha.2 added the target library. Release 1.0.0-rc.1 (2026-12-17) added the Pro tools window of the
loader ([Pro tools](user-guide/pro-tools.md)). Release 1.0.0-rc.2 added the installers. Release 1.0.0-rc.3
corrected them. Release 1.0.0-rc.4 added the ESP32 target. Release 1.0.0 (2027-01-02) is the final release of these.
