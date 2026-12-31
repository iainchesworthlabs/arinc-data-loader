# Testing

The suite has three tiers. CTest gives a label to each tier.

| Tier | Label | What it is |
| --- | --- | --- |
| Unit | `unit` | One piece of code against its contract. The pieces are the ARINC 665 library, the 615A codec, the media tree, the samples, and the platform types and the fake. They are also the application's models, settings and plain functions, and the cores of the media set generator and the mock target |
| Integration | `integration` | Pieces of code together. The 615A engine and runner run against the simulated target on the fake platform and through real loopback sockets. The platform conformance suite runs against the real host. The target library and the mock target's engine each run against the loader's engine |
| System | `system` | What a user runs. These are the three application programs, started as processes. Each must draw its window and exit 0. They also include the windows loaded offscreen and driven through Qt Quick Test, the commands (`adl_load` against `adl_target`, for example), the payload writer and the build checks. Some tests of full operations have the two labels, `integration` and `system` |

The tests are Catch2 and QtTest/Qt Quick Test programs, and checks about the
build itself and runs of the `adl_write_payloads` program. They run in CI on
Windows (MSVC), Linux (GCC) and macOS (AppleClang). Locally, the tests ran on
Windows, and on Linux in a container.

## Running them

After a build (see [Building](building.md)), use these commands:

```sh
ctest --preset windows-msvc-debug              # or linux-gcc-debug, macos-clang-debug
ctest --preset windows-msvc-debug -R platform  # names containing "platform": the build checks and a few platform tests
ctest --preset windows-msvc-debug -R tools     # just the payload writer
ctest --preset windows-msvc-debug -R docs      # the link and path checks of the Markdown files
ctest --preset windows-msvc-debug -L unit      # one tier
ctest --preset windows-msvc-debug -L integration
ctest --preset windows-msvc-debug -L system
ctest --preset windows-msvc-debug -L ui        # the tests that load or drive a window
```

The `perf` label marks the benchmarks of the `linux-perf` preset ([Performance](performance.md)). The `fuzz` label marks
the replay of the fuzzers' seeds and past crashes. Only the `linux-fuzz` preset registers it ([Fuzzing](fuzzing.md)).

The `ui` label is a second label, together with the tier label. The `ui.*` tests, `app.qml`, `media_gen.qml` and
`mock.qml` have it. They must have the Qt kit.

The same three tiers have build targets:

```sh
cmake --build --preset windows-msvc-debug --target check-unit
cmake --build --preset windows-msvc-debug --target check-integration
cmake --build --preset windows-msvc-debug --target check-system
```

`catch_discover_tests` registers each Catch2 `TEST_CASE` with CTest by name. Because of this, the CTest output names
a failing case. `ctest --preset <preset>` shows the output of each case that fails. To run the unit-test program
directly with Catch2's own filters, use these commands:

```sh
build/windows-msvc-debug/bin/adl_unit_tests --list-tests
build/windows-msvc-debug/bin/adl_unit_tests "[golden]"
build/windows-msvc-debug/bin/adl_platform_tests "[conformance]"
build/windows-msvc-debug/bin/adl_engine_tests "[operation]"
```

The primary test programs are `adl_unit_tests`, `adl_platform_tests` and `adl_engine_tests`. `adl_unit_tests` tests
the ARINC 665 library, the 615A codec, the media tree and the samples. `adl_platform_tests` tests the platform layer:
its portable types, the fake platform and the conformance suite. `adl_engine_tests` tests the 615A engine, the runner
and the full operations against a simulated target on the fake platform.

Some more test programs have no Qt in them. These are some of them:

- `adl_target_tests` (the target library) and `adl_target_system_test` (`adl_load` against `adl_target`)
- `adl_load_tests`, `adl_load_command_tests` and `adl_load_system_test` (the command `adl_load`)
- `adl_mock_tests` and `adl_mock_core_tests` (the engine, link and folders of the mock target)
- `adl_mock_cli_tests` and `adl_mock_command_test` (the command `adl_mock`)
- `adl_loopback_test` (the loader against the mock target through real sockets)

