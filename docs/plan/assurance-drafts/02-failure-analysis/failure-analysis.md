# Analysis of how the tool could insert or miss an error

Status: DRAFT. Drafted on 2026-12-17, from the repository at commit b79a57f. No person has reviewed it. It is not evidence until people have read, corrected and signed it.

| Field | Entry |
| --- | --- |
| Written by | |
| Reviewed by | |
| Date written | |
| Date reviewed | |
| Version of the tool this is for | |
| Commit this is for | |

Item 2 of the qualification kit. The plan is `docs/plan/assurance-data-pack.md` (sections 3 and 4). Section 3 of the plan is "a start". This draft is a longer start. It is for the owner to read and correct.

## 1. What this document is, and how to read it

The plan names two questions that a project must answer for each use of the tool:

1. Could the tool put an error into airborne software or into its loads? In this document: **Insert**.
2. Could the tool fail to detect an error, in the project's use of it? In this document: **Miss**.

This document goes through the functions that write a load or check a load. For each function it says:

- **Where**: the code.
- **Insert**: the ways the function could put an error into what it writes or sends.
- **Miss**: the ways the function could let an error pass that it should report.
- **Detects**: what would find the error, in the code or in the tests.
- **Evidence**: the tests and other records that exist. Test names are in double quotes. A test name is the name of a Catch2 test case unless the text says it is a QtTest function.
- **Thin where**: the places where the evidence is weak or absent.

Things to know before you read:

- The "Insert" and "Miss" lines are the drafter's reading of the code. They are possibilities, not findings. A person must check that each one is real, and must add the ones that are missing.
- Which function falls under which question, and so under which criterion of the standard that the project applies, is the project's decision. This document does not decide it, and does not name a tool qualification level.
- The tool is not shown to be free of any of these errors. This document says what the repository has that would find them.
- No person independent of the author reviewed the programs (`docs/user-guide/safety-of-use.md`).

The drafter read these source files in full or in large part: `libs/arinc665/src/load.cpp`, `libs/arinc665/include/adl/arinc665/load.hpp` and `media_set.hpp`, `libs/set_maker/src/make.cpp`, `libs/loader_core/src/media_set_check.cpp` and `libs/loader_core/src/media_source.cpp`. For the other functions it used the pages and the test names. It ran nothing.

Open: Who checks the "Insert" and "Miss" lines against the code? For most functions they rest on the pages and not on a reading of the code.

## 2. Scope

Covered:

- the CRCs and the check values (CRC-8, CRC-16, CRC-32, MD5, SHA-1);
- the writers: the header file, the batch file, the three list files, the media set, the media tree on disk, the generator (`adl_media_gen`, `adl_make_set`) and the sample writer (`adl_write_payloads`);
- the checkers: the decoders, the check of a load and of a media set, the streaming check at a target, and the loader's check of a set on disk;
- the loader's transfer: upload, download, the TFTP transfer, the status files, abort, FIND and the record that says how an operation ended;
- the platform layer where it holds file and network data;
- `adl::arinc615a_target`, which checks a load as it arrives;
- the mock targets, because a person may read their output as a result.

Not covered:

- The Pro and Enterprise tools (private repository).
- The windows (layout, translation, accessibility). They show what the libraries report. They do not write or check a load.
- The licence code (`adl_licence`, `libs/licence`). It takes no part in a load.
- The standards themselves. The tests are written from the project's own reading of ARINC 665-3 and ARINC 615A-3. The standards are not in the repository (`docs/specs/README.md`).

## 3. Evidence that applies to every function

The repository holds these records. Each function below adds its own.

