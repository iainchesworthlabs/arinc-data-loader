# Tool operational requirements

Status: DRAFT. Drafted on 2026-12-17, from the repository at commit b79a57f. No person has reviewed it. It is not evidence until people have read, corrected and signed it.

| Field | Entry |
| --- | --- |
| Written by | |
| Reviewed by | |
| Date written | |
| Date reviewed | |
| Version of the tool this is for | |
| Commit this is for | |

Item 3 of the qualification kit. The plan is `docs/plan/assurance-data-pack.md` (section 5). The plan says that requirements "must be written and agreed by people, not generated". This draft is a proposal for people to agree. It is not an agreed list.

## 1. What this document is

This document lists what the tool shall do when it is used as intended. Each requirement is short and has an identifier `ADL-TOR-nnn`. Each one names the tests or the coverage page that check it. A requirement is testable when a named test shows it.

How the list was made:

- The drafter read the behaviour that the repository's tests and pages describe, and wrote a requirement for it. A requirement therefore says what the code already does, and not what an owner or a project decided that it must do.
- Every test name below is the name of a Catch2 test case in the repository, a QtTest function (written `Class::function`) or a CTest test. The drafter checked each name against the source files with a script. The drafter did not run any test.
- Where a behaviour is described and the drafter found no test for it, it is in section 12 and is not a numbered requirement.

Open: The plan proposes the prefixes `ADL-APP-nnn` (loader), `ADL-GEN-nnn` (generator), `ADL-MOCK-nnn`, `ADL-CLI-nnn`, `ADL-PLAT-nnn` and `ADL-SEC-nnn`, and `R665-<section>` and `R615A-<section>` for the standards (`docs/plan/assurance-data-pack.md`, section 5, and `docs/plan/traceability.md`). The brief for this draft asked for `ADL-TOR-nnn`. Which scheme does the owner choose? The group names of this draft (sections 2 to 11) map to the prefixes of the plan.

Open: Who agrees the requirements, and when? Until a person has agreed a requirement, it is a proposal.

Decided: Each Catch2 test case that a row of the tables below names carries the tag of that row in its `TEST_CASE`, for example `[ADL-TOR-001]`. The check `tools/ci/check_tor_tags.py` (the CTest test `docs.tor_tags`) fails when a named test case lacks its tag, when a tag is not an identifier of this document, or when a tag is on a test case that its row does not name. The table below stays the list of what each requirement is checked by. QtTest functions and CTest tests cannot carry a Catch2 tag; section 14 lists them.

Open: The requirements say what the tool does. They do not say what level of qualification is asked. They do not say which of them a project relies on. That is for the project and for the owner.

## 2. Check values and CRCs (`adl::arinc665`)

| ID | Requirement | Checked by |
| --- | --- | --- |
| ADL-TOR-001 | The library shall calculate CRC-8, CRC-16 and CRC-32 with the parameters of ARINC 665-3 section 4.3. | `tests/unit/crc_test.cpp`: "the CRCs match the check values in ARINC 665-3 section 4.3", "the CRCs match the published results for the standard test string", "the CRCs match the Appendix L reference files". `docs/arinc665-coverage.md`, rows 4.1 to 4.3 |
| ADL-TOR-002 | The library shall give the same CRC or check value for data fed in pieces as for the same data fed whole. | `crc_test.cpp`: "feeding data in pieces gives the same CRC as feeding it whole". `integrity_checker_test.cpp`: "feeding a checker in pieces gives the same value as feeding it whole" |
| ADL-TOR-003 | The library shall calculate MD5 as RFC 1321 defines it and SHA-1 as FIPS 180 defines it. | `tests/unit/digest_test.cpp`: "MD5 matches the RFC 1321 test suite", "SHA-1 matches the FIPS 180 test vectors", "a million 'a' hashes as the standards say", "digests are right across every padding boundary". `docs/arinc665-coverage.md`, rows 5.3.1 and 5.3.2 |
| ADL-TOR-004 | The library shall store each check value with the type number, the length and the byte order that section 5.1 and Table 5.1 give. | `integrity_checker_test.cpp`: "each check value type is stored in the form section 5.1 gives", "the stored length of each check value is the one in Table 5.1". `check_value_type_test.cpp`: "the check value types have the values Table 5.1 gives them", "the check value lengths are the ones in Table 5.1" |

## 3. Writing a load (`adl::arinc665`)