With `ADL_BUILD_APP=ON`, there are more test programs. These are `adl_app_tests` and `adl_ui_tests` (the
application's logic and its window), `adl_window_state_tests`, `adl_mock_model_test` and `adl_gen_tests`. The
three offscreen QML programs and the system smoke tests in `tests/system` are also there.

Two things cause problems in a confined shell. A confined shell is a container that lets a process write only in the
source tree, or the Windows sandbox. These two problems are not test failures:

- Catch2 finds each test when the build links the test program. It runs the program and writes the list to
  `%TEMP%` (or `$TMPDIR`). If the shell refuses writes to folders that are not in the tree, point TMP and TEMP at a directory in the
  build tree. Do this before you configure. If you do not, the build stops with "Error listing tests from
  executable" and no output.
- `platform.selector` configures and builds a probe with the MSVC toolchain. The build must have `rc.exe` on PATH.
  Run `ctest` from a Visual Studio developer shell.

The window's tests run offscreen (they do not use a desktop). The environment of the test
sets `QT_QPA_PLATFORM=offscreen` and points to the plugin directory of the Qt kit.

The tags are:

- `[crc]`, `[digest]`, `[integrity]`, `[check-value]`, `[part-number]`, `[naming]`, `[header]`, `[load]`, `[batch]`,
  `[media-files]`, `[media-set]`, `[label]`, `[media-tree]`, `[portable-name]`, `[golden]`, `[compatibility]`,
  `[interop]`, `[limits]`, `[robustness]` and `[platform]`.
- The target library's tests add `[target]`.
- `public_api_test.cpp` adds `[to-string]`, `[generic]` and `[listener]`.
- The 615A codec adds `[tftp]` (with `[options]`, `[wait]` and `[abort]`), `[find]`, `[protocol-files]` (with
  `[status]`, `[text]` and `[names]`), `[golden615a]` and `[robustness615a]`.
- The platform layer adds `[memory]`, `[error]`, `[time]`, `[network]` and `[fake]`. It adds `[conformance]` (with
  `[clock]`, `[files]`, `[threads]`, `[ipc]`, `[network]`, `[process]`). The `[process]` tests start a real program on
  the real host, `adl_process_child` (`tests/process_child`). A platform that has no processes passes them without
  running them. It gives a warning when `Processes::start` returns `unsupported`. A port can remove these tests with `unsupported`. It adds `[integration]` (real UDP through the loopback interface) and `[real]` (runs on the real
  host only).
- The 615A engine adds `[engine]`. Its parts are `[tftp-transfer]`, `[loader]`, `[operation]`, `[runner]`, `[find]`
  and `[files]`. `[tftp-transfer]` has the tags `[wrap]`, `[sas]`, `[faults]`, `[timeout]`, `[wait]`, `[abort]`,
  `[options]`, `[tsize]`, `[checksum]`, `[receive]`, `[send]` and `[io]`. `[loader]` is the data loader that the
  tests drive by hand. It has the tags `[status]` and `[version]`. `[operation]` is the full operations. It has the
  tags `[information]`, `[upload]`, `[download]`, `[operator]`, `[init]`, `[port]`, `[status]`, `[timeout]`,
  `[abort]`, `[version]` and `[faults]`.

Some test cases also contain a requirement tag of the form `[ADL-TOR-nnn]`, for example `[ADL-TOR-001]`. The tag says
which requirement of the qualification draft
(`docs/plan/assurance-drafts/03-requirements/tool-operational-requirements.md`) the test case checks. Run the tests of
one requirement with `adl_unit_tests "[ADL-TOR-001]"`, or a Catch2 test program with the tag in quotes. The tag does
not change the name of the test case, so `ctest -R` and the CTest labels work as before. If a requirement names a test
case, do not rename the test case without a change to the table. `tools/ci/check_tor_tags.py` fails if the two
disagree. QtTest functions and CTest tests cannot contain a tag. The table names them.

## Coverage

The project minimum is **90% of lines and 80% of branches of the portable code**. The `linux-gcc-coverage` preset
instruments the code. Its `coverage` target runs the suite and then uses gcovr to enforce the two figures:

```sh
pip install -r .github/requirements/coverage.txt
cmake --preset linux-gcc-coverage
cmake --build --preset linux-gcc-coverage --target coverage
```

It must have gcovr. If gcovr is not there, the configure step gives a warning and there is no `coverage` target.
The second pass below also must have the Qt kit. That pass fails if the build did not make the applications. CI
configures with `-DADL_BUILD_APP=ON`. With this option, the configure step fails when it cannot find the kit.

The report is in `build/linux-gcc-coverage/coverage`. It has `index.html` (one page for each source file),
`summary.json` and `cobertura.xml`. The CI coverage job runs the same script (`cmake/CoverageReport.cmake`). It fails
the job if one of the two figures is below the minimum. The options `--exclude-throw-branches` and
`--exclude-unreachable-branches` remove branches that no test can use. These are a throwing branch and a line
that the compiler proves unreachable.

The gate measures the portable code:

- `libs/arinc665`, `libs/arinc615a`, `libs/arinc615a_mini`, `libs/arinc615a_runner` and `libs/arinc615a_target`
- `libs/media_tree`, `libs/loader_core`, `libs/set_maker` and `libs/samples`
- `libs/licence`, `libs/licence_platform`, `libs/scenario_base` and `libs/mock_scenario`
- `apps/write_payloads`, `apps/make_set` and `apps/load`
- `libs/platform/interfaces` and `libs/platform/detail`

The gate does not include the OS fragments in `libs/platform`. There are two reasons. Each host builds a
different set of fragments, and the same gate must mean the same thing on all three. The conformance suite holds
the fragments to the platform contract. gcovr cannot measure QML. Because of this, the gate is for the libraries
only. It is not a blended figure.

**A second pass measures the window-free logic of the applications.** It covers `apps/app/core`,
`apps/mock_target/core`, `apps/media_gen/core` and `libs/mock_target_core`. The first three hold the models, the
engine's worker, the settings, the host access, and the cores of the generator and the mock target.
`libs/mock_target_core` holds the engine of the mock target and its link, which has no Qt in it. The pass does not
include Qt's generated files (`moc_*`, `mocs_compilation`, `*_autogen`).

This code is plain C++ with Qt types. `app.tests`, the UI suite and the generator and
mock target tests drive it. It was not in the gate only because it must have the Qt kit.

The floor of the second pass is lower than the floor of the libraries (80% of lines, 66% of branches). When the project
set the floor, the suite measured 83.9% of 4199 lines and 70.3% of 4127 branches in CI. The floor is a small quantity below
these figures. Increase the floor each time the measured value increases. The same script runs the pass (`cmake/CoverageReport.cmake`,
`-DAPP_LINE_THRESHOLD=` and `-DAPP_BRANCH_THRESHOLD=`). Its report is in `build/linux-gcc-coverage/coverage/apps`.

The pass **fails when its measured value is too small**. That is fewer than 1000 lines or 300 branches. Possible causes are a
coverage build configured without the applications, tests that did not run, or a filter that found nothing. The
reason for the failure is that gcovr reports 0 of 0 as 100%. For this reason, the CI coverage job installs the Qt kit
and configures with `-DADL_BUILD_APP=ON`. The option does not change the first pass.

## What there is

| Test file | What it checks |
| --- | --- |
| `crc_test.cpp` | It checks the CRCs against the check values of ARINC 665-3 section 4.3 (also as `static_assert`). It checks the Appendix L reference files that have content that the standard describes, and the usual `"123456789"` results. It gives data in pieces. It checks that a CRC added at the end of its data gives zero as the CRC of all of it |
| `digest_test.cpp` | It checks MD5 against the test suite of RFC 1321 and SHA-1 against the test suite of FIPS 180. It also tests a million `a`, each padding boundary, and reading a digest in the middle of a stream |
| `integrity_checker_test.cpp`, `check_value_type_test.cpp` | It checks the five check values in the form that section 5.1 stores them. It checks the values, titles and lengths of Table 5.1, and the types that cannot be calculated |
| `part_number_test.cpp` | Check characters (the example in Appendix E), building a part number, the checks of sections 2.1.1 and 3.1 |
| `naming_test.cpp` | File names, extensions and reserved extensions (Table 3.2.2-1), pathnames, target hardware IDs |
| `header_file_test.cpp` | The layout of Figure C-1 (the fixed part, the pointers, padding, relative pointers) and round trips. Each type of damage to a header file. A subsequent format version that the code reads through its pointers. The recommendations |
| `load_test.cpp` | Building a load, each check value type for the Load Check Value, the verification of a load and each type of failure. The streaming verifier that a target uses. The tests give it a load in pieces of all sizes and a changed byte. They also give it a short file, a missing file and a file that comes two times |
| `batch_file_test.cpp` | The batch file layout, round trips, damage, the recommendations |
| `media_files_test.cpp` | The three lists: layout, round trips with and without user data, sequence numbers, damage, the recommendations |
| `media_set_test.cpp` | Media sets that the code builds and reads across members, the lists on each member, and the entries of FILES.LUM. Incomplete reads, damage to each file, and members of different sets. Files of one name that the code tells apart by directory and CRC (section 3.2.4.2). Findings |
| `portable_name_test.cpp` | The one file name predicate that the sink, the media tree, the application and the mock target share. The test is a table of hostile names. The names have separators, colons and streams, and device names in capitals or small letters and with extensions. They have trailing dots and spaces, wildcards, and control characters. They also have non-ASCII characters and a name with a NUL in it. The predicate refuses them in the same way on each platform |
| `media_tree_test.cpp` | Each sample media set, written to a directory tree and read back. The set that the test reads from the disk verifies like the set in memory. The backslash pathnames as native paths, empty files, deep directories and binary content. Names that cannot be files on each platform: device names, reserved characters, trailing dots and non-ASCII characters. Sequence numbers that are not in 1 to 255, and duplicate names with all combinations of case. The code writes nothing when anything is invalid. The code does not overwrite a non-empty member. The code refuses a stray entry or a link in a tree. A set written to a folder and read back from it, when the name of the folder is not in a Western code page. Such a name has an accented letter, Japanese, or a character not in the Basic Multilingual Plane. A file or folder with such a name, or with a name that is not text at all. A name that is not text is half of a surrogate pair on Windows. On Linux it is a byte that is not UTF-8, where the file system accepts one. The file or folder is below a member or adjacent to the members. The code refuses the set with the entry's path and does not throw. The code reads the text of a refused name as UTF-8 into the path of the failure. A byte that is not UTF-8 becomes U+FFFD. Damage on the disk that the code finds when it reads the set. `tests/support/temp_dir.hpp` makes the temporary directories. The link case makes a symbolic link. If the account cannot make one (an ordinary Windows account), the case makes a directory junction with `mklink /J`. All accounts can make a junction. For this reason the case runs on all three desktops. It is skipped only when the two cannot be made |
| `media_label_test.cpp` | The label text, its date format, the necessary items |
| `golden_test.cpp` | The library's header file, batch file and list files against files that a script wrote independently ([below](#golden-payloads)) |
| `tests/unit/other_tool_test.cpp` | The interoperability test of ARINC 665. It reads media sets that a different implementation wrote (Thomas Vogt's ARINC 665 tool suite). The sets are in `tests/fixtures/other_tool_sets`, with their input and `PROVENANCE.txt`. A set with one load reads with no finding. A set with two loads, a batch and check values verifies. A set with two members reads, with a finding about its `FILES.LUM`. A fourth case checks that each batch of the sample sets names only loads that are on the set ([ARINC 665 coverage](arinc665-coverage.md#checked-against-another-implementation)) |
| `compatibility_test.cpp` | The ARINC 615 and Boeing 777 layouts of Appendix F (`adl::samples` builds them, and `adl_write_payloads` writes them out) |
| `limits_test.cpp` | Each side of the 16-bit field limits, a load of a thousand files, a 3 MB file, a media set of many loads |
| `robustness_test.cpp` | Each decoder tested with each truncation, each single-bit change, damage with the CRC corrected, and random bytes, with the sanitizers |
| `tftp_test.cpp` | The TFTP packets of ARINC 615A-3 section 5.3.2. The layout of each, and octet mode in all cases and nothing else. Block numbers that wrap from 65535 to 1. A WRQ that the receiver acknowledges with block 0. The largest block (65464). Error and option-acknowledgement packets. An encoder that does not write past the end of a buffer that is too small for it |
| `tftp_options_test.cpp` | `blksize`, `tsize`, `timeout`, `port` and `checksum_<n>` with each side of their limits and each malformed value. Names in all cases. Unknown options that the code ignores, and repeats that the code refuses. The option builder. The WAIT and ABORT messages, with the standard's own `WAIT:50`. All 65536 wait times and all 65536 status codes in a round trip |
| `find_test.cpp` | The FIND request and answer of Attachment 3. The layout of the example, and 0x10 and NUL terminators. Each field at its limit and one more than its limit, empty fields, and the manufacturer code of three |
| `protocol_files_test.cpp` | The twelve protocol files of section 6.4. Full layouts and round trips. The file length and version. The status codes that each field can hold. The text length rule and its padding. The ratios, counts, user defined data and nested lists. A buffer too small for each file. A download request with the bytes that a different implementation's data loader sent, read and written back the same |
| `arinc615a_golden_test.cpp` | The codec's packets and files against the ones that a script wrote independently ([below](#golden-payloads)) |
| `arinc615a_robustness_test.cpp` | Each 615A decoder tested with each truncation, bit and byte change, and some changes at the same time. Also inserted and removed bytes, random bytes, and random bytes after a valid start, with the sanitizers. Each input that a decoder accepts must encode back to bytes that decode to the same thing |
| `public_api_test.cpp` | The small public vocabulary that the two libraries share. Each `to_string` for the 615A and 665 errors, status codes, notices, transfer outcomes, checksum verdicts and check value types. The Table 5.1 lengths. Which status fields can contain each code. The saturating arithmetic of the engine clock. The generic CRC that the test gives in one piece and in more than one. The default `OperationListener`: each callback is harmless, and if there is no override, a download selection is cancelled |
| `tests/engine/tftp_transfer_test.cpp` | `TftpTransfer` on its own. Two transfers run through a link in memory. They test a file read and written at 12 sizes and some block sizes, and the largest block. They test block numbers across the 65535 to 1 wrap in the two directions with 65 541 blocks. They test each datagram duplicated and the sender's block counted (the Sorcerer's Apprentice fix). 120 runs use loss, duplication and reordering from fixed seeds. Each run supplies the correct file or times out. They test reordering of a maximum of 900 ms, and the time-out of 2 seconds and one retry for each datagram. They test lost ACKs that the retry makes up for, and three losses that it does not make up for. One transfer at a time runs with each datagram written out. The tests cover WAIT as an answer to a request and as an ordinary error in the middle. They cover ABORT from the peer with each code, and ABORT from the transfer itself. They cover error packets, the options of the transfer's request, and the options of the OACK that the transfer sends and accepts. They cover an OACK that breaks the rules, which the transfer refuses with error 8. They cover a size that is not what arrives. They cover the checksum verdict for each algorithm, and an incorrect one that does not fail the transfer. They cover repeated, stray and garbage datagrams, a block too long, the dally and repeated requests. They cover a full disk, a file that cannot be read, and a request that does not fit its buffer |
| `tests/engine/operations_test.cpp` | `DataLoader` tested with each datagram written out. The tests cover the request for the initialization file of each operation and its options. These include the loader's port, when it or the target's is not 59. They cover requests that cannot be made. They cover the time-outs to the nanosecond. These are 2 s and one retry, and the DLP retry. They are also 13 s from the end of the initialization file and from the end of each status file. They cover an exception timer longer and shorter than the time-out. They cover requests that `DataLoader` refuses with the right error: before the operation starts, a different operation's file, no slot, and from a different host. They cover a repeated request, and a newer request that replaces an old one. They cover status counters (repeats, out of order, gaps, the wrap) and an invalid status file. They cover the abort and its confirmation, and a protocol version that is not A4 |
| `tests/engine/data_loader_test.cpp` | Full operations through the runner on the fake platform against the simulated target. An Information with and without status files. An Upload of a media set that `build_media_set` builds. Uploads also cover 150 000 bytes in 64 byte blocks and a short load. They cover two files of one name that have different checksum options. They also cover a file that is not available at that time, and a file refused. Media defined and operator defined Downloads. These cover an incorrect checksum, no checksum, a file nobody requested and a missing file. They cover a sink that fails, and the selection made subsequently or not made. A denied or unsupported operation, WAIT, and a silent target. The port option (also for a target that is not on 59). Status files lost and repeated, and 13 s of silence. The exception timer. The operator's abort in an upload and a download, and a target's abort. A protocol version that is not A4. 24 seeds each of an upload and a download through a network that loses, repeats and reorders. A network that loses 45%: the operation must end and must not hang. One seed gives one history |
| `tests/engine/find_client_test.cpp` | `FindClient` covers the request bytes, the 3 second window to the nanosecond, and what the client ignores. It also covers repeats, a concentrator's second identity and 64 targets. `Runner::find` on the fake network covers some targets, one that answers two times, and one that answers too late. It also covers addresses given for AFDX, a lossy network and a port that is taken |
| `tests/engine/directory_files_test.cpp` | `DirectoryFileSource` and `DirectoryFileSink` on the fake file system. Names that are safe, and reading in blocks. Names refused (paths, `..`, separators). The limit on open files. A file that comes into view only when it is completed. Nothing left for a failed transfer. No overwriting of a file. A full disk |
| `tests/engine/sim_target.cpp`, `sim_target.hpp`, `rig.hpp`, `transfer_pair.hpp` | Not tests. These files hold the simulated target and the helpers that the tests above use ([below](#the-simulated-target)). The simulated target uses `adl::arinc615a_mini` (`libs/arinc615a_mini/src/mini_tftp.cpp`), its own TFTP, which shares no code with the engine |
| `tests/target/target_test.cpp` (`adl_target_tests`, `integration`) | The [target library](arinc615a-target.md) against the data loader's engine, the two on the fake platform. FIND, Information, an upload of one load and of two, and the two types of download. A file that does not agree with the header file, and a load that the equipment refuses. An installation that takes time, and one that fails. A denied or unsupported operation, and WAIT. An abort from each end. One operation after another. A lost acknowledgement, and a link that loses, repeats and reorders datagrams ([the list](arinc615a-coverage.md#the-targets-side)) |
| `tests/slot_target` (`adl_slot_target_tests`, `integration`) | [A target with one image in flash](esp32.md), with a slot and a board in memory. The start of an ESP-IDF image and each reason to refuse it. An upload that reaches the slot. The refusals that do not touch the slot, and the failures after which nothing can start. Each condition in which the loader program starts, on the fake clock |
| `tests/loopback/slot_loader_test.cpp` (`slot_loader.system`, `system`) | The loader program against `adl_load` on real sockets: a wrong image, then the right one |
| `tests/loopback/target_command_test.cpp` (`target.system`, `system`) | `adl_load` against `adl_target` through real sockets on 127.0.0.1. An upload, an Information operation and a download. Also a load that has two files of one name, which the target keeps the two |
| `tools/ci/load_a_target.sh` (CI, with `zephyr_target.sh` and `freertos_target.sh`) | Not a CTest test. `adl_load` runs against the target examples (`examples/zephyr`, `examples/freertos`) on their simulators, across a virtual Ethernet interface. FIND, three uploads, Information and the two types of download |
| `tests/load/*_test.cpp` (`adl_load_tests`, `unit`, and `adl_load_command_tests`, `integration`) | The command `adl_load`: its options, events and reasons, and full commands against the simulated target ([the tests of the command](load-command.md#tests)) |
| `data_locations_test.cpp` | The rules that give the folders for a user's data and an administrator's files (`libs/platform/detail/data_locations.hpp`). They read no environment, so each host tests them |
| `paths_test.cpp` | `adl::platform::executable_path` names the test program that runs |
| `process_rules_test.cpp` | The rules that each platform applies to a program before it starts it (`libs/platform/detail/process_rules.hpp`). The tests check which paths are absolute on POSIX and on Windows. They also check a program, an argument and a directory that break the rules of the interface (empty, NUL, backslash, not UTF-8). They read no system state, so each host runs each case |
| `arguments_test.cpp` | A program's arguments as UTF-8 (`adl::platform::arguments`, `path_from_utf8`). Functions of the text split and convert the Windows command line (`libs/platform/detail/command_line.hpp`). For this reason each case runs on each host. The cases are the documented quoting examples, an empty argument, spaces and quotes, and a trailing backslash. They also have an accented letter, Japanese, and a character not in the Basic Multilingual Plane. They also have half of a surrogate pair (U+FFFD) and bytes that are not UTF-8. The last case is a path made from such text that a directory then holds with that name. The command line that the platform makes for a program (`emit_command_line`) splits back into the program and its arguments. This is true for each case of the documented quoting, and for text that is in no Western code page. `is_valid_utf8` finds the text that is not UTF-8 |
| `memory_test.cpp` | `Arena`, `BlockPool` and `StaticStorage`. Alignment. Exhaustion that gives a null result and not a write past the end. Marks and rewinding. Blocks that do not overlap and come back in all orders. A block that is not the pool's, which the pool refuses |
| `platform_types_test.cpp` | Error codes and their names. `Instant` arithmetic that saturates and does not wrap. The protocol's largest figures, which fit in a `Duration`. IPv4 addresses that the code reads and writes, and refuses if they are bad |
| `fake_platform_test.cpp` | The fake itself. The clock moves only when the test tells it to. Events run in time order. A latency, and a loss profile that gives the same result for the same seed. A filter that drops, duplicates and corrupts selected datagrams, and jitter that reorders and loses none. An agent that operates as a target, and two hosts on one network. Broadcast, and a receive buffer that overflows. The in-memory file system and a memory budget. Threads that run when the test joins them |
| `fake_process_test.cpp` | The fake's scripted programs. A program writes at the times its script says, on the fake clock. A script that runs out ends with 0. A request to stop ends a program that does not handle it. It also ends a program that handles it, after the program writes its line. It does nothing to a program that ignores it. A program that was not added, one that cannot start, and a working directory that is not a directory. The fake counts the programs and the ones that were ended by dropping them. A wait for a program that does not end gives up |
| `tests/conformance/*` | The platform contract. Each check runs against the fake **and** the real host that this build selected. Clock: the clock does not go back. The minimum time of a sleep is the time that the caller requested, and it is not much longer. A wall clock is plausible or `unsupported`. Memory: memory is zeroed, aligned, writable and independent. The platform refuses a request with the right reason. `resident` is granted or refused in a condition that the caller can use. Files: a file written in pieces is read back at all offsets (a short count only at the end). A file across the largest TFTP block size (65464). Exclusive creation, directories, and listing (and changing the directory while listing). A rename to the name of a file that is there. A file that outlives its removal. Paths that the interface refuses (empty, backslash, NUL). Non-ASCII names, a full disk and a closed file. Threads: join. The destruction of a thread waits for it. A thread starts at each priority level and `normal` is always applied. A mutex. The count, ceiling and time-out of a semaphore. Queues: full messages in order, a full queue, a ring that wraps, bad sizes, and storage that the caller supplies. Network: a datagram of each TFTP-relevant size arrives in full, with its source. Order, time-out, and a second bind that is refused. A port shared on request, and an address that is not the host's. Waiting on some sockets, truncation, and the maximum datagram. A send to a closed port that does not upset the sender. Broadcast that must have permission. Processes (`process_test.cpp`, `[process]`). The tests pass unusual arguments (spaces, quotes, backslashes, an empty one, non-ASCII) and do a check that they arrive in full. They read standard output and standard error independently, with buffers of all sizes, and after the program ends. They cover exit codes, the working directory, the environment, and the time-out of a read and of a wait. A flood of 1 MB on each stream does not stop the program. A request to stop has three results: the program handles it (exit 0 and 1), the system ends the program, or the program ignores it and `kill` ends it. Other tests use a program that is not there, rules that are broken and arguments that are too long. The last tests run two programs at the same time, destroy a running program, and start and drop 260 programs. A platform with no processes skips them. Real host only: threads that must have the same mutex, and a queue between threads with backpressure. One thousand datagrams echoed over real UDP. One thread that serves five sockets with `wait_readable`. A datagram that arrives from a different thread while a receive waits. A request to stop that comes from a different thread while one thread reads a program's output |
| `tests/process_child/` (`platform.process.no_console`, `integration`) | The test program `adl_process_child`, which the `[process]` tests start. A test also runs it as a caller that has no console, because a window on Windows has none. It starts one more copy of itself, asks it to stop and reports how it ended. A Python script (`test_no_console.py`) starts it with the console of the test, and on Windows with no console and with a console that has no window. For a program that handles the request, and for one that does not |
| `tests/loader_core/address_test.cpp`, `media_source_test.cpp`, `download_directory_test.cpp`, `media_set_check_test.cpp`, `operation_plan_test.cpp`, `gate_test.cpp`, `run_test.cpp`, `operation_pool_test.cpp` | What the loader does without a window. The tests run without Qt (Catch2, `adl_loader_core_tests`). `run_test.cpp` and `operation_pool_test.cpp` are the integration tests `adl_loader_core_run_tests`. The tests cover these parts. The IPv4 parser and the `<THW_ID_POS>` rule. The index of the files of a media set and the `FileSource` on it. Files of one name that the CRC tells apart. A file that changed or went away after the check, which the code finds and refuses. The download folder: the lowest free number, a number taken in between, and what each `DirectoryError` says. The code removes only an empty folder. The media set check. The sample set written as a tree and read back, and its findings. A folder that is not there, and a damaged file. The operation that the loader makes from the selections. The request keeps its own strings. The code refuses an upload of no load, and a download of no file or of a name that is not a plain file name. The gate: a request and a selection posted and forgotten, and a selection kept until the loader waits for it. Full operations against the simulated target through `run_operation`. The tests check the reason that each one ends with. The reasons are completed, refused, aborted by the target or from this side, no answer, and a protocol error. They also include a file short, a set that changed, and a loader that could not run. A different case is a target that listens on a different port than 59 and is told where the loader is. The last case is the folder that a download keeps or removes. The pool that runs some operations from one control port. The tests run one, two and eight operations on targets of their own at the same time, in about the time of one operation. They cover a failure, a refusal and a silent target adjacent to a completion, and the two types of download. They cover an abort of one operation while the others go on. They cover the refusals of `start`: not open, an address in an operation, and too many. A datagram from an address with no operation is dropped and counted. They cover an operation that the engine refuses to start, and sockets that are not in the wait window. They cover a completion that starts the next operation, a port in use, a port that the system selects, and a wait that fails. |
| `tests/loader_core/recorder_test.cpp`, `recorder_wording_test.cpp`, `record_json_test.cpp` | The operation record, tested without Qt (Catch2, `adl_loader_core_tests`). The cases that run a full operation are `integration`. The other cases are `unit`. The tests cover these parts. The recorder against the simulated target on the fake platform. The cases are an Information operation with its configuration, and an upload with its loads and their percentages. They also include the two downloads with their files, sizes and paths. They also include a target that refuses, and a target that aborts. The last case is a load that the target fails, logged one time. What the recorder logs callback by callback. This covers a description that counts only for some codes, and the time left. It covers a notice with its number in its unit, and a failure said one time. The sentences of the recorder, held to the source strings of the window in `apps/app/translations`. The file. A golden file for each type of operation, one for text that must have escaping and one with a licence, compared byte for byte. The `licence` object covers a licence in force, the Community edition with no number, an ended licence and escaping. Its `null` is for a program that says nothing. The test compares the keys that the writer writes with the keys of [`file-reference.md`](file-reference.md#the-keys-of-the-record). It also covers times, and bytes that are not UTF-8. |
| `tests/loader_scenario/player_test.cpp`, `reader_test.cpp`, `fuzz_seeds_test.cpp` (`adl_loader_scenario_tests`, `unit` and `integration`) | The loader's faults on purpose (`libs/loader_scenario`). The tests cover each action done to the bytes that the loader sends. The actions are a datagram dropped, repeated or delayed, and a datagram held back and sent after the next. They also include one byte changed, a check value changed, and a length changed. The last action is a datagram replaced by an ERROR, WAIT or ABORT. They cover the triggers (`request`, `status_file`, `after_ms`, with `every`, `times` and `operation`) and the selectors. They cover the order in which steps use datagrams. They cover the chance that each step draws from its own SplitMix64 stream. The test checks this against a second implementation that it holds. They also cover full uploads against the simulated target with the fault hook of the engine in place. With no step, the bytes on the wire are the same as with no hook. The reports are the same on each run. The reader tests cover the example of the guide, read and written back as it is. They cover each action and its limits, and each sentence that a file is refused with. They cover the size and step limits. They also cover the output of the writer, read back as the same scenario. The test replays the seeds of the harness. |
| `tests/licence/signature_test.cpp` (`adl_licence_tests`, `unit`) | Ed25519 as the licence library uses it. The vectors of RFC 8032, and the 210 Project Wycheproof vectors (`tests/licence/data/wycheproof`). A vector marked valid verifies, one marked invalid does not, and one marked `acceptable` can have the two results. The encodings that RFC 8032 refuses, base64url, and the signed envelope. The envelope tests cover the envelope written and read, and each reason to refuse it. They cover a signature for one purpose that is not accepted for a different purpose, and a key trusted for its own purpose only. They cover key windows and withdrawal, and a product that trusts no test key. They cover the six public keys of this release (their ids, purposes and bytes). They check that the test key is unknown to a release. They check that a release refuses a forgery with the id of a real key |
| `tests/licence/licence_test.cpp` (`adl_licence_tests`, `unit`) | The licence payload (the documented form, a round trip, a payload that this version cannot honour, unknown and critical fields, the email address). Each state across a term: valid, expiring, grace, expired, not yet valid, clock suspect, invalid, and a trial with no grace. A licence for a different product, and computer names. Revocation by licence number and by key. The revocation lists, and the list that the release has built in. The clock check and the stored time. The version window, features, and the best of some files |
| `tests/licence/json_test.cpp` (`adl_licence_tests`, `unit`) | The strict JSON reader in the licence library. Each type of value, numbers that are not whole numbers, and escapes. What a plain parser lets through. This is a repeated key, a comment, a trailing comma and a byte order mark. It is also text after the value and a control character. Bytes that are not UTF-8, a lone surrogate, and nesting deeper than eight. The field readers and quoting |
| `tests/licence/json_public_test.cpp` (`adl_licence_json_public_tests`, `unit`) | The strict JSON reader as a program that is not in the library uses it. The program uses `adl/licence/json.hpp` alone, with no include directory of the `src/` of the library. The tests check that the public names are the reader's own types and that the reader reads a list of objects that hold objects. They also check that a number that is not whole is a different number. They cover the errors, the depth limit and the field readers |
| `tests/scenario_base/random_test.cpp` (`adl_scenario_base_tests`, `unit`) | The random numbers of the scenario files. SplitMix64 against the outputs that the algorithm publishes (seeds 0 and 1). SplitMix64 against an independent implementation in Python, for other seeds. Also the stream of each step, the draws of a range by rejection, and a chance in a thousand. The compiler also checks the numbers. The tests also check about equal counts for the faces of a die |
| `tests/scenario_base/envelope_test.cpp` (`adl_scenario_base_tests`, `unit`) | The shared reader of the scenario files. A file with everything in it. The minimum and the limit of each number and text (characters, not bytes). The one sentence for each type of error in a file, written in full. The errors are: not JSON, and the incorrect type (the other type is named). They also include a format that is not 1 or is newer, and a key that is not known. They also include the shape of `when` and `do`, a step that draws with no seed, and the step that the sentence is about |
| `tests/scenario_base/fuzz_replay_test.cpp` (`adl_scenario_base_tests`, `unit`) | The seeds of the fuzzer of the reader, and each prefix of each seed, through the checks of the harness. The test also checks that each seed is what its name says: read, or refused for the reason in the name |
| `tests/licence/words_test.cpp` (`adl_licence_tests`, `unit`) | The eight state names, one plain sentence for each reason, and the edition that agrees with a status |
| `tests/licence/golden_test.cpp` (`adl_licence_tests`, `unit`) | Licence files, a revocation list and payloads that `tests/golden/make_golden_licence.py` writes independently of the library. It must have the Python `cryptography` package, and only to make them again. They are committed as `tests/golden/golden_licence.hpp`. The library reads them and writes the same bytes, and it refuses the damaged ones with the reason. `tools/fuzz/make_seeds.py` makes the seeds of the licence fuzz harness from the same data. These tests read nothing from external sources `libs/licence`, Monocypher and Catch2 ([Licensing](licensing.md)) |
| `tests/licence/store_test.cpp`, `memory_files.hpp` (`adl_licence_tests`, `unit`) | The licence store with files in memory. The test can make them fail: a folder that cannot be listed, a file that cannot be read or written, and a full disk. The tests cover these parts. The two folders, read and judged. The best of some files. At most 64 files from a folder. Names in the two possible sequences. A damaged or too large file as an invalid entry that hides nothing. Signed revocation lists found in a folder (accepted, refused, the newest kept) and their effect on a licence. An import. It is kept with its licence number, and does not replace a file. The same bytes are not written two times. It is refused for each reason that a file can be refused for. A licence is taken when it has ended or not started. It is refused when the folder is full or the write fails. A removal (one file of the user's folder, not the machine folder, refused for each name that is not a plain licence file name). The clock file (form, each reason to refuse it, load and save, a reset token applied one time). Names with letters not in ASCII, which pass through as the bytes that they are |
| `tests/companion/companion_test.cpp` (`adl_companion_unit_tests`, `unit`) | The manifest of a companion and the checks of steps 1 to 5 of the plan, on bytes. SHA-512 (the FIPS 180 vectors, a million bytes in pieces of all sizes, a hash that is moved). The payload of `companion.sig`: the form it is written in, a newer format, a `critical` name, and each error in its form. The paths a manifest can list (relative, no `..`, no drive letter or stream, no Windows device name, no control character, none of the two files of the companion). The manifest: the form of the plan, and a key or role that this version does not know. The tests judge what is for a newer window before anything else. They cover each cause of an invalid manifest. These are the JSON, the numbers, the names, the tools, the files and a hash of the incorrect form. They also cover a path that is there two times (or two times with a difference of case only), a file that is the folder of a different file, and more than 64 files. The signature. The tests cover a correct signature, a damaged one, and one for a different purpose, by a different key or by a licence key. They cover a key that the window does not hold, the dates of a key, and a withdrawn key. They also cover a payload that names a different manifest, id or version, the order of the checks, and the system. A customer's window trusts no test key. The golden companions that `tests/golden/make_golden_companion.py` writes (it shares no code with the library) read, and the library writes the same payload and the same envelope |
| `tests/companion/companion_keys_test.cpp` (`adl_companion_unit_tests`, `unit`) | The list of the keys that sign companions, on bytes (`adl/licence/companion_keys.hpp`). The test root is a key of its own, and a release holds no root key at this time. A list is written and read back, by hand and by the writer, and each reason why the reader refuses one (the format and `critical` for a newer window, the serial, the time, a key of a different purpose or a root key in the key slot, a public key that is short or in hexadecimal, a date that is not a time or ends before it starts, the same id two times, a repeated key, a comment, a list that is too deep, too large, or has too many keys). The payload. The order of the checks of the two files. The tests cover the envelope, a signature for a different purpose and an unknown root key. They cover a signature by a different key with the id of the root, and a list that changed after its signature. They also cover a payload that names a different serial or time, and a list that the reader refuses. A root key withdrawn by a date, and the reserve root. A key of a different purpose is not a root key. A test key can be named by a test root only. Rotation: a manifest that a new list's key signed becomes valid. Withdrawal by `revoked_from` (before, at and after), by the key's dates, and by a list without the key. Which of two lists is used. The file of the highest serial seen. The golden lists that `tests/golden/make_golden_companion_keys.py` writes (it shares no code with the library) read, and the library writes the same list, the same payload and the same envelope |
| `tests/companion/key_list_test.cpp`, `built_key_list.hpp` (`adl_companion_integration_tests`, `integration`) | Where a window finds the list of signing keys and which it uses, on the fake file system. The places of a window, and `ADL_SETTINGS_DIR` as the only one. No root key means nothing is looked for, and no list means nothing is used. A list in the user's folder and in a companion's folder. The highest serial wins, and a tie goes to the subsequent time and then to the first found. The window ignores a list with a serial lower than the highest that it knows, and uses a list with the same serial. A damaged file counts as no serial. The window writes the file only when it uses a higher serial. The window ignores a list that is unsigned, damaged, changed or too large. It ignores a list with a signature for a manifest, by the signing key or by an unknown key. It also ignores a list with a root key in the key slot. It gives the reason, and the list does not block a valid one. The limit of 16 folders. A rotation and a withdrawal, through the search. The two files of a list in a companion's folder are listed by its manifest. A window with a root key and no valid list says that nothing was checked |
| `tests/companion/folder_test.cpp`, `golden_package.hpp` (`adl_companion_integration_tests`, `integration`) | The folder of a companion, which the tests check through `adl::platform::FileSystem`. The tests use the two golden companions on the fake file system. One has a file of three blocks. They also use a scratch folder of this computer with letters not in ASCII in its name. The folder in all spellings. Each case of `companion.json` and `companion.sig` (missing, a folder, too large, empty, unreadable, grown). The check reads only the two files before it accepts the signature. A listed file that is changed (a byte, the last byte of a large file), shorter, longer, not there, a folder or of a different case. A file that becomes larger during the read, a file with an incorrect size from `stat`, and a file that the system cannot read. A file the list does not hold (adjacent to the manifest, below it, with the name of one of the two, hidden, a device), and the limits of the walk (files, folders, depth). Hashing at the edges of a block. A program that is checked again before it starts |
| `tests/companion/lines_test.cpp`, `events_test.cpp`, `commands_test.cpp`, `fuzz_seeds_test.cpp` (`adl_companion_unit_tests`, `unit`) | The parts of the runner of a companion, on bytes. The line reader. The tests give it lines in pieces of all sizes, a carriage return before the line feed, and a last line with no line feed. They also check the limit of a line: only the limit, one byte more, and a line that arrives in many pieces. The reader of an event: each type of key, and each type of line that is not an event with its reason. The contract of the events: `started` is first and occurs one time, with an events number that the window knows. `finished` is last, with the exit code of the program, and nothing follows it. An exit code from 2 to 6 gives no event. The tests also cover a program that the system ended. The exit codes and the roles. The command line of each role, and each request that is refused. The seeds of the events fuzz harness |
| `tests/companion/search_test.cpp`, `built_companion.hpp` (`adl_companion_integration_tests`, `integration`) | Where a window looks for companions, on the fake file system. The roots of a window, and `ADL_SETTINGS_DIR` as the only root. A companion found and checked, and what each role is offered by. No key means no search. Entries that are skipped (a dot, a file, a folder that is not a companion). A companion that fails a check, listed with the reason. The same `id` in two roots, and in one. The limit of 16 folders for the two roots together. A root that is not there |
| `tests/companion/runner_fake_test.cpp` (`adl_companion_integration_tests`, `integration`) | The runner against the fake platform's scripted programs, on the fake clock. A role run and read. The program started by its path with the arguments given, in a working folder that is gone afterwards. `--version` one time for each tool, and each error that it can have. The check of the folder at each start, and the hash immediately before each start (the test changes the file between the two). A window that does not trust the key, or that is for a different system. Each error that a program can make in the contract of its events. The exit codes. The limits (2,000 events, 64 KiB of standard error, a line of 1 MiB). The check of a plan before its run. Stop: a program that handles it, one that does not and one that ignores it. One call at a time |
| `tests/companion/runner_real_test.cpp`, `fake_companion/main.cpp` (`adl_companion_integration_tests`, `integration`) | The runner on this computer's own host. A signed companion folder, with letters not in the code page in its name, and with tools that are copies of the test program `adl_fake_companion`. The arguments arrive in full, the program starts in a folder of its own, with the environment of the test and with no input. The exit code and the tool's own sentence. A file that is not a program, and one that does not answer `--version`. Stop as the request of the system (a program that handles it, and one that ignores it, with the presses from a different thread). Standard error flooded with three million bytes. A plan that is checked and then run |
| `tests/licence_platform/locations_test.cpp` (`adl_licence_platform_unit_tests`, `unit`) | The folders in which the product keeps its licences and its clock file. The spelling of the product folder for each system. The two base folders of the platform, and a base that the platform does not have. What `ADL_SETTINGS_DIR` moves (the machine folder with the others). A settings folder with letters not in the code page, which stays UTF-8 text |
| `tests/licence_platform/environment_test.cpp` (`adl_licence_platform_environment_tests`, `unit`, as the one test `licence_platform.environment`) | `adl::licence_platform::environment_variable`, which `adl_licence` and `adl_load` use for `ADL_SETTINGS_DIR`. The cases are a variable that is set, and one that is not set. A different case is a variable that has a value with letters not in ASCII (UTF-8 on each system, from a value that CMake gives the test). The last case is a name that is not a variable |
| `tests/licence_platform/stamp_test.cpp` (`adl_licence_platform_integration_tests`, `integration`) | The stamp that a record contains (`adl::licence_platform::stamp_for` and `stamp_of`). The cases are no licence file, and a Pro and an Enterprise licence in force. They include one in the state "ends soon" and one in its grace period, the two in force, with their number. They include one that has ended or not started, and one for other computers. They include a build that has no keys in its list, and a clock that reads before a time that a program has seen. A case with no licence in force gives the Community edition, with the state and no number. The tests also check that reading writes nothing, and this includes the clock file. They check that the licensee is no part of the stamp. They also read the stamp through the file system and the clock of a host, in the folders that `ADL_SETTINGS_DIR` moves |
| `tests/load/licence_test.cpp`, `tests/load/licence_files_test.cpp`, and the case in `serve_test.cpp` (`adl_load_command_tests` and `adl_load_licence_tests`, `integration`) | The licence in the record of `adl_load`. It is null when no source is given. It is the answer of the source when a source is given. The loader asks the source one time for each operation and before anything is written. Each operation of `serve` reads it when it starts. The tests cover a source that cannot say. They check that the events and the exit code are the same with a licence, with none and with one that has ended. They check that the log of the record has no line about the licence. On a desktop, the tests also read the licence files of the computer through the host. The cases are Pro in force, ended, none, and a build that has no keys in its list |
| `tests/licence_platform/files_test.cpp`, `store_over_platform_test.cpp` (`adl_licence_platform_integration_tests`, `integration`) | `PlatformFiles` is the file interface of the store on `adl::platform::FileSystem`. The tests run it on the fake file system. They cover folders made when they are necessary, a file that is not replaced, and an incomplete file that the code removes again. They cover a clock file that is fully replaced or not changed, and a path below a file that the code refuses. The tests also run the full store on it. The cases are a licence imported, found and removed, and a machine folder that is read and not written. Other cases are `ADL_SETTINGS_DIR` hiding the real folders, the clock file, and a system with no user folder |
| `tests/licence_platform/real_files_test.cpp` (`adl_licence_platform_integration_tests`, `integration`) | The same store on the file system of this computer, in a scratch folder. One case is a rename to the name of a file that is there. Other cases use folders and files with a space and letters not in the code page in their names. The letters are accented, Japanese and an emoji. The test writes the names as UTF-8 bytes. The store lists, reads, writes and removes them with the names that they were given |
| `tests/licence/owner_test.cpp` (`adl_licence_owner_tests`, `unit`) | The licence tool of the owner in process ([the tool](licence-owner-tool.md#tests)). UTF-16 to UTF-8, and names not in the code page. The form of a licence number, a key id and a public key file. The options, and the git work tree check. A signed file that the tool reads back and removes when the check fails. The commands run against streams |
| `tests/licence/test_owner_tool.py` (`licence.owner_tool`, `system`) | The built tool as a process. Each command, and each refusal. A key made (at random and from a seed file) and used from end to end. Names that are not in the code page. The manifest of test licences (`tests/licence/data/licences/manifest.txt`, a row for each state), judged by `verify`. The test also runs `make_test_licences.py --check`. That command makes the test licences again from `tests/licence/data/requests` and compares them with the committed files byte for byte |
| `tests/licence/test_package_check.py` (`licence.package_check`, `system`) | `tools/release/check_package_contents.py` fails a package that holds the tool of the owner, a signing library, a key file or the private half of one of the two test keys. It tests a `.zip`, a `.tar.gz` and a folder. It passes a clean package |
| `tests/licence_cli/cli_test.cpp` (`adl_licence_cli_unit_tests`, `unit`) | The commands of `adl_licence` in process, with licence files in memory. The tests use the test key and a clock of the test's own ([the command](user-guide/command-line.md#adl_licence)). The tests cover the usage and the version, and each command line that cannot be used. `show`: with no file, with a licence in each part of its term, and with each field. Also with some files and the one in use, and with a list of withdrawn licences. Also with a build that has no key in its list, and with a folder that holds too much or cannot be read. The tests also check that `show` writes nothing. `import`: a licence (one time, and again), and an Enterprise licence. Also a licence that has ended, is in its grace period, has not started or is judged by an incorrect clock. Also a list, and a licence that a list in the folder withdraws. Also a clock reset applied one time, and each refusal and its sentence. Also each failure of the computer: a file that is missing, too large or unreadable, a full folder, and a disk that fails. `remove`: a file, a list, and a file of the folder of the computer. Also each name that is refused, and a file that cannot be removed. `verify`: what an import accepts (it keeps nothing), a list, each refusal, and a full folder. The tests also check that nothing printed holds a control character from a file |
| `tests/licence_cli/manifest_test.cpp` (`adl_licence_cli_unit_tests`, `unit`) | Each row of the manifest of test licences (`tests/licence/data/licences/manifest.txt`), shown by `show` and checked by `verify`. The tests check the state and the reason of the row, and the edition. They check an exit code of 1 for a licence that is not valid |
| `tests/licence_cli/text_test.cpp` (`adl_licence_cli_unit_tests`, `unit`) | What `adl_licence` prints of text from a file. It keeps letters not in ASCII. It replaces control characters, the separators of lines and paragraphs, the marks that set the direction of text and each byte that is not UTF-8. The tests also cover the UTC date of a time, and the list of the features of a licence. They cover the commit time of a build with its offset, and each text that is not one. They cover the sentences with their values |
| `tests/licence_cli/real_files_test.cpp` (`adl_licence_cli_integration_tests`, `integration`) | The commands on the file system of this computer, in a scratch folder. The folders of `ADL_SETTINGS_DIR`, made only by an import. A licence imported from a folder and with names with letters not in the code page (accented, Japanese), shown, checked and removed. The same file two times, and a name that is a folder. A file that is missing and one that is too large. The folders that a `SystemEnvironment` gives |
| `tests/licence_cli/test_adl_licence.py` (`licence.cli`, `system`) | The built `adl_licence` as a process, with an `ADL_SETTINGS_DIR` of its own. The tests cover the usage, the version, and each command line that cannot be used (exit 2). They cover an empty computer. The release refuses a licence made with the test key, a key that it does not know, as one for a newer version. Each test licence in a folder is shown as not valid. Names not in the code page arrive in the program in full. The test also runs `adl_licence_test_program`. It runs the same commands with the test key, and with a clock and a computer name that the test sets. The program is not installed. The cases are a licence imported, shown, checked and removed end to end, in each part of its term. Other cases are each licence that a program refuses, a licence for some computers, and a list of withdrawn licences. Other cases are a licence in the folder of the computer itself that cannot be removed, and a clock reset applied one time. The tests check that `show` and `verify` write nothing. They also judge the manifest of test licences through the command line |
| `libs/licence/fuzz` (`fuzz.regress.licence`, `fuzz.regress.companion` and `fuzz.regress.companion_keys`, `fuzz`) | The replay of the seeds and the past crashes of the fuzz harnesses of the licence library. These are the licence files, the manifest of a companion with its signature, and the list of signing keys with its signature ([Fuzzing](fuzzing.md)) |
| `libs/companion/fuzz` (`fuzz.regress.events`, `fuzz`) | The replay of the seeds and the past crashes of the fuzz harness of what a companion writes ([Fuzzing](fuzzing.md)) |
| `libs/licence_cli/fuzz` (`fuzz.regress.licence_cli`, `fuzz`) | The replay of the seeds and the past crashes of the fuzz harness of the commands ([Fuzzing](fuzzing.md)) |
| `apps/app/tests/address_test.cpp`, `notice_text_test.cpp`, `models_test.cpp` | The plain parts of the application (QtTest, `app.tests`). The IPv4 parser: four decimal octets and nothing else, with no blanks, signs, hexadecimal or short forms. The target's `<THW_ID_POS>`. Each engine notice said with its unit (each enumerator of `Notice`, each with a sentence of its own). The four list models. They cover roles, and the log that keeps the newest 2000 lines. They cover the role numbers of the log that the shared `LogView` reads. They cover the ticks of the loads and their locking while a job runs. They cover the progress of an upload shown with the related loads |
| `apps/app/tests/loader_model_test.cpp` | Full jobs through `LoaderModel` on its engine thread, against the simulated target on the fake platform. The jobs are an Information operation. It covers the result, the hardware and parts, the log in order, and one request that the target sees. Next is FIND, with a target listed and then none. Next is FIND that runs by itself before an operation. It covers one answer taken, and none or some answers that start nothing. It covers one answer with a `THW_ID_POS` that cannot be used. That answer stops the job with a message and not with a different FIND. The other jobs are the selection of a target, and an abort before the target has accepted. To make sure of the abort, the test stops the engine thread at the start of the job. The next job then runs. Other cases are a second job refused while one runs, and a host that cannot start. The last cases are a media set read from a directory and one that is not there. One more is the model destroyed while a job is in the queue. The tests also check a target changed after a FIND and an Information (`reconcile_target`). The selection, the configuration and the receipt go. The log stays. A media set result is not a receipt, and it survives. They check `resultIsTransfer` and `resultWasDownload` for each type of job, and also a failed download. They check the application's own `system_host_factory` on the real host, with a download directory that has a name not in ASCII. Nothing answers on the loopback. The test stops the operation after the numbered directory is there on the real disk. The Upload operation. A media set written as a tree and read back. A load ticked and uploaded. This covers the files that the target read, the progress that only goes forward to 100, the log, and the ticks locked meanwhile. It covers what an upload must have before it can start: a media set, a tick and a valid target. It covers a file that the media set does not have, where the target ends the operation. It covers an abort before the target has accepted, and **an abort in the middle of an Upload and of a Download**. For the abort in the middle, the target is slow (`work_time`). The test holds the engine's thread in the file call that starts the second file ([below](#holding-a-transfer-half-way)). The test aborts the model and asserts the target's confirmation (`The target confirmed that it stopped.`), the incomplete `files_read` / `files_written` and the progress that the model reported. The edition stamp: the words of the window are the first line of the log of a transfer and the last line of the receipt. The job keeps the words that it started with when the window changes them while it runs. An empty stamp adds nothing. A media set read is not a transfer, and the job does not stamp it |
| `apps/app/tests/loader_model_test.cpp` (`MessageTest`, `a_language_switch_reaches_...`) | `Message`: verbatim text, placeholders that the code replaces in one pass, a sequence, a count, and that the text follows the installed translator. The tests also check a language switch. The French catalogue is installed while a result, the log and a failure are on show. After `retranslate()`, the model reads the text again. |
| `apps/app/tests/media_source_test.cpp` | The index of the files of a media set and the `FileSource` on it, on files in the fake platform's memory. The tests cover paths below the member and directory, and a pathname that a tree cannot hold. They cover two files of one name that the CRC in the request tells apart, and the fall-backs. They cover a file in the lists and not on disk, reads at offsets and at the end, and the limit of open files. The fall-backs: if there is one file of a name, the source serves it whatever the CRC. If there are some files of a name and no CRC fits, the source does not find a file. If there are some files of a name and the request has no CRC, the source serves the first |
| `apps/app/tests/controls_test.cpp`, `download_directory_test.cpp`, `engine_worker_test.cpp`, `settings_test.cpp` | More of the application's logic (QtTest, `app.tests`). The runner's controller. The window's thread posts the operator's abort and the deferred file selection of an operator defined download. The runner's thread reads them. One `clear` removes the two. If the loader does not wait for a selection at that time, the controller keeps the selection for the next poll. The download directory `DNLD_DATA_<THW_ID_POS>_<number>`. Its name, and the ids that a directory cannot be named after. A chain of directories that the code makes, and a directory that is there, which it does not change. The lowest free number, and a number taken between the check and the creation. Why a directory could not be made. The code removes only an empty directory. The jobs of the engine worker, called on one thread. A download that the target denies does not keep a download directory. A silent target, a request that the loader refuses, a port that cannot be opened and a network wait that fails also keep none. A download that received a file keeps its directory. The settings. The defaults, and what the code writes and reads back. Numbers out of range kept as they were. The first run complete only one time. The last target remembered apart from the default one |
| `apps/app/tests/qml_test.cpp` (`app.qml`) | The window: `Main.qml` loaded offscreen with the real model. The test runs a FIND and an Information operation through the window against the simulated target. Then it reads a media set, ticks its load through the window's own check box and starts an Upload from the window's button. Each QML warning causes the test to fail (a binding to a name that is not there, a property that cannot be overridden). The test can save pictures of the window: `adl_app_qml_test <workbench.png> <first-run.png> <right-to-left.png> <preferences.png> <about.png>`. Each argument is optional, in that order. `ADL_DARK=1` selects the dark scheme. The offscreen platform on Windows has no fonts, unless `QT_QPA_FONTDIR` points to fonts |
| `tests/ui/qml/tst_main_window.qml` (`ui.tst_main_window`) | The loader window through Qt Quick Test. It uses the real `Main.qml` and `LoaderModel`, offscreen. It uses Qt Quick Test's own mouse and key events on the window's items. The tests cover typing a target, FIND, and clicking the target that it found. They cover reading the information into the configuration list, and the selection and re-check of a media set. They cover ticking its loads through the check box and the All/None buttons. They cover an upload started from the Upload button and checked against what the target read. They cover the two download modes. One mode is a media defined name. The other is the operator defined selection with its confirm button, unticked file by file through `downloadChoiceCheck`. "Choose none" cancels the download. They cover a refused operation that opens the error dialog, and its OK that dismisses it. They cover Clear that empties the activity log. They also cover **Abort in the middle of an upload and of a download**. The test stops the engine in the middle of the transfer. It asserts that the progress bar is shown and Abort cannot be pressed two times. It asserts that the target confirms the stop and part of the load is across. It asserts that the error dialog is open. The test asserts this, and does not check "if it is visible". `tst_dialogs.qml` (`ui.tst_dialogs`) opens Preferences, the media set and target properties and About. It types into their fields and closes them through their standard buttons. **Preferences is transactional, and the tests say so.** The test changes each field. Before Save, the model and the settings file continue to have the initial values. Save then writes all of the values to the two (the test reads them back through a second `LoaderModel` on the same ini). Cancel and Esc do not change the model and the file. When the test opens the dialog again, it shows the stored values and not the stopped edit. `test_05` opens About and its Licences page. `tst_first_run.qml` (`ui.tst_first_run`) starts on a settings file with nothing in it. The first-run screen covers the workbench. The test types the defaults into its own fields (address, `THW_ID_POS`, download directory). Start loading opens the workbench, and the workbench starts from the defaults. A new model with the same file finds the first run completed and the same defaults. `tst_window_close.qml` (`ui.tst_window_close`) closes the window. If the window is idle, it closes without a question. If a job runs, the window asks. "Keep working" does not change the job and the window. "Abort and close" aborts, waits for the job to end and then closes. If the job ended while the question was open, no change of state is left to close the window. In that case the window closes immediately and does not abort anything. The receipt of an upload and of a download contains the edition stamp. The window hands the words of the licence model to the loader |
| `tests/ui/qml/tst_right_to_left.qml` (`ui.tst_right_to_left`) | The right-to-left languages, which the test switches through the real `LanguageManager`. In Hebrew and Yiddish the rail is on the right, and the header actions and the segments interchange. A check box keeps its box on the reading side of its label, with its detail indented from the right. A spin box has its steppers on the left. A progress bar fills from the right. A switch to English puts the window back to its initial condition. The test also checks that the manager says which of the eight languages are right to left. |
| `tests/ui/qml/tst_keyboard.qml` (`ui.tst_keyboard`) | Principle 9 for the dialogs, on the real window. The tests check where the focus starts in Preferences, About, the stop-and-close question and the error dialog. In Preferences it starts in the first field, then Tab goes through the fields. In the stop-and-close question the focus is on "Keep working", where Return does not stop anything. They check Enter that saves, Esc that does not change the stored values, and Esc that acknowledges a failure as OK does. They check the focus that goes back to the control that opened the dialog |
| `tests/ui/qml/tst_navigation.qml` (`ui.tst_navigation`) | The loader's lists and groups by keyboard. Three FIND answers (shown without a FIND) are one tab stop with Up/Down/Home/End/Enter and a 2 px marked selection. The dock tabs are one control with arrow keys that wrap and that a click cannot uncheck. The activity log scrolls by Page/Home/End and copies with Ctrl+C. Its description names the platform's own copy key. The configuration list is a tab stop. The header chip and the status bar agree after a failure. The title of the next-step banner is the same as its button |
| `tests/ui/qml/tst_accessibility.qml` (`ui.tst_accessibility`) | The 2 px ring on a field and a spin box. The 24 px steppers and check box rows. Accessible names that contain the text on the screen (and the name of the spin box editor). A field that an external tool sets (UI Automation, voice control), and that goes into the model |
| `tests/ui/qml/tst_layout.qml` (`ui.tst_layout`) | The window at its 1000×620 minimum. The key controls in the window. The dock folded, and the plan a minimum of 340 px. An open dock of 150-260 px. A scroll bar that you can see on the upload and download pages that overflow. Check tile details that wrap and do not elide |
| `tests/ui/qml/tst_tones.qml` (`ui.tst_tones`) | The status vocabulary. One glyph for each tone. Warn and fail that do not share an ink or surface. The log's four severity words. A chip's glyph, fill and border for each tone, and chip text at 11 px or more. The contrast of each tone's ink, the selection border, the progress fill, the disabled label and the focus ring in the two schemes. The setting for less motion, and `Theme.fileUrl` |
| `apps/app/tests/companion_model_test.cpp` (`CompanionModelTest`, `app.tests`) | The loader's Pro tools (`CompanionModel`), with a companion in memory and tools that are scripted programs on the fake platform. The list says what was found: a companion that passed, one that failed a check with its sentence and details, and none at all. A window with no key looks for nothing, and one with no Pro package and no paid licence offers no list. A button for a role is there only when a tool that was checked fills it. To keep a record, the window must have an archive. It then runs the tool with the arguments of the role and a copy of the record, and removes the copy afterwards. The key file and the text are given only with a key. Exit code 5 says the licence does not cover the tool and offers the licence. A comparison says that the two agree, or how many findings there are. A plan is checked and run and holds the loader's port. A plan that is not valid is not run. Stop asks, and the second press ends it. A tool that breaks its contract is said to have. A file that changed after the window looked stops the call. With a root key, the keys come from the list of signing keys. The window uses the list in the user's folder and remembers its serial. With no valid list, the window tells you that it checked nothing, and it offers no tool. It ignores a list older than the serial that it knows, and tells you why. A newer list with a new key makes a companion usable, and a list that withdraws the key stops the companion. Each call selects the list again. Thus a list that arrives after the search can withdraw the key at the start. The record of each operation is kept only when that is on, and a line of the log says how it went. The model is destroyed while a tool runs |
| `apps/app/tests/loader_model_test.cpp` (`LoaderModelTest`, the record) | The record that the window makes when an Information operation ends. The same code makes the file of `adl_load --record`. The record has the program, the licence from the window and the parts that the target held. The next operation removes it. A window that gives no licence names none. A plan that holds the loader's port keeps each operation from starting. A line from external sources the engine joins the log |
| `tests/ui/qml/tst_pro_tools.qml` (`ui.tst_pro_tools`) | What the loader's window shows of the Pro tools. The tests use the real `Main.qml`, a `CompanionModel` with a companion in memory (`tests/ui/companion_rig.hpp`: `companionRig.use(scenario)` and `companionRig.behave(command, how)`) and the suite's `licence`. A Community window with no Pro tools shows nothing and points to nothing. A paid licence with none found gets a list that says so. A companion that was found is listed with its signer and roles. One that failed a check says why and offers no role. The buttons of the roles are there with no licence, and with an ended one, and are not greyed. A button that uses a record waits for one. The tests cover a record that the window keeps, and a tool that has no licence (with its sentence and a link to the Licence window). They also cover a plan that holds the loader's port, and Stop two times. They also cover a plan that is not valid, a comparison with a baseline, and a tool that breaks its contract. Keeping each record is off until it is turned on, and then asks nothing. If you close the window while a tool runs, it asks first. The list lays out right to left in Hebrew |
| `tests/ui/qml/tst_licence.qml` (`ui.tst_licence`) | What the window of the loader shows about the licence. The tests use the real `Main.qml` and a `LicenceModel` with licence files in memory. They use the published test key and a time of the test's own. `tests/ui/licence_rig.hpp` has `licenceRig.use(state)`, which puts the rig in each state. The tests cover the edition chip in each state, and its tone and accessible name. They cover the chip that opens the Licence dialog by mouse and by keyboard. They cover each state shown in the dialog, and what the licence includes and why not. They cover two files listed with the better one in use. They cover the notice below the header and its two types of dismissal. They cover the edition line of About and its procedure to the dialog. They cover the Support dialog that copies a licence number, an address and the details to the clipboard. They cover importing a licence and a damaged file. They cover removing a licence after asking (the safe answer is the default). They check that no control is disabled in all states |
| `tests/ui/licence_model_test.cpp` (`ui.licence_model`) | `LicenceModel` (`libs/ui/licence_model.cpp`), QtTest, offscreen. The words, tones and chip for each state. The states are none, valid, ends soon, grace period, ended, not started, and the date looks incorrect. They also include not valid for each reason, and a build with no keys. The features and why not. The notice, and what dismissing it remembers across runs. Importing an edition, and the same file again. Importing a damaged file, and a missing file. Importing an ended or future licence, a full folder, and a failing disk. Removing. The clock reset of a licence. Support in its three forms. No word says activate, register or unlock. The stamp that the loader writes (`stamp`). It gives the Community edition. While a licence is in force (valid, ending soon, grace period), it gives the edition with its licence number. When the licence has ended, it gives the edition without the number |
| `tests/system/smoke_app.cmake` (`system.*.starts`) | The built programs as processes. `adl_app`, `adl_media_gen` and `adl_mock_target` each start offscreen with `--smoke-test`. Each **must draw its window's first frame, print `smoke-test: first frame drawn` and exit 0**. An application that cannot load its QML or find a Qt plugin exits with an error. An application that does not show its window runs until the time-out. The two fail. `ADL_SETTINGS_DIR` redirects the settings of the programs to a directory in the build tree. The test makes sure that the program wrote its ini file there. This proves that the redirection worked and that the program did not use the real registry key or configuration file |
| `tests/ui/window_state_test.cpp` (`ui.window_state`) | The window geometry that the three programs share (`libs/ui/window_state.cpp`), on a bare window on the offscreen platform. The default size and place when nothing is stored. A stored size and position that come back. A size below the minimum that the code increases. A size larger than the screen, which the code decreases to the screen (less 48 and 80 pixels). A position on no screen that the code ignores. The code does not use a position that nobody saved. A maximised window that opens maximised. What the code writes when the window closes: it does not remember the maximised rectangle as the size of the window |
| `tests/unit/translations_test.cpp` and `translations.current.*` | The Qt Linguist catalogues of the three programs and the shared interface. The test reads them as files, so it runs on each leg, with Qt or without. It checks that no message is unfinished or vanished, and none is empty. It checks that placeholders, plural forms, markup and identifiers are kept. It checks that no sentence stays in English. It checks that all seven translations have the same messages (the eight languages are English and these seven). It checks that the English plural catalogues are complete. The `translations.current.*` tests (`cmake/CheckTranslations.cmake`) run lupdate on a copy of the catalogues. They fail if the catalogues do not agree with the sources. They ignore `<location>` lines. They check shape and not if the translations are good ([translations](translations.md)). |
| `apps/app/tests/window_state_test.cpp` (`app.tests`) | The placement rule of `libs/ui/window_state.cpp` as plain functions. A stored coordinate that the code reads as signed. This holds also when the Windows registry kept it as an unsigned DWORD (a window on a monitor to the left of the primary one). A title bar that must be reachable (96 by 24 px) on the available area of some screen, and not a single pixel of overlap |
| `apps/media_gen/tests/generator_test.cpp` (`media_gen.tests`) | The model and worker of the generator (QtTest). The header file name follows the load part number. A generated media set verifies, and the loader's own reader (`read_media_set_summary`) accepts it. A form that the generator refuses. The tests cover an invalid part number, and a file name that the naming rules refuse. They cover a file, header or batch name that the standard accepts and that the portable name rule of the folder tree refuses. They cover duplicate names and no data files. A change of language keeps the outcome of the run. The Check value column is what the `NO CHECK VALUES` chip counts. The generator places data files round-robin on the members. It makes the batch file when it is requested. A cancel before anything is written writes nothing. A cancel after the tree is written, and after the set verified, makes the generator remove what it wrote and tell the operator. A write that fails keeps no incomplete set. An allocation that fails ends the job cleanly. The set comes into view with its name in one step, and does not replace one that is there. `the_form_and_the_plan_rules_agree` holds the form of the window and `adl::set_maker::validate` to the same answer on a table of inputs. This makes the window and `adl_make_set` refuse the same sets |
| `apps/media_gen/tests/qml_test.cpp` (`media_gen.qml`) | The window of the generator, `GeneratorWindow.qml`, loaded offscreen with the real model. The test fills in the form and starts a generation from the window's own Generate button. The generation must end with a verified media set. Each QML warning causes the test to fail. The test also checks that the window marks a name that the folder tree refuses on its row. It checks that the `NO CHECK VALUES` chip follows the Check value column. It checks the footer's state mark. It checks that a change of language keeps the outcome of the run. If the test gets a second argument, it saves a picture of the window |
| `tests/mock_target_core/storage_test.cpp` and `settings_test.cpp` (`mock.core`) | The folders that the mock target reads and writes. The tests cover a safe name for each file, an upload stored byte for byte, and the files that it holds. They cover what cannot be made or written. They also cover what the settings of the operator become in the configuration of the engine, without Qt |
| `tests/mock_cli/json_test.cpp`, `events_test.cpp` and `options_test.cpp` (`mock.cli`) | The command `adl_mock` without a network. The tests cover its hand-written JSON writer: escaping, bytes that are not UTF-8, and the number with milliseconds. A strict reader of the test's own reads the output back. They cover each event as a JSON line and a plain line. They cover the options (each one, its limits, and what is refused, with `--scenario` and the fault options that it cannot be given with). They cover the events of a scenario (`scenario_step`, `scenario_datagram`, and the keys that are added to `started` and `stopped`, with `scenario_features` and `scenario_idle`) and `--scenario-actions`. They also replay the seeds of the fuzzer of the command line with the ordinary compilers (`libs/mock_target_core/fuzz`, [Fuzzing](fuzzing.md)) |
| `tests/mock_scenario/scenario_file_test.cpp`, `scenario_player_test.cpp` and `fuzz_replay_test.cpp` (`mock.scenario`) | The scenario file of the mock target. The file tests cover the example of the guide, read and written back byte for byte. They cover each action with each trigger that you can use with it, and the parameters of each action and their limits. They cover the operation that a step is for, and the writer. They cover the file on a disk: one that is not there, a folder, too large, and a name not in the code page. Each case has its own full sentence. The player tests run without an engine. They cover the nth request, then each kth, and `times`. They cover the operation that the player counts for, and status files and times. They cover the draws of a chance and of a range of delays, checked against an independent implementation. They cover what the observer is told, and the steps that did not fire. The player tests also cover the faults on a datagram. They cover the selector `on`, and `count`. They cover a chance that each datagram that agrees draws from the own stream of the step. They cover a delay that keeps its draw at the trigger. They cover armed steps dropped when an operation ends, and the steps armed that met none. The tests also run the seeds of the fuzzer of the file, and each prefix of them, through the checks of the harness |
| `tests/mock_scenario/engine_test.cpp` (`mock.scenario.engine`) | Scenarios run against the real engine of the loader (`DataLoader` and `Runner` with a fake host) on the fake network. The cases are a slow start (WAIT on the first request, a delayed answer to the second upload request). Other cases are status files lost by chance and a drawn delay. The last cases are a refusal with 0x1002, an abort and a silence. The cases for the faults on a datagram are an acknowledgement lost, and a block of a status file lost. Each is sent again after the time-out of its sender, so that the upload is longer by that time. Other cases are a datagram delayed, and one sent three times. Other cases are one held until the next goes, and one held until its time is up. For the first, the test writes down the order of the datagrams of the target on the wire. In one more case each acknowledgement is lost, and the loader gives up. In one more case datagrams are lost by chance, the same for the same seed and not for a different seed. The last case is `corrupt_served` in a media download. The loader reports the check value that does not agree and keeps the file. The one byte that is different is the middle one. The clock is the clock of the fake world, and the draws are integer arithmetic. So each run gives the events that the test records, with their times, on each run and each system. The test runs each case two times, and a different seed gives different lost files |
| `tests/mock_cli/command_test.cpp` (`mock.command`) | The own run function of the program runs in a thread on 127.0.0.1. The real engine of the loader (`DataLoader` driven by `Runner`) runs against it through real sockets. The cases are Information, an Upload stored byte for byte, the two Downloads, and a refused operation counted. Other cases are `--seconds`, the plain output, `--version` and `--help`. The last cases are the exit codes for incorrect usage, a folder that cannot be used and a port that cannot be opened. The test reads each line in `--json` mode as JSON. The test also runs each fault of the command through the same real sockets. It checks what the engine of the loader reports and the events that the program writes. The faults are WAIT on the first request (the loader asks again) and on each request (it gives up). They include each operation refused with 0x1000 (denied) and with 0x1002 (not supported). They include an initialization file of invalid structure (a protocol error, and a status of `null`). They include the loss of each second status file (a gap in the counter). They include a bit flipped in what it serves (an unsupported protocol version). They include an incorrect check value option (reported, the file kept). They include an abort after two status files. The last fault is a silent target (the time-out of the loader, and no end event). The WAIT limit and the time-out of the loader are shorter for the last two. The run time of the group is about 40 seconds. The test also runs `--scenario` through real sockets. It covers the events. These are the keys of `started`, and each `scenario_step` with its seconds, status or milliseconds. They are also the steps that did not fire in `stopped`. It checks the same events without their times (and the port of the loader) on each run. It covers the plain lines. It covers a fault on a datagram with its `scenario_datagram` event, and the steps armed that met none (`scenario_idle`). It covers `--scenario-actions` and the `scenario_features` of `started`. It covers a refusal with 0x1002 written before the operation ends. It covers each reason to refuse a scenario, with its exit code and sentence. The reasons are a file that is not valid, and a file that is not there. They are also a fault option adjacent to it, and a silent step with no `--seconds` |
| `tools.adl_mock*` (CTest) | The built `adl_mock` started as a process: `--version`, `--help`, incorrect options refused, and one second of running with its events written. `tools.adl_mock.unicode_folders` (`tests/mock_cli/mock_unicode.cmake`) starts it with `--holds` and `--storage` named with an accented letter, Japanese, a character not in the Basic Multilingual Plane and spaces. The loader (the hidden client of `adl_mock_command_test`, tag `[unicode_client]`) is the next command of the same `execute_process`. The loader downloads a file that the folder holds and uploads a load. The test checks that the folders that CMake lists have the names that it gave. It checks that the upload is in the storage folder. It checks that the program names it with the same bytes. With `main` reading `argv` it fails on Windows. It has the lock of `mock.command`, because it uses the ports of that test |
| `tests/mock_target_core/engine_test.cpp` (`mock.engine`) | The mock target's engine against the loader's real engine (`DataLoader` and `Runner`) on the fake network. This shows that it is a target that the loader can use. The cases are FIND answered with the configured identity, and Information. Information also runs with the mock target on a port other than 59 and the loader on 59. Other cases are an Upload that supplies each file byte for byte, and the two Download modes. Other cases are an operator abort in the middle of an Upload and at the first status file, each one confirmed. The last cases are the injections. The injections are a refused Upload, a silent target, a garbage initialization file and an incorrect checksum option. They are also a lost status file seen as a gap, the target's own abort after a number of status files, and a WAIT answer. The test also checks what the engine does when the loader does not do its part. It uses a loader that is a script (`scripted_loader.hpp`) adjacent to the engine of the loader. In one case the acknowledgement of the initialization file is lost, and block 1 is sent again after two seconds. In one case the acknowledgement is not given. The target sends block 1 two times, then it is ready for the next request. In one case the script sends an ABORT with a code of its own. The target answers with 0x1004, and the operation ends. In the last case the loader goes silent. The operation ends eight seconds after the first status file, with 0x1003. An Information operation of the engine of the loader follows each of these, and the target serves it |
| `apps/mock_target/tests/model_test.cpp` (`mock.model`) | `MockTargetModel` on its worker thread with the fake platform. The tests cover start and stop. They cover an Upload through the model that stores its files. They cover a link that fails and so reports the error. They cover the bind to the loopback address only when it is requested. They cover a name that the loader sends. The model stores it only if it is plain and portable: a load directory is not a device or a dotted name. They cover a start and an immediate stop, after which the worker is free. They cover the role numbers of the activity log that the shared `LogView` reads |
| `apps/mock_target/tests/qml_test.cpp` (`mock.qml`) | The window of the mock target, `TargetWindow.qml`, loaded offscreen with the real model. The test starts and stops the target through the window's own buttons (the footer's state mark follows). The Ctrl+C text of the activity log contains the time and the severity word of each line. Each QML warning causes the test to fail. If the test gets a second argument, it saves a picture of the window |
| `tests/loopback/load_command_test.cpp` (`load.system`, the cases tagged `timeout`) | A loader that is a script on a real socket of the loopback address (`tests/mock_target_core/scripted_loader.hpp`). It runs against the engine of the mock target on a thread of its own. The script says ABORT with a code of its own (the target answers 0x1004 and ends the operation). Or the script reads the initialization file and goes away (the target ends the operation at its time-out with 0x1003). Then the real `adl_load` runs an Information operation, which is served and completes |
| `tests/loopback/loopback_test.cpp` (`loopback.integration`) | The loader's real engine (`DataLoader` driven by `Runner`) against the mock target's engine through real UDP sockets on 127.0.0.1. The mock target's engine runs on a thread of its own. The scenarios are Information, and an Upload byte for byte. They are also a media defined and an operator defined Download, and an operator abort in the middle of an Upload. Each port is above 1024 and below the dynamic range. The status heartbeat of the mock target is 1 second. Each scenario builds its own target, host and directories. The test does not run FIND, because the standard fixes it to port 1001 on the two ends |
| `tools.write_payloads*` (CTest) | The tests check that `adl_write_payloads` writes each scenario to a fresh directory and verifies it. The setup test `tools.write_payloads.clean` empties the directory first, because the program does not overwrite. They check that `--list` works. They check that the program refuses an unknown scenario or a missing output directory. `tools.write_payloads.unicode_folder` (`tests/system/write_payloads_unicode.cmake`) starts the program as a process. The output folder is named with an accented letter, Japanese, a character not in the Basic Multilingual Plane and spaces. It checks that the folder that CMake lists has that name. It checks that a media set is in it, and that the program names the folder with the same bytes. With the program reading `argv` it fails on Windows |
| `tests/set_maker/*_test.cpp` (`set_maker.make`, `set_maker.inspect`, `set_maker.plan`, `set_maker.validate`) | The media set generator without a window (`libs/set_maker`), on real files in a temporary folder with no Qt. `make`: one load on one member is a set that the own check of the loader accepts. The data files of some members are dealt out as the window does. Two loads and a batch. Each check value type is recorded and verifies. The same plan gives the same bytes into two folders. A stop at each of the five places keeps nothing. A file that cannot be allocated, all other failures of memory and an unexpected exception end the job. A source that cannot be read. A place that is taken (refused before a file is read). An empty folder that the program uses. The first free name. Unfinished sets adjacent to the place and the limit on them. A folder that cannot be made. `inspect`: the facts of a made set are the facts of its plan. The tree and its members give the same answer. The rule that finds the files of a load is a copy of the one in `libs/arinc665/src/media_set.cpp`. It finds the file that `read_media_set` finds, in a made set and in the four sample scenarios. A file that `FILES.LUM` does not list. What is not a media set says why. `plan` and `validate`: the default names, and the batch targets that are derived. Also the load types, the check type words, and each rule of the window applied to a full plan |
| `tests/make_set/*_test.cpp` (`make_set.description`, `make_set.cli`, `make_set.fuzz`, `make_set.docs`, `make_set.command`) | `adl_make_set`, with no Qt. `description`: the example of the guide is read. The tests cover the defaults, each key, each limit and each sentence of a refusal, with its place in the file. An unknown key is refused wherever it is. A source is a relative path with `/`. What the strict reader refuses is refused. A description written out and read again is the same description. `cli`: the JSON that the program writes (escapes, bytes that are not UTF-8, seconds, commas), and the options and each refusal. `docs`: the program reads the example description on `docs/file-reference.md`. The page names each key of that example and of an inspection document that the program writes. `fuzz`: the seeds and the inputs that caused a crash of the harnesses in the past of `libs/set_maker/fuzz`. Also each prefix of a description seed, run by the checks of the harnesses. Also each set seed, through the disk also. `command` (system): the function of the program on temporary folders. The own check of the loader says that what the program makes is a media set. The tests cover the events, in order and with their keys, read back as JSON. They cover the plain lines, and the same bytes from two places. They cover each exit code 0 to 5 with its `reason` and its events. They cover `verify` and `inspect` of a good set and of one with a byte changed. They cover the keys of the inspection document and the facts of the description in it. They cover standard output that cannot be written, and names in three languages. They cover the golden set. The test has the SHA-1 values of its files, so that the three desktops have one answer |
| `tools.adl_make_set*` (CTest) | The built `adl_make_set` as a process: `--version` says `adl_make_set <version> events 1`, and no command is incorrect usage. `tools.adl_make_set.unicode_folders` (`tests/make_set/make_set_unicode.cmake`) starts the program with a description, sources and an output folder. The output folder is named with an accented letter, Japanese, a character not in the Basic Multilingual Plane and spaces. It checks that the folder that CMake lists has that name. It checks that the program names it with the same bytes, and that `verify` and `inspect` find the set by it. With the arguments read from `argv` it fails on Windows |
| `tests/platform/check_fragments.cmake` | `platform.fragments`: each fragment satisfies the platform contract, on each host that runs the test |
| `tests/platform/check_selector.cmake` | `platform.selector`: configures the project with `ADL_TARGET_PLATFORM` set. It checks that the configure step refuses a platform with no code and gives the reason. It checks that it refuses QNX until `ADL_ACCEPT_UNBUILT_PLATFORM` is on and then configures. It checks that a name that is not a platform makes it list the platforms that are there |
| `tools/checks/check_platform_isolation.ps1` | `platform.isolation`: no preprocessor conditionals or defines, no OS headers not in the platform section, no OS tests in CMake that are not in the selector |
| `tools/checks/check_doc_links.ps1` | `docs.links`: each relative link and `#anchor` in each Markdown file resolves, and each picture that a page shows is there. The check must have `pwsh`. It does not use the network. It does not follow links to other sites |
| `tools/ci/check_messages.py` | `docs.messages`: the user's guide describes each text of the C++ code of the programs that says something to the person who uses them. These are the catalogue entries that have a `.cpp` or `.hpp` file as their source. The guide also describes each exit code (`adl_write_payloads`, `adl_load`, the windowed programs, `--smoke-test`). It also describes the sentences and the usage text of `adl_load`. A new message fails the check until the guide has it. The check has its own test, `ci.check_messages` (`tools/ci/test_check_messages.py`) |
| `tools/ci/check_claims.py` | `docs.claims`: no page of the published documentation claims a certification, a qualification, an approval, compliance or a guarantee. The README, the changelog and the security policy have the same rule. The script lists these five words. A page can use them only where `tools/docs/claims_exceptions.json` has an exception that the owner signed off. The programme of a user can apply two standards. The check also keeps the names of these standards to the one page that can use them. The check has its own test, `ci.check_claims` |
| `tools/ci/check_traceability.py` | `docs.traceability`: each test file and test case that the "Tests" column of the two coverage tables names is there. Each row has a test or says why it has none. The check prints the gaps. It has its own test, `ci.check_traceability` |
| `tools/ci/check_tor_tags.py` | `docs.tor_tags`: the requirements table of the qualification draft names Catch2 test cases in its rows. Each of these test cases contains the tag `[ADL-TOR-nnn]` of its row. Each such tag is an identifier of the table, and the row names its test case. It has its own test, `ci.check_tor_tags` |
| `tools/ci/test_publish_site.py` | `ci.publish_site`: the wiring of publishing the site between releases ([CI](ci.md#publishing-the-site-between-releases)). It holds `publish-site.yml`, `docs.yml`, `release.yml`, the `docs-site` action and `plan.json` to the list in `tools/docs/site_paths.json`. The publishing itself is in `icl-common-infra`, with its tests. It uses no `git` and no network. The job `Docs build (strict)` runs it too |
| `tools/checks/check_doc_paths.ps1` | `docs.paths`: each repository path that a Markdown file names in a code span is a file or folder that the repository has. An example of a path is `apps/app/core` or `tools/ci/sync_cmake.py`. The case is the same. The check does not read fenced blocks. It does not check placeholders (`<name>`, `*`, `$HOME`), and it does not check a path that does not start at the repository root. It skips `deps/` and a short allow-list in the script. The allow-list holds a standard that is not in the repository, a planned folder and a file in a package, each with its reason. Fix a stale path in the page. Use the allow-list for a path that must not be there on purpose. The check must have `pwsh` |
| `tests/system/check_notices.cmake` | `system.notices`: `NOTICES.txt` and `LICENSE.txt` are in the same folder as the executables. `NOTICES.txt` names what the build ships (Qt at the version that the build used, the typefaces, the publisher of the standards). It has the text of the terms (the LGPL and the OFL) and what the platform adds. It has no `{{placeholder}}` left. `LICENSE.txt` is the GPL |
| `tests/packaging/check_install.cmake` | `system.install_consumer`: the development package ([Releasing](releasing.md#the-development-package)). The test installs its component into a scratch prefix. The headers, the CMake package and `LICENSE.txt` are there. The exported targets do not name the source tree, the build tree or a build-only target (`adl_warnings`, `adl_sanitizers`, `adl_coverage`, `adl_tracy`). A small program that the test builds against the package with `find_package(adl)` runs. The build registers the test only for an optimised build. The libraries of a Debug build contain the sanitizers, and a program that uses them must also be built with the sanitizers. Because of this, the test runs on the Release builds of CI and in `release.yml` |
| `tools/release/check_sbom_libraries.py` | `release.sbom_libraries`: the libraries that `tools/release/make_sbom.py` lists in the bill of materials are the ones that the development package installs, no more and no fewer. The package installs each `adl_install_library` in `libs` |

## The UI suite

`tests/ui` is the suite for the window, written with Qt Quick Test. Each
`tests/ui/qml/tst_*.qml` file is a `TestCase`. CTest runs one process for each
file (`ui.tst_main_window`, `ui.tst_dialogs`, `ui.tst_first_run`, `ui.tst_window_close`, `ui.tst_right_to_left`,
`ui.tst_keyboard`, `ui.tst_navigation`, `ui.tst_accessibility`, `ui.tst_layout`, `ui.tst_tones` and `ui.tst_licence`).
Because of this, a media set that one file reads cannot have an effect on the next file. `ui.window_state` and
`ui.licence_model` are separate QtTest programs.

`UiSetup` (`tests/ui/ui_setup.hpp`) makes the same rig that the other tests of the application use. The rig has the real
`LoaderModel` on its engine thread and the simulated target on the fake platform. It also has a media set that the setup
writes to disk and mirrors into the fake host. `UiSetup` gives the model and a small `Harness` to QML as context
properties.

The build compiles the QML of the application into a module. Its controls come from `libs/ui/qml`. Because of this, the
build of the suite copies the shared QML and the window QML into one directory. The directory has a `qmldir` that
declares the `Theme` singleton. The tests load the `Main.qml` in that directory.

This `Main.qml` is the window's own source. The build copies it and does not reimplement it. The copy lets a direct
component load see the same components as the module.

The events are the events of Qt Quick Test. `mouseClick` clicks the button or check box. `keyClick` types each
character into a field. `tryCompare` and `tryVerify` wait for the model on its worker thread.

The assertions read what
the window shows. This is `statusState`, the configuration list, the result label and the text of the error dialog.
They also read what the operation did. `Harness` reports the files that the target read, the downloads in the fake
file system and the rows of each list.

The test makes the window sufficiently tall for the full left column to be on screen. The
window does not receive a click on an item that has scrolled out of view.

The error dialog is a Qt Quick `Dialog`, like the other dialogs. It is not a native message box, because a native modal
runs its own event loop and Qt Quick Test cannot drive it. This also keeps the look of the dialog the same on each
desktop. The suite uses the footer buttons of the dialogs. `AppDialog.standardButton()` maps `Dialog.Ok`, `Dialog.Save`
and `Dialog.Close` to the primary button and `Dialog.Cancel` to the secondary button. For this reason the test clicks
the same Save/Close that the operator clicks.

## Settings in the tests

A test does not read or write the settings of the person who runs it. It also does not read or write the settings
that a different test, or the run before, left. There are three mechanisms. The mechanism is different for each thing that the test
runs:

- **A test program that uses `QSettings`** (`app.tests`, `app.qml`, `ui.*`, `ui.window_state`) moves the default
  format and place into a scratch directory (`tests/support/scratch_settings.hpp`). `adl::test::ScratchSettings` is
  an ini file in a `QTemporaryDir`. `LoaderModelTest::init()` and `WindowStateTest::init()` move it to a new empty
  directory before each test and delete the old directory. For this reason `lastAddress`, `downloadDirectory` and the
  last media set of one test are not there for the next test. `settings_in()` gives each `LoaderModel` test its own
  file. The `Harness` of the UI suite has an ini of its own.
- **A program that starts as a process** (`system.*.starts`) gets `ADL_SETTINGS_DIR`, which points to a place below
  the build tree. The program then uses an ini file there ([the application](app.md#where-the-settings-are-kept)).
  Each `main()` reads the variable through one helper, `adl::ui::redirect_settings_from_environment()`
  (`libs/ui/settings_location.cpp`).
- **The scratch space** of the full run is in the build tree. `ctest --preset` and the `check-*`
  targets set `TEMP`, `TMP` and `TMPDIR` to it. A test removes the directories that it makes.

## Holding a transfer half way

The fake platform runs in virtual time. A full transfer uses some milliseconds of real time. A test on a
different thread cannot be sure that the transfer continues to be in progress when the test presses Abort. The
earlier abort tests held the host factory. For this reason the abort came before the target had contact.

`tests/support/gated_host.hpp` is a `Host` that forwards to a different `Host`. It can hold the thread that uses it at a
selected file call.

For an upload, `arm(Event::open_read, 2)` holds the engine's thread when the target requests its second file. At
that point the target read the first file. Before an upload starts, the application opens each file of the set one
time, to see that none changed since the check. The count starts after those calls. For a download,
`arm(Event::create, 2)` holds the thread when the second file starts to arrive.

The test waits until the thread is at the gate, requests the abort and releases the gate. The test makes the target
slow (`SimPlan::work_time`), so the target cannot complete on its own. The UI suite uses the same gate in
`Harness::holdUploadAtSecondFile()` and `holdDownloadAtSecondFile()`. The run is deterministic. The engine is
single-threaded and the clock is virtual. For this reason, what the target did when the thread gets to the gate is
the same each time.

## The RTOS test programs

FreeRTOS and Zephyr have test programs of their own, because an RTOS image is a project of its own
(`tests/platform/zephyr`, `tests/platform/freertos`, [building](building.md#zephyr-and-freertos)). Each program
builds the same Catch2 sources as the desktop programs, from one list
(`tests/platform/rtos_support/test_sources.cmake`).

The list has everything that `adl_platform_tests` runs. This is the portable types, the memory types, the fake platform,
and the conformance suite. The suite runs against the real host of the port and against the fake. It also has everything
that `adl_engine_tests` runs: the 615A engine, the runner and full operations against a simulated target on the fake
platform. Each program has two test cases of its own (`stack_storage_test.cpp`: a thread on a stack that the caller
made, which only an RTOS port has).

The last line of the Zephyr program is `All tests passed (36355 assertions in 231 test cases)`, on `native_sim` and in
QEMU. The host in the test is different: the port, on `native_sim` of Zephyr or on the FreeRTOS POSIX simulator. If you
add a test to the lists of `tests/CMakeLists.txt`, add it to that file also. If you do not, the RTOS programs will not
run it.

`tests/platform/rtos_support/temp_dir.hpp` replaces `tests/support/temp_dir.hpp` for these programs. It
makes the scratch directory, and removes it with everything in it. It does this through the platform's own `FileSystem`
in the mount point (`/lfs` on Zephyr, the root of littlefs on FreeRTOS). The reason is that the file system of the host is
not the file system that the port sees. The `[conformance]` tag works as it does on the desktops:

```sh
ADL_CATCH_ARGS="[conformance][network]" tools/ci/zephyr_native_sim.sh   # Zephyr: Catch2's arguments in an environment variable
build/freertos-posix-sim/bin/adl_freertos_tests "[conformance]"           # FreeRTOS: a program with a command line
```

`tests/platform/zephyr_smoke` is not part of this suite. It has some checks (clock, memory, threads, a mutex, a queue,
UDP) that run on a Cortex-M3 in QEMU. The toolchain of the Zephyr SDK builds it, with no exceptions
(`tools/ci/zephyr_qemu_smoke.sh`). The Zephyr test program itself also runs on a Cortex-A9 in QEMU with that toolchain
(`tools/ci/zephyr_qemu_suite.sh`). It runs the same 231 test cases.

The RTOS programs do not run these tests. They are the codec and ARINC 665 unit tests (`adl_unit_tests`), the tests of
the target library (`adl_target_tests`), the tests of the application, and the loopback integration test. The unit tests
test code that the desktops run. The loopback integration test runs the engine of the mock target through real sockets.

The target library runs on the RTOS simulators differently. CI builds the examples `examples/zephyr` and
`examples/freertos`, and `adl_load` loads each one (`tools/ci/zephyr_target.sh`, `tools/ci/freertos_target.sh`).
[Platform abstraction](platform-abstraction.md#the-freertos-and-zephyr-ports) lists what the simulators do not show.

## Golden payloads

`tests/golden/make_golden.py` writes a header file, a batch file and the three lists
of a two-member media set. It is a second implementation of the formats. It follows
the tables and figures of the standard, and it shares no code with the library. It
gets the CRC from the sample program in Appendix K and the digests from Python's
`hashlib`.

Its output is `tests/golden/golden_payloads.hpp`. The repository holds this file, so you do not use
Python to build the tests. `golden_test.cpp` builds the same scenario with the library and compares
the bytes. `tests/support/fixtures.hpp` forwards to the scenario in `adl::samples`, which mirrors
the script, input for input.

If the format changes on purpose, change the two and regenerate:

```sh
python tests/golden/make_golden.py
```

This catches a mistake in the C++. It does not catch a misreading of the standard
that the script shares. [The coverage page](arinc665-coverage.md#places-the-standard-is-unclear)
lists where the standard is unclear.

`tests/golden/make_golden_615a.py` does the same for ARINC 615A-3. It writes the TFTP requests,
option acknowledgement, ACK, DATA and error packets (with `WAIT:50` and `ABORT:1004`), the
FIND request and answer, and each protocol file. It follows the tables of section 6.4,
Attachment 3 and the layouts of RFCs 1350 and 2347. It shares no code with the library. Its
output is `tests/golden/golden_615a.hpp`. The repository holds this file.

`arinc615a_golden_test.cpp` builds the same packets and files with the library and compares
the bytes. It also reads the independent bytes back.

The test builds through `tests/support/sample_615a.hpp`, which mirrors the script input
for input. If the format changes on purpose, change the two and run
`python tests/golden/make_golden_615a.py`.

The script uses the same selections that [the codec page](arinc615a-codec.md#places-the-standard-is-unclear)
lists. Because of this, it cannot show that they agree with a different implementation. The [interoperability
test](#interoperability-with-another-implementation) does that for some of them. The packet examples of Appendix G
are figures with no bytes in them. For this reason the standard gives nothing to check the TFTP layouts against,
but not the `WAIT` and FIND examples and the RFCs.

## Interoperability with another implementation

The golden payloads come from this project's reading of the standards. These tests use data that code from someone
else made. The other implementation is Thomas Vogt's open-source ARINC 665 and ARINC 615A tool suites.

CI runs two checks with that data:

- `tests/unit/other_tool_test.cpp` reads the media sets in `tests/fixtures/other_tool_sets`. The other tool wrote
  them from input that this project invented for the test. `PROVENANCE.txt` records the version of the tool and the
  command.
- A case in `tests/unit/protocol_files_test.cpp` holds the codec to the bytes of a download request that the other
  data loader sent.

To make the fixtures again, follow `PROVENANCE.txt`. The tool is not part of this repository.

The project also ran the programs against the two suites by hand, in the two directions. CI does not do that run.
[What has been checked](status.md#checked-against-another-implementation) lists what ran, what passed, the faults
that the run found and what the run did not try.

## Breaking the code on purpose

The project broke the code on purpose and ran the tests. This showed if the suite fails when the code is incorrect. The
breaks in the ARINC 665 library were an incorrect pointer in the header, and file resolution that ignores the CRC. They
were also check characters added where they are exclusive-ored, and a Load CRC of the incorrect part of the header.
The last breaks were a Load Check Value that starts too early, and text fields not padded to a word. The tests caught each
break. 53 test cases caught the last break.

The project checked the 615A codec in the same way, with 25 deliberate breaks, one at a time:

- a block number that wraps to 0
- a different transfer mode
- a WAIT text without its colon
- lower-case ABORT digits
- block size limits that are off by one
- a FIND terminator
- the FIND field limits
- a different version
- a text length without its terminator
- a left-adjusted ratio
- a file length that does not include its own four bytes
- the fields of `.LUS`, `.LCS` and `.LNR` interchanged or incorrect by one
- a status code permitted in the incorrect field
- a decoder that ignores the file length or the version
- an empty necessary text
- a checksum with no limit on its length
- case-sensitive option names
- an oversized DATA block
- an empty OACK

The tests caught each break. At first, they did not catch one break: the FIND hardware identifier limit. The reason is
that the test took its figure from the same constant that the library used. The test writes the limits out.

The project checked the engine in the same way, with 38 deliberate breaks, one at a time. For each break, it rebuilt
the code and ran the tests (`adl_engine_tests` runs for 15 seconds). These are the breaks:

- a sender that answers a duplicate ACK with the block again
- a block number that wraps to 0
- two retries and not one
- no dally
- a size mismatch ignored
- a checksum that always agrees or that fails the transfer
- a repeated block not acknowledged
- all block sizes accepted
- a stray transfer ID answered
- a WAIT in the middle taken as a WAIT
- an abort that sends nothing
- an OACK with a larger block size accepted
- the time-outs of the standard changed by a second (TFTP, DLP, FIND)
- a second DLP retry
- an exception timer ignored
- a repeated status counter shown again
- lost status files not counted
- a first counter of 1 called a gap
- the list written before the accepted status
- an abort that does not close transfers or does not answer the first status file request
- the protocol version not checked
- a file nobody requested taken
- a checksum mismatch failing the operation
- the Information fast path lost
- WAIT not waited for
- no fallback when the target refuses the options
- `WAIT` answered with an error
- completion that does not wait for a transfer that is open
- a FIND answer accepted late, repeated, or with no identifier
- a list transfer that does not suspend the time-out
- the port option always sent

Six breaks survived the first run:

- the block size that a server accepts
- the time-out that runs while a status file or the list arrives
- a first counter of 1 reported
- an abort that waits for the status file and does not end the open transfers
- completion that does not wait
- the suspension of the list transfer

At this time, each of the six has a test that finds it.

One break continues to survive, and it is equivalent. The guard in `check_watchdog` skips the check while a transfer
suspends the time-out. The guard is redundant, because the deadline has the value `never` at that moment. The
Sorcerer's Apprentice break made the test program loop for ever. This is how the bug looks, so the break counts as
caught.

The run did not catch a bug in the runner, but the sanitizer did.
The first version used a socket that an earlier command of the same round closed.

## Adding a test

Put a `TEST_CASE` in the file for the thing that it tests. Or add a file in
`tests/unit/` and list it in `tests/CMakeLists.txt`. Name the case as a
sentence about behaviour. Tag the case. If the standard gives the answer,
use the standard's value and say where it comes from.

Put a test of the code of one platform in `tests/platform/`. The platform section is the one place where the
isolation check accepts OS headers. The helpers that build byte strings, damage a
file and make its CRC correct again are in `tests/support`.

A bug fix comes with the test that failed before the fix.

## The fake and the conformance suite

The tests of the platform layer compare two implementations of one contract. The fake (`tests/fake`, [described
here](platform-abstraction.md#the-fake-platform)) runs in memory on a clock that moves only when the test tells
it to. Because of this, the tests of the engine use no socket and no real time. The conformance suite then
checks that the fake and the real host of each platform behave in the same way. Because of this, the results of
the engine's tests say something about the real host.

A conformance check uses `GENERATE(HostKind::fake, HostKind::real)` and `HostUnderTest`
(`tests/conformance/host_under_test.hpp`). `HostUnderTest` gives the check a host and a scratch directory. A check that
uses real concurrency is for the real host only and has the tag `[real]`. A port runs the suite on its target as
its first test.

## The simulated target

The tests of the operations of the engine use a simulated 615A target (`tests/engine/sim_target.hpp`). The target is
an `adl::fake::Agent` attached to the fake network at an address of its own, with the loader at a different address. It
behaves as sections 5.4 and 6.3 say a target does:

- It serves the initialization file.
- It writes status files as a heartbeat (counters and all).
- It reads the files of the load from the loader (an upload).
- It writes the files and the lists of a download.
- It writes `.LCL`.
- It answers FIND.

A `SimPlan` makes it slow, silent, denying, aborting, waiting or refusing options. A `SimPlan` also makes it speak a
different protocol version, and lose or repeat a status file. It can send an incorrect checksum, announce an exception
timer, or request a file that was not offered.

Its TFTP is `MiniTransfer` (`libs/arinc615a_mini/src/mini_tftp.cpp`). It has lock-step
blocks, a time-out of 2 seconds and one retry. It is plain and shares no code with the engine. For this
reason the engine runs against a second reading of RFC 1350 and section 5.3.2, and not against itself. The target does
use the codec for the packets. The golden tests check the codec against a writer of their own.

Everything runs on the fake clock, which moves only when the test tells it to. Because of this, a transfer of 13
seconds of silence uses some milliseconds. The same seed gives the same history on each platform (the generator is
SplitMix64, not the distribution of a standard library). The `LinkProfile` of the network (latency, jitter, loss,
duplication, corruption) makes loss, repeats and reordering. The faults of the target itself are in the plan.

After the
runner returns, the rig moves the clock 1 second more. This lets the target receive the last datagram of the
loader. `Rig::ended` is the time when the runner stopped.

`adl::arinc665::build_media_set` builds the media set that the Upload loads, from the sample load (`adl::samples`). A
`FileSource` on the members of the set serves the files. It tells two files of one name apart by the CRC in the
request, as the entries of a header file do. The target knows which files to read and what each file must contain.
Because of this, it checks each byte that it reads.

## Known gaps

- No test in CI runs a live 615A operation against a different implementation. CI only reads [data that one
  made](#interoperability-with-another-implementation). The first things to confirm against real equipment are
  [the choices of the codec](arinc615a-codec.md#places-the-standard-is-unclear) and [the choices of the
  engine](arinc615a-coverage.md#places-the-standard-is-unclear). The simulated target has a TFTP of its own,
  but the TFTP is the same reading of the standard.
- The application ran against the simulated target and the mock target. The automated tests drive its window
  offscreen with Qt Quick Test, at one size and in the light theme. The script that makes the screenshots
  ([Screenshots](screenshots.md)) also drove the window on a real Windows desktop, in the two colour schemes. This
  is not part of the automated tests. `app.tests`, `app.qml` and the `ui.*` tests (eleven `ui.tst_*` suites,
  `ui.window_state` and `ui.licence_model`) run on the three desktop legs.
- The loopback integration test (`loopback.integration`) runs full operations through real sockets, against the
  engine of the mock target on the same machine. If not, the runner runs on the fake platform. The conformance
  suite covers the sockets of the platforms. The tests of the engine ran on macOS only in CI.
- The codec and the engine are meant for a build without exceptions and RTTI. The `Zephyr (QEMU, SDK toolchain)`
  job builds them in this way for a Cortex-M3 (the `prj.conf` of the smoke program turns the two off). That
  program does not run them. No job builds them in this way with the desktop compilers. They compile in this way
  with g++ 15 and `-fno-exceptions -fno-rtti`. The project checked this one time by hand.
- The golden payloads come from the same reading of the standard as the library. The fixtures from the other tool
  cover only some of the formats and selections.
- The random reference files and the Ethernet frame of Appendix L are not in the
  standard.
- Nobody ran the macOS platform sources on a Mac by hand. CI builds and tests them on its macOS leg. The Linux
  sources also ran in a container with GCC 15 with the sanitizers.
- VxWorks has no sources. A port will use the conformance suite to find out
  where it is different. FreeRTOS and Zephyr ran the suite on simulators
  ([below](#the-rtos-test-programs)).
- The conformance suite cannot show a data race. The fake runs a thread when the test joins it. The real-host checks
  are some contended runs and not a proof.
- No test asks a real allocator for a quantity of memory that is too large, with the sanitizers.
  The sanitizers abort the process and do not return null. `resource_exhausted` has a test
  on the fake.