- **Unit tests** against the standard's own numbers and examples, round trips, and every truncation, single-bit change and random input of a good file, under the sanitizers (`docs/status.md`, level 1; `docs/testing.md`).
- **A second implementation** written separately: Python scripts `tests/golden/make_golden.py` and `tests/golden/make_golden_615a.py`. Their output is compared byte for byte in `golden_test.cpp` and `arinc615a_golden_test.cpp`. They share no code with the library. They share its reading of the standard (`docs/testing.md`, "Golden payloads"). The 665 script covers one scenario: a header file, a batch file and the three lists of a two-member set.
- **Another implementation, by one other author** (Thomas Vogt's tools). CI reads three media sets that it wrote (`tests/fixtures/other_tool_sets`, `tests/unit/other_tool_test.cpp`). On 2026-12-10 the project also ran the two tool suites against its programs by hand, in both directions. CI does not repeat that run (`docs/status.md`, "Checked against another implementation").
- **Breaking the code on purpose.** The project made 6 breaks in the ARINC 665 library, 25 in the 615A codec and 38 in the engine, one at a time. Each was caught, after the project added tests for 1 codec break and 6 engine breaks. One engine break is equivalent to the code as written (`docs/testing.md`, "Breaking the code on purpose").
- **Fuzzing.** 31 libFuzzer harnesses. Five are for the ARINC 665 files, 11 for the 615A packets and files, one for everything that arrives at a target, three for `adl_make_set` (`docs/fuzzing.md`). The repository keeps seeds and crash inputs, and CI replays them.
- **Coverage.** CI fails if the portable code has less than 90 percent of lines or 80 percent of branches covered. A second pass for the window-free logic of the applications has lower floors (80 and 66 percent) (`docs/testing.md`, "Coverage").
- **Builds.** CI builds with warnings as errors on Windows, Linux and macOS. It runs the tests under AddressSanitizer and UndefinedBehaviorSanitizer on Linux, and under AddressSanitizer on Windows. ThreadSanitizer runs on Linux (`docs/status.md`).

Limits of this evidence, which apply to every function:

- **Same reading.** The tests, the golden scripts and the simulated target were written from the same reading of the standards as the library. They show that the code does what that reading says. They cannot show that the reading is right (`docs/status.md`, "In short").
- **Same code on both sides.** The code that writes a CRC or a check value and the code that checks it are the same functions. A wrong algorithm used on both sides would produce files that the tool reads without complaint. Only the golden scripts, the standard's published values and the other tool would find it. See F-01 and F-02.
- **No real equipment.** Nothing ran against real equipment or on a board.
- **One other implementation.** It is one author's reading. Its run did not exercise WAIT, abort, refusal, lost datagrams or time-outs.

Open: The number of test cases differs between pages. `docs/plan/assurance-data-pack.md` says 556 (at 0.1.1), `docs/qualification-kit.md` says 551 passed in the command-line build on Windows at v0.1.2, and `docs/assurance.md` says more than 1,300. This draft gives no count. Which count should the kit state, for which version?

## 4. The functions that write

### F-01 CRC-8, CRC-16, CRC-32

- **Where:** `libs/arinc665/include/adl/arinc665/crc.hpp`. The tests are in `tests/unit/crc_test.cpp`.
- **Insert:** a wrong polynomial, start value, final exclusive-or or bit order gives a wrong CRC in a header file, a list or a status field. The error is in every file that carries the CRC.
- **Miss:** the checker uses the same function. A wrong CRC that is the same on both sides is accepted.
- **Detects:** the standard's check values, the Appendix L reference files that the standard describes completely, the golden scripts (they take the CRC from the sample program in Appendix K), and the other tool reading media sets.
- **Evidence:** "the CRCs match the check values in ARINC 665-3 section 4.3"; "the CRCs match the Appendix L reference files"; "the CRCs match the published results for the standard test string"; "feeding data in pieces gives the same CRC as feeding it whole"; "a 16-bit CRC appended big-endian makes the CRC of the whole zero"; "the header file is the one written independently"; "a media set another tool made is read and verifies".
- **Thin where:** The random reference files T05 to T09 and the Ethernet frame T10 of Appendix L are not in the standard. No test covers their CRCs (`docs/arinc665-coverage.md`, "Not yet verified"). The CRC of a file larger than 512 MB is advice to the supplier and the code does not enforce it (row 4.4.2 of that page).

### F-02 MD5, SHA-1 and the storage of a check value

- **Where:** `libs/arinc665/src/md5.cpp`, `libs/arinc665/src/sha1.cpp`, `libs/arinc665/src/integrity_checker.cpp`, `libs/arinc665/include/adl/arinc665/check_value.hpp`.
- **Insert:** a wrong digest, a wrong length or a wrong byte order in the stored value. An odd-sized value must have a zero byte before it (section 5.1).
- **Miss:** the checker recomputes with the same code. A type that the library cannot calculate is read and kept and is not checked (`libs/arinc665/src/load.cpp`, `verify_file`; `docs/arinc665-coverage.md`, "What reading is lenient about"). A file whose header lists such a type passes the check of the load.
- **Detects:** the test vectors of RFC 1321 and FIPS 180, the digests of Python's `hashlib` in the golden script, and the other tool.
- **Evidence:** "MD5 matches the RFC 1321 test suite"; "SHA-1 matches the FIPS 180 test vectors"; "a million 'a' hashes as the standards say"; "digests are right across every padding boundary"; "each check value type is stored in the form section 5.1 gives"; "the stored length of each check value is the one in Table 5.1"; "there is no checker for none or for a type the standard has not defined"; "a file with a check value of a type this library does not know is not checked"; "a load verifies with each kind of load check value, or none".
- **Thin where:** The "not checked" case is by design and is tested as such. The loader reports no finding for it that I could find. Open: Should a check value of an unknown type be reported to the operator? The pages say only that it is not checked.

### F-03 Writing a load: the header file and the lengths, CRCs and check values

- **Where:** `build_load` in `libs/arinc665/src/load.cpp`; `encode_header_file` in `libs/arinc665/src/header_file.cpp`.
- **Insert:** a wrong length in words or bytes; a wrong pointer; a wrong padding; a wrong file CRC or check value recorded for a file; the files listed in the wrong order; a wrong Header File CRC; a Load CRC or Load Check Value taken over the wrong bytes or in the wrong order. A wrong part number or hardware ID in the header would make a target refuse or accept the wrong load.
- **Miss:** none by itself. The function writes. The function that checks is F-10 and F-11.
- **Detects:** decoding the bytes that were written (`verify_load`); the golden header file; other tool.
- **Evidence:** "building a load records every file in the header"; "a built load's header file decodes to the header it was built with"; "the files of a built load are in the order the header lists them"; "a built load verifies"; "the load check value and the load CRC depend on the whole load"; "a header file has the fixed layout of Figure C-1"; "the pointers of a header file with nothing optional say so"; "a header file with every part reads back as written"; "a data file's length is given in words and in bytes"; "a header file refuses what does not fit its fields"; "the header file is the one written independently"; "the independently written header file reads back as the sample"; "a text field can be 65535 characters and not one more"; "a check value fills at most 65531 bytes of its 16-bit length"; "a load of many files builds, reads and verifies".
- **Thin where:**
  - The standard does not say in what order the files go into the Load CRC and the Load Check Value. The library takes the header, the data files, then the support files. The maintainer confirmed it as intended, and one other implementation does the same. Nothing real has been tried (`docs/arinc665-coverage.md`, "Places the standard is unclear", choice 1). A wrong choice would give a Load CRC that a real target refuses. The golden script shares the choice.
  - Choices 2, 5, 10 and 11 of the same list also affect what is written (support file entry, absent check value, Data File Length in Bytes, versions). The other tool agrees with them (`docs/arinc665-coverage.md`, "Not yet verified").
  - The golden comparison covers one scenario.

### F-04 Writing a batch file

- **Where:** `libs/arinc665/src/batch_file.cpp`.
- **Insert:** a wrong pointer to the next load-list block, a wrong target or load name, a wrong CRC.
- **Miss:** none by itself.
- **Detects:** decoding; golden file; other tool.
- **Evidence:** "a batch file has the layout of Table 2.3.1-1"; "a batch file reads back as written"; "the pointer of a load-list block is the distance to the next, and zero in the last"; "the batch file is the one written independently"; "another tool's set of two loads and a batch, with check values, verifies"; "the batches of every sample set name only loads that are on it".
- **Thin where:** Choice 4 (the pointer to the next block is written as a relative pointer) is the project's reading (`docs/arinc665-coverage.md`). The loader reads a batch file and counts it, and does not use it (`docs/user-guide/limits.md`), so an error in a batch would reach a target only if another tool reads the set.

### F-05 Writing the lists and laying out a media set

- **Where:** `libs/arinc665/src/media_files.cpp` (LOADS.LUM, FILES.LUM, BATCHES.LUM) and `build_media_set` in `libs/arinc665/src/media_set.cpp`.
- **Insert:** a file on the wrong member or in the wrong directory; a file missing from FILES.LUM or listed with a wrong CRC or check value; a list that differs between members in more than the sequence number and the CRC; a wrong CRC of the list itself; a wrong check value of FILES.LUM.
- **Miss:** none by itself.
- **Detects:** `read_media_set` (F-11) checks that every file that FILES.LUM lists is there with the recorded CRC and check value, and that the lists agree between members.
- **Evidence:** "every member has the three lists in its root"; "each file is on the member it was placed on, in the directory it was placed in"; "the list files differ between members only in the media sequence number and the CRC"; "FILES.LUM lists every file but itself, with the member each is on"; "FILES.LUM records each file's CRC and check value"; "the CRC FILES.LUM gives LOADS.LUM and BATCHES.LUM is zero"; "FILES.LUM has a check value of its own over all but the check value and CRC"; "a media set reads back as it was built"; "LOADS.LUM has the layout of Table 3.2.3.1"; "FILES.LUM has the layout of Table 3.2.3.2"; "BATCHES.LUM has the layout of Table 3.2.3.3-1"; "the media set's list files are the ones written independently"; "files of one name in different directories are told apart by directory and CRC"; "a media set that cannot be built is refused".
- **Thin where:** Choices 3, 6, 8 and 9 of `docs/arinc665-coverage.md` are the project's. Choice 6 (what FILES.LUM's own check value covers) and choice 9 (another tool writes FILES.LUM differently on each member) are the least sure. The other tool's two-member set is read with a finding ("another tool's two-member set is read, with a finding about its file lists"). The golden scenario is one two-member set. The tree layout on disk (`member_NNN`) is the project's own.