| ID | Requirement | Checked by |
| --- | --- | --- |
| ADL-TOR-010 | `build_load` shall record in the header file the length, the CRC-16 and, when asked, the check value of every data file and support file. | `tests/unit/load_test.cpp`: "building a load records every file in the header", "a built load's header file decodes to the header it was built with" |
| ADL-TOR-011 | `build_load` shall list the files in the header file in the order that they were given. | `load_test.cpp`: "the files of a built load are in the order the header lists them" |
| ADL-TOR-012 | `build_load` shall calculate the Load Check Value, when one is asked for, and the Load CRC over the header file, the data files and the support files, in that order. | `load_test.cpp`: "a load verifies with each kind of load check value, or none", "the load check value and the load CRC depend on the whole load", "a built load verifies". `docs/arinc665-coverage.md`, rows 2.2.3.1.61 and 2.2.3.1.63 and choice 1 of "Places the standard is unclear" |
| ADL-TOR-013 | The header file that `build_load` writes shall have the layout of ARINC 665-3 Figure C-1 and shall be byte for byte the file that the independent script writes for the same load. | `tests/unit/header_file_test.cpp`: "a header file has the fixed layout of Figure C-1", "a header file with every part reads back as written". `tests/unit/golden_test.cpp`: "the header file is the one written independently" |
| ADL-TOR-014 | `build_load` shall refuse a load with no data file and a field that does not fit its size in the file. | `header_file_test.cpp`: "a header file needs a data file and whole words of user data", "a header file refuses what does not fit its fields". `load_test.cpp`: "a load is not built from what it cannot be built from". `tests/unit/limits_test.cpp`: "a text field can be 65535 characters and not one more", "a count can be 65535 and not one more" |
| ADL-TOR-015 | The library shall write a batch file with the layout of Table 2.3.1-1, byte for byte the file that the independent script writes. | `tests/unit/batch_file_test.cpp`: "a batch file has the layout of Table 2.3.1-1", "a batch file reads back as written". `golden_test.cpp`: "the batch file is the one written independently" |

## 4. Writing a media set (`adl::arinc665`)

| ID | Requirement | Checked by |
| --- | --- | --- |
| ADL-TOR-020 | `build_media_set` shall write LOADS.LUM and FILES.LUM in the root of every member, and BATCHES.LUM only when the set has a batch. | `tests/unit/media_set_test.cpp`: "every member has the three lists in its root", "a set without a batch has no BATCHES.LUM" |
| ADL-TOR-021 | The list files shall be the same on every member except for the media sequence number and the CRC. | `media_set_test.cpp`: "the list files differ between members only in the media sequence number and the CRC" |
| ADL-TOR-022 | FILES.LUM shall list every file of the set but itself, with the member, the CRC-16 and the check value of each. | `media_set_test.cpp`: "FILES.LUM lists every file but itself, with the member each is on", "FILES.LUM records each file's CRC and check value" |
| ADL-TOR-023 | The CRC that FILES.LUM records for LOADS.LUM and BATCHES.LUM shall be 0x0000. FILES.LUM shall carry a check value of its own over all of the file but that check value and its CRC. | `media_set_test.cpp`: "the CRC FILES.LUM gives LOADS.LUM and BATCHES.LUM is zero", "FILES.LUM has a check value of its own over all but the check value and CRC". `docs/arinc665-coverage.md`, choice 6 |
| ADL-TOR-024 | `build_media_set` shall refuse a set of no member or of more than 255 members, a load on a member that the set does not have, and two files of one name in one directory of a member. | `media_set_test.cpp`: "a media set that cannot be built is refused". `tests/unit/media_files_test.cpp`: "a list is refused for a media sequence number the set cannot have" |
| ADL-TOR-025 | The list files shall be byte for byte the files that the independent script writes for the same set. | `golden_test.cpp`: "the media set's list files are the ones written independently" |
| ADL-TOR-026 | Files of one name in different directories shall be told apart by directory and by CRC. | `media_set_test.cpp`: "files of one name in different directories are told apart by directory and CRC", "a file name that is in two loads' directories is found in its own load's" |

## 5. The media set on disk (`adl::media_tree`)

