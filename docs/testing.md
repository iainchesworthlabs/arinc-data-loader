# Testing

The suite has three tiers. CTest gives a label to each tier.

| Tier | Label | What it is |
| --- | --- | --- |
| Unit | `unit` | One piece of code against its contract: the ARINC 665 library, the 615A codec, the media tree, the samples, the platform types and the fake, the application's models, settings and plain functions, and the cores of the media set generator and the mock target |
| Integration | `integration` | Pieces of code together: the 615A engine and runner against the simulated target on the fake platform and over real loopback sockets, the platform conformance suite against the real host, and the mock target's engine against the loader's engine |
| System | `system` | What a user runs: the three application programs, started as processes (each must draw its window and exit 0), the windows loaded offscreen and driven through Qt Quick Test, the payload writer, and the build checks. The tests of whole operations have both labels, `integration` and `system` |

The tests are Catch2 and QtTest/Qt Quick Test programs, plus checks about the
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
`mock.qml` have it. They need the Qt kit.

The same three tiers have build targets:

```sh
cmake --build --preset windows-msvc-debug --target check-unit
cmake --build --preset windows-msvc-debug --target check-integration
cmake --build --preset windows-msvc-debug --target check-system
```

`catch_discover_tests` registers every Catch2 `TEST_CASE` with CTest by name. Because of this, the CTest output names
a failing case. `ctest --preset <preset>` shows the output of each case that fails. To run the unit-test program
directly with Catch2's own filters, use these commands:

```sh
build/windows-msvc-debug/bin/adl_unit_tests --list-tests
build/windows-msvc-debug/bin/adl_unit_tests "[golden]"
build/windows-msvc-debug/bin/adl_platform_tests "[conformance]"
build/windows-msvc-debug/bin/adl_engine_tests "[operation]"
```

The main test programs are `adl_unit_tests`, `adl_platform_tests` and `adl_engine_tests`. `adl_unit_tests` tests the
ARINC 665 library, the 615A codec, the media tree and the samples. `adl_platform_tests` tests the platform layer: its
portable types, the fake platform and the conformance suite. `adl_engine_tests` tests the 615A engine, the runner and
the whole operations against a simulated target on the fake platform.

