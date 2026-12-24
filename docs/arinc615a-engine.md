# ARINC 615A engine

`adl::arinc615a` (`libs/arinc615a`) is the data loader's side of ARINC 615A-3, together with the
[codec](arinc615a-codec.md). It does the TFTP transfer, the Information, Upload and Download operations of
section 5.4, the time-outs and retries of Attachment 4, and FIND (Attachment 3). `adl::arinc615a_runner`
(`libs/arinc615a_runner`) is the thin layer that drives it on `adl::platform`. This page describes the design
of the engine. It also says what is not clear in the standard, what the project selected, what the tests check,
and what they do not check.

[The coverage page](arinc615a-coverage.md) maps the standard onto the engine, section by section.
Section numbers are those of 615A-3. 615A-3 is not in the repository ([docs/specs](specs/README.md)).

The engine is the loader's half of the protocol. It is for a ground tool or for embedding. The Qt application,
[the application](app.md), is a window on this engine.

The target's half is a different library, [`adl::arinc615a_target`](arinc615a-target.md). The repository also has
two targets for tests and demonstrations. They are the simulated target of `tests/engine` and the mock target
application ([the mock target](mock-target.md)).

## Shape

| Header | What it holds |
| --- | --- |
| `time.hpp`, `endpoint.hpp` | `Instant`, `Duration`, `Endpoint`: the engine's own small types for time and addresses, with the same representation as the platform's. Because of these types, the engine includes nothing of the platform |
| `tftp_transfer.hpp` | `TftpTransfer`: one file transfer, in the two roles and the two directions, as a state machine |
| `checksum.hpp` | `ChecksumVerifier`: checks the `checksum_<n>` option as the bytes arrive |
| `file_io.hpp` | `FileSource` and `FileSink` (where the files of an upload come from and where the files of a download go) and `IoResult` |
| `data_loader.hpp` | `DataLoader`: an operation against one target. Also `Operation`, `OperationListener`, `Outcome`, `LoaderConfig` |
| `command.hpp` | `Command`: send these bytes, close that socket. It is what the loader asks of whatever drives it |
| `fault_hook.hpp` | `FaultHook`: the one place where a fault enters the loader. A test can use it, or a supplier who wants to see how a target reacts to a loader that does something incorrect on purpose |
| `find_client.hpp` | `FindClient`: the broadcast request and the window of 3 seconds |
| `limits.hpp` | Adds the figures of Attachment 4 and Attachment 3: `tftp_timeout` 2 s, `tftp_retries` 1, `dlp_timeout` 13 s, `dlp_retries` 1, `tftp_dally` 2.5 s, `find_window` 3 s |
| `runner.hpp` (runner library) | `Runner`: sockets, the wait, the clock, `RunController` |
| `directory_files.hpp` (runner library) | `DirectoryFileSource` and `DirectoryFileSink` on a directory of the platform's files |

A second TFTP implementation, `adl::arinc615a_mini` (`libs/arinc615a_mini`), is not part of the engine. It is
separate code from the engine. It is the TFTP of the simulated target of the tests
and of the mock target application. It uses the codec and the figures in `limits.hpp`. Because of this, the tests
do not check the 2 s time-out, the retry count and the default block size independently.

### Sans-I/O

The core holds no thread, socket, clock or file system. The caller tells a state machine the time and the bytes
that arrived. The state machine answers with the bytes to send and the time when it wants the next call:

```cpp
loader.on_control_datagram(now, from, bytes);          // the target sent a request
loader.on_transfer_datagram(now, slot, from, bytes);   // a datagram for one transfer's socket
loader.on_timer(now);                                  // time passed
for (const Command& c : loader.take_commands()) { ... } // send, send from the control port, close a socket
const Instant wake = loader.next_wake();               // when to call on_timer next, or `never`
```

A transfer is one **slot**, and a slot is one socket. The runner opens the socket at the first send of the
transfer. The runner closes it on a `release_slot` command.

The commands of a call are valid until the next call. `take_commands()` gives them one time.

A driver can contain them out again after a step that did not call the loader. An example is a poll of its
controller. Then the driver repeats a `release_slot`. That `release_slot` can arrive after the slot goes to a new
transfer. It then closes the socket of the new transfer.