| ID | Requirement | Checked by |
| --- | --- | --- |
| ADL-TOR-030 | `adl::media_tree` shall write each member of a media set to a folder of its own and shall read back the same bytes. | `tests/unit/media_tree_test.cpp`: "every sample media set survives a trip through a directory tree", "each member is a directory and each pathname a path below it", "binary content is kept byte for byte" |
| ADL-TOR-031 | `adl::media_tree` shall refuse a name that cannot be a file on every platform, and shall write nothing when any name is invalid. | `media_tree_test.cpp`: "names that are not usable on every platform are refused". `tests/unit/portable_name_test.cpp`: "hostile file names are refused on every platform", "device names are told with or without an extension" |
| ADL-TOR-032 | `adl::media_tree` shall never write over a member that has files in it, and shall never follow a link. | `media_tree_test.cpp`: "a tree is never written over", "a link in a tree is refused, not followed" |
| ADL-TOR-033 | A write that fails shall remove what it made. | `media_tree_test.cpp`: "a file that cannot be written leaves nothing behind", "a write that fails part of the way removes what it made" |
| ADL-TOR-034 | Reading a tree shall find damage done to a file on the disk. | `media_tree_test.cpp`: "damage done to a file on the disk is found when the set is read" |

## 6. The generator (`adl_media_gen`, `adl_make_set make`, `adl::set_maker`)

| ID | Requirement | Checked by |
| --- | --- | --- |
| ADL-TOR-040 | The generator shall write the set to a temporary folder, read it back with the loader's media set check, and move it to its place only after the check passes. | `tests/set_maker/make_test.cpp`: "make_set: one load on one member is a set that the loader's own check accepts". QtTest `GeneratorTest::generates_a_verified_media_set` and `GeneratorTest::the_set_appears_under_its_name_in_one_step` (`apps/media_gen/tests/generator_test.cpp`). See section 12, point 1 |
| ADL-TOR-041 | The generator shall leave nothing behind when it stops at any place, when a write fails or when a file cannot be read. | `make_test.cpp`: "make_set: a stop at any place leaves nothing", "make_set: a source that cannot be read ends the job before anything is written". QtTest `GeneratorTest::cancel_writes_nothing`, `GeneratorTest::a_cancel_after_the_tree_is_written_removes_it_and_says_so`, `GeneratorTest::a_write_that_fails_leaves_no_partial_set` |
| ADL-TOR-042 | The generator shall never overwrite a set or a folder that has files in it. | `make_test.cpp`: "make_set: the first free name is taken, and nothing is overwritten", "make_set: a place that is taken is refused before the files are read". QtTest `GeneratorTest::a_set_that_exists_is_never_overwritten` |
| ADL-TOR-043 | The generator shall refuse an invalid part number, an invalid file name and a duplicate name before it writes anything. | `tests/set_maker/validate_test.cpp`: "validate: a good plan has no problem", "validate: the media set", "validate: a load", "validate: the files of a load". QtTest `GeneratorTest::refuses_an_invalid_form`, `GeneratorTest::refuses_duplicate_file_names`, `GeneratorTest::refuses_a_name_the_folder_tree_would_refuse` |
| ADL-TOR-044 | The same plan or description shall give the same bytes on every run and on every desktop. | `make_test.cpp`: "make_set: the same plan gives the same bytes every time". `tests/make_set` tests: "command: the same description makes the same bytes, wherever it is made from", "command: the golden description makes the golden set on every desktop" |
| ADL-TOR-045 | The generator shall record every check value type that it offers, and the set shall verify. | `make_test.cpp`: "make_set: every check value type is recorded and verifies" |
| ADL-TOR-046 | With more than one member, the generator shall put the header file and the support files on member 1 and deal the data files out round-robin. | `make_test.cpp`: "make_set: the data files of several members are dealt out as the window does". QtTest `GeneratorTest::places_data_files_over_the_members` |
| ADL-TOR-047 | The window and `adl_make_set` shall apply the same rules to names and part numbers. | QtTest `GeneratorTest::the_form_and_the_plan_rules_agree`. `tests/make_set` tests: "description: the rules of the window are the rules of the description" |
| ADL-TOR-048 | `adl_make_set` shall end with the exit code that its page gives: 0 done, 1 set invalid, 2 usage, 3 an input that cannot be used, 4 output exists, 5 local error. | `tests/make_set` tests: "command: make writes a set that the loader's own check accepts, and says so in events", "command: wrong usage is exit 2, with the sentence and the usage on the error output", "command: a description that cannot be used is exit 3, with the sentences, and nothing is written", "command: an output folder that is taken is exit 4 and is not touched", "command: a folder that cannot be made is exit 5". `docs/user-guide/command-line.md`, "Exit codes of `adl_make_set`" |
| ADL-TOR-049 | `adl_make_set verify` and `adl_make_set inspect` shall write nothing to disk, and shall say whether a folder is a media set. | `tests/make_set` tests: "command: verify says what the loader's own check found", "command: inspect writes one document that has the facts of the description", "command: inspect of what is not a media set is a document that says so"; `tests/set_maker/inspect_test.cpp`: "inspect: what is not a media set says why" |
| ADL-TOR-050 | `adl_write_payloads` shall write each sample scenario to a fresh folder, never overwrite, and read each set back and verify it. | CTest tests `tools.write_payloads`, `tools.write_payloads.unknown_scenario`, `tools.write_payloads.no_output_directory` (`tests/CMakeLists.txt`) |