### F-06 Part numbers and file names

- **Where:** `libs/arinc665/src/part_number.cpp`, `libs/arinc665/src/naming.cpp`, `libs/arinc665/src/portable_name.cpp`.
- **Insert:** a name or part number that the standard does not allow is written without a warning. A name that is allowed by the standard but cannot be a file on every system is written to a tree (see F-07). A wrong check character in a part number.
- **Miss:** a bad part number, file name or hardware ID is a finding and not an error. The loader reads it and shows a warning. It does not stop an upload (`docs/user-guide/limits.md`; `docs/app.md`, "Check a media set"). The library does not hold the list of manufacturers' codes and checks a code for its form only.
- **Detects:** the findings of `check_load` and `read_media_set`; the generator refuses invalid input before it writes (`validate`).
- **Evidence:** "the check characters are the exclusive-or of the characters, in hex"; "a part number is refused for a code or identifier of the wrong form"; "a load part number is checked against section 2.1.1"; "a media set part number is checked against section 3.1"; "a file name is checked against section 2.2.2"; "a header file name ends in LUH and begins with a manufacturer's code"; "a pathname starts at the root, ends in a backslash and is at most four deep"; "a target hardware ID is four hexadecimal characters or begins with a manufacturer's code"; "an ordinary file name is portable"; "hostile file names are refused on every platform"; "device names are told with or without an extension"; "a load's findings come from its header and its header file name"; "a load's header file is checked against the recommendations".
- **Thin where:** Choice 7 of `docs/arinc665-coverage.md` (the list of characters that are not allowed is garbled in the project's copy of the standard) is the project's reading. Choice 8 (four directory levels) is the project's reading.

### F-07 Putting a media set on disk and reading it back

- **Where:** `libs/media_tree/src/media_tree.cpp`.
- **Insert:** a file written into the wrong member folder or path; a name that another system cannot hold; a partial write left as if whole; a file overwritten.
- **Miss:** a tree that was changed on disk after it was written is found only when the tree is read (F-13).
- **Detects:** the tree is read back by the generator (F-08); the writer refuses invalid names and writes nothing when anything is invalid; a write that fails removes what it made; it never writes over a non-empty member.
- **Evidence:** "every sample media set survives a trip through a directory tree"; "each member is a directory and each pathname a path below it"; "a pathname of the standard becomes a path of this platform"; "binary content is kept byte for byte"; "a file that cannot be written leaves nothing behind"; "a write that fails part of the way removes what it made"; "names that are not usable on every platform are refused"; "a tree is never written over"; "a link in a tree is refused, not followed"; "damage done to a file on the disk is found when the set is read".
- **Thin where:** The test of a disk that fails part of the way uses a name that no file system takes, and in the generator a hook. No test uses a real disk fault. The tree layout is the project's own (`docs/arinc665-coverage.md`, "Not yet verified").

### F-08 The generator: `adl::set_maker::make_set`, `adl_media_gen`, `adl_make_set make`

- **Where:** `libs/set_maker/src/make.cpp`, `libs/set_maker/src/validate.cpp`, `libs/set_maker/src/plan.cpp`; the description reader in `apps/make_set`; the window in `apps/media_gen`.
- **What it does:** it reads every source file whole, builds each load and the set, writes the members to a temporary folder `<name>.writing`, reads that folder back with `adl::loader_core::check_media_set`, compares what it read with the plan, and only then renames the folder to its place. A failure removes what was written.
- **Insert:**
  - A source file read short or changed in memory. The CRC is calculated from the bytes in memory, so a wrong byte read from the source file would be recorded as right.
  - A plan or description that is read wrongly, so that the written hardware ID, load type, check value type, file name or member differs from what the person chose.
  - A file placed on the wrong member (the generator deals data files out round-robin).
  - A set moved into the wrong place or over another set.
- **Miss:**
  - The read-back uses the same libraries as the writer (F-01, F-02, F-03, F-05, F-10, F-11). A fault that the writer and reader share is not found.
  - The comparison with the plan, `differs_from_plan` in `libs/set_maker/src/make.cpp`, compares the part number, the number of members, loads and batches, each load's part number and header file name, and the number of data and support files. I found no comparison there of the bytes of the data files with the source files, of the hardware IDs, of the load type or of the check value types.
- **Detects:** the read-back check of the set (lengths, CRCs, check values, lists, loads); refusal of invalid input before anything is read; the golden set.
- **Evidence:**
  - "make_set: one load on one member is a set that the loader's own check accepts"
  - "make_set: the data files of several members are dealt out as the window does"
  - "make_set: two loads and a batch"
  - "make_set: every check value type is recorded and verifies"
  - "make_set: the same plan gives the same bytes every time"
  - "make_set: a stop at any place leaves nothing"
  - "make_set: a source that cannot be read ends the job before anything is written"
  - "make_set: a place that is taken is refused before the files are read"
  - "make_set: the first free name is taken, and nothing is overwritten"
  - "make_set: unfinished sets beside the place are never taken over, and there is a limit"
  - "command: make writes a set that the loader's own check accepts, and says so in events"
  - "command: the same description makes the same bytes, wherever it is made from"
  - "command: the golden description makes the golden set on every desktop" (it holds the SHA-1 values of the files)
  - "description: the rules of the window are the rules of the description"
  - "validate: a good plan has no problem"; "validate: the files of a load"; "validate: the batch"
  - QtTest `GeneratorTest::generates_a_verified_media_set` and `GeneratorTest::the_form_and_the_plan_rules_agree` (`apps/media_gen/tests/generator_test.cpp`)
  - fuzz harnesses `description`, `inspect_set` and `options` (`libs/set_maker/fuzz`)
- **Thin where:**
  - I searched `tests/` and `apps/*/tests` for a test that makes the read-back fail. The failure kinds `read_back_failed`, `not_verified` and `not_the_set_described` (`libs/set_maker/include/adl/set_maker/make.hpp`) and the words of `differs_from_plan` appear in no test. The code path that stops a bad set from being moved into place was therefore, as far as I found, never made to fire by a test. Open: Is there a test that I did not find, for example one that reaches those branches by another name? If there is none, the coverage gate does not show it, because the other lines of the file are covered.
  - No test compares the written data files with the source files except the golden description, whose output files have SHA-1 values in the test.
  - The window does not show the list of findings. It shows the count (`docs/media-gen.md`).
  - Sets of many gigabytes are not tried. The generator reads each file whole into memory (`docs/user-guide/limits.md`).

### F-09 Sample sets: `adl_write_payloads` and `libs/samples`

- **Where:** `apps/write_payloads/main.cpp`, `libs/samples`.
- **Insert:** a sample that departs from the standard. A person who tries another loader on it would then think the other loader is wrong.
- **Miss:** none by itself. The program reads each set back and verifies it (`docs/user-guide/command-line.md`).
- **Evidence:** the CTest tests `tools.write_payloads`, `tools.write_payloads.unknown_scenario`, `tools.write_payloads.no_output_directory` (`tests/CMakeLists.txt`); "every sample media set survives a trip through a directory tree"; the sample sets are the input of the golden scenario (`docs/architecture.md`).
- **Thin where:** The samples of the ARINC 615 and Boeing 777 layouts of Appendix F are checked by `compatibility_test.cpp` against the project's reading. No tool of those makers read them.

## 5. The functions that check

### F-10 The decoders: header file, batch file, lists

- **Where:** `decode_header_file`, `decode_batch_file`, `decode_loads_list`, `decode_files_list`, `decode_batches_list` in `libs/arinc665/src`.
- **Insert:** none. They read.
- **Miss:** a damaged file accepted. The decoders are lenient on purpose about spare Part Flags bits, the value of the NUL that pads a text, a part number, file name or hardware ID that is not in the recommended form (a finding), a check value of a type that cannot be calculated, and a version later than the one known (`docs/arinc665-coverage.md`, "What reading is lenient about"). They refuse a load header of version 0x8003.
- **Detects:** the length, pointers and CRC-16 of each file; every truncation, bit change and random input in the robustness test.
- **Evidence:** "a header file that is damaged is refused for the right reason"; "a header file is read by its pointers, so what a later version adds is skipped"; "a batch file that is damaged is refused for the right reason"; "a list file that is damaged is refused for the right reason"; "a FILES.LUM check value that has been cut away is refused"; "every decoder refuses every truncation of a good file"; "every decoder survives every single-bit change of a good file"; "every decoder survives damage the CRC does not catch"; "every decoder survives random bytes"; "every decoder survives random bytes behind a plausible start"; "reading a media set survives damaged members"; the five fuzz harnesses `header_file`, `batch_file`, `loads_list`, `files_list` and `batches_list` (`libs/arinc665/fuzz`).
- **Thin where:** The tests check that a decoder does not crash and refuses damage. They do not show that every damage that the standard would call an error is refused: the lenient cases above are accepted by design.

### F-11 Checking a load and a media set: `verify_load`, `read_media_set`

- **Where:** `verify_load` in `libs/arinc665/src/load.cpp`; `read_media_set` in `libs/arinc665/src/media_set.cpp`.
- **Insert:** none. They read.
- **Miss:**
  - A check value of an unknown type is not checked (F-02).
  - Members that are left out of a call are not checked. A load that needs one fails with `file_not_found` (`libs/arinc665/include/adl/arinc665/media_set.hpp`). The loader reads all members of the folder.
  - A file on a member that FILES.LUM does not list is reported as a finding, not refused.
  - The checks use the code of F-01 and F-02.
- **Detects:** every file that FILES.LUM lists is there with its recorded CRC and check value; every load's header, data and support files verify; the lists agree across members; every batch decodes.
- **Evidence:** "a load that has been damaged does not verify"; "a media set that has been damaged is not read"; "members of different sets are not read as one"; "a load whose header file disagrees with LOADS.LUM is not read"; "a load that needs a member that was not given cannot be read"; "a file on a member that FILES.LUM does not list is reported, not refused"; "a set that departs from the recommendations is read and reported"; "reading a media set reports what differs from the recommendations"; "a media set another tool made is read and verifies"; "another tool's set of two loads and a batch, with check values, verifies".
- **Thin where:** The sets from the other tool are three and are made from input that the project invented. The check against a media set made by equipment makers' tools has not been done (`docs/status.md`, "No tool that is used on an aircraft programme read a media set from this project").

### F-12 The streaming check of a load at a target: `StreamingLoadVerifier`

- **Where:** `libs/arinc665/src/load.cpp`, class `StreamingLoadVerifier`. It is used by `adl::arinc615a_target`.
- **Insert:** none.
- **Miss:** a file that arrives wrong but passes. It does the checks of `verify_load` as the bytes arrive, in the header's order. Its Load CRC and Load Check Value use the order of choice 1.
- **Detects:** a changed byte, a short file, a missing file, a wrong Load CRC.
- **Evidence:** "a load verifies as it arrives, whatever the size of the pieces"; "a changed byte in any file stops the streaming verifier at that file"; "a file given again after restart_file verifies"; "the streaming verifier refuses a short file and a load with a file missing"; "the streaming verifier checks the Load CRC of the whole load"; "a file that does not match the header file is not installed" (target).
- **Thin where:** Only the project's own loader and one other implementation sent loads to it.

### F-13 The loader's check of a set on disk, and what is sent

- **Where:** `check_media_set` in `libs/loader_core/src/media_set_check.cpp`; `MediaSetIndex` and `MediaTreeSource` in `libs/loader_core/src/media_source.cpp`.
- **What it does:** it reads the whole set into memory, verifies it with F-11, and builds an index of the files. The index holds a fingerprint of each file: its size and its SHA-1. When an upload starts, and each time the target opens a file, the loader compares the file on disk with the fingerprint. A difference stops the upload (`docs/app.md`, "What was checked is what is uploaded").
- **Insert:** the loader sends a file that is not the file that was checked, if it does not notice a change.
- **Miss:**
  - A file that changes after the target has opened it is not compared again. The loader reads blocks at the offsets that the target asks for (`MediaTreeSource::read`). The target's own check of the load (F-12) is then the only check.
  - A finding does not stop an upload.
  - The check reads every file whole into memory. A set larger than memory cannot be chosen. Nothing is said about it beyond that. A set of many gigabytes is not tried.
- **Detects:** the fingerprint check at the start of an upload and at each open; the verification of the set when it is chosen and when it is checked again.
- **Evidence:** "a media set on disk is read and reported"; "a departure from a recommendation is a finding, not an error"; "a media set that cannot be read says why and leaves no index"; "a file changed after the set was checked is found and refused"; "an upload that completes, and one whose set changed after it was checked"; "a media set that changed after it was checked is not sent, exit code 3"; "a media set that changes while it is being sent stops the upload, exit code 3"; QtTest `LoaderModelTest::a_corrupted_set_fails_the_check_and_stays_refused`, `LoaderModelTest::check_media_set_revalidates_files_changed_on_disk`, `LoaderModelTest::a_set_edited_after_the_check_is_not_uploaded`, `LoaderModelTest::findings_warn_but_do_not_block_the_upload` (`apps/app/tests/loader_model_test.cpp`).
- **Thin where:** The fingerprint is a SHA-1 and its purpose is to find a change, not tampering (`docs/security.md`). The test that a set changes while it is sent is for a change between opens. No test changes a file after it is opened (the fake platform runs a transfer in a few milliseconds of real time).

Open: Does the owner want the file to be compared again after it is opened? The pages describe what is done. They do not say that this is the intended depth.

## 6. The loader's transfer

### F-14 Upload: what is sent for each file

- **Where:** `UploadOperation` and `DataLoader` in `libs/arinc615a/src`; `MediaTreeSource` in `libs/loader_core/src/media_source.cpp`; `Runner` in `libs/arinc615a_runner/src/runner.cpp`.
- **Insert:**
  - The wrong file is sent. When a media set has several files with one name, the target names the one it means by the 16-bit CRC in the `checksum_<n>` option. The index takes the file whose CRC in FILES.LUM is the one asked for. With one file of the name, the loader serves it whatever CRC the request carries. With several files and a CRC that none has, it refuses (`docs/app.md`, "Finding the file the target means").
  - A block is sent with a wrong offset or length, or a block is repeated or lost without notice.
  - A file is sent that is changed in transit (see F-15).
- **Miss:** the loader does not itself check that the target received what it sent. The target reads the files and checks them. The loader reports what the target reports. It "does not decide that a target is genuine" (`docs/security.md`).
- **Detects:** the target's check of each file (CRC-16, check value) and of the whole load; the simulated target in the tests compares every byte it reads.
- **Evidence:** "a load of a media set is uploaded to the target"; "a large load goes across in a few thousand blocks"; "a short load is the target asking for fewer files"; "two files of one name are told apart by the checksum option"; "a file that is not there yet is answered with WAIT and read again"; "a load sent to the target comes back from it unchanged"; "files of one name are told apart by the CRC in the request"; "an upload over a network that loses, repeats and reorders datagrams"; "an Upload over real sockets delivers every file byte for byte"; "an upload leaves the load's files in the store and installs it"; "adl_load uploads to adl_target, reads it back and downloads from it".
- **Thin where:**
  - The choice of file by CRC, and the use of the 16-bit CRC from FILES.LUM where a real target may use the one in the header, are the project's choices and are not checked against a real target (`docs/app.md`; `docs/user-guide/limits.md`).
  - An upload where the files are in two directories of one name is tested at the source but not end to end (`docs/app.md`, "Not checked").
  - The project did not check which check value a real target asks for each file of an upload (`docs/user-guide/limits.md`).
  - Both ends of the tests were written by the project.

### F-15 The TFTP transfer

- **Where:** `TftpTransfer` in `libs/arinc615a/src/tftp_transfer.cpp`; the codec in `libs/arinc615a/src/tftp.cpp`.
- **Insert:** a block lost, repeated or reordered without notice, a wrong block number after 65535, a wrong block size, a size announced wrongly.
- **Miss:** a transfer size that does not match is a failure. A wrong checksum is reported and does not fail the transfer (F-16).
- **Detects:** the block numbers; the size option; the checksum option; time-outs and one retry.
- **Evidence:** "a file is read whatever its size and block size"; "a file is written whatever its size and block size"; "block numbers go 65535 and then 1, and never 0"; "a file is written across the wrap too"; "duplicated datagrams never make a sender resend a block"; "loss, duplication and reordering still deliver the file or fail cleanly"; "reordered datagrams do not corrupt a transfer"; "a transfer size that is not what arrives fails the transfer"; "a block longer than the block size is an illegal operation"; "the TFTP requests are the ones written independently"; "the ACK, DATA and error packets are the ones written independently"; the fuzz harness `tftp_packet`.
- **Thin where:** Time-outs run on a clock that moves only when the test says so. Nobody measured them on a desktop that can be late (`docs/arinc615a-coverage.md`, "Not yet verified"). Appendix G of ARINC 615A-3 has no packet bytes, so the TFTP layouts are checked only against the RFCs and the standard's WAIT and FIND examples. Nothing ran over a physical network.

### F-16 Download: the files written and the check value verdict

- **Where:** `DirectoryFileSink` in `libs/arinc615a_runner/src/directory_files.cpp`; `ChecksumVerifier` in `libs/arinc615a/src/checksum.cpp`; `libs/arinc615a/src/data_loader_operations.cpp`.
- **Insert:** a file written whole under the wrong name; a file left half-written under its final name; a file overwritten; a name that leaves the download folder.
- **Miss:**
  - **A file whose check value does not match is reported and kept, and the operation can still end as completed.** The standard recommends that the loader verifies the file and does not let the option fail the transfer. The loader follows this (`docs/arinc615a-coverage.md`, row 5.3.2.3.8.5). `docs/user-guide/log-and-receipt.md` says the notice "does not fail the transfer by itself. Do not trust the file". In the source the only use of `checksum_mismatches` is where it is counted (`libs/arinc615a/src/data_loader_operations.cpp`; I searched `libs` and `apps`). Open: Does `adl_load` exit with 0 for such a download? I did not run it. If it does, a script that reads only the exit code would miss the error.
  - A check value of an algorithm that the loader cannot calculate gives only a notice "checksum algorithm not supported".
- **Detects:** the verdict of the checksum option while the blocks arrive; the sink writes under a temporary name ending in `.part` and renames when the file is whole.
- **Evidence:** "a wrong checksum is reported and the file is kept all the same"; "a file with no checksum has none to check"; "a checksum is verified and never fails the transfer"; "every algorithm the library can calculate is checked"; "a file damaged on the way is shown by its checksum, and never passes for good"; "a file nobody asked for is refused"; "files missing at the end are reported"; "a sink makes a file when it is complete and not before"; "a sink leaves nothing behind for a transfer that failed"; "a sink never overwrites and refuses what is not a name"; "a sink reports a full disk"; "only plain names are safe"; "names a host treats specially are not safe"; "a download directory takes the lowest free number".
- **Thin where:** The "kept all the same" rule is the standard's recommendation and the project's reading of it. No real target was tried.

### F-17 Status files, time-outs and the outcome of an operation

- **Where:** `DataLoader` in `libs/arinc615a/src/data_loader.cpp`; the outcomes in `libs/arinc615a/include/adl/arinc615a/data_loader.hpp`.
- **Insert:** none directly.
- **Miss:** an operation reported as completed that did not complete, or a failure not reported. Examples: status 0x0003 taken as final while a transfer is still open (choice 5); a lost status file (reported as a notice and "not an error by itself"); a status file that arrives twice (ignored); a target that is silent for longer than 13 seconds (the operation ends with no answer).
- **Detects:** the counter of the status files; the 13 second time-out; the completion that waits for open transfers; `success` of the application is `completed` with no load failed and every requested file received.
- **Evidence:** "a lost status file is seen in the counter"; "a status file that arrives twice is shown once"; "thirteen seconds without a status file ends the operation"; "a status file that says completed waits for a list still coming"; "an exception timer longer than thirteen seconds is waited for"; "a target that keeps saying WAIT is given up on"; "a target that denies or does not support an operation ends it at once"; "the time-out of thirteen seconds runs from the end of the initialization file"; "the same seed gives the same history"; "a network that loses most datagrams ends the operation instead of hanging".
- **Thin where:** Choices 1 and 2 of `docs/arinc615a-coverage.md` (the DLP time-out for `.LNO`, `.LCL` and `.LNL`) are the first to confirm against a real device. The run against the other implementation did not exercise time-outs, WAIT or abort.

### F-18 Abort

- **Where:** `DataLoader::abort`, `abort_status`, in `libs/arinc615a/src`.
- **Insert:** none.
- **Miss:** an abort that the target did not confirm shown as confirmed, or the reverse.
- **Evidence:** "the operator's abort stops an upload and the target confirms it"; "an abort before the target has accepted needs nothing from it"; "an abort the target never confirms ends after the data load protocol time-out"; "a download is aborted by the operator and the file in flight is thrown away"; "an operator abort right after the first status file is confirmed at once"; "an operator's abort stops an upload and the target confirms it" (target); QtTest `LoaderModelTest::abort_in_the_middle_of_an_upload_is_confirmed_by_the_target` and `LoaderModelTest::abort_in_the_middle_of_a_download_is_confirmed_by_the_target`.
- **Thin where:** The run against the other implementation did not exercise abort.

### F-19 FIND and the choice of target

- **Where:** `FindClient` in `libs/arinc615a/src/find_client.cpp`; `Runner::find`; the `THW_ID_POS` rule in `libs/loader_core/src/address.cpp`.
- **Insert:** a load or a download goes to the wrong target if the address or the `THW_ID_POS` is wrong. The loader takes the address that the operator typed or chose. The way a target's hardware ID and position become its `THW_ID_POS` follows the standard's examples and was not confirmed with a real target (`docs/user-guide/limits.md`).
- **Miss:** the loader does not authenticate the target (`docs/security.md`).
- **Evidence:** "valid answers are registered for three seconds and then the window closes"; "what is not a valid answer is ignored"; "an address is four decimal numbers of 0 to 255"; "anything else is not an address"; "a target's THW_ID_POS is its hardware identifier and its position"; "a THW_ID_POS is checked the way the loader checks it".
- **Thin where:** FIND between the loader and the mock target on one computer does not work on Windows. FIND with more than one network adapter, or across routers, was not tried.

### F-20 The record and the exit code

- **Where:** `libs/loader_core/src/recorder.cpp`, `libs/loader_core/src/record_json.cpp`; the events and exit codes in `apps/load/src`.
- **Insert:** none.
- **Miss:** a record or exit code that says "completed" when the operation failed, or loses a notice. A script that reads the exit code alone depends on it.
- **Evidence:** "every reason is the contract's word with the contract's exit code"; "the reasons of an operation that ran are the same words"; "the reasons have the words a command prints"; "finished says how it ended and carries the keys that apply"; "an upload in which the target fails a load is load_failed"; "a file the target does not have is missing_files, and the files that came are kept"; the golden record files in `tests/load/golden`.
- **Thin where:** See F-16 for the download with a wrong check value.

## 7. The platform layer

### F-21 Files, memory, threads, clock and UDP

- **Where:** `libs/platform`. The interfaces are in `libs/platform/interfaces/adl/platform/`. Each system has its implementation beside them.
- **Insert:** a short write reported as a success; a read at the wrong offset; a datagram cut or changed; a clock that goes backwards, which would change the time-outs.
- **Miss:** a failed call reported as a success.
- **Detects:** the conformance suite runs each check on the fake and on the real host of the build. The tests of the engine run on the fake platform.
- **Evidence:** "a file written is read back at any offset"; "a failed write reports an error and not a partial success"; "a file crosses the largest TFTP block size and back"; "creating a file does not overwrite unless asked"; "rename moves a file and replaces one that is there"; "a datagram arrives whole with the address it came from"; "a datagram larger than the buffer is cut and says so"; "a thousand datagrams make the round trip over real loopback UDP"; "a clock never goes backwards". CI runs the suite on Windows, Linux and macOS, and on the FreeRTOS and Zephyr simulators (231 test cases).
- **Thin where:** The conformance suite cannot show a data race. Nobody ran the macOS sources by hand. Nothing ran on a board. No test asks a real allocator for an impossible amount of memory under the sanitizers (`docs/testing.md`, "Known gaps"). The suite does not cause hardware faults.

## 8. The target side

### F-22 `adl::arinc615a_target`

- **Where:** `libs/arinc615a_target/src`.
- **What it does:** it checks the header file, each file's length, CRC-16 and check value, and the Load CRC and Load Check Value, as the load arrives, before `install` is called (`docs/arinc615a-target.md`, "What the engine checks").
- **Insert:** it passes a file to `install` that was not checked, or discards one that was good.
- **Miss:** a wrong load that passes the check. It is as strong as F-12. It does not check who sent the load. A check value of a type that cannot be calculated is not checked.
- **Evidence:** "a file that does not match the header file is not installed"; "an upload leaves the load's files in the store and installs it"; "an upload of two loads installs both"; "the equipment can refuse a load once it has seen the header file"; "an installation that fails ends the operation with the reason"; "an upload gets through a link that loses, repeats and reorders datagrams"; the fuzz harness `target_datagrams`; CI loads the Zephyr and FreeRTOS examples with `adl_load` in simulators.
- **Thin where:** Tested against the project's own loader and by hand against one other loader. Nothing ran on a board.

### F-23 The mock targets

- **Where:** `libs/mock_target_core`, `apps/mock_target`, `apps/mock`.
- **Miss:** a mock target compares each file of an upload with the check value in the header file. A file that does not match is written in the log as a warning, **stored all the same, and the upload still ends 0x0003** (`docs/mock-target.md`, row "Upload"). A real target is expected to refuse it. A person who reads "completed" from the mock target would miss an error.
- **Insert:** none. Its output is a test aid and is not part of anything loaded (`docs/plan/assurance-data-pack.md`, section 3).
- **Evidence:** "an Upload delivers every file byte for byte"; "a wrong checksum option on a download is reported and kept".
- **Thin where:** The mock target is the project's reading of a target. It is not a real target. I found no test for the upload of a file that does not match its check value, which is the case that `docs/mock-target.md` describes as stored all the same.

## 9. The places where the evidence is thin: a list

This list repeats the "Thin where" points that matter most. It is for the owner to rank.

1. The generator's read-back cannot find a fault that the writer and reader share. The only independent checks are the golden scripts (one scenario for ARINC 665), three media sets from one other tool, and a run by hand.
2. `differs_from_plan` compares names and counts only. I found no run-time comparison of the written bytes with the source files, and no test that makes the read-back fail (F-08).
3. The order of the files in the Load CRC and the Load Check Value is the project's choice. Only one other implementation agrees (F-03).
4. A file whose check value is wrong is kept by a download, and the operation can end as completed (F-16).
5. A check value of an unknown type is not checked, in the check of a load and at a target (F-02, F-11, F-22).
6. A file that changes after the target opens it is not compared again (F-13).
7. A finding does not stop an upload (F-06, F-13).
8. The selection of the file by CRC, and the `THW_ID_POS` from a FIND answer, are not confirmed with a real target (F-14, F-19).
9. Time-outs ran in virtual time only (F-15, F-17).
10. A set larger than memory cannot be chosen, and nothing was tried with a set of many gigabytes (F-08, F-13).
11. The mock target stores a file that fails its check value (F-23).
12. Nothing ran against real equipment or on a board, and no independent person reviewed the code.

## 10. What the project that uses the tool decides

The project decides, for each use of the tool:

- whether the function can insert an error into what the project takes as airborne software or its load, or can fail to detect an error that the project relies on the tool to detect;
- which criterion and which level then apply;
- whether it checks the output by another route, so that it does not rely on the tool for that function.

Open: Which functions does the maker offer an analysis for at which depth? The plan names the criteria and leaves the levels to the project. The offered levels and the independence of the review are decisions for the owner (`docs/plan/editions.md`, decision 9).

Open: Should the tool qualification level that each function could fall under be listed here for the project's convenience? This draft leaves it out, as the plan says that the cell of the standard's table must be read from the standard and not from the plan.

Open: The statements about the standards in sections 2 and 3 of the plan are not checked against the documents (`docs/plan/assurance-data-pack.md`). Who checks them, and when?