The loader is the TFTP client for the initialization file and for the list that it writes. The loader is the TFTP
server for everything that the target starts, on its control port (59, or the port that the `port` option names).
Because of this, some slots are open at the same time. `Runner` waits on all of them from one thread with
`Network::wait_readable`.

The runner is sufficiently small to read at one time (`libs/arinc615a_runner/src/runner.cpp`). This is by
design. Anything that can send a UDP datagram and tell the time can drive the engine. This includes an RTOS
port (the FreeRTOS and Zephyr ports are experimental). A test can also drive the engine with no network at
all ([Testing](#what-has-been-checked-and-what-has-not)).

### Memory, buffers and lifetimes

- **No allocation, no exceptions, no RTTI, no `iostream`.** The one exception to "allocates nothing" is the
  calculation of a checksum. `adl::arinc665::IntegrityChecker::check_value()` returns the value in a
  `std::vector`. Because of this, a file that has a checksum costs one small allocation when the file ends. The
  runner library (`adl::arinc615a_runner`) is host code. It uses `std::vector` and `std::string`.
- **The caller gives the loader a workspace** (`DataLoader::workspace_bytes(config)`). The workspace is about
  270 KB with the defaults. Most of it is the protocol file buffers of 32 KB: one for each of the 6 slots and one
  for the outgoing list. For each slot, the workspace holds a datagram buffer and a protocol file buffer. It also
  holds a buffer for the outgoing list that the loader encodes. It holds a pool for the names for a download.

  The `DataLoader` object itself holds the slots, the expected files and the commands. The size was about 16 KB on
  MSVC when the author wrote this page. Nobody measured it again after that. Keep the object off a small stack. The
  loader refuses a protocol file that is larger than `max_protocol_file_bytes`, with error 3.
- **A decoded packet or file holds a view of the bytes that it decoded.** Because of this, the loader owns each
  buffer that it holds a view into. The protocol file that the loader receives stays in the slot's buffer until
  the loader decodes it, shows it to the listener and handles it. The data that the loader gives to the listener
  (a status file, a list, a file name) is valid **during the call only**. A listener that wants to keep the data
  copies it.
- **`Command::bytes` points into a slot's datagram buffer** and is valid until the next call. The runner runs
  the commands after each call, in order, before it makes a different call.
- **The work has bounds.** The maximums are:
  - 8 slots (6 by default)
  - 256 files for a download
  - 128 files selected in an operator defined download
  - 64 targets in a FIND
  - 64 commands for each call

  If a request is more than a bound, the code refuses it with an error code. The quantity of data does not increase.

## One transfer: `TftpTransfer`

A transfer starts in one of 4 ways. `start_read` and `start_write` start a transfer when the transfer sends a
request. `accept_read` and `accept_write` start a transfer when a peer's request arrives. These rules apply to a
transfer:

- **Lock-step blocks.** The block numbers start at 1. The acknowledgment of a write request is block 0.
  **After 65535 comes 1**, not 0 (5.3.2.3.9). A test of the wrap uses 65 541 blocks of 8 bytes each way.
- **A time-out of 2 seconds and 1 retry for each exchange.** After 2 attempts in all, the transfer fails
  (Attachment 4, 4-3). When a receiver waits for a block, it sends its last ACK again. A sender
  sends its last block again. A client sends its request again. A peer's `timeout` option sets the interval.
- **The Sorcerer's Apprentice fix.** A sender does not send a block again because it saw a duplicate ACK
  (4-3.3). It sends the block again only when its time-out ends. A test duplicates each datagram on the link
  and counts the blocks that the sender sent. The sender sent each block one time.
- **The options of 5.3.2.3.8:** `blksize`, `tsize`, `timeout`, `port` and `checksum_<n>`. The loader's own
  requests request `blksize`. The server decreases the value and does not increase it. A read requests `tsize`
  with
  0. A write gives the size of the file in `tsize`. The OACK does not include an option that the transfer does
  not know. A transfer does not fail for an option that the peer did not accept (5.3.2.2). If the peer did not accept
  `blksize`, the block size is 512.
- **A `tsize` that does not agree fails the transfer** (5.3.2.3.8.2). If the length of a file that the transfer
  receives is not the size that the peer announced, the result is `size_mismatch`. The transfer sends an error
  packet back.
- **The checksum does not fail a transfer** (5.3.2.3.8.5). If the transfer can calculate the algorithm, it acknowledges
  the `checksum_<n>` option of a write request. The transfer calculates the value as the blocks arrive
  (`ChecksumVerifier`). It reports the verdict (`matched`, `mismatched`, `not_given`, `unsupported`) with the file. A
  `checksum_<n>` option with an `<n>` that is not 1 to 5 names an algorithm that the library does not know. The
  transfer treats it as an unknown option, does not put it in the OACK and does not fail. It keeps the number
  (`TransferOptions::unsupported_checksum`) and the file's verdict is `unsupported`. The engine then causes the notice
  `checksum_unsupported` with the number as its value, so that the operator is told the file was not checked. The
  transfer handles a file that did not agree in the same way as a file that did agree. The engine counts the files
  that did not agree (`Outcome::checksum_mismatches`) and continues to end with `completed`. What the programs make of
  the count is not the engine's business: `run_operation` (`libs/loader_core`) gives a download that completed with
  each file and a count above 0 the reason `checksum_mismatch`, and `adl_load` ends with exit code 1 ([the
  reasons](load-command.md#reasons-and-exit-codes)).
- **WAIT** (5.3.2.3.4): An answer `WAIT:x` to a *request* ends the transfer with `wait_requested` and `x`. The
  same text during a transfer is an ordinary error. 5.3.2.3.5 says the same ("only when a connection request is
  received").
- **ABORT** (5.3.2.3.6): `ABORT:XXXX` from the peer ends the transfer with the status code. `abort()` sends an
  `ABORT:XXXX` to the peer, if the transfer knows who the peer is.
- **A repeated request.** If the first answer to a client was lost and the client sends the request again, the transfer sends
  the first answer again. It does not start a second transfer. If a block arrives again, the transfer
  acknowledges it again and writes it one time.
- **The dally.** After the last ACK of a file that it received, a receiver stays for the **dally** (2.5 seconds).
  The standard calls the dally "optional" in 5.4.3.1. During the dally, the receiver answers a repeat of the last
  block. The sender sends that repeat 2 seconds after the first time, so the dally is longer than that. After the
  dally, the loader releases the transfer. It releases one sooner when each transfer is taken and a new one is
  necessary.
- **Datagrams that are not for it.** The transfer ignores a datagram from a different host. It ignores a
  datagram from a different port than the port that the peer uses. It ignores a datagram with bytes that do not
  decode. For the transfer, these bytes are lost, because a damaged UDP datagram is lost. A block longer than
  the block size is an illegal operation (error 4).

## An operation: `DataLoader`

### Information (5.4.2, 6.3.1)

The loader reads `<THW_ID_POS>.LCI`. If the target accepts, the target writes `<THW_ID_POS>.LCL` (the list). If
the operation is slow, the target also writes `.LCS` status files.

The operation is complete when the list has arrived and the target sent no status file. The operation is also
complete when the list has arrived and the target sent a status file that says 0x0003. The first case is the fast case of 6.3.1. Its text is "the operation will be completed at the end of
transmission of the .LCL file".

### Upload, short load and full load (5.4.3, 6.3.2)

The loader reads `.LUI`. The target writes a `.LUS` status file that says "accepted, not yet started" (0x0001).
Only after this, the loader writes `.LUR`, the list of loads (6.2.7.3). From then, the loader is a TFTP server
"without any hypothesis in the sequence of the target hardware request files" (6.3.2). It serves header files and
data files through the `FileSource`, some at a time. Status files continue to arrive during this time.

Short load and full load use the same protocol (5.4.3.2). The difference is that the target requests fewer or
more files. The loader does the same for the two. The operation is complete at the status 0x0003.

The engine does not read the header file. The header file holds the names of the data files, and the target
requests the data files by name. Because of this, the loader asks the `FileSource` for each name when the
request comes. If a file is not available at this time, the loader answers with `WAIT:x` ([File_Not_Available],
6.2.8).

A load can
have two files of one name (section 3.2.4 of 665, the two disks of an ARINC 615 part). The loader tells them
apart by the 16-bit CRC that the target puts in the `checksum_2` option of the request. The `FileSource` receives
this CRC.

### Download (5.4.4, 6.3.3, 6.3.4)

*Media defined*: The loader reads `.LND`. At the status 0x0001, the loader writes `.LNR` (the files to fetch).
The target writes the files and the status files.

*Operator defined*: The loader reads `.LNO`. The target writes `.LNL` (the files that it can give). The listener
selects in `on_download_list`, with 3 options: it fills a `FileSelection`, or it defers the selection and calls
`DataLoader::provide_selection` subsequently, or it cancels. A cancel aborts the operation. The loader writes `.LNA`.
The target writes the files.

The loader accepts only the files that the operation requested. It accepts each file by name and one time. It
refuses a write request for any other file with error 2, so a target cannot select a path. The `FileSink` can
also defend itself, and `DirectoryFileSink` does this with `is_safe_file_name`. `is_safe_file_name` accepts only
the portable, platform independent names of `adl::arinc665::is_portable_file_name`, and not a name that ends in
the sink's own `.part` suffix. Because of this, a colon, a device name or a trailing dot cannot go to the file
system on a host.

Each file goes to the `FileSink` as it arrives. The loader makes the file permanent only when the file is complete
(`finish`). If not, the loader discards it (`discard`).

`is_valid_thw_id_pos` checks `<THW_ID_POS>`. A valid value has 1 to 240 characters. None of the characters is a
control character, a slash or a backslash. `DataLoader::start` refuses any other value with `invalid_value`.

The library exports the function. A caller can make something from the id first (the application's download
directory). The exported function lets the caller use the loader's own rule, not its own copy.

### The data load protocol time-out (Attachment 4, 4-4.1)

The target has **13 seconds** between the end of one of the listed transfers and the start of the next. The table
lists `.LCI→.LCS`, `.LCS→.LCS`, `.LUI→.LUS`, `.LUS→.LUS`, `.LNI→.LNS` and `.LNS→.LNS`. These points show how the
engine resolves what is not clear in the standard:

- **`.LNI` is not a file of the standard.** The standard's own list of protocol files (Table 6.4-1) has `.LND` and `.LNO` and no
  `.LNI`. Those two files are the initialization files of the download. The engine applies the time-out to the
  two files, with the start of `.LNS` as the event that ends the time-out. In the operator defined mode, the
  target's next transfer can also be `.LNL`.
- **`.LCI→.LCL`.** 6.3.1 says that the target can send no status file if "the `.LCI`-`.LCL` sequence is
  initiated before expiration of the DLP-TO". After `.LCI`, the loader accepts a status file or the list.
- **After the loader's own list** (`.LUR`, `.LNR`, `.LNA`) **and after the target's list** (`.LCL`, `.LNL`), the
  table says nothing. The engine applies the same 13 seconds from the end of that transfer. The standard
  also says that the target must send status files "within the maximum delay". It must send them "as soon as the
  list transfer step phase begins".
- **The time-out does not run while the loader transfers a status file, the loader's own list or the target's
  `.LNL`.** The target's `.LCL` suspends the time-out only when no status file has arrived at this time. The TFTP
  time-out covers that transfer. The transfer of a data file does *not* suspend the time-out (5.4.5.1 says status
  files are the heartbeat).

  A target that uses more than 13 seconds for one file must do one of two things. It sends status files
  in parallel (6.3.2: "status file exchanges are relative to the whole transfer step"). Or it announces the
  delay with the exception timer.
- **The exception timer** (6.3.1) is a field of the status file. Only status 2 and 4 use the field. The
  loader waits `max(13 s, timer)` for the next status file. If none comes, the operation ends with
  `exception_timer_expired`.
- **A time-out is fatal**, with no retry (4-4.1). The operation ends with `dlp_timed_out`. The loader ends
  everything that is open with `ABORT:1004`.

### Retries (Attachment 4, 4-4.2)

The **DLP retry number** is 1 for each file. It applies to the loader's own requests (`.LCI`, `.LUI`, `.LND`, `.LNO`,
`.LUR`, `.LNR`, `.LNA`). A transfer can fail by a time-out, an error from the peer or an OACK that broke the rules. In
that case, the loader makes the transfer again, one time. The second failure ends the operation with `transfer_failed`.
The retry does not apply to a local file error, to an ABORT or to WAIT.

WAIT is not an error. After `x` seconds, the loader makes the request again, and this does not use the retry. The
standard sets no limit. The loader stops after `max_waits` (10 by default). Because of this, a target cannot hold the
loader for ever.

If a target answers the loader's request with error 8 ("option refused"), the loader asks again without
options. This also does not use the retry (5.3.2.2 recommends that a transfer does not fail for an option that
is not implemented).

The loader does not retry what the target starts: "it is up to the client to activate the iterations"
(Attachment 4). A newer request from the target for the status file, a list or the same file replaces an older
request that continues to be open. The target no longer waits for the older request. The loader sends nothing
to the old request.

### Status files (5.4.5.1, 6.4)

- **The counter** starts at 0, goes up by one with each status file and wraps from 0xFFFF to 0 (6.4.3).
  "Initial value is 0x0000" and "incremented before sending" can mean that the first file has a 0 or a 1. The
  loader uses the two as the first file. A larger number is a gap.

  A counter equal to the last counter is a **repeat**. In a repeat, the target did not see the loader's last ACK
  and sent the file again. A counter that is behind the last counter by less than 32768 is **out of order**. The
  loader does not show a repeat or an out of order file to the operator again. If a counter increases by more
  than one, status files were **lost**. The loader says how many (`Notice::status_counter_gap`).
- **The status code** decides when the operation ends. Status 0x0003 completes the operation, but only after the
  transfers for the list or the files that continue to be open have ended. Status 0x1003 is an abort by the target
  (5.4.5.2). Status 0x1004 and 0x1005 confirm an abort of the loader. If the loader did not abort and a target reports
  0x1004 or 0x1005, the operation ends with that outcome. All other status codes are "in progress". A status that says an
  operation completes before the loader sent its list is a protocol error.
- **A file with an invalid structure is fatal** (6.3.1 and the other charts say: "any invalid structure is
  considered a fatal error"). It ends the operation with `protocol_error`. The loader aborts everything that is
  open.
- A status file can list loads or files. Some of them can have the status 0x1007, which means that they failed.
  The number of failed items is in `Outcome::items_failed`. The operation's own outcome is the status of all
  of it.

### Interruptions (5.4.5.2, 6.2.17, 6.3.5)

- **The operator's abort** (`DataLoader::abort`, with 0x1005, or 0x1004 for the protocol's own abort): The
  loader ends each open transfer with `ABORT:XXXX`. If no ABORT went to the target on a different transfer, the
  loader answers the target's next request for a status file with `ABORT:XXXX` too. An ABORT on a different
  transfer also tells the target.

  The status file after that is the target's confirmation (it echoes the code). It ends the operation with
  `Outcome::abort_confirmed` set. If no confirmation comes in 13 seconds, the operation ends without
  confirmation. Until then, the loader answers a request for anything but a status file with `ABORT:XXXX`. If the
  operator aborts before the target accepts the operation, there is nothing to confirm, and the operation ends
  immediately.
- **The target's abort** is a status file that says 0x1003. The operation ends after the loader acknowledges the
  file. That is the acknowledgment that 6.3.5 requests. The loader ends everything else that is open with
  `ABORT:1003`.
- **A protocol version that is not `A4`** (6.4): The loader does not read the file. The loader answers the first
  status file request with `ABORT:1004`. The operation ends with `unsupported_protocol_version`.

### What a refused request gets

The loader sends the replies to a target's request that it does not accept **from the control port**, not from a
socket of their own. Because of this, a target that waits for the answer from the port that it wrote to sees the
answer.

| Request | Answer |
| --- | --- |
| before the operation is accepted | error 4, illegal operation |
| a protocol file that is not this operation's, a file that nobody requested, a read when the loader uploads nothing | error 2, access violation |
| the list or a file received | error 6, file is there |
| a file of a media defined download before the loader sends the list | error 4, illegal operation |
| no sink is configured, or the sink refuses to open the file | error 2, access violation (error 3 when the sink has no space) |
| no slot is free | error 3, "disk full or allocation exceeded", as 5.3.2.3.3 recommends for the loader |
| the file is not there | error 1. For a file that is there subsequently: `WAIT:x` |
| an abort is in progress (anything but a status file) | `ABORT:XXXX` |
| from a different host than the target | nothing |

## FIND (Attachment 3)

`FindClient` builds the request (`0x0001 0x00 0x10`) and opens a window of 3 seconds. `Runner::find` sends the
request from a socket that is bound to port 1001. It sends the request to the limited broadcast address, or to
each address of a list. AFDX must have the list (Appendix E). `Runner::find` gives the answers back to the
engine.

The engine ignores these items (3-2: no errors in FIND):

- a packet that does not decode as an answer
- an answer with no hardware identifier
- a repeat of an answer that it registered
- an answer after the window

A concentrator can answer for some units. Because of this, only an equal answer from the same host is a
repeat. There is no retry. The standard has one request. The engine accepts answers from all ports. It sends the
request to port 1001, but the standard does not say that a target must answer from that port.

## The runner

`Runner::run` opens the control port and starts the operation. Then it repeats these steps. It waits on the
control socket and each open slot until the next wake-up. It reads what arrived, gives the data to the loader,
runs the commands, and calls `on_timer`.

`Runner::run` ends when the loader is `idle()`. In this state, the loader has an outcome and no transfer is open.
This includes a receiver that stays for the dally.

The runner polls a `RunController` between waits (at intervals of 100 ms by default) for an operator's abort or a deferred
selection. The runner treats a datagram that it cannot send as lost.

## The fault hook

`LoaderServices::faults` is a pointer to a `FaultHook` (`fault_hook.hpp`). It is null unless the caller sets one. With
no hook, the loader does what it did before there were hooks. With one, the loader calls the hook at the start of each call
into the loader (`begin_call`). It also calls the hook for each datagram that arrives (`on_arrival`, observation only)
and for each command that the loader makes (`on_command`).

In `on_command`, the hook writes into the loader's list what the loader must do. That can be nothing (the loader
drops the datagram). It can be the command, or a changed command. It can be some commands (a datagram sent two
times). Subsequently, from `on_timer`, it can be a command that the hook kept. The hook can also request the
loader's own abort at a selected moment (`take_abort`).

The loader cannot tell that the hook caused a fault. To the loader, a datagram that the hook dropped or damaged is one
that the network dropped or damaged. Its time-outs and retries work in the same way as they do for a network fault.
`next_wake()` includes the hook's own wake time, so that a delayed datagram goes out when it is due, whatever drives the
loader. The engine continues to allocate nothing and throws nothing. The hook is `noexcept`, and the hook owns what it
holds.

The hook is an interface. `adl::loader_scenario` (`libs/loader_scenario`) is the implementation that the
repository uses. It runs a scenario file. The [file reference](file-reference.md) describes the file and what
each fault does. A hook acts on the loader's side of a session only. It cannot change what the target sends to
the loader.

## Things chosen where the standard is silent

1. **The loader's block size**: The loader requests 1024 and agrees to a maximum of 4096. It uses the block
   size that the target answers, down to 8. The standard asks only for the option and its fragmentation.
   5.3.2.3.8.1 says: the loader "should implement the block size option". `LoaderConfig` has the two values.
2. **Port 59** is the loader's control port unless the configuration tells it differently. It is also the target's port
   unless the configuration tells it differently. The loader sends the `port` option when the target has no
   other information about where the loader is. This is the case in two conditions. In the first, the loader's port is not 59.
   In the second, the target's port is not 59. In the second case, the option contains the loader's port, and this
   includes 59.

   The standard puts each target on 59. For a target elsewhere, the standard does not say where the target writes.
   Such a target is a test target, or a target that shares a machine. The loader has only the option to tell that
   target where to write. If the loader and the target are the two on 59, the loader sends nothing.

   If a target does not put
   the option in its OACK, the target refused the option. 5.3.2.3.8.6 says about this that "the load operation
   may fail". The operation continues, and the loader reports `Notice::port_option_ignored`. If the target then
   writes to a place other than the loader, the loader does not hear it. The 13 second time-out then ends the
   operation.
3. **Strays**: The engine ignores a datagram from a different port of the right host. RFC 1350 says to answer it
   with error 5. The engine does not do this. Because of this, the engine does not speak to a host that is not
   its peer in the transfer.
4. **The loader writes the list after status 0001, not before** (6.2.7.3 says so for `.LUR`). The loader does the
   same for `.LNR`, because its chart (6.3.3) shows the same wait. For `.LNA` it is the operator's selection.
5. **A WRQ for a file that the target has** gets error 6. A target that did not see the loader's last ACK repeats
   the last block, not the full request. The dally answers the repeated block.
6. **Completion** waits until each transfer for the list or a file has ended. Section 6.3 says that status
   0x0003 is "the last file sent". The list and the files are separate transfers, and they can overlap.
7. **What the engine does not do**: The engine does not read a header file. It does not know which files belong to a
   load. The `FileSource` does know. It does not make the `DNLD_DATA_<THW_ID_POS>_<number>` directory of 5.4.4.3.
   That is the job of the application, with the sink. It does not run FIND before each operation. The application can
   do that. It does not show the display texts of Table 6.4.10-1. It does not do the target's side, which is [another
   library](arinc615a-target.md).

## What has been checked, and what has not

`tests/engine` (the `adl_engine_tests` program, [testing](testing.md)) tests these things:

- The transfer on its own. In one test, 2 transfers run through a link in memory, with a seed for loss, duplication
  and reordering. In a different test, 1 transfer runs at a time, and the test writes out each datagram.
- The loader with hand-written datagrams. The tests check what the loader sends and when, to the nanosecond, at
  the figures of Attachment 4.
- Full operations through the runner on the fake platform against a **simulated target**
  (`tests/engine/sim_target.cpp`). The simulated target has its own TFTP endpoint (`adl::arinc615a_mini`,
  `libs/arinc615a_mini/src/mini_tftp.cpp`) that shares no code with the engine.

A full load of a media set that `adl::arinc665::build_media_set` built goes to the target. Files come back in a
media defined download and in an operator defined download. These tests also run through a network that loses,
repeats and reorders datagrams. In them, the target asks to wait, goes silent, aborts, announces an exception
timer, loses and repeats status files, or sends an incorrect checksum. In one test, the operator aborts. Each
history is deterministic from a seed.

The engine also runs against the target library:

- `tests/target` runs the two on the fake platform.
- `tests/loopback/target_command_test.cpp` runs `adl_load` against `adl_target` through loopback sockets.
- CI runs `adl_load` against the target examples on the Zephyr and FreeRTOS simulators.

The project also ran the engine by hand against [one other
implementation](status.md#checked-against-another-implementation). `adl_load` did FIND, Information, Upload and the two
types of Download with its example target.

**Not checked:**

- The engine against real equipment. The run against the other implementation did not exercise time-outs, WAIT or
  abort.
- The engine on a real network or against a device. `loopback.integration` (`tests/loopback`) runs full operations
  through the runner and the real host's sockets on 127.0.0.1. It runs them against the engine of the mock target,
  and the TFTP of that engine is `adl::arinc615a_mini` (the same reading of the standard). Because of this, it
  checks the sockets and the runner and does not check the selections. The conformance suite of `adl::platform`
  covers the sockets on their own.
- The 615A tests with `-fno-exceptions -fno-rtti`. The `Zephyr (QEMU, SDK toolchain)` job builds the engine in
  that way (see [testing](testing.md#known-gaps)).
- The selections above that the page marks as the project's own. Selections 1 to 3 and the applications of the
  DLP-TO to `.LNO`, `.LCL` and `.LNL` are the first to confirm against a real device.