## 7. Reading and checking a media set (`adl::arinc665`, `adl::loader_core`)

| ID | Requirement | Checked by |
| --- | --- | --- |
| ADL-TOR-060 | `verify_load` shall refuse a load in which a file differs from what the header file records: its name, length, CRC-16 or check value; and the Load CRC or the Load Check Value. | `load_test.cpp`: "a load that has been damaged does not verify" |
| ADL-TOR-061 | `read_media_set` shall check that every file that FILES.LUM lists is on the members given, with the CRC and check value that FILES.LUM records, and that each load verifies. | `media_set_test.cpp`: "a media set reads back as it was built", "a media set that has been damaged is not read" |
| ADL-TOR-062 | `read_media_set` shall refuse members of different sets, and a load whose header file disagrees with LOADS.LUM. | `media_set_test.cpp`: "members of different sets are not read as one", "a load whose header file disagrees with LOADS.LUM is not read" |
| ADL-TOR-063 | Each decoder shall return an error, and shall not crash or read outside its bytes, for every truncation, every single-bit change and random bytes. | `tests/unit/robustness_test.cpp`: "every decoder refuses every truncation of a good file", "every decoder survives every single-bit change of a good file", "every decoder survives damage the CRC does not catch", "every decoder survives random bytes", "reading a media set survives damaged members". Fuzz harnesses `header_file`, `batch_file`, `loads_list`, `files_list`, `batches_list` (`libs/arinc665/fuzz`) |
| ADL-TOR-064 | Where the standard says "should", the reader shall read the set and report each departure as a finding. | `media_set_test.cpp`: "a set that departs from the recommendations is read and reported", "reading a media set reports what differs from the recommendations". `tests/loader_core/media_set_check_test.cpp`: "a departure from a recommendation is a finding, not an error" |
| ADL-TOR-065 | The streaming verifier shall give the same verdict whatever the size of the pieces, shall stop at a changed byte, and shall refuse a short file and a missing file. | `load_test.cpp`: "a load verifies as it arrives, whatever the size of the pieces", "a changed byte in any file stops the streaming verifier at that file", "the streaming verifier refuses a short file and a load with a file missing", "the streaming verifier checks the Load CRC of the whole load" |
| ADL-TOR-066 | The loader shall refuse a media set that does not read, say why, and keep no index of it. | `media_set_check_test.cpp`: "a media set that cannot be read says why and leaves no index". QtTest `LoaderModelTest::a_corrupted_set_fails_the_check_and_stays_refused`. `tests/load` tests: "a media set that cannot be read is refused, exit code 3" |
| ADL-TOR-067 | The loader shall check a media set again on demand, and shall find a file that changed on disk. | QtTest `LoaderModelTest::check_media_set_revalidates_files_changed_on_disk` |
| ADL-TOR-068 | The loader shall not send a file that is not what it checked. It shall find the change before the upload starts, and when the target opens the file. | `tests/loader_core/media_source_test.cpp`: "a file changed after the set was checked is found and refused". `tests/loader_core/run_test.cpp`: "an upload that completes, and one whose set changed after it was checked". `tests/load` tests: "a media set that changed after it was checked is not sent, exit code 3", "a media set that changes while it is being sent stops the upload, exit code 3". QtTest `LoaderModelTest::a_set_edited_after_the_check_is_not_uploaded` |
| ADL-TOR-069 | A finding shall not stop an upload. | QtTest `LoaderModelTest::findings_warn_but_do_not_block_the_upload` |

## 8. Loader operations (`adl::arinc615a`, `adl::arinc615a_runner`, `adl::loader_core`, `adl_app`, `adl_load`)

