# What has been checked

This page is for engineers, technicians and programmers. They must know in one place what the project checked in these programs and libraries, and what it did not check. The page defines the levels of evidence and sets each component against them. It lists the operating systems and RTOS ports. It also lists what is not done. Each entry comes from a page named adjacent to it or from the code and tests.

## In short

- **The project did not check anything against real equipment** ([the user's guide](user-guide/limits.md), [the README](../README.md#status)). It checked itself against one other implementation of the two standards, in the two directions ([below](#checked-against-another-implementation)).
- The tests are the project's own. A test has two ends: the library, and the simulated or mock target. The project wrote the two ends from the same reading of the standards. The tests show that the code does what that reading says. They cannot show that the reading is right.
- The automated tests run on Windows, Linux and macOS in continuous integration. The project used the programs by hand on Windows only.
- FreeRTOS and Zephyr ran on simulators only. No board ran them.
- The ESP32 example ran in an emulator. A different project loaded one ESP32-S3 board, one time ([An ESP32 board as a target](esp32.md)).
- The project builds the paid tools of Pro and Enterprise in a private repository. [One section](#the-paid-tools) of this page says what the project ran with them and what it did not run.

## The evidence levels

Levels 1 to 6 are checks that the project made itself, with code that it wrote. Level 7 is a check against something that the project did not write. The levels are not a ranking of the first six.

| Level | What it means | What it does not show |
| --- | --- | --- |
| 1. Unit-tested | A test program checks a piece of code against its contract. The test uses the standard's own numbers and examples. It uses the test vectors of RFC 1321 (MD5) and FIPS 180 (SHA-1). It uses round trips. It also uses each truncation, bit change and random input of a good file. The checks run with the sanitizers of the Debug build. For the programs, the level includes the windows that Qt Quick Test loads offscreen and drives | That the standard was read correctly |
| 2. Second implementation | A test compares the code with a second implementation of the same thing, written independently. The tests compare the ARINC 665 header file, batch file and list files with the output of Python scripts in `tests/golden`. They compare the 615A packets and protocol files in the same way. The comparison is byte for byte. The scripts share no code with the library. The simulated target and the mock target use `adl::arinc615a_mini` for TFTP. The project wrote it independently of the TFTP of the engine. The platform's conformance suite runs the same checks on the fake platform and on the real host | A misreading that the two implementations share. `adl::arinc615a_mini` uses the codec and the figures in `limits.hpp`. Because of this, no independent check covers the 2 second time-out, the retry count and the default block size |
| 3. Simulated target | The tests run full operations through the runner on the fake platform against the simulated target of `tests/engine`. The clock moves only when the test tells it. The network can lose, repeat and reorder datagrams, from fixed seeds. The target can, for example, wait, go silent, abort or send an incorrect checksum | That a real target behaves like the simulated one |
| 4. Loopback sockets | `loopback.integration` runs the loader's runner through the real host's UDP sockets on 127.0.0.1 against the mock target's engine | Anything between two machines. The mock target's TFTP is the same second implementation. This level checks the sockets and the runner. It does not check the decisions that the project made where the standard is unclear |
| 5. Full programs on Windows | The three programs run together on one Windows machine, and a script drives them through the full demonstration. The system tests also start each program on all three desktops. Each program must draw its first window and exit with 0 | Linux and macOS by hand. More than one machine |
| 6. Simulator | The platform conformance suite and the 615A engine tests run on an RTOS simulator. The simulators are FreeRTOS on its POSIX simulator port, Zephyr on `native_sim`, and Zephyr on QEMU. On QEMU, a Cortex-A9 runs the full suite and a Cortex-M3 runs a smoke program without exceptions | A board: interrupts, a real link, real flash |
| 7. A different tool | One of three things occurs. A different tool reads a media set that this project wrote. Or this project reads a media set that a different tool wrote. Or the project exchanges the 615A dialogue with the loader or target of a different author | Behaviour that the run did not exercise. The project did this one time, against one implementation ([below](#checked-against-another-implementation)) |

### How the tests were tested

The project also checked the tests. It broke the code on purpose and ran the tests. It broke the ARINC 665 library with 6 different errors. It broke the 615A codec with 25 different errors and the engine with 38. It made one break at a time.

The tests found all the breaks but one. At first, the tests missed 1 break in the codec and 6 breaks in the engine. The project added a test for each of those.

One engine break does not cause a test to fail. It is equivalent to the code as written. See [Testing](testing.md#breaking-the-code-on-purpose).

The coverage job fails if the portable code has less than 90% of lines or less than 80% of branches covered. The job also fails if the window-free logic of the programs has less coverage than a lower floor ([Testing](testing.md#coverage)).

## Components against the levels

The columns are the levels above. The table uses these entries.

- **yes** means that the pages named below say the project did it.
- **none** means that the project did nothing at this level.
- **n/a** means that the level does not apply to the component.
- **via X** means that the component runs in the tests of X and has no tests of its own at this level.
- **partly** means that the notes below tell you about the entry.

| Component | 1 Unit | 2 Second impl. | 3 Simulated target | 4 Loopback | 5 Windows | 6 Simulator | 7 A different tool |
| --- | --- | --- | --- | --- | --- | --- | --- |
| ARINC 665 library | yes | yes | through engine | through engine | through programs | not fully | yes |
| 615A codec | yes | yes | through engine | through engine | through programs | through engine | yes |
| 615A engine | yes | not fully | yes | yes | through programs | yes | yes |
| 615A target | yes | none | yes | yes | none | yes | yes |
| Runner | yes | none | yes | yes | through programs | yes | yes |
| Media tree | yes | none | n/a | n/a | through programs | n/a | yes |
| Loader (`adl_app`) | yes | n/a | yes | through runner | yes | n/a | none |
| Generator (`adl_media_gen`) | yes | n/a | n/a | n/a | yes | n/a | none |
| Mock target (`adl_mock_target`) | yes | n/a | yes | yes | yes | n/a | not fully |
| Platform layer (`adl::platform`) | yes | yes | n/a | yes | through programs | yes | none |

### Where each entry comes from

- **615A target.** Levels 1, 3 and 4: `tests/target` and `tests/loopback/target_command_test.cpp` ([The ARINC 615A target](arinc615a-target.md#what-has-been-run)). Level 6: the examples for Zephyr (`native_sim`) and FreeRTOS (the POSIX simulator), which `adl_load` loads in CI. Level 7: the loader of the other implementation did each operation against it, on Linux and on Zephyr.
- **Mock target.** Level 7 is `partly` because the other implementation ran against `adl_mock`, which has the same engine and no window.
- **ARINC 665 library.**
  - Levels 1 and 2: see [ARINC 665-3 coverage](arinc665-coverage.md#in-short) and [Testing](testing.md#golden-payloads).
  - Level 3: an upload loads a media set that `build_media_set` builds ([ARINC 615A engine](arinc615a-engine.md#what-has-been-checked-and-what-has-not)).
  - Level 4: the loopback test builds its load with the library.
  - Level 6: the simulators do not run `adl_unit_tests`, the tests of the codec and of ARINC 665. The library runs on the simulators in the engine tests ([Testing](testing.md#the-rtos-test-programs)). The Zephyr job on QEMU also compiles the library without exceptions.
  - Level 7: [the run against another implementation](#checked-against-another-implementation). Its media sets are test fixtures in `tests/fixtures/other_tool_sets`, and `tests/unit/other_tool_test.cpp` reads them.
- **615A codec.**
  - Levels 1 and 2: see [ARINC 615A codec](arinc615a-codec.md#what-has-been-checked-and-what-has-not).
  - The other levels are those of the engine.
  - Level 7: [the run against another implementation](#checked-against-another-implementation).
- **615A engine.**
  - Levels 1 and 3: see [ARINC 615A engine](arinc615a-engine.md#what-has-been-checked-and-what-has-not).
  - Level 2 is "partly". The simulated target's TFTP is a second implementation of the transfer, but the state machines and operations have no second implementation.
  - Level 4: `loopback.integration`, through the runner.
  - Level 6: the RTOS test programs run everything that `adl_engine_tests` runs ([Testing](testing.md#the-rtos-test-programs)).
  - No job runs the tests of the 615A code with exceptions and RTTI switched off ([ARINC 615A-3 coverage](arinc615a-coverage.md#not-yet-verified)).
- **Runner.**
  - Levels 1 and 3: the engine tests run full operations through the runner on the fake platform.
  - Level 4: `loopback.integration`.
  - Level 6: see [Testing](testing.md#the-rtos-test-programs).
  - The project did not measure how the time-outs behave on a desktop that can be late.
- **Media tree.**
  - Level 1: `media_tree_test` ([Testing](testing.md#what-there-is)).
  - The folder layout is the project's own. [One other tool](#checked-against-another-implementation) read the trees that the project wrote.
- **Loader.**
  - Levels 1 and 3: see [The application](app.md#what-has-and-has-not-been-checked).
  - Level 4: the integration test runs the runner, not the window.
  - Level 5: a script drove the window on a real Windows desktop, against the mock target on the same machine ([The application](app.md#what-has-and-has-not-been-checked)).
  - Persons use the programs by hand on Windows. Linux and macOS build and run their tests in CI. Nobody drove the windows on Linux or macOS ([Where files go, and limits](user-guide/files-and-limits.md#what-has-not-been-checked)).
- **Generator.**
  - Levels 1 and 5: see [The media set generator](media-gen.md#what-has-and-has-not-been-checked).
  - A generated set reads back with no findings. The loader's own media set summary accepts it.
- **Mock target.**
  - Levels 1, 3, 4 and 5: see [The mock target](mock-target.md#what-has-and-has-not-been-checked).
  - It is not a real target.
  - FIND between the loader and the mock target on one machine does not work on Windows. For this reason the operator names the target by hand in the demonstration.
- **Platform layer.**
  - Levels 1, 2, 4 and 6: see [Testing](testing.md#the-fake-and-the-conformance-suite) and [Platform abstraction](platform-abstraction.md#the-freertos-and-zephyr-ports).
  - The conformance suite runs each check on the fake and on the real host of the platform.

## Operating systems and RTOS ports

| Platform | Status | What has run |
| --- | --- | --- |
| Windows | Supported | CI builds and tests it with MSVC, in a Release build and in a build with AddressSanitizer. The release workflow builds, tests and packages the Release preset. The project used it by hand |
| Linux | Supported | CI builds and tests it with GCC (Release and Debug) and with Clang (AddressSanitizer with UBSan, and ThreadSanitizer). The maintainer ran it in a container (GCC 15, Debug with AddressSanitizer and UBSan, and Release). Nobody drove the windows by hand |
| macOS | Supported, not tried by hand | CI builds and tests it with AppleClang, in a Release build. Nobody ran it on a Mac by hand |
| FreeRTOS | Experimental | CI builds it. The conformance suite and the 615A engine tests run on the kernel's POSIX simulator port. The setup is FreeRTOS-Kernel V11.2.0, lwIP 2.2.1 through its loopback interface, and littlefs on a RAM block device. CI also builds the example target and loads it with `adl_load`. Nobody built it with an embedded toolchain |
| Zephyr | Experimental | CI builds it. The conformance suite and the 615A engine tests run on `native_sim` (Zephyr 4.4.2, its own IPv4/UDP stack through its loopback interface, littlefs on simulated flash). The full suite also runs on QEMU as a Cortex-A9 with the Zephyr SDK's own toolchain. A smoke program runs on a Cortex-M3 without exceptions. CI also builds the example target and loads it with `adl_load`. No board ran it |
| ESP32-S3, ESP32-P4 (ESP-IDF v6.1) | Experimental | CI builds the component and the example for the two chips. It loads an ESP32-S3 in Espressif's emulator with `adl_load`. The conformance suite does not run on it. A different project loaded one ESP32-S3 board, one time. Nothing loaded an ESP32-P4 ([An ESP32 board as a target](esp32.md#not-done-and-not-known)) |
| QNX Neutrino | Port written | Code is there. The selector accepts it only if you give `-DADL_ACCEPT_UNBUILT_PLATFORM=ON`. The Enterprise target example for QNX builds with QNX SDP 8.0 for `aarch64le` and `x86_64`. In an `x86_64` virtual machine, `adl_load` found that target, read its configuration, uploaded a load and downloaded a file. Nothing ran on a board |
| INTEGRITY 5.0.8 (GHS) | Unbuilt | Code is there. Nobody compiled or ran it. No GHS toolchain is there on the project's machines |
| INTEGRITY-178B (GHS) | Unbuilt | Code is there. Nobody compiled it. `Threading::spawn` and the `FileSystem` are `unsupported` on purpose |
| VxWorks | Port written | No code in this repository. A build stops with an explanation. The Enterprise target example for VxWorks has a port of its own. It builds with the VxWorks SDK for the Raspberry Pi 4. It did not run |

"Experimental" is a status of its own. It is more than unbuilt code, because the code compiles and a test suite passes on it in CI. For the ESP32, CI loads the example in an emulator in the place of the suite. It is less than supported, because CI ran the code only on a simulator. The sources are [Platform abstraction](platform-abstraction.md#what-is-verified-and-what-is-a-design) and, for the INTEGRITY ports, [Green Hills INTEGRITY](platform-ghs.md).

### What CI and the release workflow build and run

| Desktop | CI, before a change merges | Release workflow |
| --- | --- | --- |
| Windows | `Windows (MSVC, Release)` and `Windows (MSVC, ASan)` on `windows-2025-vs2026`. The two build without warnings (`/W4 /WX`) and run all of ctest | `Windows (MSVC, Release)`: builds `windows-msvc-release` and runs ctest (each tier) on the optimised build. Then it packages the build, unpacks the package and starts the programs with no Qt in the environment. It also makes the installer, and installs, upgrades and removes it |
| Linux | `Linux (GCC, Release)`, `Linux (GCC, Debug)`, `Linux (Clang, ASan and UBSan)` and `Linux (Clang, TSan)` on `ubuntu-26.04`. All build without warnings and run ctest. The ThreadSanitizer job does not include the tests that run Qt threads. `Coverage (Linux, GCC)` also enforces the coverage minimum | `Linux (GCC, Release)`: as above for `linux-gcc-release`. It also makes the `.deb` and the `.rpm`, and installs, runs and removes them in containers of Ubuntu 24.04, Ubuntu 26.04, Debian 13 and Fedora |
| macOS | `macOS (AppleClang, Release)` on `macos-26` (Apple silicon). It builds without warnings and runs all of ctest | `macOS (AppleClang, Release)`: as above for `macos-clang-release` |

A pull request that is ready for review runs only some of these jobs. The merge queue runs all of them. The release workflow also builds a program against the development package and writes the software bill of materials. On a version tag it signs and attests the files. The three simulator jobs (`Zephyr (native_sim)`, `FreeRTOS (POSIX simulator)` and `Zephyr (QEMU, SDK toolchain)`) are not required checks. The sources are [CI](ci.md#the-jobs-in-ciyml) and [Releasing](releasing.md).

## Checked against another implementation

On 2026-12-10 the project ran its programs against Thomas Vogt's tool suites for [ARINC 665](https://git.thomas-vogt.de/avionics/arinc-665) (commit `b2ffa0a`) and [ARINC 615A](https://git.thomas-vogt.de/avionics/arinc-615a) (commit `44f816d`). They are open source, and their author wrote them independently of this project. The project made a one-line change so that they compile with GCC 14. Then it ran them as programs. None of their code is in this project.

| What ran | Result |
| --- | --- |
| Their tool reads media sets that `adl_make_set` and `adl_write_payloads` wrote | Passed |
| This project reads media sets that their tool wrote, and also one with two members | Passed |
| `adl_load` against their example target: FIND, Information, Upload, the two types of Download | Passed |
| Their command-line loader against `adl_mock`: the same operations | Passed |
| Their loader against [the new target](arinc615a-target.md), on Linux and on Zephyr in `native_sim` | Passed |
| A media set from each side, loaded by the other side's loader | Passed |
| The `checksum` option with each of its five types, the `port` option, and user defined data in a download list | Passed |
| Wireshark's ARINC 615A decoder reads the captured traffic, with no malformed packet | Passed |

The first run did not pass everything. It found these faults in this project. All of them are corrected.

- The list of a media defined download of two or more files was laid out incorrectly. Because of this, the two sides could not download more than one file by name from the other.
- The loader refused a file that arrived before the target's acknowledgement of the loader's list.
- The mock target read only the first load of an upload of two, and said the upload was complete.
- The mock target requested files with the header file's check value, not the 16-bit CRC.
- The library refused a two-member set in which each member lists only its own list files. It reads the set and reports a finding.
- A sample media set had a batch that named a load the set did not have.

Where the standards are unclear, the two implementations agree on these selections:

- the order of the files in the Load CRC (header, data, support)
- the layout of the entry of a support file
- the length of a text in a protocol file includes its terminator
- the first status file has number 0
- the form of the value of the checksum option
- the form of a ratio

Media sets that the other tool wrote are test fixtures in `tests/fixtures/other_tool_sets`. The tests of `tests/unit/other_tool_test.cpp` read them in each CI build. `PROVENANCE.txt` in that folder records how the project made them.

**What this does not show.** It is one other implementation, by one author. Its target is an example program and not a piece of equipment. The runs did not exercise WAIT, abort, refusal, lost datagrams or time-outs. They also did not exercise Supplements 2 and 4 of ARINC 615A.

## What is not done

### Real equipment and other tools

- The project ran no ARINC 615A operation against real equipment. This includes FIND, Information, Upload and Download ([Testing](testing.md#known-gaps) and [Where files go, and limits](user-guide/files-and-limits.md#what-has-not-been-checked)).
- No tool that is used on an aircraft programme read a media set from this project, or wrote one that the project read.
- The project made its own selections where the standards are not clear. [ARINC 665-3 coverage](arinc665-coverage.md#places-the-standard-is-unclear), [ARINC 615A codec](arinc615a-codec.md#places-the-standard-is-unclear) and [ARINC 615A-3 coverage](arinc615a-coverage.md#places-the-standard-is-unclear) list the selections. The first selections to confirm against a real device are these:
  - ARINC 665: the order of the files in the Load CRC, which one other implementation shares.
  - The codec: the status codes and the FIND manufacturer code. One other implementation shares its text lengths and checksum values.
  - The engine: the time-outs applied to `.LNO`, `.LCL` and `.LNL`.
- The project did not confirm which check value a real target requests each file of an upload. It also did not confirm how a real target forms its `THW_ID_POS` ([Where files go, and limits](user-guide/files-and-limits.md#what-has-not-been-checked)).
- The random reference files of ARINC 665-3 Appendix L (T05 to T10) are not in the standard. The tests do not check their CRCs. The tests check manufacturer's codes for form only ([ARINC 665-3 coverage](arinc665-coverage.md#not-yet-verified)).

### The paid tools

The project builds the Pro and Enterprise tools in a private repository. This is what the project ran.

- **All of them.** CI tests them on Windows and Linux. They drive the Community commands `adl_load` and `adl_mock`. The project did not run them on macOS or against real equipment.
- **The rig, records, lab and media tools** (`adl_rig`, `adl_records`, `adl_lab` and `adl_media`). Their tests run against stand-ins for the Community commands. The project also ran each of them by hand against the real Community commands on Windows, and corrected the faults that it found.
- **The conformance kit** (`adl_conformance`). On one Windows computer, on loopback, the kit ran each case on each operation it applies to. It ran them against `adl_mock --scenario` and `adl_load --scenario` of version 0.1.2. That was 131 runs. Of these, 88 had the correct result. 41 only say what occurred. 1 result was different from the correct result. For 1 run, the kit could not judge the result. The project then ran the full library again in WSL Debian (GCC 14) on the same computer, with the same counts. The project did not run it on macOS or on a Linux computer that is not WSL. It did not run it against a target other than `adl_mock`, or against a loader other than `adl_load` ([the conformance kit](conformance-kit.md)).
- **The qualification kit generator** (`adl_qualkit`). It ran one time on a checkout of the public `develop` branch, and its author read the result. No assessor saw the kit. The kit has templates for the seven items that persons write. The project has drafts of these items. No person reviewed the drafts ([the qualification kit](qualification-kit.md)).
- **The platform pack** (`adl_platform`). The project ran the tool on the Windows platform of the public `develop` branch (commit 3de348d, MSVC 19.51, Debug). `check` found 0 errors and 0 warnings. `run` passed 79 of 79 tests of the platform suite in 78.8 seconds. It also passed 79 of 79 on a copy of the Windows platform that is not in the checkout. On Linux (Debian 13 in WSL2, GCC 14.2), 78 of 79 tests passed. The one that failed sends a datagram of 8196 bytes through the loopback address. That WSL2 computer used the mirrored network mode. In that mode, the kernel did not supply a UDP datagram larger than 1472 bytes. A short Python program that is not part of this project showed the same result. The same test passes in CI on Ubuntu. On Linux, it also built and ran the FreeRTOS test project (POSIX simulator) and the Zephyr test project (`native_sim`), and their tests passed. It did not run with QNX, INTEGRITY or VxWorks, with a run-prefix, on a board, or with an embedded toolchain. The tool used for the sample run was a development build, which checks no licence ([the platforms page](platforms.md)).

### Conditions not tried

- A media set of many gigabytes, a very slow or lossy network, and a target that is busy with a different loader.
- FIND with more than one network adapter, or across routers.
- The windows at scales other than 100%, keyboard use and screen readers other than for the controls' accessible names.
- The translations. A machine drafted the first versions of seven of the eight languages. No speaker read them ([Translations](translations.md)).
- Timing on a real-time system. The tests run the time-outs on a clock that moves only when the test tells it ([ARINC 615A-3 coverage](arinc615a-coverage.md#not-yet-verified)).

The sources for this group are [Where files go, and limits](user-guide/files-and-limits.md#what-has-not-been-checked), [The application](app.md#what-has-and-has-not-been-checked), [The mock target](mock-target.md#what-has-and-has-not-been-checked) and [The media set generator](media-gen.md#what-has-and-has-not-been-checked).

### In the tests

- No job runs the 615A tests with exceptions and RTTI switched off. The Zephyr job on QEMU compiles the libraries that way for a Cortex-M3 and runs only a platform smoke program. No job builds them that way with a desktop compiler ([ARINC 615A codec](arinc615a-codec.md#shape) and [Testing](testing.md#known-gaps)).
- The loopback test does not include FIND through real sockets. This is because two sockets that share port 1001 on one machine are not reliable on each platform ([Roadmap](roadmap.md#4-the-application)).
- The conformance suite cannot show a data race. The tests do not ask a real allocator for a quantity of memory that is too large, with the sanitizers ([Testing](testing.md#known-gaps)).

### Platforms and embedded targets

- FreeRTOS and Zephyr: no board ran them ([Platform abstraction](platform-abstraction.md#the-freertos-and-zephyr-ports) and [Roadmap](roadmap.md#6-an-embedded-target)). These items continue to be open:
  - Interrupt latency.
  - A real link (FIND's broadcast that goes out of a machine, a 65 KB datagram that the network fragments on the wire).
  - Real flash.
  - A priority plan that the project makes final after a check with the threads of the network stack.
  - A FreeRTOS build with an embedded toolchain.
- Nobody compiled the two INTEGRITY ports. VxWorks has no code in this repository. The port of the Enterprise example builds and did not run.
- "No allocation after start-up" is a goal and is not a fact. `adl::arinc665` allocates. The platform layer also allocates for each handle ([Platform abstraction](platform-abstraction.md#gaps-and-risks)).

### Packages and profiling

- The project does not ship these items ([Releasing](releasing.md#what-is-not-shipped-and-why)):
  - An AppImage.
  - An Authenticode signature that Windows trusts and a Developer ID signature.
  - Notarisation.
  - Builds for architectures other than Windows x86-64, Linux x86-64 and macOS arm64.
- The profiling work that is not done has three items ([Roadmap](roadmap.md#5-profiling)):
  - A trace of an I/O-bound upload of a media set of many gigabytes.
  - The target's transfer timing through a real network.
  - GPU zones.
