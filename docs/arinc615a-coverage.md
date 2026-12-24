# ARINC 615A-3 coverage

This page reviews `docs/specs/615A-3.pdf` (not in the repository) against `adl::arinc615a` and `adl::arinc615a_runner`.
`adl::arinc615a` has the [codec](arinc615a-codec.md) and the [engine](arinc615a-engine.md). The page shows what each
section requests, where the code does it, and which tests hold it down. It is also the list of places where the standard
is unclear. An interoperability test against a real loader or target matters most in those places.

The page has the form of [the 665 page](arinc665-coverage.md). The section numbers are the section numbers of the 615A-3 edition in `docs/specs/`.

The table covers the **data loader's** half of the protocol. A target's half answers `.LCI` and writes status files.
It is a separate library, `adl::arinc615a_target` ([the ARINC 615A target](arinc615a-target.md)).
[The target's side](#the-targets-side) lists its tests.

## In short

- The code includes everything that the standard asks of a data loader in sections 5.3 to 6.4 and Attachments 2 to 4, with
  two exceptions. The first is the download directory of 5.4.4.3, which the application makes. The second is the display
  texts of Table 6.4.10-1. The code includes:
  - the TFTP of 5.3.2 with its options, WAIT and ABORT
  - FIND
  - the Information, Upload (short and full load) and Download (media defined and operator defined) operations with the
    status files
  - the time-outs and retries of Attachment 4
  - the abort paths of 5.4.5.2
  - the protocol files of 6.4
- The code is **sans-I/O**. The state machines hold no socket, thread, clock or file system. They work on bytes,
  allocate nothing (but not for the value of a checksum), throw nothing and do not use RTTI. Because of this, they can
  run on an RTOS, and a test can run them without a network. The runner is the only code that calls `adl::platform`.
- In the tests, a full load of a media set built with `adl::arinc665::build_media_set` goes to a simulated target. Files
  come back in the two download modes. The tests do this through a clean network and through a network that loses, repeats and
  reorders datagrams. They use deterministic seeds. Many of the tests deliberately break the protocol. They use a target
  that:
  - waits
  - goes silent
  - aborts
  - loses or repeats status files
  - sends an incorrect checksum
  - announces an exception timer
  - refuses options
  - speaks a different protocol version
  - writes a file that was not requested
- The project ran the code against [one other implementation](#checked-against-another-implementation) of the standard,
  in the two directions.
- **Nobody checked the code with real equipment** (see [Not yet verified](#not-yet-verified)).
- The simulated target's TFTP (`adl::arinc615a_mini`) is a second implementation. The project wrote it independently of the engine's TFTP. But it uses the codec and the figures in `limits.hpp`. These are the time-outs, the retry
  count and the default block size. So the tests do not check those figures independently. The two are the project's
  reading of the standard.
- Not built: hardware (sections 1 to 4, Attachments 1 and 5).

## Section by section

| Section | What the standard asks | Where | Tests |
| --- | --- | --- | --- |
| 5.1, 5.2 | Introduction and scope: the data loader and the target, on Ethernet or AFDX | the library is the loader. The transport is UDP/IPv4 through `adl::platform` | n/a |
| 5.3.1 | Layers: application, load protocol (DLP and THP), TFTP, UDP, IP | `DataLoader` is the DLP layer, `TftpTransfer` is the TFTP layer, and `Runner` and `adl::platform` are the others. The DLA is the `OperationListener` and the caller | `data_loader_test`, `operations_test` |
| 5.3.2, 5.3.2.1 | All exchanges but FIND are TFTP file transfers (RFCs 1123, 1350, 2347 to 2349, 1785) | `TftpTransfer`, `tftp.hpp` | `tftp_transfer_test`, `tftp_test`, `tftp_options_test` |
| 5.3.2.2 | A transfer can use options, and it does not fail for an option that is not implemented. Octet mode only. No UDP data after the last option | if an option is not in an OACK, the code uses the default for it. If a target refuses a request with error 8, the loader repeats it without options. The codec writes and reads octet mode only, and it refuses bytes after the options | `tftp_transfer_test` ("the block size we ask for", "an OACK that breaks the rules"), `data_loader_test` ("a target that refuses options is asked again without them"), `tftp_test` |
| 5.3.2.3.1 | Error packets with code 0 contain 615A messages | `interpret_error` | `tftp_options_test` |
| 5.3.2.3.2 | Port 59 for all 615A TFTP | `tftp_control_port`, the loader's control port and the target's request port (`LoaderConfig::target`) | `data_loader_test` ("the port option") |
| 5.3.2.3.3 | Error codes 0 to 8. Code 3 when the loader has no resources for a new TFTP process | refusals use 1 (no such file), 2 (not permitted), 3 (no slot), 4 (illegal), 6 (is there), 8 (options). The loader reports a peer's code | `operations_test` ("every transfer is in use", "files that are not part of the operation"), `tftp_transfer_test` |
| 5.3.2.3.4 | WAIT: `WAIT:x`, x a maximum of 65535 s. The receiver aborts the transfer and starts a new one after x | `WaitMessage`. A transfer that gets this answer ends with `wait_requested`. The loader asks again after x and does not count it as a retry | `tftp_transfer_test` ("a WAIT answer"), `data_loader_test` ("a WAIT answer to the first request", "a target that keeps saying WAIT"), `tftp_options_test` (all 65 536 values) |
| 5.3.2.3.5 | WAIT only in answer to a connection request | a WAIT in the middle of a transfer is an ordinary error | `tftp_transfer_test` ("a WAIT in the middle") |
| 5.3.2.3.6, 5.3.2.3.7 | ABORT: `ABORT:XXXX`, four hexadecimal characters of the status code. It is the answer to a request. The DLP uses it on an abort request and on problems that the DLP detects | `AbortMessage`. The loader sends it as the answer to the target's status file request and to other requests, and on open transfers | `tftp_transfer_test` ("an ABORT from the peer", "our own abort"), `operations_test` ("an abort is answered"), `data_loader_test` (the abort tests) |
| 5.3.2.3.8, .8.1 | A device can implement options, and an unknown option is ignored. The standard recommends that the loader implements the block size option | `blksize`: requested (1024), decreased by the server, 8 to 65 464. The server answers a request's option in the OACK | `tftp_transfer_test` ("a file is read whatever its size and block size", "the largest block size works"), `tftp_options_test` |
| 5.3.2.3.8.2 | If the transfer size is given and does not agree, the transfer fails | `size_mismatch` for a received file. A write announces its size. A read answer contains the file's size | `tftp_transfer_test` ("a transfer size that is not what arrives fails the transfer", "a read request's size") |
| 5.3.2.3.8.3 | A transfer can use the timeout option | the code gets it from a peer's request (1 to 255 s) and uses it for its own retransmissions | `tftp_transfer_test` ("the timeout option the peer asks for") |
| 5.3.2.3.8.4 | "Part Number" option | **there is none**. The text of 5.3.2.3.8.4 repeats the Timeout paragraph. Nothing is implemented | n/a (see [below](#places-the-standard-is-unclear)) |
| 5.3.2.3.8.5 | `checksum_<n>` on a read request names one of two files that have the same name (the 16-bit CRC from the header). On a write request, it gives a check value of the file. The standard recommends that the loader verifies the file. The option must not fail the transfer. The loader handles the file the same in the two cases | Read: the code hands it to the `FileSource`. Write: the loader acknowledges the option if it can calculate the algorithm. It calculates the value while the blocks arrive, reports the verdict and keeps the file. The loader does not put an algorithm number that it does not know in the OACK. It tells the operator that it did not check the file | `tftp_transfer_test` ("a checksum is verified", "every algorithm", "a read request's 16-bit CRC"), `data_loader_test` ("two files of one name", "a wrong checksum is reported and the file is kept") |
| 5.3.2.3.8.6 | The `port` option, on an operation's initialization request only, moves the loader's control port for the operation. The target's port stays 59. A refusal can fail the operation | the loader sends it with the initialization request when its own port is not 59 and when the target's port is not 59. The option then names the loader's port, 59 included. If the target does not accept the option, the result is a notice. The time-out ends the operation if the target writes elsewhere | `data_loader_test` ("the port option moves", "the default control port", "a target that ignores the port option", "a target that is not on port 59 is told where the loader is"), `operations_test` ("the first thing sent", "the loader's port is sent whenever the target could not otherwise know it") |
| 5.3.2.3.9 | Block numbers have 16 bits. The first is 1. A WRQ is acknowledged with 0. After 65535 comes 1 | `next_block`, used by the two directions | `tftp_transfer_test` ("block numbers go 65535 and then 1", written across too), `tftp_test` |
| 5.3.3, Attachment 3 | FIND: one broadcast request on port 1001, 3 s window, answers registered, invalid ones ignored | `FindClient`, `Runner::find` | `find_client_test`, `find_test` (codec) |
| 5.3.4 | `THW_ID_POS`: the identifier, an underscore and 0 to 8 characters | the loader gets it from its configuration (`thw_id_pos`) and uses it in the names of the protocol files. The code refuses a name with a path in it | `operations_test` ("a request that cannot be made") |
| 5.4.1 | Operations are independent and serial. For a target, one completes before the next one starts. All operations can be aborted | one operation for each `DataLoader`, and `abort()` | `operations_test`, `data_loader_test` (the abort tests) |
| 5.4.1 | A target that does not support an operation answers its initialization with 0x1002 | `OutcomeCode::not_supported`. 0x1000 is `denied` | `data_loader_test` ("a target that denies or does not support an operation") |
| 5.4.2 | Information: `.LCI` read, `.LCL` and status files written by the target. Options can give an integrity check | `DataLoader` with `InformationOperation` | `data_loader_test` ("an Information operation ...", the two forms) |
| 5.4.3 | Upload: `.LUI` read, `.LUS` written, `.LUR` written by the loader after status 0x0001. Then the target reads the files. The loader checks nothing for it | `UploadOperation`, `FileSource` | `data_loader_test` ("a load of a media set is uploaded", "a large load", "a file that is not there yet", "a file the source will not give") |
| 5.4.3.1, 5.4.3.2 | Short load and full load are the same protocol: the target decides which files it requests | nothing to do for the two | `data_loader_test` ("a short load is the target asking for fewer files") |
| 5.4.4, 5.4.4.1 | Media defined download: `.LND` read, the list `.LNR` written by the loader, the target writes the files | `MediaDownloadOperation`, `FileSink`. The expected files are the files in the list | `data_loader_test` ("a media defined download", "a file nobody asked for is refused", "files missing at the end are reported") |
| 5.4.4, 5.4.4.2 | Operator defined download: `.LNO` read, `.LNL` written by the target, `.LNA` by the loader | `OperatorDownloadOperation`, `OperationListener::on_download_list`, `FileSelection`, `provide_selection` | `data_loader_test` ("an operator defined download ...", "whose choice is made later", "an operator who chooses nothing") |
| 5.4.4 | Checksum of downloaded data is for information and does not stop the export | as 5.3.2.3.8.5 | `data_loader_test` ("a wrong checksum is reported and the file is kept") |
| 5.4.4.3 | The download directory `DNLD_DATA_<THW_ID_POS>_<number>`, `DNLD_INFO_...` | **not in the engine**: it is the application's, with the sink. The application makes only `DNLD_DATA_...` (`DNLD_INFO_...` is not built). `DirectoryFileSink` writes to the directory that it gets | `directory_files_test` |
| 5.4.5.1 | Status messages are the heartbeat, the abort, and the close of an operation | `on_*_status` of the listener and the DLP time-out. 0x0003 completes | `data_loader_test` ("thirteen seconds without a status file", "an Information operation with status files") |
| 5.4.5.2 | Interruptions: the loader answers the target's status file write request with ABORT (codes 0x1004 or 0x1005). The target echoes the code in its status file. The target aborts with 0x1003 | `DataLoader::abort`, `abort_status`, and the target's 0x1003 | `data_loader_test` ("the operator's abort stops an upload", "an abort before the target has accepted", "an abort the target never confirms", "a target's own abort", "a download is aborted"), `operations_test` |
| 6.1, 6.2 | The messages between the DLA and the DLP, and the protocol files each uses | `OperationListener` callbacks and `DataLoader`'s inputs, one for each message. [TH_Information_Initialization] is `start`. [Information_Initialization_Response] is `on_initialization`. [TH_Information] is `on_configuration_list`. [Information_Status] is `on_configuration_status`. [Load_List] is the `UploadOperation`. [File_Not_Available] is `Notice::file_not_available`. [Upload_Information_Status] is `on_upload_status`. [Downloading_Media_Initialization] and [..._Operator_...] are the two download operations. [Downloading_File_Receipt] is `on_file_received`. [Downloading_Information_Status] is `on_download_status`. [Downloading_File_List_Receipt] and [File_Selection] are `on_download_list`. [Abort_Request] is `abort` | `data_loader_test` |
| 6.2.1.2 etc. | A WAIT in answer to the initialization read: the DLP retries after the wait | as 5.3.2.3.4 | `data_loader_test` |
| 6.2.7.3 | The `.LUR` write starts after the `.LUS` that says "accepted, not yet started" | `apply_status` sends the list at 0x0001. The simulated target refuses a list that comes before | `data_loader_test` (each upload). The simulated target of `tests/engine` refuses a list that comes before |
| 6.2.17 | On an abort request, the loader refuses the target's next status file request with ABORT. The target then writes a status file with 0x1004 or 0x1005 | as 5.4.5.2 | as 5.4.5.2 |
| 6.3.1 | Information chart: "any invalid structure is a fatal error". The target sends the status file a minimum of one time in the DLP time-out. WAIT lets the target reboot. The exception timer. With a fast `.LCL`, the target can send no status. In other cases, the last status file is 0x0003 | `DataLoader` | `data_loader_test` (the Information tests, the status and time-out tests), `operations_test` |
| 6.3.2 | Upload chart. The loader is a TFTP server "without any hypothesis in the sequence" of requests. The loader serves some reads at a time. A file that is not available means WAIT | a maximum of 8 slots. `FileSource::open` `not_available` gives `WAIT:x` | `data_loader_test` ("a file that is not there yet ..."), `operations_test` ("every transfer is in use") |
| 6.3.3 | Media defined chart: the status 0x0001 before `.LNR` | as 6.2.7.3 | `data_loader_test` |
| 6.3.4 | Operator defined chart | as 5.4.4.2 | `data_loader_test` |
| 6.3.5 | Interruption service | as 5.4.5.2 | as 5.4.5.2 |
| 6.4 | Protocol version `A4`: the loader adapts or aborts at the first status file request | `peek_protocol_version`, `unsupported_protocol_version` | `data_loader_test` ("a protocol version that is not A4"), `operations_test` |
| 6.4.1 to 6.4.9 | The twelve protocol files | the [codec](arinc615a-codec.md) | `protocol_files_test` ("a download request from another implementation is read, and written the same"), `arinc615a_golden_test`, `arinc615a_robustness_test` |
| 6.4.3 to 6.4.5, 6.4.7 | The status counter starts at 0, goes up by one and wraps. Its purpose is "to detect the duplication of status files or the loss" | `take_counter` does not show repeated and out-of-order files again, and it counts gaps | `operations_test` ("status files out of order", "the counter wraps"), `data_loader_test` ("a lost status file", "a status file that arrives twice") |
| 6.4.3 to 6.4.5, 6.4.7 | The exception timer: seconds of silence, only with status 2 and 4 | the window is `max(13 s, timer)`, with `exception_timer_expired` | `operations_test` ("an exception timer longer than thirteen seconds"), `data_loader_test` (the two exception tests) |
| 6.4.10 | The status code table | `StatusCode`, with each code's outcome in `apply_status` | `data_loader_test`, `operations_test` |
| Att. 2 | Load scenarios (configuration query, upload, disk defined and operator defined downloads) | the four operations | `data_loader_test` |
| Att. 3 | FIND packets and the 3 s window | the codec and `FindClient` | `find_client_test`, `find_test` (codec) |
| Att. 4, 4-3.1 | TFTP time-out 2 s | `tftp_timeout`, for each exchange | `tftp_transfer_test` ("a request nobody answers is sent twice and then fails after four seconds", "a receiver that waits"), `operations_test` ("the request is repeated after two seconds") |
| Att. 4, 4-3.2 | TFTP retry number 1: one more try of each exchange, the count starts again for each exchange | `tftp_retries`. The count restarts at each exchange | `tftp_transfer_test` ("lost ACKs are covered by the retry") |
| Att. 4, 4-3.3 | Sorcerer's Apprentice: do not send the current data packet again on a duplicate ACK | `on_ack` | `tftp_transfer_test` ("duplicated datagrams never make a sender resend a block", "a duplicate ACK is ignored by the sender") |
| Att. 4, 4-4.1 | DLP time-out 13 s between the listed transfers (`.LCI→.LCS`, `.LCS→.LCS`, `.LUI→.LUS`, `.LUS→.LUS`, `.LNI→.LNS`, `.LNS→.LNS`). It is fatal, with no retry. `.LCI→.LCL` is permitted | `DataLoader::arm_watchdog` and the suspension rules, with `.LNI` read as `.LND` and `.LNO` | `operations_test` (to the nanosecond), `data_loader_test` (the time-out tests) |
| Att. 4, 4-4.2 | DLP retry number 1, for each file, a full file transfer again, no cumulative count | `on_client_finished` | `operations_test` ("the request is repeated after two seconds and the transfer retried once"), `data_loader_test` ("a target that never answers the first request ...") |
| App. E | AFDX has no broadcast: FIND by unicast | `FindConfig::destinations` | `find_client_test` ("FIND to listed addresses") |
| App. F, G | File transfer and TFTP examples | the exchanges of F are the Upload. The figures of G contain no bytes (see below) | `data_loader_test` |

## The target's side

`adl::arinc615a_target` answers FIND and does the Information, Upload and Download operations. The tests of
`tests/target/target_test.cpp` run it against the data loader's engine on the fake platform.

| What the target does | Sections | Test cases |
| --- | --- | --- |
| Answers FIND | Att. 3 | "a target answers FIND with who it is" |
| Information | 5.4.2 | "an Information operation reports what the target holds" |
| Upload, with the checks of each load | 5.4.3 | "an upload leaves the load's files in the store and installs it", "an upload of two loads installs both", "a file that does not match the header file is not installed", "the equipment can refuse a load once it has seen the header file" |
| An installation that takes time, or fails | 5.4.3 | "an installation that takes a while is reported while it runs", "an installation that fails ends the operation with the reason" |
| The two types of download | 5.4.4 | "a media defined download gives the files asked for and says which it has not", "an operator defined download offers the files and sends the ones chosen" |
| Refuses an operation, or asks the loader to wait | 5.3.2.3.4, 5.4.1 | "the equipment can deny an operation, or say it does not do it", "a target with nowhere to put files does not support an upload or a download", "a target that is not ready asks the data loader to wait" |
| Abort from each end | 5.4.5.2 | "an operator's abort stops an upload and the target confirms it", "the equipment can give up an operation under way" |
| One operation after another | 5.4.1 | "one target serves one operation after another" |
| A link with faults | Att. 4 | "an upload goes on when the acknowledgement of the load list is lost", "a downloaded file that overtakes the acknowledgement of the list is accepted", "an upload gets through a link that loses, repeats and reorders datagrams" |

`tests/loopback/target_command_test.cpp` runs `adl_load` against `adl_target` through sockets on 127.0.0.1. CI also runs
`adl_load` against the target examples on the Zephyr and FreeRTOS simulators.

## Checked against another implementation

The project ran its programs by hand against Thomas Vogt's open-source ARINC 615A tool suite, in the two
directions. That suite is separate work and shares no code with this project.

- FIND, Information, Upload and the two types of Download passed, with `adl_load` against its example target.
- The same operations passed with the other loader against `adl_mock`.
- The other loader also passed against this project's [target](arinc615a-target.md), on Linux and on Zephyr in
  `native_sim`.
- Wireshark's ARINC 615A decoder read the captured traffic and found no malformed packet.

The run found faults in this project, and the project fixed them. It did not exercise WAIT, abort, refusal, lost
datagrams or time-outs, or Supplements 2 and 4 of ARINC 615A. [What has been checked](status.md#checked-against-another-implementation)
has the versions, the full list of results and the faults.

CI does not run that suite. It does run a test that holds the codec to bytes that the other loader sent
(`tests/unit/protocol_files_test.cpp`).

## Places the standard is unclear

The selections are the project's. The code isolates each selection, so that you can change it in one place. Each selection is a
reason to check against a real device. [The engine page](arinc615a-engine.md) says how the engine resolves each
selection. The codec has its own separate list of selections
([here](arinc615a-codec.md#places-the-standard-is-unclear)).

1. **Attachment 4 lists `.LNI`**, which is not a protocol file (Table 6.4-1 has `.LND` and `.LNO`). The code reads it as
   those two. The 13 seconds apply to `.LND→.LNS` and `.LNO→.LNS` (or `.LNO→.LNL` in the operator defined mode).
2. **The table of DLP time-outs does not include some transfers.** These are `.LCI→.LCL` (6.3.1 lets the loader do this), the loader's
   own `.LUR`, `.LNR` and `.LNA`, and the target's `.LCL` and `.LNL`. After each of them, the code applies the same 13
   seconds. The time-out does not run during three transfers: a status file, the loader's own list and the target's
   `.LNL`. It does not stop for the transfer of a data file. The target's `.LCL` suspends the time-out only before the
   first status file arrives.
3. **5.3.2.3.8.4 (Part Number) and the first paragraph of 5.3.2.3.8.5 repeat the Timeout paragraph**. So
   there is no Part Number option. The text that follows defines the Checksum option (also in
   [the codec's list](arinc615a-codec.md#places-the-standard-is-unclear)).
4. **What "Initial value is 0x0000" and "incremented before sending" mean for the first status file**: 0 or
   1. The code accepts the two. A larger number counts as lost files.
5. **When status 0x0003 is the last one** relative to the transfer of a list or a file. The standard calls it "the last file
   sent", but a transfer can be open. The loader waits for those transfers to end. An Information operation that
   completes with no list is a protocol error.
6. **What tells the target about an abort**: Section 6.2.17 has the loader answer the status file request with the abort.
   Section 6.3.5 has the loader abort *any other* transfer with the message also. The two tell the target. The status
   file after that is its confirmation.
7. **How many WAITs**: the standard sets no limit. The loader gives up after 10.
8. **Where an error to a refused request comes from**: the control port that received the request. RFC 1350 gives
   it a new transfer ID.
9. **A stray datagram** (a transfer ID that is not the peer's): the loader ignores it. RFC 1350 recommends an answer with error 5.
10. **The dally**: the standard says "optional" in 5.4.3.1, and its text speaks of two seconds. The loader stays for 2.5
    seconds after the last ACK of a received file. This is because the sender repeats the block after two seconds.
11. **The block size** that the loader requests (1024) and the maximum that it accepts (4096): the standard does not set it.
12. **The `port` option**: the standard says "should" be 49152 or more (the codec accepts all ports). The loader notes a
    target that does not acknowledge it, and does not fail the operation. The standard has each target on 59. If a
    target is not on 59, the loader sends the option also. The option names the loader's own port (59 included).
    Nothing else tells that target where to write.
13. **Appendix G is figures with no packet bytes**. The tests check the TFTP layouts and options against only the
    RFCs and the standard's WAIT and FIND examples.
14. **The text on the screen** of Table 6.4.10-1 is the application's. The engine reports codes.

## Not yet verified

- **Against real equipment.** The project built the simulated target from the same reading of the standard, with its own
  TFTP code. The [other implementation](#checked-against-another-implementation) agrees on the usual operations. It did
  not exercise time-outs, WAIT or abort. A real target is likeliest to be different in the selections above. The first
  to confirm are 1 and 2.
- **Through a real network.** The tests run the runner on the fake platform against the simulated target. They also run it
  on the real host's sockets in `loopback.integration` (`tests/loopback`). That test runs full operations on 127.0.0.1
  against the mock target's engine. The TFTP of that target is the same second implementation. So the test checks the
  sockets and the runner, not the selections above.

  No test runs an operation through a physical network or against a device. The conformance suite of `adl::platform` also
  covers the real platforms' sockets. macOS runs these tests only in its CI leg ([CI](ci.md)), not by hand.
- **The tests with `-fno-exceptions -fno-rtti`.** The `Zephyr (QEMU, SDK toolchain)` job compiles this library and
  the runner that way with the SDK's GCC and with warnings as errors. But its smoke program runs only the platform
  layer. The library sources also compile that way with g++ 15 on a desktop. The objects hold no reference to
  `typeinfo` or to a throw (checked one time by hand). No job runs the 615A tests without exceptions.
- **Timing on a real-time system.** The tests run the time-outs on a clock that moves only when the test moves it. Nobody has
  measured the behaviour of the time-outs on a desktop that can be late. The loader's 2 and 13 second figures are more
  than sufficient for such a desktop.