| ID | Requirement | Checked by |
| --- | --- | --- |
| ADL-TOR-070 | An upload shall send each file that the target asks for, byte for byte, from the media set on disk. | `tests/engine/data_loader_test.cpp`: "a load of a media set is uploaded to the target", "a load sent to the target comes back from it unchanged", "a large load goes across in a few thousand blocks". `tests/loopback/loopback_test.cpp`: "an Upload over real sockets delivers every file byte for byte" |
| ADL-TOR-071 | When a media set has several files of one name, the loader shall serve the file whose CRC-16 is the one that the target asks for. | `data_loader_test.cpp`: "two files of one name are told apart by the checksum option". `media_source_test.cpp`: "files of one name are told apart by the CRC in the request". `docs/app.md`, "Finding the file the target means" |
| ADL-TOR-072 | An upload shall send only the loads that the operator chose, and shall be refused when none is chosen. | `tests/loader_core/operation_plan_test.cpp`: "an upload names the loads in the order they were chosen", "an upload of no load is refused". QtTest `LoaderModelTest::upload_sends_the_ticked_loads`, `LoaderModelTest::an_upload_needs_a_target_a_media_set_and_a_tick` |
| ADL-TOR-073 | A TFTP transfer shall deliver the file whatever its size and block size, or fail. | `tests/engine/tftp_transfer_test.cpp`: "a file is read whatever its size and block size", "a file is written whatever its size and block size", "loss, duplication and reordering still deliver the file or fail cleanly", "reordered datagrams do not corrupt a transfer" |
| ADL-TOR-074 | Block numbers shall count from 1, go from 65535 to 1, and never be 0 in a data block. | `tftp_transfer_test.cpp`: "block numbers go 65535 and then 1, and never 0", "a file is written across the wrap too". `tests/unit/tftp_test.cpp` (codec). `docs/arinc615a-coverage.md`, row 5.3.2.3.9 |
| ADL-TOR-075 | A transfer shall fail when the size that arrives is not the size that was announced. | `tftp_transfer_test.cpp`: "a transfer size that is not what arrives fails the transfer" |
| ADL-TOR-076 | A duplicated acknowledgement shall not make the sender send a block again. | `tftp_transfer_test.cpp`: "duplicated datagrams never make a sender resend a block", "a duplicate ACK is ignored by the sender" |
| ADL-TOR-077 | The loader shall send a request again after 2 seconds, once, and end the operation when the target is silent for 13 seconds. | `tftp_transfer_test.cpp`: "a request nobody answers is sent twice and then fails after four seconds". `tests/engine/operations_test.cpp`: "the request is repeated after two seconds and the transfer retried once", "the time-out of thirteen seconds runs from the end of the initialization file". `tests/engine/data_loader_test.cpp`: "thirteen seconds without a status file ends the operation". `docs/arinc615a-coverage.md`, Attachment 4 rows |
| ADL-TOR-078 | The loader shall end an operation as completed only when the target's last status file says so and no transfer is still open. | `operations_test.cpp`: "a status file that says completed waits for a list still coming". `docs/arinc615a-coverage.md`, choice 5 of "Places the standard is unclear" |
| ADL-TOR-079 | The loader shall count a status file that is lost, and shall show a status file that arrives twice once. | `data_loader_test.cpp`: "a lost status file is seen in the counter", "a status file that arrives twice is shown once". `operations_test.cpp`: "status files out of order are not shown twice", "the counter wraps from 65535 to 0" |
| ADL-TOR-080 | A download shall write each file under a temporary name and give it its name only when the file is whole. It shall never overwrite a file. | `tests/engine/directory_files_test.cpp`: "a sink makes a file when it is complete and not before", "a sink leaves nothing behind for a transfer that failed", "a sink never overwrites and refuses what is not a name" |
| ADL-TOR-081 | A download shall refuse a file name that is not a plain file name, and shall write nothing under a name that a host treats specially. | `directory_files_test.cpp`: "only plain names are safe", "names a host treats specially are not safe", "a sink writes nothing under a name a host treats specially". `tests/unit/portable_name_test.cpp` |
| ADL-TOR-082 | A download shall write into a new folder `DNLD_DATA_<THW_ID_POS>_<number>` where the number is the lowest free number from 1, and shall remove the folder when nothing was received. | `tests/loader_core/download_directory_test.cpp`: "the directory is named after the target and a number", "a download directory takes the lowest free number", "only an empty directory is removed". `tests/loader_core/run_test.cpp`: "an operation that cannot run says where it stopped, and a download that never began leaves no folder". `tests/load` tests: "a second download goes into the next folder", "a download that received nothing leaves no folder, and says so" |
| ADL-TOR-083 | When a target gives a check value for a downloaded file, the loader shall calculate it while the file arrives and shall report a mismatch as a notice. The file is kept, and the transfer does not fail. | `tftp_transfer_test.cpp`: "a checksum is verified and never fails the transfer", "every algorithm the library can calculate is checked". `data_loader_test.cpp`: "a wrong checksum is reported and the file is kept all the same", "a file damaged on the way is shown by its checksum, and never passes for good". `docs/arinc615a-coverage.md`, row 5.3.2.3.8.5. See section 12, point 2 |
| ADL-TOR-084 | A download that lacks a file that was asked for shall report the files that are missing. | `data_loader_test.cpp`: "files missing at the end are reported". `tests/load` tests: "a file the target does not have is missing_files, and the files that came are kept" |
| ADL-TOR-085 | The operator's abort shall stop the operation, and the loader shall report whether the target confirmed that it stopped. | `data_loader_test.cpp`: "the operator's abort stops an upload and the target confirms it", "an abort the target never confirms ends after the data load protocol time-out", "a download is aborted by the operator and the file in flight is thrown away". QtTest `LoaderModelTest::abort_in_the_middle_of_an_upload_is_confirmed_by_the_target`, `LoaderModelTest::abort_in_the_middle_of_a_download_is_confirmed_by_the_target` |
| ADL-TOR-086 | The loader shall end an operation that the target denies or does not support, and shall say which. | `data_loader_test.cpp`: "a target that denies or does not support an operation ends it at once" |
| ADL-TOR-087 | When the target answers WAIT, the loader shall ask again after the wait, and shall give up when the target keeps saying WAIT. | `data_loader_test.cpp`: "a WAIT answer to the first request makes the loader ask again after the wait", "a target that keeps saying WAIT is given up on" |
| ADL-TOR-088 | The loader shall abort at the first status file request when the target's protocol version is not A4. | `data_loader_test.cpp`: "a protocol version that is not A4 is aborted at the first status file request" |
| ADL-TOR-089 | FIND shall register each valid answer that arrives within 3 seconds, once for each target, and shall ignore an answer that is not valid. | `tests/engine/find_client_test.cpp`: "valid answers are registered for three seconds and then the window closes", "an answer after the window is not registered", "what is not a valid answer is ignored", "an answer repeated is registered once, and a second identity from one host is kept" |
| ADL-TOR-090 | The loader shall accept an address only as four decimal numbers of 0 to 255. | `tests/loader_core/address_test.cpp`: "an address is four decimal numbers of 0 to 255", "anything else is not an address" |
| ADL-TOR-091 | The loader shall refuse to download from a target whose `THW_ID_POS` cannot name a folder. | `address_test.cpp`: "a target's THW_ID_POS is its hardware identifier and its position". `download_directory_test.cpp`: "only an id that can name a directory can be downloaded from". QtTest `LoaderModelTest::an_id_a_download_directory_cannot_be_named_after_is_refused` |
| ADL-TOR-092 | The loader shall run one job at a time and shall refuse a second one while the first runs. | QtTest `LoaderModelTest::a_second_job_is_refused_while_a_download_runs` |
| ADL-TOR-093 | `adl_load` shall end with the exit code that goes with each reason: 0 completed; 1 the target refused, ended the operation or failed a load, files missing, protocol error or aborted; 2 usage; 3 the media set is unreadable or changed; 4 no answer; 5 local error. | `tests/load/reason_test.cpp`: "every reason is the contract's word with the contract's exit code", "the reasons of an operation that ran are the same words". `tests/load` tests: "a target that does not answer is no_answer, exit code 4", "a port that cannot be opened is a local error, exit code 5". `docs/load-command.md`, "Reasons and exit codes" |
| ADL-TOR-094 | `adl_load` shall write a record of each operation in the form that `docs/file-reference.md` gives, whatever the outcome. | `tests/loader_core/record_json_test.cpp`: "an upload record is written as its golden file", "every record has every key, in the same order", "the keys the writer writes are the keys of the page that documents them". `tests/load/record_test.cpp`: "a record is written whatever the outcome", "the record of an upload holds the media set and the loads as the target last reported them" |