Some more test programs have no Qt in them. These are `adl_mock_tests` and `adl_mock_core_tests` (the engine, link and
folders of the mock target), `adl_mock_cli_tests` and `adl_mock_command_test` (the command `adl_mock`), and
`adl_loopback_test`. With `ADL_BUILD_APP=ON`, more test programs exist: `adl_app_tests` and `adl_ui_tests` (the
application's logic and its window), `adl_window_state_tests`, `adl_mock_model_test`, `adl_gen_tests`, the three
offscreen QML programs and the system smoke tests in `tests/system`.

Two things cause problems in a confined shell (a container where only the source tree can be written, or the Windows
sandbox). Neither is a test failure:

- Catch2 finds every test when the build links the test program. It runs the program and writes the list to
  `%TEMP%` (or `$TMPDIR`). If the shell refuses writes outside the tree, point TMP and TEMP at a directory inside
  the build tree. Do this before you configure. If you do not, the build stops with "Error listing tests from
  executable" and no output.
- `platform.selector` configures and builds a probe with the MSVC toolchain. The build needs `rc.exe` on PATH. Run
  `ctest` from a Visual Studio developer shell.

The window's tests run offscreen (they need no desktop). The environment of the test sets
`QT_QPA_PLATFORM=offscreen` and points to the plugin directory of the Qt kit.

The tags are:

- `[crc]`, `[digest]`, `[integrity]`, `[check-value]`, `[part-number]`, `[naming]`, `[header]`, `[load]`, `[batch]`,
  `[media-files]`, `[media-set]`, `[label]`, `[media-tree]`, `[portable-name]`, `[golden]`, `[compatibility]`,
  `[limits]`, `[robustness]` and `[platform]`.
- `public_api_test.cpp` adds `[to-string]`, `[generic]` and `[listener]`.
- The 615A codec adds `[tftp]` (with `[options]`, `[wait]` and `[abort]`), `[find]`, `[protocol-files]` (with
  `[status]`, `[text]` and `[names]`), `[golden615a]` and `[robustness615a]`.
- The platform layer adds `[memory]`, `[error]`, `[time]`, `[network]`, `[fake]`, `[conformance]` (with `[clock]`,
  `[files]`, `[threads]`, `[ipc]`, `[network]`), `[integration]` (real UDP over the loopback interface) and `[real]`
  (runs on the real host only).
- The 615A engine adds `[engine]`, with `[tftp-transfer]` (and `[wrap]`, `[sas]`, `[faults]`, `[timeout]`, `[wait]`,
  `[abort]`, `[options]`, `[tsize]`, `[checksum]`, `[receive]`, `[send]`, `[io]`), `[loader]` (the data loader that
  the tests drive by hand, with `[status]` and `[version]`), `[operation]` (the whole operations, with
  `[information]`, `[upload]`, `[download]`, `[operator]`, `[init]`, `[port]`, `[status]`, `[timeout]`, `[abort]`,
  `[version]`, `[faults]`), `[runner]`, `[find]` and `[files]`.

## Coverage

The project minimum is **90% of lines and 80% of branches of the portable code**. The
`linux-gcc-coverage` preset instruments the code. Its `coverage` target runs the suite and then uses gcovr to enforce
both figures:

```sh
pip install -r .github/requirements/coverage.txt
cmake --preset linux-gcc-coverage
cmake --build --preset linux-gcc-coverage --target coverage
```

It needs gcovr. If gcovr is not there, the configure step gives a warning and there is no `coverage` target. The
second pass below also needs the Qt kit. That pass fails if the build did not make the applications. CI configures
with `-DADL_BUILD_APP=ON`. With this option, a kit that cannot be found is an error at configure time.

The report is in `build/linux-gcc-coverage/coverage`. It has `index.html` (one page per source file), `summary.json`
and `cobertura.xml`. The CI coverage job runs the same script (`cmake/CoverageReport.cmake`). It fails the job if one
of the two figures is below the minimum. The options `--exclude-throw-branches` and
`--exclude-unreachable-branches` leave out branches that no test can take. These are a throwing branch and a line
that the compiler proves unreachable.

The gate measures the portable code:
`libs/arinc665`, `libs/arinc615a`, `libs/arinc615a_mini`, `libs/arinc615a_runner`, `libs/media_tree`,
`libs/loader_core`, `libs/samples`, `apps/write_payloads`, `apps/load` and `libs/platform/interfaces` with
`libs/platform/detail`.

The gate leaves out the OS fragments under `libs/platform`. There are two reasons. Each host builds a different set
of fragments, and the same gate must mean the same thing on all three. The conformance suite holds the fragments to
the platform contract. gcovr cannot measure QML. Because of this, the gate is for the libraries only. It is not a
blended figure.

**A second pass measures the window-free logic of the applications.** It covers `apps/app/core`,
`apps/mock_target/core`, `apps/media_gen/core` and `libs/mock_target_core`. The first three hold the models, the
engine's worker, the settings, the host access, and the cores of the generator and the mock target.
`libs/mock_target_core` holds the engine of the mock target and its link, which has no Qt in it. The pass leaves out
Qt's generated files (`moc_*`, `mocs_compilation`, `*_autogen`).

This code is plain C++ with Qt types. `app.tests`, the UI suite and the generator
and mock target tests drive it. It was outside the gate only because it needs the Qt kit.

The floor of the second pass is lower than the floor of the libraries (80% of lines, 66% of branches). It is a little
under the figures that the suite measured in CI when the floor was set (83.9% of 4199 lines, 70.3% of 4127
branches). Raise the floor each time the measure rises. The same script runs the pass (`cmake/CoverageReport.cmake`,
`-DAPP_LINE_THRESHOLD=` and `-DAPP_BRANCH_THRESHOLD=`). Its report is in `build/linux-gcc-coverage/coverage/apps`.

The pass **fails when it measures too little**. That is fewer than 1000 lines or 300 branches. Possible causes are a
coverage build configured without the applications, tests that did not run, or a filter that matched nothing. The
reason for the failure is that gcovr reports 0 of 0 as 100%. For this reason, the CI coverage job installs the Qt kit
and configures with `-DADL_BUILD_APP=ON`. The option does not change the first pass.

## What there is

| Test file | What it checks |
| --- | --- |
| `crc_test.cpp` | The CRCs against the check values of ARINC 665-3 section 4.3 (also as `static_assert`), the Appendix L reference files that have content that the standard describes, the usual `"123456789"` results, data fed in pieces, and that a CRC added at the end of its data gives zero as the CRC of the whole |
| `digest_test.cpp` | MD5 against the test suite of RFC 1321 and SHA-1 against the test suite of FIPS 180, a million `a`, every padding boundary, and reading a digest in the middle of a stream |
| `integrity_checker_test.cpp`, `check_value_type_test.cpp` | The five check values in the form that section 5.1 stores them, the values, titles and lengths of Table 5.1, and types that cannot be calculated |
| `part_number_test.cpp` | Check characters (the example in Appendix E), building a part number, the checks of sections 2.1.1 and 3.1 |
| `naming_test.cpp` | File names, extensions and reserved extensions (Table 3.2.2-1), pathnames, target hardware IDs |
| `header_file_test.cpp` | The layout of Figure C-1 (the fixed part, the pointers, padding, relative pointers), round trips, each way in which a header file can be damaged, a later format version that the code reads through its pointers, the recommendations |
| `load_test.cpp` | Building a load, every check value type for the Load Check Value, the verification of a load and each way in which it can fail |
| `batch_file_test.cpp` | The batch file layout, round trips, damage, the recommendations |
| `media_files_test.cpp` | The three lists: layout, round trips with and without user data, sequence numbers, damage, the recommendations |
| `media_set_test.cpp` | Media sets that the code builds and reads across members, the lists on each member, the entries of FILES.LUM, partial reads, damage to every file, members of different sets, files of one name that the code tells apart by directory and CRC (section 3.2.4.2), findings |
| `portable_name_test.cpp` | The one file name predicate that the sink, the media tree, the application and the mock target share. The test is a table of hostile names: separators, colons and streams, devices in any case and with extensions, trailing dots and spaces, wildcards, control characters, non-ASCII characters, and a name with a NUL in it. The predicate refuses them in the same way on every platform |
| `media_tree_test.cpp` | Every sample media set, written to a directory tree and read back (the set that the test reads from the disk verifies like the set in memory), the backslash pathnames as native paths, empty files and deep directories, binary content, names that cannot be files on every platform (device names, reserved characters, trailing dots, non-ASCII), sequence numbers outside 1 to 255, duplicate names whatever their case, nothing written when anything is invalid, a non-empty member that the code never writes over, a stray entry or a link in a tree that the code refuses, a set written to a folder and read back from it when the name of the folder is outside every Western code page (an accented letter, Japanese and a character outside the Basic Multilingual Plane), a file or folder with such a name, or with a name that is not text at all (half of a surrogate pair on Windows, a byte that is not UTF-8 on Linux, where the file system takes one), below a member or beside the members (the code refuses the set with the entry's path and does not throw), the text of a refused name that the code reads as UTF-8 into the path of the failure (a byte that is not UTF-8 is U+FFFD), and damage on the disk that the code finds when it reads the set. `tests/support/temp_dir.hpp` makes the temporary directories. The link case makes a symbolic link. If the account cannot make one (an ordinary Windows account), the case makes a directory junction with `mklink /J`, which any account can make. For this reason the case runs on all three desktops. It is skipped only when neither can be made |
| `media_label_test.cpp` | The label text, its date format, the required items |
| `golden_test.cpp` | The library's header file, batch file and list files against files that a script wrote independently ([below](#golden-payloads)) |
| `compatibility_test.cpp` | The ARINC 615 and Boeing 777 layouts of Appendix F (`adl::samples` builds them, and `adl_write_payloads` writes them out) |
| `limits_test.cpp` | Each side of the 16-bit field limits, a load of a thousand files, a 3 MB file, a media set of many loads |
| `robustness_test.cpp` | Every decoder tested with every truncation, every single-bit change, damage with the CRC corrected, and random bytes, under the sanitizers |
| `tftp_test.cpp` | The TFTP packets of ARINC 615A-3 section 5.3.2: the layout of each, octet mode in any case and nothing else, block numbers that wrap from 65535 to 1, a WRQ that the receiver acknowledges with block 0, the largest block (65464), error and option-acknowledgement packets, an encoder that never writes past the end of a buffer that is too small for it |
| `tftp_options_test.cpp` | `blksize`, `tsize`, `timeout`, `port` and `checksum_<n>` with each side of their limits and every malformed value, names in any case, unknown options that the code ignores, repeats that the code refuses, the option builder, and the WAIT and ABORT messages: the standard's own `WAIT:50`, and all 65536 wait times and all 65536 status codes in a round trip |
| `find_test.cpp` | The FIND request and answer of Attachment 3 (the layout of the example, 0x10 and NUL terminators, each field at its limit and one over, empty fields, the manufacturer code of three) |
| `protocol_files_test.cpp` | The twelve protocol files of section 6.4: exact layouts, round trips, the file length and version, the status codes that each field can hold, the text length rule and its padding, the ratios, counts, user defined data, nested lists, and a buffer too small for every file |
| `arinc615a_golden_test.cpp` | The codec's packets and files against the ones that a script wrote independently ([below](#golden-payloads)) |
| `arinc615a_robustness_test.cpp` | Every 615A decoder tested with every truncation, bit and byte change, several changes at once, inserted and removed bytes, random bytes and random bytes behind a valid beginning, under the sanitizers. Each input that a decoder accepts must encode back to bytes that decode to the same thing |
| `public_api_test.cpp` | The small public vocabulary that both libraries share: every `to_string` for the 615A and 665 errors, status codes, notices, transfer outcomes, checksum verdicts and check value types, the Table 5.1 lengths, which status fields can carry each code, the saturating arithmetic of the engine clock, the generic CRC that the test feeds whole and in pieces, and the default `OperationListener` (every callback is harmless, and if there is no override, a download choice is cancelled) |
| `tests/engine/tftp_transfer_test.cpp` | `TftpTransfer` on its own. Two of them run over a link in memory: a file read and written at 12 sizes and several block sizes, the largest block, block numbers across the 65535 to 1 wrap in both directions with 65 541 blocks, every datagram duplicated and the sender's block counted (the Sorcerer's Apprentice fix), 120 runs with loss, duplication and reordering from fixed seeds that either deliver the file exactly or time out, reordering of up to 900 ms, the time-out of 2 seconds and one retry for each datagram, lost ACKs that the retry makes up for, and three losses that it does not make up for. One transfer at a time runs with every datagram written out: WAIT as an answer to a request and as an ordinary error in the middle, ABORT from the peer with each code and ABORT from the transfer itself, error packets, the options of the transfer's request and of the OACK that the transfer sends and accepts, an OACK that breaks the rules and that the transfer refuses with error 8, a size that is not what arrives, the checksum verdict for each algorithm and a wrong one that does not fail the transfer, repeated and stray and garbage datagrams, a block too long, the dally, repeated requests, a full disk, a file that cannot be read, a request that does not fit its buffer |
| `tests/engine/operations_test.cpp` | `DataLoader` tested with every datagram written out: the request for the initialization file of each operation and its options (the loader's port, when either it or the target's is not 59), requests that cannot be made, the time-outs to the nanosecond (2 s and one retry, the DLP retry, 13 s from the end of the initialization file and from the end of each status file, an exception timer longer and shorter than the time-out), requests that `DataLoader` refuses with the right error (before the operation starts, another operation's file, no slot, from another host), a repeated request, a newer request that replaces an old one, status counters (repeats, out of order, gaps, the wrap), an invalid status file, the abort and its confirmation, a protocol version that is not A4 |
| `tests/engine/data_loader_test.cpp` | Whole operations through the runner on the fake platform against the simulated target: an Information with and without status files, an Upload of a media set that `build_media_set` builds (also 150 000 bytes in 64 byte blocks, a short load, two files of one name that the checksum option tells apart, a file not yet available, a file refused), media defined and operator defined Downloads (a wrong checksum, no checksum, a file nobody asked for, a missing file, a sink that fails, the choice made later or not at all), a denied or unsupported operation, WAIT, a silent target, the port option (also for a target that is not on 59), status files lost and repeated, 13 s of silence, the exception timer, the operator's abort in an upload and a download, a target's abort, a protocol version that is not A4, 24 seeds each of an upload and a download over a network that loses, repeats and reorders, a network that loses 45% (the operation must end and must not hang), and that one seed gives one history |
| `tests/engine/find_client_test.cpp` | `FindClient` (the request bytes, the 3 second window to the nanosecond, what the client ignores, repeats, a concentrator's second identity, 64 targets) and `Runner::find` on the fake network (several targets, one that answers twice, one that answers too late, addresses given for AFDX, a lossy network, a port that is taken) |
| `tests/engine/directory_files_test.cpp` | `DirectoryFileSource` and `DirectoryFileSink` on the fake file system: names that are safe, reading in blocks, names refused (paths, `..`, separators), the limit on open files, a file that appears only when complete, nothing left for a failed transfer, no overwriting of a file, a full disk |
| `tests/engine/sim_target.cpp`, `sim_target.hpp`, `rig.hpp`, `transfer_pair.hpp` | Not tests. These files hold the simulated target and the helpers that the tests above use ([below](#the-simulated-target)). The simulated target uses `adl::arinc615a_mini` (`libs/arinc615a_mini/src/mini_tftp.cpp`), its own TFTP, which shares no code with the engine |
| `paths_test.cpp` | `adl::platform::executable_path` names the test program that runs |
| `arguments_test.cpp` | A program's arguments as UTF-8 (`adl::platform::arguments`, `path_from_utf8`). Functions of the text split and convert the Windows command line (`libs/platform/detail/command_line.hpp`), so every case runs on every host: the documented quoting examples, an empty argument, spaces and quotes, a trailing backslash, an accented letter, Japanese, a character outside the Basic Multilingual Plane, half of a surrogate pair (U+FFFD), bytes that are not UTF-8, and a path made from such text that a directory then holds under that name |
| `memory_test.cpp` | `Arena`, `BlockPool` and `StaticStorage`: alignment, exhaustion that gives a null result and never a write past the end, marks and rewinding, blocks that do not overlap and come back in any order, a block that is not the pool's, which the pool refuses |
| `platform_types_test.cpp` | Error codes and their names, `Instant` arithmetic that saturates and does not wrap, the protocol's largest figures, which fit in a `Duration`, IPv4 addresses that the code reads and writes (and refuses if they are bad) |
| `fake_platform_test.cpp` | The fake itself: the clock moves only when the test tells it to, events run in time order, a latency, a loss profile that gives the same result for the same seed, a filter that drops, duplicates and corrupts chosen datagrams, jitter that reorders and loses none, an agent that acts as a target, two hosts on one network, broadcast, a receive buffer that overflows, the in-memory file system, a memory budget, threads that run when the test joins them |
| `tests/conformance/*` | The platform contract. Each check runs against the fake **and** the real host that this build selected. Clock: the clock never goes backwards, a sleep lasts at least the time that the caller asked for and not much more, a wall clock that is plausible or `unsupported`. Memory: memory that is zeroed, aligned, writable and independent, a request that the platform refuses with the right reason, `resident` that the platform grants or refuses in a useful way. Files: a file written in pieces is read back at any offset (a short count only at the end), a file across the largest TFTP block size (65464), exclusive creation, directories, listing (and changing the directory while listing), rename over a file, a file that outlives its removal, paths that the interface refuses (empty, backslash, NUL), non-ASCII names, a full disk, a closed file. Threads: join, the destruction of a thread waits for it, a thread starts at every priority level and `normal` is always applied, a mutex, the count, ceiling and time-out of a semaphore. Queues: whole messages in order, a full queue, a ring that wraps, bad sizes, storage that the caller supplies. Network: a datagram of each TFTP-relevant size arrives whole with its source, order, time-out, a second bind that is refused, a port shared on request, an address that is not the host's, waiting on several sockets, truncation, the maximum datagram, a send to a closed port that does not upset the sender, broadcast that needs permission. Real host only: threads that contend on a mutex, a queue between threads under backpressure, a thousand datagrams echoed over real UDP, one thread that serves five sockets with `wait_readable`, a datagram that arrives from another thread while a receive waits |
| `tests/loader_core/address_test.cpp`, `media_source_test.cpp`, `download_directory_test.cpp`, `media_set_check_test.cpp`, `operation_plan_test.cpp`, `gate_test.cpp`, `run_test.cpp`, `operation_pool_test.cpp` | What the loader does without a window. The tests run without Qt (Catch2, `adl_loader_core_tests`). `run_test.cpp` and `operation_pool_test.cpp` are the integration tests `adl_loader_core_run_tests`. The tests cover these parts. The IPv4 parser and the `<THW_ID_POS>` rule. The index of the files of a media set and the `FileSource` over it (files of one name that the CRC tells apart, a file that changed or went away after the check is found and refused). The download folder (the lowest free number, a number taken in between, what each `DirectoryError` says, only an empty folder removed). The media set check (the sample set written as a tree and read back, its findings, a folder that is not there, a damaged file). The operation that the loader makes from the choices (the request keeps its own strings, and a choice that the loader would refuse is refused). The gate (a request and a choice posted and forgotten, a choice kept until the loader waits for it). Whole operations against the simulated target through `run_operation` (the reason that each one ends with: completed, refused, aborted by the target or from this side, no answer, a protocol error, a file short, a set that changed, a target that listens on another port than 59 and is told where the loader is, a loader that could not run, and the folder that a download keeps or removes). The pool that runs several operations from one control port (one, two and eight operations on targets of their own at once, in about the time of one operation, a failure, a refusal and a silent target beside a completion, both kinds of download, an abort of one operation while the others go on, the refusals of `start` (not open, an address in an operation, too many), a datagram from an address with no operation (dropped and counted), an operation that the engine refuses to start, sockets beyond the wait window, a completion that starts the next operation, a port in use, a port that the system chooses, and a wait that fails). |
| `tests/loader_core/recorder_test.cpp`, `recorder_wording_test.cpp`, `record_json_test.cpp` | The operation record, tested without Qt (Catch2, `adl_loader_core_tests`). The cases that run a whole operation are `integration`. The other cases are `unit`. The tests cover these parts. The recorder against the simulated target on the fake platform (an Information operation with its configuration, an upload with its loads and their percentages, both downloads with their files, sizes and paths, a target that refuses, a target that aborts, and a load that the target fails, logged once). What the recorder logs callback by callback (a description that counts only for some codes, the time left, a notice with its number in its unit, a failure said once). The sentences of the recorder, held to the source strings of the window in `apps/app/translations`. The file: a golden file for each kind of operation, one for text that needs escaping and one with a licence, compared byte for byte, the `licence` object (a licence in force, the Community edition with no number, an ended licence, escaping) and its `null` for a program that says nothing, the keys that the writer writes against the keys of [`file-reference.md`](file-reference.md#the-keys-of-the-record), times, and bytes that are not UTF-8. |
| `tests/loader_scenario/player_test.cpp`, `reader_test.cpp`, `fuzz_seeds_test.cpp` (`adl_loader_scenario_tests`, `unit` and `integration`) | The loader's faults on purpose (`libs/loader_scenario`). The tests cover each action done to the bytes that the loader sends (a datagram dropped, repeated, delayed, held back and sent after the next, one byte changed, a check value changed, a length changed, replaced by an ERROR, WAIT or ABORT). They cover the triggers (`request`, `status_file`, `after_ms`, with `every`, `times` and `operation`), the selectors, the order in which steps take datagrams, and the chance that each step draws from its own SplitMix64 stream (checked against a second implementation that the test holds). They also cover whole uploads against the simulated target with the fault hook of the engine in place: the same bytes on the wire with no step as with no hook, and the same reports on every run. The reader tests cover the example of the guide, read and written back as it is, every action and its limits, every sentence that a file is refused with, the size and step limits, and the output of the writer, read back as the same scenario. The test replays the seeds of the harness. |
| `tests/licence/signature_test.cpp` (`adl_licence_tests`, `unit`) | Ed25519 as the licence library uses it: the vectors of RFC 8032, the 210 Project Wycheproof vectors (`tests/licence/data/wycheproof`: a vector marked valid verifies, one marked invalid does not, and one marked acceptable can go either way), the encodings that RFC 8032 does not allow, base64url, and the signed envelope. The envelope tests cover: written and read, every way it is refused, a signature for one purpose that never passes as another, a key trusted for its own purpose only, key windows and withdrawal, a product that trusts no test key, the four public keys of this release (their ids, purposes and bytes), that the test key is unknown to a release, and that a release refuses a forgery under the id of a real key |
| `tests/licence/licence_test.cpp` (`adl_licence_tests`, `unit`) | The licence payload (the documented form, a round trip, a payload that this version cannot honour, unknown and critical fields, the email address), every state across a term (valid, expiring, grace, expired, not yet valid, clock suspect, invalid, and a trial with no grace), a licence for another product, computer names, revocation by licence number and by key, the revocation lists and the list that the release has built in, the clock check and the stored time, the version window, features, and the best of several files |
| `tests/licence/json_test.cpp` (`adl_licence_tests`, `unit`) | The strict JSON reader inside the licence library: every kind of value, numbers that are not whole numbers, escapes, what a plain parser lets through (a repeated key, a comment, a trailing comma, a byte order mark, text after the value, a control character), bytes that are not UTF-8, a lone surrogate, nesting deeper than eight, the field readers and quoting |
| `tests/licence/json_public_test.cpp` (`adl_licence_json_public_tests`, `unit`) | The strict JSON reader as a program outside the library reaches it, through `adl/licence/json.hpp` alone and with no include directory of the `src/` of the library. The tests check that the public names are the reader's own types and that the reader reads a list of objects that hold objects. They also check that a number that is not whole is another number. They cover the errors, the depth limit and the field readers |
| `tests/scenario_base/random_test.cpp` (`adl_scenario_base_tests`, `unit`) | The random numbers of the scenario files: SplitMix64 against the outputs that the algorithm publishes (seeds 0 and 1) and against an independent implementation in Python (other seeds, the stream of each step, the draws of a range by rejection, a chance in a thousand). The compiler also checks the numbers. The tests also check about equal counts for the faces of a die |
| `tests/scenario_base/envelope_test.cpp` (`adl_scenario_base_tests`, `unit`) | The shared reader of the scenario files: a file with everything in it, the minimum and the limit of every number and text (characters, not bytes), and the one sentence for every way a file is wrong, written out whole. The ways are: not JSON, the wrong kind (the other kind is named), a format that is not 1 or is newer, a key that is not known, the shape of `when` and `do`, a step that draws with no seed, and the step that the sentence is about |
| `tests/scenario_base/fuzz_replay_test.cpp` (`adl_scenario_base_tests`, `unit`) | The seeds of the fuzzer of the reader, and every prefix of each seed, through the checks of the harness. The test also checks that each seed is what its name says: read, or refused for the reason in the name |
| `tests/licence/words_test.cpp` (`adl_licence_tests`, `unit`) | The eight state names, one plain sentence for each reason, and the edition that a status amounts to |
| `tests/licence/golden_test.cpp` (`adl_licence_tests`, `unit`) | Licence files, a revocation list and payloads that `tests/golden/make_golden_licence.py` writes independently of the library (it needs the Python `cryptography` package, and only to make them again). They are committed as `tests/golden/golden_licence.hpp`. The library reads them and writes the same bytes, and it refuses the damaged ones with the reason. `tools/fuzz/make_seeds.py` makes the seeds of the licence fuzz harness from the same data. These tests read nothing from outside `libs/licence`, Monocypher and Catch2 ([Licensing](licensing.md)) |
| `tests/licence/store_test.cpp`, `memory_files.hpp` (`adl_licence_tests`, `unit`) | The licence store over files held in memory that the test can make fail (a folder that cannot be listed, a file that cannot be read or written, a full disk). The tests cover these parts. Both folders, read and judged. The best of several files. At most 64 files from a folder. Names listed in either order. A damaged or too large file as an invalid entry that hides nothing. Signed revocation lists found in a folder (accepted, refused, the newest kept) and their effect on a licence. An import (taken under its licence number, never replacing a file, the same bytes not written twice, refused for each reason that a file can be refused for, taken when ended or not started, refused when the folder is full or the write fails). A removal (one file of the user's folder, never the machine folder, refused for any name that is not a plain licence file name). The clock file (form, every way it is refused, load and save, a reset token applied once). Names with letters outside ASCII, which pass through as the bytes that they are |
| `tests/licence_platform/locations_test.cpp` (`adl_licence_platform_unit_tests`, `unit`) | The folders in which the product keeps its licences and its clock file: the spelling of the product folder for each system, the two base folders of the platform, a base that the platform does not have, what `ADL_SETTINGS_DIR` moves (the machine folder with the rest), and a settings folder with letters outside the code page, which stays UTF-8 text |
| `tests/licence_platform/environment_test.cpp` (`adl_licence_platform_environment_tests`, `unit`, as the one test `licence_platform.environment`) | `adl::licence_platform::environment_variable`, which `adl_licence` and `adl_load` use for `ADL_SETTINGS_DIR`: a variable that is set, one whose value has letters outside ASCII (UTF-8 on every system, from a value that CMake gives the test), one that is not set, and a name that is not a variable |
| `tests/licence_platform/stamp_test.cpp` (`adl_licence_platform_integration_tests`, `integration`) | The stamp that a record carries (`adl::licence_platform::stamp_for` and `stamp_of`): no licence file, a Pro and an Enterprise licence in force, one that ends soon and one in its grace period (both still in force, with their number), one that has ended or not started, one for other computers, a build whose list has no keys, a clock that reads before a time that a program has seen (all the Community edition, with the state and no number). The tests also check that reading writes nothing (not even the clock file), that the licensee is no part of the stamp, and the same through the file system and the clock of a host in the folders that `ADL_SETTINGS_DIR` moves |
| `tests/load/licence_test.cpp`, `tests/load/licence_files_test.cpp`, and the case in `serve_test.cpp` (`adl_load_command_tests` and `adl_load_licence_tests`, `integration`) | The licence in the record of `adl_load`: null when no source is given, the answer of the source when a source is given (asked once for each operation and before anything is written, and each operation of `serve` reads it when it starts), a source that cannot say, that the events and the exit code are the same with a licence, with none and with one that has ended, and that the log of the record has no line about the licence. On a desktop, the tests also read the licence files of the computer through the host: Pro in force, ended, none, and a build whose list has no keys |
| `tests/licence_platform/files_test.cpp`, `store_over_platform_test.cpp` (`adl_licence_platform_integration_tests`, `integration`) | `PlatformFiles`, the file interface of the store over `adl::platform::FileSystem`, on the fake file system (folders made as needed, a file never replaced, a file not written whole removed again, a clock file replaced whole or left as it was, a path below a file refused). The tests also run the whole store over it: a licence imported, found and removed, a machine folder that is read and never written, `ADL_SETTINGS_DIR` hiding the real folders, the clock file, and a system with no user folder |
| `tests/licence_platform/real_files_test.cpp` (`adl_licence_platform_integration_tests`, `integration`) | The same store over the file system of this computer, in a scratch folder: a rename over a file that is there, and folders and files with a space and letters outside the code page (accented, Japanese, an emoji) in their names. The test writes the names as UTF-8 bytes. The store lists, reads, writes and removes them under the names that they were given |
| `tests/licence/owner_test.cpp` (`adl_licence_owner_tests`, `unit`) | The licence tool of the owner in process ([the tool](licence-owner-tool.md#tests)): UTF-16 to UTF-8, names outside the code page, the form of a licence number, a key id and a public key file, the options, the git work tree check, a signed file that the tool reads back and removes when the check fails, and the commands run against streams |
| `tests/licence/test_owner_tool.py` (`licence.owner_tool`, `system`) | The built tool as a process: every command, every refusal, a key made (at random and from a seed file) and used from end to end, names outside the code page, and the manifest of test licences (`tests/licence/data/licences/manifest.txt`, a row for each state) judged by `verify`. The test also runs `make_test_licences.py --check`. That command makes the test licences again from `tests/licence/data/requests` and compares them with the committed files byte for byte |
| `tests/licence/test_package_check.py` (`licence.package_check`, `system`) | `tools/release/check_package_contents.py` fails a package that holds the tool of the owner, a signing library or a key file, as a `.zip`, a `.tar.gz` and a folder. It passes a clean package |
| `tests/licence_cli/cli_test.cpp` (`adl_licence_cli_unit_tests`, `unit`) | The commands of `adl_licence` in process, over licence files held in memory, with the test key and a clock of the test's own ([the command](user-guide/command-line.md#adl_licence)). The tests cover the usage and the version, and every command line that cannot be used. `show`: with no file, with a licence in each part of its term, with every field, with several files and the one in use, with a list of withdrawn licences, with a build whose list has no key, and with a folder that holds too much or cannot be read. The tests also check that `show` writes nothing. `import`: a licence (once, and again), an Enterprise licence, one that has ended, is in its grace period, has not started or is judged by a wrong clock, a list, a licence that a list in the folder withdraws, a clock reset applied once, every refusal and its sentence, and every failure of the computer (a file that is missing, too large or unreadable, a full folder, a disk that fails). `remove`: a file, a list, a file of the folder of the computer, every name that is refused, and a file that cannot be removed. `verify`: what an import would take (it keeps nothing), a list, every refusal, and a full folder. The tests also check that nothing printed holds a control character from a file |
| `tests/licence_cli/manifest_test.cpp` (`adl_licence_cli_unit_tests`, `unit`) | Every row of the manifest of test licences (`tests/licence/data/licences/manifest.txt`), shown by `show` and checked by `verify`: the state and the reason of the row, the edition, and an exit code of 1 exactly for a licence that is not valid |
| `tests/licence_cli/text_test.cpp` (`adl_licence_cli_unit_tests`, `unit`) | What `adl_licence` prints of text from a file. It keeps letters outside ASCII. It replaces control characters, the separators of lines and paragraphs, the marks that set the direction of text and every byte that is not UTF-8. The tests also cover the UTC date of a time, the list of the features of a licence, the commit time of a build with its offset (and every text that is not one), and the sentences with their values |
| `tests/licence_cli/real_files_test.cpp` (`adl_licence_cli_integration_tests`, `integration`) | The commands over the file system of this computer, in a scratch folder: the folders of `ADL_SETTINGS_DIR`, made only by an import, a licence imported from a folder and under names with letters outside the code page (accented, Japanese), shown, checked and removed, the same file twice, a name that is a folder, a file that is missing and one that is too large, and the folders that a `SystemEnvironment` gives |
| `tests/licence_cli/test_adl_licence.py` (`licence.cli`, `system`) | The built `adl_licence` as a process, with an `ADL_SETTINGS_DIR` of its own: the usage, the version, every command line that cannot be used (exit 2), an empty computer, the release that refuses a licence made with the test key (a key that it does not know) as one for a newer version, every test licence in a folder shown as not valid, and names outside the code page that reach the program whole. The test also runs `adl_licence_test_program` (the same commands with the test key, and with a clock and a computer name that the test sets, never installed): a licence imported, shown, checked and removed end to end, in each part of its term, every licence that a program refuses, a licence for some computers, a list of withdrawn licences, a licence in the folder of the computer itself that cannot be removed, a clock reset applied once, that `show` and `verify` write nothing, and the manifest of test licences judged through the command line |
| `libs/licence_cli/fuzz` (`fuzz.regress.licence_cli`, `fuzz`) | The replay of the seeds and the past crashes of the fuzz harness of the commands ([Fuzzing](fuzzing.md)) |
| `apps/app/tests/address_test.cpp`, `notice_text_test.cpp`, `models_test.cpp` | The plain parts of the application (QtTest, `app.tests`): the IPv4 parser (four decimal octets and nothing else: no blanks, signs, hexadecimal or short forms), the target's `<THW_ID_POS>`, each engine notice said with its unit (every enumerator of `Notice`, each with a sentence of its own), and the four list models (roles, the log that keeps the newest 2000 lines, the role numbers of the log that the shared `LogView` reads, the ticks of the loads and their locking while a job runs, and the progress of an upload matched to the loads) |
| `apps/app/tests/loader_model_test.cpp` | Whole jobs through `LoaderModel` on its engine thread, against the simulated target on the fake platform. The jobs are: an Information operation (the result, the hardware and parts, the log in order, one request that the target sees), FIND (a target listed, then none), FIND that runs by itself before an operation (one answer taken, none or several answers that start nothing, and one answer whose `THW_ID_POS` cannot be used, which stops the job with a message and not with another FIND), choosing a target, an abort before the target has accepted (the test makes this certain by holding the engine thread at the start of the job) and the next job that runs, a second job refused while one runs, a host that cannot start, a media set read from a directory and one that is not there, and the model destroyed while a job is queued. The tests also check a target changed after a FIND and an Information (`reconcile_target`: the selection, the configuration and the receipt go, the log stays, and a media set result is not a receipt and survives), `resultIsTransfer` and `resultWasDownload` for every kind of job (including a failed download), and the application's own `system_host_factory` on the real host, with a download directory whose name is not ASCII (nothing answers on the loopback, and the test stops the operation after the numbered directory exists on the real disk). The Upload operation: a media set written as a tree and read back, a load ticked and uploaded (the files that the target read, the progress that only goes forward to 100, the log, the ticks locked meanwhile), what an upload needs before it can start (a media set, a tick, a valid target), a file that the media set does not have (the target ends the operation), an abort before the target has accepted, and **an abort in the middle of an Upload and of a Download**. For the abort in the middle, the target is slow (`work_time`) and the test holds the engine's thread inside the file call that begins the second file ([below](#holding-a-transfer-half-way)). The test aborts the model and asserts the target's confirmation (`The target confirmed that it stopped.`), the partial `files_read` / `files_written` and the progress that the model already reported. The edition stamp: the words of the window are the first line of the log of a transfer and the last line of the receipt. The job keeps the words that it started with when the window changes them while it runs. An empty stamp adds nothing. A media set read is not a transfer, and the job does not stamp it |
| `apps/app/tests/loader_model_test.cpp` (`MessageTest`, `a_language_switch_reaches_...`) | `Message`: verbatim text, placeholders that the code replaces in one pass, a sequence, a count, and that the text follows the installed translator. Also, that after a language switch (the French catalogue installed while a result, the log and a failure are on show) the model reads the text again after `retranslate()`. |
| `apps/app/tests/media_source_test.cpp` | The index of the files of a media set and the `FileSource` over it, on files in the fake platform's memory: paths below the member and directory, a pathname that a tree cannot hold, two files of one name that the CRC in the request tells apart, the fall-backs, a file in the lists and not on disk, reads at offsets and at the end, and the limit of open files. The fall-backs: if there is one file of a name, the source serves it whatever the CRC. If there are several files of a name and no CRC fits, the source does not find a file. If there are several files of a name and the request has no CRC, the source serves the first |
| `apps/app/tests/controls_test.cpp`, `download_directory_test.cpp`, `engine_worker_test.cpp`, `settings_test.cpp` | More of the application's logic (QtTest, `app.tests`). The runner's controller: the window's thread posts the operator's abort and the deferred file choice of an operator defined download, and the runner's thread reads them. One `clear` forgets both. If the loader does not yet wait for a choice, the controller keeps the choice for the next poll. The download directory `DNLD_DATA_<THW_ID_POS>_<number>`: its name, the ids that a directory cannot be named after, a chain of directories that the code makes and an existing directory that it leaves alone, the lowest free number, a number taken between the check and the creation, why a directory could not be made, and that the code removes only an empty directory. The jobs of the engine worker, called on one thread: a download that the target denies, a silent target, a request that the loader refuses, a port that cannot be opened and a network wait that fails each leave no download directory. A download that received a file keeps its directory. The settings: the defaults, what the code writes and reads back, numbers out of range kept as they were, the first run complete only once, and the last target remembered apart from the default one |
| `apps/app/tests/qml_test.cpp` (`app.qml`) | The window: `Main.qml` loaded offscreen with the real model. The test runs a FIND and an Information operation through the window against the simulated target. Then it reads a media set, ticks its load through the window's own check box and starts an Upload from the window's button. Any QML warning fails the test (a binding to a name that is not there, a property that cannot be overridden). The test can save pictures of the window: `adl_app_qml_test <workbench.png> <first-run.png> <right-to-left.png> <preferences.png> <about.png>`. Each argument is optional, in that order. `ADL_DARK=1` selects the dark scheme. The offscreen platform on Windows has no fonts, unless `QT_QPA_FONTDIR` points to fonts |
| `tests/ui/qml/tst_main_window.qml` (`ui.tst_main_window`) | The loader window through Qt Quick Test: the real `Main.qml` and `LoaderModel`, offscreen, with Qt Quick Test's own mouse and key events on the window's items. The tests cover: typing a target, FIND and clicking the target that it found, reading the information into the configuration list, choosing and re-checking a media set, ticking its loads through the check box and the All/None buttons, an upload started from the Upload button and checked against what the target read, both download modes (a media defined name, and the operator defined choice with its confirm button, unticked file by file through `downloadChoiceCheck`, and "Choose none" that cancels the download), a refused operation that opens the error dialog and its OK that dismisses it, and Clear that empties the activity log. They also cover **Abort in the middle of an upload and of a download**. The test holds the engine half way through the transfer. It asserts that the progress bar is shown, Abort cannot be pressed twice, the target confirms the stop, part of the load is across, and the error dialog is open (the test asserts this, and does not check "if it is visible"). `tst_dialogs.qml` (`ui.tst_dialogs`) opens Preferences, the media set and target properties and About. It types into their fields and closes them through their standard buttons. **Preferences is transactional, and the tests say so.** The test changes every field. Before Save, the model and the settings file still hold the old values. Save then writes all of the values to both (the test reads them back through a second `LoaderModel` over the same ini). Cancel and Esc leave the model and the file as they were. When the test opens the dialog again, it shows the stored values and not the abandoned edit. `test_05` opens About and its Licences page. `tst_first_run.qml` (`ui.tst_first_run`) starts on a settings file with nothing in it. The first-run screen covers the workbench. The test types the defaults into its own fields (address, `THW_ID_POS`, download directory). Start loading hands over to the workbench, and the workbench starts from the defaults. A new model over the same file finds the first run done and the same defaults. `tst_window_close.qml` (`ui.tst_window_close`) closes the window. If the window is idle, it closes without a question. If a job runs, the window asks. "Keep working" leaves the job and the window alone. "Abort and close" aborts, waits for the job to end and then closes. If the job ended while the question was open, no change of state is left to close the window. In that case the window closes at once and does not abort anything. The receipt of an upload and of a download carries the edition stamp, and the window hands the words of the licence model to the loader |
| `tests/ui/qml/tst_right_to_left.qml` (`ui.tst_right_to_left`) | The right-to-left languages, which the test switches through the real `LanguageManager`: in Hebrew and Yiddish the rail is on the right, the header actions and the segments swap, a check box keeps its box on the reading side of its label with its detail indented from the right, a spin box has its steppers on the left, and a progress bar fills from the right. A switch to English restores the window. The test also checks that the manager says which of the eight languages are right to left. |
| `tests/ui/qml/tst_keyboard.qml` (`ui.tst_keyboard`) | Principle 9 for the dialogs, on the real window: where the focus starts in Preferences (its first field, then Tab through the fields), About, the stop-and-close question (on "Keep working", where Return does not stop anything) and the error dialog, Enter that saves, Esc that leaves the stored values, Esc that acknowledges a failure as OK does, and the focus that goes back to the control that opened the dialog |
| `tests/ui/qml/tst_navigation.qml` (`ui.tst_navigation`) | The loader's lists and groups by keyboard: three FIND answers (shown without a FIND) as one tab stop with Up/Down/Home/End/Enter and a 2 px marked choice, the dock tabs as one control with arrow keys that wrap and that a click cannot uncheck, the activity log that scrolls by Page/Home/End and copies with Ctrl+C (and its description, which names the platform's own copy key), the configuration list as a tab stop, the header chip and the status bar that agree after a failure, and the title of the next-step banner that is the same as its button |
| `tests/ui/qml/tst_accessibility.qml` (`ui.tst_accessibility`) | The 2 px ring on a field and a spin box, the 24 px steppers and check box rows, accessible names that contain the visible text (and the name of the spin box editor), and a field that an outside tool sets (UI Automation, voice control) and that reaches the model |
| `tests/ui/qml/tst_layout.qml` (`ui.tst_layout`) | The window at its 1000Ã—620 minimum: the key controls inside the window, the dock folded and the plan at least 340 px, an open dock of 150-260 px, a visible scroll bar on the upload and download pages that overflow, and check tile details that wrap and do not elide |
| `tests/ui/qml/tst_tones.qml` (`ui.tst_tones`) | The status vocabulary: one glyph per tone, warn and fail that do not share an ink or surface, the log's four severity words, a chip's glyph, fill and border per tone, chip text at 11 px or more, the contrast of every tone's ink, the selection border, the progress fill, the disabled label and the focus ring in both schemes, reduced motion, and `Theme.fileUrl` |
| `tests/ui/qml/tst_licence.qml` (`ui.tst_licence`) | What the window of the loader shows about the licence, through the real `Main.qml` and a `LicenceModel` over licence files in memory, with the published test key and a time of the test's own (`tests/ui/licence_rig.hpp`: `licenceRig.use(state)` puts it in any state). The tests cover: the edition chip in every state and its tone and accessible name, the chip that opens the Licence dialog by mouse and by keyboard, every state shown in the dialog, what the licence includes and why not, two files listed with the better one in use, the notice under the header and its two kinds of dismissal, the edition line of About and its way to the dialog, the Support dialog that copies a licence number, an address and the details to the clipboard, importing a licence and a damaged file, removing a licence after asking (the safe answer is the default), and that no control is disabled in any state |
| `tests/ui/licence_model_test.cpp` (`ui.licence_model`) | `LicenceModel` (`libs/ui/licence_model.cpp`), QtTest, offscreen: the words, tones and chip for each state (none, valid, ends soon, grace period, ended, not started, the date looks wrong, not valid for each reason, a build with no keys), the features and why not, the notice and what dismissing it remembers across runs, importing (an edition, the same file again, a damaged file, a missing file, an ended or future licence, a full folder, a failing disk), removing, the clock reset of a licence, support in its three forms, and that no word says activate, register or unlock. The stamp that the loader writes (`stamp`): the Community edition, and the edition with its licence number while a licence is in force (valid, ending soon, grace period), without the number once it has ended |
| `tests/system/smoke_app.cmake` (`system.*.starts`) | The built programs as processes. `adl_app`, `adl_media_gen` and `adl_mock_target` each start offscreen with `--smoke-test`. Each **must draw its window's first frame, print `smoke-test: first frame drawn` and exit 0**. An application that cannot load its QML or find a Qt plugin exits with an error. An application that never shows its window reaches the time-out. Both fail. `ADL_SETTINGS_DIR` redirects the settings of the programs to a directory under the build tree. The test requires that the program wrote its ini file there. This proves that the redirection worked and that the program did not use the real registry key or configuration file |
| `tests/ui/window_state_test.cpp` (`ui.window_state`) | The window geometry that the three programs share (`libs/ui/window_state.cpp`), on a bare window on the offscreen platform: the default size and place when nothing is stored, a stored size and position that come back, a size below the minimum that the code raises, a size larger than the screen allows that the code brings inside the screen (less 48 and 80 pixels), a position on no screen that the code ignores (and a position that nobody saved is not used), a maximised window that opens maximised, and what the code writes when the window closes (it does not remember the maximised rectangle as the size of the window) |
| `tests/unit/translations_test.cpp` and `translations.current.*` | The Qt Linguist catalogues of the three programs and the shared interface. The test reads them as files, so it runs on every leg, with Qt or without. It checks that no message is unfinished or vanished, none is empty, placeholders, plural forms, markup and identifiers are kept, no sentence stays in English, all seven translations have the same messages (the eight languages are English and these seven), and the English plural catalogues are complete. The `translations.current.*` tests (`cmake/CheckTranslations.cmake`) run lupdate over a copy of the catalogues. They fail if the catalogues no longer match the sources. They ignore `<location>` lines. They check shape and not whether the translations are good ([translations](translations.md)). |
| `apps/app/tests/window_state_test.cpp` (`app.tests`) | The placement rule of `libs/ui/window_state.cpp` as plain functions: a stored coordinate that the code reads as signed even when the Windows registry kept it as an unsigned DWORD (a window on a monitor to the left of the primary one), and a title bar that must be reachable (96 by 24 px) on the available area of some screen, and not a single pixel of overlap |
| `apps/media_gen/tests/generator_test.cpp` (`media_gen.tests`) | The model and worker of the generator (QtTest): the header file name that follows the load part number, a generated media set that verifies and that the loader's own reader (`read_media_set_summary`) accepts, a form that the generator refuses (an invalid part number, a file name that the naming rules refuse, a file, header or batch name that the standard allows and that the portable name rule of the folder tree refuses, duplicate names, no data files), a change of language that keeps the outcome of the run, the Check value column that the `NO CHECK VALUES` chip counts, data files placed round-robin over the members, the batch file when it is requested, a cancel before anything is written (nothing is written), after the tree is written and after the set verified (the generator removes what it wrote, and tells the operator), a write that fails and leaves no partial set, an allocation that fails and ends the job cleanly, and the set that appears under its name in one step and never over one that exists. `the_form_and_the_plan_rules_agree` holds the form of the window and `adl::set_maker::validate` to the same answer on a table of inputs, so that the window and `adl_make_set` refuse the same sets |
| `apps/media_gen/tests/qml_test.cpp` (`media_gen.qml`) | The window of the generator, `GeneratorWindow.qml`, loaded offscreen with the real model. The test fills in the form and starts a generation from the window's own Generate button. The generation must end with a verified media set. Any QML warning fails the test. The test also checks that the window marks a name that the folder tree refuses on its row, that the `NO CHECK VALUES` chip follows the Check value column, the footer's state mark, and that a change of language keeps the outcome of the run. If the test gets a second argument, it saves a picture of the window |
| `tests/mock_target_core/storage_test.cpp` and `settings_test.cpp` (`mock.core`) | The folders that the mock target reads and writes (a safe name for each file, an upload stored byte for byte, the files that it holds, what cannot be made or written), and what the settings of the operator become in the configuration of the engine, without Qt |
| `tests/mock_cli/json_test.cpp`, `events_test.cpp` and `options_test.cpp` (`mock.cli`) | The command `adl_mock` without a network. The tests cover its hand-written JSON writer (escaping, bytes that are not UTF-8, the number with milliseconds), read back by a strict reader of the test's own. They cover every event as a JSON line and a plain line. They cover the options (each one, its limits, and what is refused, among them `--scenario` and the fault options that it cannot be given with). They cover the events of a scenario (`scenario_step`, `scenario_datagram`, and the keys that `started` and `stopped` gain, among them `scenario_features` and `scenario_idle`) and `--scenario-actions`. They also replay the seeds of the fuzzer of the command line under the ordinary compilers (`libs/mock_target_core/fuzz`, [Fuzzing](fuzzing.md)) |
| `tests/mock_scenario/scenario_file_test.cpp`, `scenario_player_test.cpp` and `fuzz_replay_test.cpp` (`mock.scenario`) | The scenario file of the mock target. The file tests cover the example of the guide, read and written back byte for byte, every action with each trigger that it goes with, what each action takes and its limits, the operation that a step is for, the writer, and the file on a disk (one that is not there, a folder, too large, a name outside the code page), each with its exact sentence. The player tests run without an engine: the nth request, then every kth, `times`, the operation that the player counts for, status files and times, the draws of a chance and of a range of delays (checked against an independent implementation), what the observer is told, and the steps that never fired. The player tests also cover the faults on a datagram: the selector `on`, `count`, a chance that each datagram that matches draws from the own stream of the step, a delay that keeps its draw at the trigger, armed steps dropped when an operation ends, and the steps armed that met none. The tests also run the seeds of the fuzzer of the file, and every prefix of them, through the checks of the harness |
| `tests/mock_scenario/engine_test.cpp` (`mock.scenario.engine`) | Scenarios run against the real engine of the loader (`DataLoader` and `Runner` over a fake host) on the fake network. The cases are: a slow start (WAIT on the first request, a delayed answer to the second upload request), status files lost by chance and a drawn delay, and a refusal with 0x1002, an abort and a silence. The cases for the faults on a datagram are: an acknowledgement lost and a block of a status file lost (each sent again after the time-out of its sender, so that the upload ends that much later), a datagram delayed and one sent three times, one held until the next goes (the order of the datagrams of the target on the wire, written down) and one held until its time is up, every acknowledgement lost (the loader gives up), datagrams lost by chance (the same for the same seed, and not for another), and `corrupt_served` in a media download (the loader reports the check value that does not match and keeps the file, and the one byte that differs is the middle one). The clock is the clock of the fake world, and the draws are integer arithmetic. So each run leaves the events that the test writes down, with their times, on every run and every system. The test runs each case twice, and a different seed gives different lost files |
| `tests/mock_cli/command_test.cpp` (`mock.command`) | The own run function of the program, in a thread on 127.0.0.1, with the real engine of the loader (`DataLoader` driven by `Runner`) against it over real sockets. The cases are: Information, an Upload stored byte for byte, both Downloads, a refused operation counted, `--seconds`, the plain output, `--version`, `--help`, and the exit codes for wrong usage, a folder that cannot be used and a port that cannot be opened. The test reads every line in `--json` mode as JSON. The test also runs each fault of the command over the same real sockets, with what the engine of the loader reports and the events that the program writes: WAIT on the first request (the loader asks again) and on every request (it gives up), each operation refused with 0x1000 (denied) and with 0x1002 (not supported), an initialization file of invalid structure (a protocol error, and a status of `null`), every second status file lost (a gap in the counter), a bit flipped in what it serves (an unsupported protocol version), a wrong check value option (reported, the file kept), an abort after two status files, and a silent target (the time-out of the loader, and no end event). The WAIT limit and the time-out of the loader are shorter for the last two. The group takes about 40 seconds. The test also runs `--scenario` over real sockets: the events (the keys of `started`, each `scenario_step` with its seconds, status or milliseconds, and the steps that never fired in `stopped`), the same events without their times (and the port of the loader) on every run, the plain lines, a fault on a datagram with its `scenario_datagram` event and the steps armed that met none (`scenario_idle`), `--scenario-actions` and the `scenario_features` of `started`, a refusal with 0x1002 written before the operation ends, and each way a scenario is refused (a file that is not valid, not there, a fault option beside it, a silent step with no `--seconds`) with its exit code and sentence |
| `tools.adl_mock*` (CTest) | The built `adl_mock` started as a process: `--version`, `--help`, wrong options refused, and one second of running with its events written. `tools.adl_mock.unicode_folders` (`tests/mock_cli/mock_unicode.cmake`) starts it with `--holds` and `--storage` named with an accented letter, Japanese, a character outside the Basic Multilingual Plane and spaces. The loader (the hidden client of `adl_mock_command_test`, tag `[unicode_client]`) is the next command of the same `execute_process`. The loader downloads a file that the folder holds and uploads a load. The test checks that the folders that CMake lists have the names that were given, that the upload is in the storage folder, and that the program names it with the same bytes. With `main` reading `argv` it fails on Windows. It has the lock of `mock.command`, whose ports it uses |
| `tests/mock_target_core/engine_test.cpp` (`mock.engine`) | The mock target's engine against the loader's real engine (`DataLoader` and `Runner`) on the fake network, to show that it is a target that the loader can use: FIND answered with the configured identity, Information (also with the mock target on a port other than 59 and the loader on 59), an Upload that delivers every file byte for byte, both Download modes, an operator abort in the middle of an Upload and at the first status file, each one confirmed, and the injections: a refused Upload, a silent target, a garbage initialization file, a wrong checksum option, a lost status file seen as a gap, the target's own abort after a number of status files, and a WAIT answer. The test also checks what the engine does when the loader does not do its part, with a loader that is a script (`scripted_loader.hpp`) beside the engine of the loader: the acknowledgement of the initialization file lost (block 1 sent again two seconds later) or never given (sent twice, then the target is ready for the next request), an ABORT with a code of its own (answered with 0x1004, the operation ends), and a loader that goes silent (the operation ends eight seconds after the first status file, with 0x1003). An Information operation of the engine of the loader follows each of these, and the target serves it |
| `apps/mock_target/tests/model_test.cpp` (`mock.model`) | `MockTargetModel` on its worker thread over the fake platform: start and stop, an Upload through the model that stores its files, a link that fails and so reports the error, the bind to the loopback address only when it is requested, a name that the loader sends and that the model stores only if it is plain and portable (a load directory is never a device or a dotted name), a start and a stop in quick succession that leave the worker free, and the role numbers of the activity log that the shared `LogView` reads |
| `apps/mock_target/tests/qml_test.cpp` (`mock.qml`) | The window of the mock target, `TargetWindow.qml`, loaded offscreen with the real model. The test starts and stops the target through the window's own buttons (the footer's state mark follows). The Ctrl+C text of the activity log carries the time and the severity word of every line. Any QML warning fails the test. If the test gets a second argument, it saves a picture of the window |
| `tests/loopback/load_command_test.cpp` (`load.system`, the cases tagged `timeout`) | A loader that is a script on a real socket of the loopback address (`tests/mock_target_core/scripted_loader.hpp`), against the engine of the mock target on a thread of its own. The script says ABORT with a code of its own (the target answers 0x1004 and ends the operation). Or the script reads the initialization file and goes away (the target ends the operation at its time-out with 0x1003). Then the real `adl_load` runs an Information operation, which is served and completes |
| `tests/loopback/loopback_test.cpp` (`loopback.integration`) | The loader's real engine (`DataLoader` driven by `Runner`) against the mock target's engine over real UDP sockets on 127.0.0.1. The mock target's engine runs on a thread of its own. The scenarios are: Information, an Upload byte for byte, a media defined and an operator defined Download, and an operator abort in the middle of an Upload. Every port is above 1024 and below the dynamic range. The status heartbeat of the mock target is 1 second. Each scenario builds its own target, host and directories. The test does not run FIND, because the standard fixes it to port 1001 on both ends |
| `tools.write_payloads*` (CTest) | The tests check that `adl_write_payloads` writes every scenario to a fresh directory and verifies it (the setup test `tools.write_payloads.clean` empties the directory first, because the program never overwrites), that `--list` works, and that the program refuses an unknown scenario or a missing output directory. `tools.write_payloads.unicode_folder` (`tests/system/write_payloads_unicode.cmake`) starts the program as a process with an output folder named with an accented letter, Japanese, a character outside the Basic Multilingual Plane and spaces. It checks that the folder that CMake lists has that name, that a media set is in it, and that the program names the folder with the same bytes. With the program reading `argv` it fails on Windows |
| `tests/set_maker/*_test.cpp` (`set_maker.make`, `set_maker.inspect`, `set_maker.plan`, `set_maker.validate`) | The media set generator without a window (`libs/set_maker`), on real files in a temporary folder with no Qt. `make`: one load on one member is a set that the own check of the loader accepts. The data files of several members are dealt out as the window does. Two loads and a batch. Every check value type is recorded and verifies. The same plan gives the same bytes into two folders. A stop at each of the five places leaves nothing. A file that cannot be allocated, any other failure of memory and an unexpected exception end the job. A source that cannot be read. A place that is taken (refused before a file is read). An empty folder taken over. The first free name. Unfinished sets beside the place and the limit on them. A folder that cannot be made. `inspect`: the facts of a made set are the facts of its plan. The tree and its members give the same answer. The rule that finds the files of a load (a copy of the one in `libs/arinc665/src/media_set.cpp`) finds the file that `read_media_set` finds, in a made set and in the four sample scenarios. A file that `FILES.LUM` does not list. What is not a media set says why. `plan` and `validate`: the default names, the batch targets that are derived, the load types, the check type words, and each rule of the window applied to a whole plan |
| `tests/make_set/*_test.cpp` (`make_set.description`, `make_set.cli`, `make_set.fuzz`, `make_set.docs`, `make_set.command`) | `adl_make_set`, with no Qt. `description`: the example of the guide is read. The tests cover the defaults, each key, each limit and each sentence of a refusal, with its place in the file. An unknown key is refused wherever it is. A source is a relative path with `/`. What the strict reader refuses is refused. A description written out and read again is the same description. `cli`: the JSON that the program writes (escapes, bytes that are not UTF-8, seconds, commas), and the options and every refusal. `docs`: the program reads the example description on `docs/file-reference.md`, and the page names every key of that example and of an inspection document that the program writes. `fuzz`: the seeds and the inputs that once crashed the harnesses of `libs/set_maker/fuzz`, and every prefix of a description seed, run by the checks of the harnesses, and every set seed through the disk as well. `command` (system): the function of the program on temporary folders, with the own check of the loader to say that what the program makes is a media set. The tests cover the events, in order and with their keys, read back as JSON, the plain lines, the same bytes from two places, each exit code 0 to 5 with its `reason` and its events, `verify` and `inspect` of a good set and of one with a byte changed, the keys of the inspection document and the facts of the description in it, standard output that cannot be written, names in three languages, and the golden set, whose files' SHA-1 values are written down in the test so that the three desktops have one answer |
| `tools.adl_make_set*` (CTest) | The built `adl_make_set` as a process: `--version` says `adl_make_set <version> events 1`, and no command is wrong usage. `tools.adl_make_set.unicode_folders` (`tests/make_set/make_set_unicode.cmake`) starts the program with a description, sources and an output folder named with an accented letter, Japanese, a character outside the Basic Multilingual Plane and spaces. It checks that the folder that CMake lists has that name, that the program names it with the same bytes, and that `verify` and `inspect` find the set by it. With the arguments read from `argv` it fails on Windows |
| `tests/platform/check_fragments.cmake` | `platform.fragments`: each fragment satisfies the platform contract, on any host that runs the test |
| `tests/platform/check_selector.cmake` | `platform.selector`: configures the project with `ADL_TARGET_PLATFORM` set. It checks that the configure step refuses a platform with no code and gives the reason, that it refuses QNX until `ADL_ACCEPT_UNBUILT_PLATFORM` is on and then configures, and that a name that is not a platform makes it list the platforms that exist |
| `tools/checks/check_platform_isolation.ps1` | `platform.isolation`: no preprocessor conditionals or defines, no OS headers outside the platform section, no OS tests in CMake outside the selector |
| `tools/checks/check_doc_links.ps1` | `docs.links`: every relative link and `#anchor` in every Markdown file resolves, and every picture that a page shows exists. The check needs `pwsh`. It does not use the network. It does not follow links to other sites |
| `tools/ci/check_messages.py` | `docs.messages`: the user's guide describes every text of the C++ code of the programs that says something to the person who uses them (the catalogue entries whose source is a `.cpp` or `.hpp` file) and every exit code (`adl_write_payloads`, `adl_load`, the windowed programs, `--smoke-test`). It also describes the sentences and the usage text of `adl_load`. A new message fails the check until the guide has it. The check has its own test, `ci.check_messages` (`tools/ci/test_check_messages.py`) |
| `tools/ci/check_claims.py` | `docs.claims`: no page of the published documentation, the README, the changelog or the security policy claims a certification, a qualification, an approval, compliance or a guarantee (five words, listed in the script), except where `tools/docs/claims_exceptions.json` has an exception that the owner signed off. The check also keeps the names of the two standards that the programme of a user can apply to the one page that can use them. The check has its own test, `ci.check_claims` |
| `tools/ci/check_traceability.py` | `docs.traceability`: every test file and test case that the "Tests" column of the two coverage tables names exists, and every row has a test or says why it has none. The check prints the gaps. It has its own test, `ci.check_traceability` |
| `tools/checks/check_doc_paths.ps1` | `docs.paths`: every repository path that a Markdown file names in a code span (for example `apps/app/core` or `tools/ci/sync_cmake.py`) is a file or folder that the repository has, with the same case. The check does not read fenced blocks. It does not check placeholders (`<name>`, `*`, `$HOME`), a path that does not start at the repository root, `deps/`, and a short allow-list in the script. The allow-list holds a standard that is not in the repository, a planned folder and a file inside a package, each with its reason. Fix a stale path in the page. Use the allow-list for a path that is meant not to exist. The check needs `pwsh` |
| `tests/system/check_notices.cmake` | `system.notices`: `NOTICES.txt` and `LICENSE.txt` are in the same folder as the executables. `NOTICES.txt` names what the build ships (Qt at the version that the build used, the typefaces, the publisher of the standards). It has the text of the terms (the LGPL and the OFL) and what the platform adds. It has no `{{placeholder}}` left. `LICENSE.txt` is the GPL |
| `tests/packaging/check_install.cmake` | `system.install_consumer`: the development package ([Releasing](releasing.md#the-development-package)). The test installs its component into a scratch prefix. The headers, the CMake package and `LICENSE.txt` are there. The exported targets do not name the source tree, the build tree or a build-only target (`adl_warnings`, `adl_sanitizers`, `adl_coverage`, `adl_tracy`). A small program that the test builds against the package with `find_package(adl)` runs. The build registers the test only for an optimised build. The libraries of a Debug build carry the sanitizers, and a program that uses them must also be built with the sanitizers. Because of this, the test runs in `release.yml` and not on the Debug legs |
| `tools/release/check_sbom_libraries.py` | `release.sbom_libraries`: the libraries that `tools/release/make_sbom.py` lists in the bill of materials are the ones that the development package installs (every `adl_install_library` under `libs`), no more and no fewer |

## The UI suite

`tests/ui` is the suite for the window, written with Qt Quick Test. Each
`tests/ui/qml/tst_*.qml` file is a `TestCase`. CTest runs one process for each
file (`ui.tst_main_window`, `ui.tst_dialogs`, `ui.tst_first_run`, `ui.tst_window_close`, `ui.tst_right_to_left`,
`ui.tst_keyboard`, `ui.tst_navigation`, `ui.tst_accessibility`, `ui.tst_layout`, `ui.tst_tones` and `ui.tst_licence`).
Because of this, a media set that one file reads cannot affect the next file. `ui.window_state` and
`ui.licence_model` are separate QtTest programs.

`UiSetup` (`tests/ui/ui_setup.hpp`) creates the same rig that the other tests of the application use. The rig has
the real `LoaderModel` on its engine thread and the simulated target on the fake platform. It also has a media set
that the setup writes to disk and mirrors into the fake host. `UiSetup` gives the model and a small `Harness` to QML as context
properties.

The QML of the application is compiled into a module, and its controls come from `libs/ui/qml`. Because of this, the
build of the suite copies the shared QML and the window QML into one directory. The directory has a `qmldir` that
declares the `Theme` singleton. The tests load the `Main.qml` in that directory.

This `Main.qml` is the window's own source. The build copies it and does not reimplement it. The copy makes a direct
component load see the same components as the module.

The events are the events of Qt Quick Test. `mouseClick` clicks the button or check box. `keyClick` types each
character into a field. `tryCompare` and `tryVerify` wait for the model on its worker thread. The assertions read both
what the window shows (`statusState`, the configuration list, the result label and the text of the error dialog) and
what the operation did (`Harness` reports the files that the target read, the downloads in the fake file system and
the rows of each list).

The test makes the window tall enough for the whole left column to be on screen. The window
does not receive a click on an item that is scrolled out of view.

The error dialog is a Qt Quick `Dialog`, like the other dialogs. It is not a native message box, because a native modal
runs its own event loop and Qt Quick Test cannot drive it. This also keeps the look of the dialog the same on every
desktop. The suite uses the footer buttons of the dialogs. `AppDialog.standardButton()` maps `Dialog.Ok`,
`Dialog.Save` and `Dialog.Close` to the primary button and `Dialog.Cancel` to the secondary button. For this reason
the test clicks the same Save/Close that the operator clicks.

## Settings in the tests

A test never reads or writes the settings of the person who runs it. It also never reads or writes the settings that
another test, or the run before, left. There are three mechanisms. The mechanism depends on what the test runs:

- **A test program that uses `QSettings`** (`app.tests`, `app.qml`, `ui.*`, `ui.window_state`) moves
  the default format and place into a scratch directory (`tests/support/scratch_settings.hpp`:
  `adl::test::ScratchSettings`, an ini file in a `QTemporaryDir`). `LoaderModelTest::init()` and
  `WindowStateTest::init()` move it to a new empty directory before every test and delete the old directory. For this
  reason `lastAddress`, `downloadDirectory` and the last media set of one test are not there for the next test.
  `settings_in()` gives each `LoaderModel` test its own file. The `Harness` of the UI suite has an ini of its own.
- **A program that starts as a process** (`system.*.starts`) gets `ADL_SETTINGS_DIR`, which points to a place below
  the build tree. The program then uses an ini file there ([the application](app.md#where-the-settings-are-kept)).
  Every `main()` reads the variable through one helper, `adl::ui::redirect_settings_from_environment()`
  (`libs/ui/settings_location.cpp`).
- **The scratch space** of the whole run is under the build tree. `ctest --preset` and the `check-*`
  targets set `TEMP`, `TMP` and `TMPDIR` to it. A test removes the directories that it makes.

## Holding a transfer half way

The fake platform runs in virtual time. A whole transfer takes a few milliseconds of real time. A test on another
thread cannot be sure that the transfer is still in progress when the test presses Abort. The earlier abort tests
held the host factory. For this reason the abort came before the target had any contact.

`tests/support/gated_host.hpp` is a `Host` that forwards to another `Host`. It can hold the thread that uses it at a
chosen file call.

For an upload, `arm(Event::open_read, 2)` holds the engine's thread when the target asks for its
second file. At that point the target read the first file. Before an upload starts, the application opens each file
of the set once, to see that none changed since the check. The count starts after those calls. For a download,
`arm(Event::create, 2)` holds the thread when the second file begins to arrive.

The test waits for the thread to reach the gate, asks for the abort and releases the gate. The test makes the target
slow (`SimPlan::work_time`), so the target cannot finish on its own. The UI suite uses the same gate in
`Harness::holdUploadAtSecondFile()` and `holdDownloadAtSecondFile()`. The run is deterministic. The engine is
single-threaded and the clock is virtual. For this reason, what the target did when the thread reaches the gate is
the same every time.

## The RTOS test programs

FreeRTOS and Zephyr have test programs of their own, because an RTOS image is a project of its own
(`tests/platform/zephyr`, `tests/platform/freertos`, [building](building.md#zephyr-and-freertos)). Each program
builds the same Catch2 sources as the desktop programs, from one list
(`tests/platform/rtos_support/test_sources.cmake`). The list has everything that `adl_platform_tests` runs: the
portable types, the memory types, the fake platform, and the conformance suite against the real host of the port and
against the fake. It also has everything that `adl_engine_tests` runs: the 615A engine, the runner and whole
operations against a simulated target on the fake platform. Each program has two test cases of its own
(`stack_storage_test.cpp`: a thread on a stack that the caller made, which only an RTOS port has).

The last line of the Zephyr program is `All tests passed (36288 assertions in 227 test cases)`, on `native_sim` and in
QEMU. The host under test is different: the port, on `native_sim` of Zephyr or on the FreeRTOS POSIX simulator. If you
add a test to the lists of `tests/CMakeLists.txt`, add it to that file also. If you do not, the RTOS programs will not
run it.

`tests/platform/rtos_support/temp_dir.hpp` takes the place of `tests/support/temp_dir.hpp` for these programs. It
makes the scratch directory, and removes it with everything in it, through the platform's own `FileSystem` under the
mount point (`/lfs` on Zephyr, the root of littlefs on FreeRTOS). The reason is that the file system of the host is
not the file system that the port sees. The `[conformance]` tag works as it does on the desktops:

```sh
ADL_CATCH_ARGS="[conformance][network]" tools/ci/zephyr_native_sim.sh   # Zephyr: Catch2's arguments in an environment variable
build/freertos-posix-sim/bin/adl_freertos_tests "[conformance]"           # FreeRTOS: a program with a command line
```

`tests/platform/zephyr_smoke` is not part of this suite. It has a few checks (clock, memory, threads, a mutex, a queue,
UDP) that run on a Cortex-M3 in QEMU. The toolchain of the Zephyr SDK builds it, with no exceptions
(`tools/ci/zephyr_qemu_smoke.sh`). The Zephyr test program itself also runs on a Cortex-A9 in QEMU with that toolchain
(`tools/ci/zephyr_qemu_suite.sh`). It runs the same 227 test cases.

The RTOS programs do not run these tests: the codec and ARINC 665 unit tests (`adl_unit_tests`), the tests of the
application, and the loopback integration test. The unit tests test code that the desktops already run. The loopback
integration test runs the engine of the mock target over real sockets.
[Platform abstraction](platform-abstraction.md#the-freertos-and-zephyr-ports) lists what the simulators leave open.

## Golden payloads

`tests/golden/make_golden.py` writes a header file, a batch file and the three
lists of a two-member media set. It is a second implementation of the formats.
It is written from the tables and figures of the standard, and it shares no code with the
library. It takes the CRC from the sample program in Appendix K and the digests from
Python's `hashlib`.

Its output is `tests/golden/golden_payloads.hpp`. This file is
committed, so you need no Python to build the tests. `golden_test.cpp` builds the
same scenario with the library and compares the bytes. `tests/support/fixtures.hpp` forwards to the
scenario in `adl::samples`, which mirrors the script, input for input.

If the format changes on purpose, change both and regenerate:

```sh
python tests/golden/make_golden.py
```

This catches a mistake in the C++. It does not catch a misreading of the standard
that the script shares. [The coverage page](arinc665-coverage.md#places-the-standard-is-unclear)
lists where the standard is unclear.

`tests/golden/make_golden_615a.py` does the same for ARINC 615A-3. It writes the TFTP requests,
option acknowledgement, ACK, DATA and error packets (including `WAIT:50` and
`ABORT:1004`), the FIND request and answer, and every protocol file. It is written from the
tables of section 6.4, Attachment 3 and the layouts of RFCs 1350 and 2347, and it shares no code
with the library. Its output is `tests/golden/golden_615a.hpp`, which is committed.
`arinc615a_golden_test.cpp` builds the same packets and files with the library and compares
the bytes. It also reads the independent bytes back.

The test builds through
`tests/support/sample_615a.hpp`, which mirrors the script input for input. If the format
changes on purpose, change both and run `python tests/golden/make_golden_615a.py`.

The script uses the same choices that
[the codec page](arinc615a-codec.md#places-the-standard-is-unclear) lists. Because of this, it cannot show
that they match another implementation. The packet examples of Appendix G are figures with no
bytes in them. For this reason the standard gives nothing to check the TFTP layouts against, except
the `WAIT` and FIND examples and the RFCs.

## Breaking the code on purpose

The code was broken on purpose and the tests ran, to see if the suite fails when the code is wrong.
The ARINC 665 library was broken in these ways: a wrong pointer in the header, file resolution that
ignores the CRC, check characters added where they are exclusive-ored, a Load CRC over the wrong part of
the header, a Load Check Value that starts early, and text fields not padded to a word. Each break was caught.
53 test cases caught the last break.

The 615A codec was checked in the same way, with 25 deliberate breaks, one at a time:

- a block number that wraps to 0
- another transfer mode
- a WAIT text without its colon
- lower-case ABORT digits
- block size limits that are off by one
- a FIND terminator
- the FIND field limits
- a different version
- a text length without its terminator
- a left-adjusted ratio
- a file length that leaves out its own four bytes
- the fields of `.LUS`, `.LCS` and `.LNR` swapped or off by one
- a status code allowed in the wrong field
- a decoder that ignores the file length or the version
- an empty required text
- a checksum of any length
- case-sensitive option names
- an oversized DATA block
- an empty OACK

Each break was caught. At first, one break was not caught: the FIND hardware identifier limit. The reason is that the
test took its figure from the same constant that the library used. The test now writes the limits out.

The engine was checked in the same way, with 38 deliberate breaks, one at a time. For each break, the code was rebuilt
and the tests ran (`adl_engine_tests` takes 15 seconds). These are the breaks:

- a sender that answers a duplicate ACK with the block again
- a block number that wraps to 0
- two retries and not one
- no dally
- a size mismatch ignored
- a checksum that always matches or that fails the transfer
- a repeated block not acknowledged
- any block size accepted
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
- an abort that leaves transfers open or does not answer the first status file request
- the protocol version not checked
- a file nobody asked for taken
- a checksum mismatch failing the operation
- the Information fast path lost
- WAIT not waited for
- no fallback when options are refused
- `WAIT` answered with an error
- completion that does not wait for a transfer still open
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

Each of the six now has a test that catches it.

One break still survives, and it is equivalent. The guard in
`check_watchdog` skips the check while a transfer suspends the time-out. The guard is redundant, because the deadline
has the value `never` at that moment. The Sorcerer's Apprentice break made the test program loop for ever. This is
how the bug looks, so the break counts as caught.

The run did not catch a bug in the runner, but the sanitizer did.
The first version used a socket that an earlier command of the same round closed.

## Adding a test

Put a `TEST_CASE` in the file for the thing that it tests. Or add a file under
`tests/unit/` and list it in `tests/CMakeLists.txt`. Name the case as a
sentence about behaviour. Tag the case. If the standard gives the answer,
use the standard's value and say where it comes from.

Put a test of the code of one platform in `tests/platform/`. The platform section is the one place where the
isolation check allows OS headers. The helpers that build byte strings, damage a
file and make its CRC correct again are in `tests/support`.

A bug fix comes with the test that failed before the fix.

## The fake and the conformance suite

The tests of the platform layer compare two implementations of one contract. The
fake (`tests/fake`, [described here](platform-abstraction.md#the-fake-platform))
runs in memory on a clock that moves only when the test tells it to. Because of this, the tests of the engine
need no socket and no real second. The conformance suite then checks that the fake
and the real host of each platform behave in the same way. Because of this, the results of the engine's tests say
something about the real host.

A conformance check uses
`GENERATE(HostKind::fake, HostKind::real)` and `HostUnderTest`
(`tests/conformance/host_under_test.hpp`). `HostUnderTest` gives the check a host and a scratch
directory. A check that needs real concurrency is for the real host only and has the tag `[real]`. A port runs the suite on its target as its first test.

## The simulated target

The tests of the operations of the engine use a simulated 615A target (`tests/engine/sim_target.hpp`). The target is
an `adl::fake::Agent` attached to the fake network at an address of its own, with the loader at another address. It
behaves as sections 5.4 and 6.3 say a target does:

- It serves the initialization file.
- It writes status files as a heartbeat (counters and all).
- It reads the files of the load from the loader (an upload).
- It writes the files and the lists of a download.
- It writes `.LCL`.
- It answers FIND.

A `SimPlan` makes it slow, silent, denying, aborting, waiting or refusing options. A `SimPlan` also makes it speak
another protocol version, lose or repeat a status file, send a wrong checksum, announce an exception timer, or ask for
a file that was not offered.

Its TFTP is `MiniTransfer` (`libs/arinc615a_mini/src/mini_tftp.cpp`). It has lock-step
blocks, a time-out of 2 seconds and one retry. It is written plainly and shares no code with the engine. For this
reason the engine runs against a second reading of RFC 1350 and section 5.3.2, and not against itself. The target does
use the codec for the packets. The golden tests check the codec against a writer of their own.

Everything runs on the fake clock, which moves only when the test tells it to. Because of this, a transfer of 13
seconds of silence takes a few milliseconds. The same seed gives the same history on every platform (the generator is
SplitMix64, not the distribution of a standard library). The `LinkProfile` of the network (latency, jitter, loss,
duplication, corruption) makes loss, repeats and reordering. The faults of the target itself are in the plan.

After the
runner returns, the rig advances the clock 1 second more. This lets the target receive the last datagram of the
loader. `Rig::ended` is the time when the runner stopped.

`adl::arinc665::build_media_set` builds the media set that the Upload loads, from the sample load (`adl::samples`). A
`FileSource` over the members of the set serves the files. It tells two files of one name apart by the CRC in the
request, as the entries of a header file do. The target knows which files to read and what to expect of each file.
Because of this, it checks every byte that it reads.

## Known gaps

- Nothing in the 615A codec or engine is checked against another implementation of the
  protocol, a target or a loader. The first things to confirm are
  [the choices of the codec](arinc615a-codec.md#places-the-standard-is-unclear)
  and [the choices of the engine](arinc615a-coverage.md#places-the-standard-is-unclear).
  The simulated target has a TFTP of its own, but the TFTP is the same reading of the standard.
- The application ran against the simulated target and the mock target, and never against a real target. The automated
  tests drive its window offscreen with Qt Quick Test, at one size and in the light theme. The script that takes the
  screenshots ([Screenshots](screenshots.md)) also drove the window on a real Windows desktop, in both colour
  schemes. This is not part of the automated tests.
  `app.tests`, `app.qml` and the `ui.*` tests (ten `ui.tst_*` suites and `ui.window_state`) run on the three desktop legs.
- No test runs a 615A operation against a real target. The loopback integration test
  (`loopback.integration`) runs whole operations over real sockets, but against the engine of the mock
  target on the same machine. Otherwise the runner runs on the fake platform. The conformance suite covers the
  sockets of the platforms. The tests of the engine ran on macOS only in CI.
- The codec and the engine are meant for a build without exceptions and RTTI. The `Zephyr (QEMU, SDK toolchain)`
  job builds them in this way for a Cortex-M3 (the `prj.conf` of the smoke program turns both off). That program
  does not run them. No job builds them in this way with the desktop compilers. They compile in this way under
  g++ 15 with `-fno-exceptions -fno-rtti`. This was checked once by hand.
- The golden payloads come from the same reading of the standard as the library.
  Nothing is yet checked against a load or a media set that another
  tool wrote.
- The random reference files and the Ethernet frame of Appendix L are not in the
  standard.
- No tool other than this one read the trees that `adl_write_payloads` writes.
- The macOS platform sources are not yet run on a Mac. The first CI run of
  the platform layer is their first test. The Linux sources ran in a container
  with GCC 15 under the sanitizers.
- The QNX sources were never compiled, and VxWorks has no sources. A port will use the conformance suite to find out
  where it differs. FreeRTOS and Zephyr ran the suite on simulators only
  ([below](#the-rtos-test-programs)). No board ran it.
- The conformance suite cannot show a data race. The fake runs a thread when the test joins it. The real-host checks
  are a few contended runs and not a proof.
- No test asks a real allocator for an impossible amount of memory under the
  sanitizers. The sanitizers abort the process and do not return null. `resource_exhausted`
  is tested on the fake.