## 9. Untrusted input (`adl::arinc615a`, `adl::arinc665`)

| ID | Requirement | Checked by |
| --- | --- | --- |
| ADL-TOR-100 | Each encoder shall report a buffer that is too small and shall write nothing past its end. | `tests/unit/protocol_files_test.cpp`: "every encoder reports a buffer that is too small and writes nothing past it". `tests/unit/tftp_test.cpp` |
| ADL-TOR-101 | Each ARINC 615A decoder shall refuse a truncated file or packet and shall not crash on a damaged one. | `tests/unit/arinc615a_robustness_test.cpp`: "every decoder refuses every truncation that cannot be whole", "every decoder survives every single-bit change of a good one", "every decoder survives random bytes", "a hostile count or length cannot make a decoder read or do much". Fuzz harnesses of `libs/arinc615a/fuzz` |
| ADL-TOR-102 | The codec shall write the TFTP packets, the FIND packets and the twelve protocol files byte for byte as the independent script writes them. | `tests/unit/arinc615a_golden_test.cpp`: "the TFTP requests are the ones written independently", "the FIND packets are the ones written independently", "the .LCL and .LCS are the ones written independently", "the .LUR and .LUS are the ones written independently", "the .LNR, .LNS, .LNL and .LNA are the ones written independently" |
| ADL-TOR-103 | The codec shall read the download request that another implementation sent, and write it back the same. | `tests/unit/protocol_files_test.cpp`: "a download request from another implementation is read, and written the same" |

## 10. The target library (`adl::arinc615a_target`)

| ID | Requirement | Checked by |
| --- | --- | --- |
| ADL-TOR-110 | The target library shall check each load as it arrives, and shall not install a file that does not match the header file. | `tests/target/target_test.cpp`: "a file that does not match the header file is not installed", "an upload leaves the load's files in the store and installs it", "an upload of two loads installs both". `docs/arinc615a-target.md`, "What the engine checks" |
| ADL-TOR-111 | The target library shall let the equipment refuse a load once it has seen the header file, and report a failed installation. | `target_test.cpp`: "the equipment can refuse a load once it has seen the header file", "an installation that fails ends the operation with the reason" |
| ADL-TOR-112 | The target library shall answer FIND, and shall do the Information operation and both kinds of download. | `target_test.cpp`: "a target answers FIND with who it is", "an Information operation reports what the target holds", "a media defined download gives the files asked for and says which it has not", "an operator defined download offers the files and sends the ones chosen" |
| ADL-TOR-113 | The target library shall stop an operation on an abort from either end. | `target_test.cpp`: "an operator's abort stops an upload and the target confirms it", "the equipment can give up an operation under way" |
| ADL-TOR-114 | The target library shall go on, or fail without a crash, for any datagrams in any order. | Fuzz harness `target_datagrams` (`libs/arinc615a_target/fuzz`). `target_test.cpp`: "an upload gets through a link that loses, repeats and reorders datagrams" |

## 11. The platform layer (`adl::platform`) and the mock target

| ID | Requirement | Checked by |
| --- | --- | --- |
| ADL-TOR-120 | A file written through the platform shall read back at any offset with the bytes that were written. | `tests/conformance/files_test.cpp`: "a file written is read back at any offset", "a file crosses the largest TFTP block size and back" |
| ADL-TOR-121 | A failed write shall report an error and shall not report a partial success. | `files_test.cpp`: "a failed write reports an error and not a partial success" |
| ADL-TOR-122 | Creating a file shall not overwrite one that exists unless asked. | `files_test.cpp`: "creating a file does not overwrite unless asked" |
| ADL-TOR-123 | A UDP datagram shall arrive whole with the address it came from. | `tests/conformance/network_test.cpp`: "a datagram arrives whole with the address it came from", "a datagram larger than the buffer is cut and says so", "a thousand datagrams make the round trip over real loopback UDP" |
| ADL-TOR-124 | The platform clock shall never go backwards, and a sleep shall last at least the time asked. | `tests/conformance/clock_memory_test.cpp`: "a clock never goes backwards", "sleeping takes at least the time asked and not wildly more" |
| ADL-TOR-125 | Each check of the conformance suite shall pass on the fake platform and on the real host of the build. | `tests/conformance/*` (`docs/testing.md`, "The fake and the conformance suite"). CI runs the suite on Windows, Linux and macOS, and on the FreeRTOS and Zephyr simulators |
| ADL-TOR-130 | The mock target shall store each file of an upload under the load's part number, byte for byte. | `tests/mock_target_core/storage_test.cpp`: "an upload is stored under its part number, each file byte for byte". `tests/mock_target_core/engine_test.cpp`: "an Upload delivers every file byte for byte" |
| ADL-TOR-131 | The mock target shall answer FIND, and shall serve the Information operation and both kinds of download. | `engine_test.cpp`: "FIND is answered with the configured identity", "an Information operation delivers the configuration", "a media defined Download writes the held files", "an operator defined Download serves only the chosen files" |

## 12. What the pages describe and the drafter found no test for

These behaviours are described in the repository. The drafter searched `tests/`, `apps/*/tests` and `libs` for a test and found none. They are not numbered requirements.

1. **The generator's read-back failing.** `make_set` ends with `read_back_failed`, `not_verified` or `not_the_set_described` and removes what it wrote (`libs/set_maker/src/make.cpp`; `libs/set_maker/include/adl/set_maker/make.hpp`). No test makes any of the three happen. ADL-TOR-040 rests on the tests of the good path and on the tests of the stops. Open: Is there a test that was not found? If there is none, should one be written, and should ADL-TOR-040 wait for it?
2. **A download whose check value is wrong and the exit code of `adl_load`.** The loader reports a notice and keeps the file. No test that I found shows the `reason` and the exit code of `adl_load` for such a download. Open: What shall the exit code be?
3. **The mock target's upload of a file that does not match its check value.** `docs/mock-target.md` says that the mock target writes a warning, stores the file all the same, and ends 0x0003. I found no test for it.
4. **A file that changes after the target has opened it.** The loader compares the file at the start and at each open, and not later. No test changes a file after it is opened.
5. **Which check the loader reports for a check value of an unknown type.** The code leaves it unchecked (`libs/arinc665/src/load.cpp`). `load_test.cpp` has "a file with a check value of a type this library does not know is not checked". No requirement is written, because the repository does not say whether the loader shall report it.

## 13. Requirements that the plan names and this draft does not write

The plan names these topics for the loader and the generator (`docs/plan/assurance-data-pack.md`, section 5). Each is covered above except as noted.

- Reading and checking a media set (sections 7 and 8). Covered.
- What the check refuses and what it reports (ADL-TOR-060 to 066, 069). Covered.
- The operations and their time-outs (ADL-TOR-070 to 088). Covered for the time-outs of Attachment 4. The time-outs for `.LNO`, `.LCL` and `.LNL` are the project's choice and are unconfirmed (`docs/arinc615a-coverage.md`, choices 1 and 2).
- What is sent for an upload byte for byte (ADL-TOR-070, 071). Covered.
- Where files are written and what is never overwritten (ADL-TOR-032, 042, 080 to 082). Covered.
- Abort (ADL-TOR-085). Covered.
- For the generator: what is written, in what layout, with which check values, and the read-back (sections 3, 4, 5 and 6). Covered, with the gap in section 12, point 1.
- The limits of the programs, in `docs/user-guide/limits.md`. Not written. Open: Which limits should be requirements? The page lists 8 files open, 64 targets for FIND, 256 files in a media defined download, 240 characters of `THW_ID_POS` and others. The page says that the project checked the numbers of some rows against the code.
- What the tool does about untrusted input (`ADL-SEC`). Only the decoders and encoders are written (section 9). Open: Which other behaviours belong here (file names from a target, the strict reader of the scenario and description files)?
- The platform layer's behaviour beyond files, UDP and the clock (memory, threads, queues). Not written. They are in the conformance suite.

## 14. Tests that carry no tag

A Catch2 tag goes on a Catch2 test case. These tests are of another kind. The table names them, and the code does not point back at the requirement.

- QtTest functions, written `Class::function`. They are in ADL-TOR-040, 041, 042, 043, 046, 047, 066, 067, 068, 069, 072, 085, 091 and 092 (21 functions in `GeneratorTest` and `LoaderModelTest`).
- CTest tests that run a program: `tools.write_payloads`, `tools.write_payloads.unknown_scenario` and `tools.write_payloads.no_output_directory` (ADL-TOR-050).
- Pages, the conformance suite and the fuzz harnesses, which are named in the cell of ADL-TOR-063, 101, 114 and 125 beside Catch2 test cases or alone.
- ADL-TOR-050, 067, 069, 092 and 125 have no Catch2 test case at all, so no test case carries their tag. `python3 tools/ci/check_tor_tags.py --report` lists them.
