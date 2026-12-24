# The mock target

`apps/mock_target` is the second Qt application. It is a mock ARINC 615A target that runs on
Windows, macOS and Linux through real UDP sockets. With it, you can demonstrate the dialogues of
the data loader end to end, without equipment. It is a mock for demonstrations, not a real
target, and it is not what the loader's tests run against (those use the simulated target of
`tests/engine`, which runs in memory on the fake platform).

The window shows what the target does. It answers FIND with the identity that the operator set.
It serves the initialization files and writes its status files. For an upload, it reads the
files of the load and stores them on disk.

For a download, it writes the files to the loader. The operator can also make it fail on
purpose. It can answer WAIT, refuse an operation, drop status files, send an incorrect
checksum, abort on its own, or go silent.

## What it does

| What | How |
| --- | --- |
| FIND | Listens on UDP port 1001 (configurable) and answers a FIND request with the configured identity: target hardware ID, type name, position, literal name and manufacturer code (`adl::arinc615a`'s FIND codec). |
| Initialization files | A TFTP server on port 59 (configurable) serves `<THW_ID_POS>.LCI`, `.LUI`, `.LND` and `.LNO` with an "accepted" status file and protocol version A4. It honors the loader's options (block size, and the `port` option that lets the loader use a control port of its own). With an injection it answers WAIT or refuses the operation with 0x1000 ("operation denied"), so the loader's error paths can be shown. The engine can also refuse with 0x1002 and serve an initialization file of an invalid structure (`Config::refusal`, `Config::garbage_init`). The window has no control for these two. |
| Information | Writes the configuration status files (`.LCS`), then the configuration list (`.LCL`, hardware with parts), then the last status 0x0003, on the DLP status cadence. |
| Upload | Reads the upload request (`.LUR`), then each load's header, data and support files from the loader, comparing each with the check value the header file records. Writes upload status files (`.LUS`) with per-load progress. Stores what it read to `<storage folder>/<load part number>/<file name>`. Ends 0x0003. If a file does not agree with its check value, the target writes a warning in the log and stores the file. The upload continues to end 0x0003. A real target must refuse such a load. The mock target does not. |
| Download | The two modes: for a media defined download it serves the files the loader's `.LNR` requests. For an operator defined one it writes the list of files it holds (`.LNL`) and serves only the ones the loader's `.LNA` selects. The target reads the files that it can serve **one time, when you press Start** (the session), from `<storage folder>/holds`. You make this folder. If you put a file there while the target runs, stop and start the target to serve it. With no storage folder, no `holds` folder or nothing in `holds` it holds one demonstration file, `DEMO.TXT`. Download status files (`.LNS`) contain the progress. It ends 0x0003. |
| Aborts | When the loader sends ABORT, the mock target stops its transfers. It ends the operation with a last status file that contains the loader's code. Because of this file, the loader reports the abort as confirmed. A status file can hold only the three codes of an abort (0x1003, 0x1004 and 0x1005). An ABORT with a different code (the standard gives a data loader none, and `adl_load` does not send one) is answered with 0x1004, aborted by the data loader, and the operation ends all the same. The target is then ready for the next request. |
| When the loader does not answer | Each file that the target writes to the loader has the time-out and the retry of Attachment 4. These are two seconds, one more try of each exchange, and the full file again, which is eight seconds in all. If a status file does not arrive in that time, the operation ends. The log says `the loader does not answer: ends the operation`, and `operation_ended` has the status 0x1003 (`aborted_by_target`). The target is then ready for the next request. After "accepted", an Upload or a media defined Download waits for the list of the loader. If the loader acknowledges each status file but does not send the list, the operation stays open. The target has no time limit for that wait. |
| The last block of an initialization file | If the acknowledgement of the loader does not come in two seconds, the target sends it again. It stops after two sends (four seconds in all), as Attachment 4, 4-3.1 and 4-3.2 say. The operation starts only when the loader has acknowledged the last block. A loader can lose the acknowledgement and stop listening for a repeat. It then waits for a status file that does not come, and ends with "no answer" at its own 13 second time-out. The loader of this repository keeps its transfer for two and a half seconds after its acknowledgement, so the repeat finds it. A loader that stays for two seconds or less can miss it. |
| Injections | The faults are:<br>- Answer the first request with WAIT for N seconds, or answer each request with WAIT.<br>- Refuse one selected operation (Information, Upload, Download media defined, Download operator defined).<br>- Drop each Nth status file.<br>- Change one bit in each file that the target serves. This includes the protocol files, so a download ends immediately as "unsupported protocol version".<br>- Send an incorrect checksum option. The loader reports a notice, keeps the file and completes the operation.<br>- Abort (status 0x1003) after N status files.<br>- Go silent after the first status file. The loader then ends at its 13 second data load protocol time-out. Think time (0 to 60 000 ms, default 1000) and the status file period (0 to 3600 s, default 4) shape the pace of a dialogue. Defaults: behave. |
| The log | Each status file, file read or written, WAIT and abort as a line with a severity, shown in the window like the loader's activity log. |
| The language | A language box in the header, adjacent to About, offers the eight languages of the family. The selection applies immediately and is kept. Hebrew and Yiddish mirror the window ([Hebrew picture](images/mock-hebrew.png)). The window, its model's messages and the shared components are translated (machine drafts no speaker has read, [translations](translations.md)). The activity lines the 615A engine writes about its own work (`listening: FIND on port ...`, `served ...`) are English in each language. |

## The command

`adl_mock` is the same mock target as a command, for test rigs and CI jobs: no window, no Qt, one target in
one process. A job starts it, points a loader at it by address, and reads what occurred. It is a mock, not a
real target, and it has not been run against real equipment. It answers FIND, serves the initialization
files, and runs the Information, Upload and Download operations as the window's target does (the engine is
the same, [How it is put together](#how-it-is-put-together)). Its source is `apps/mock`.

```sh
adl_mock --storage out/kept --operations 1 --json
```

It runs until it has served `--operations` operations, or for `--seconds`, or until it is killed. It handles
no signal: killing it stops what it was doing, and the loader that was in an operation times out by itself.

### Options

Options are written `--name value`. A value is not a list with commas: if an option accepts more than one value (`--part`), it is
given one time for each value. The same options and exit codes, and each message, are in the user's guide: [Command line and exit
codes](user-guide/command-line.md#adl_mock). A folder (`--holds`, `--storage`) is given as the system writes it, with all
characters that it accepts: `main` gets its arguments from `adl::platform::arguments` as UTF-8, and makes each folder with
`path_from_utf8` ([Command-line programs](architecture.md#command-line-programs)).

| Option | Meaning | Default |
| --- | --- | --- |
| `--hardware-id <text>`, `--position <text>` | The target's identity. `THW_ID_POS` is the two joined by `_`, and it names the protocol files. Letters, digits, `.`, `_` and `-` only. At most 15 and 8 characters. | `HNPFMS`, `L` |
| `--type-name <text>`, `--literal-name <text>`, `--manufacturer <text>` | The remaining part of the FIND answer: at most 8, 20 and 3 characters | `FMS`, `FMS LEFT`, `HNP` |
| `--part <hardware>:<part number>[:<amendment>[:<designation>]]`, repeatable | The hardware and parts the Information operation reports. The parts of one piece of hardware share its name. The serial numbers are `SN-0001`, `SN-0002` and so on in the order the hardware is first named. A part with no designation is designated by its hardware | The engine's own list |
| `--holds <folder>` | The files it holds for a download: the files directly in the folder, read one time when the program starts | One demonstration file, `DEMO.TXT` |
| `--storage <folder>` | Where uploads are stored, as `<folder>/<load part number>/<file name>`. The folder is made if it is not there | None: uploads are served and not kept |
| `--address <ipv4>` | The local address it listens on. `0.0.0.0` is all interfaces | `127.0.0.1` |
| `--tftp-port <n>`, `--find-port <n>` | The ports | 59, 1001 |
| `--think-time-ms <n>`, `--status-period <seconds>` | The pace: 0 to 60000 ms before it starts work, and 0 to 3600 s between status files | 1000, 4 |
| `--wait-first <seconds>`, `--wait-every <seconds>` | Answer the first request, or each request, with WAIT for that many seconds (1 to 65535) | Off |
| `--refuse <operation>` | Refuse that operation: `information`, `upload`, `download-media` or `download-operator` | Off |
| `--refuse-code <code>` | Refuse with `0x1000` (denied) or `0x1002` (not supported). Use it with `--refuse` | `0x1000` |
| `--invalid-init-file` | Serve an initialization file of an invalid structure | Off |
| `--drop-status-every <n>` | Lose each nth status file (not the first or the last) | Off |
| `--corrupt-served` | Flip a bit in the files it serves | Off |
| `--wrong-checksum` | Write an incorrect check value option | Off |
| `--abort-after <n>` | Abort (0x1003) after n status files | Off |
| `--silent` | Say nothing after the first status file, so the loader runs into its 13 second time-out. The operation does not end, so it must have `--seconds` | Off |
| `--scenario <file>` | Get the faults from a scenario file, which says which fault occurs when, in place of the fault options above ([Scenarios](#scenarios)) | Off |
| `--scenario-actions` | Print the words that `action` can have in a scenario file, one for each line, and end with exit code 0 | |
| `--operations <n>`, `--seconds <n>` | Stop after n operations (a refused one counts), or after n seconds | Run until killed |
| `--json` | One JSON object a line | One plain line an event |
| `--help`, `--version` | The usage. `adl_mock <version> events 1` | |

Faults are as in [the window](#what-it-does), with two that the window has no control for: `--refuse-code 0x1002` and
`--invalid-init-file`. The program refuses incorrect options with exit code 2 and writes nothing on standard output.
Examples are an option given two times, a number out of its range, and parts that do not fit in a configuration list.
Others are `--refuse-code` without `--refuse`, `--silent` without `--seconds`, and `--wait-first` with `--wait-every`.

FIND is fixed to port 1001. If two programs on one computer share that port, the result is not reliable. For this
reason, a loader on the same computer names the target by its address, as with the window. On Linux and macOS privileges can be necessary for ports
below 1024 (59 and 1001).

Give `--tftp-port` and `--find-port` high ports and tell the loader the TFTP port. The default address, `127.0.0.1`,
listens on this computer only and causes no firewall prompt. A rig that wants the network says `--address 0.0.0.0`
(or the address of one interface).

There can be some targets on one computer. The engine writes some of its datagrams from ports of its own, from 40000
up, on the address that it listens on. Two targets on one address use the same ports, and this causes problems. Give each its own
address (`127.0.0.2`, `127.0.0.3` and so on). They have port 59 and port 1001 each. A datagram that cannot be sent
because its port is in use is lost, as is usual for UDP, and the loader's operation then times out.

### Output

Standard output contains the events and nothing else. Standard error contains what is not a result: a usage
error, a file that could not be stored, why a run failed. Each event is written, and flushed, when it occurs.

By default an event is one plain line for a person: the seconds since the program started, the name of the event
and `key=value` pairs (a value with a space or a quote in it is written as a JSON string):

```text
0.003 started program=adl_mock version=0.1.1 events=1 thw_id_pos=HNPFMS_L address=127.0.0.1 find_port=1001 tftp_port=59 faults=none scenario_features=wait,refuse,invalid_init_file,drop_status_file,abort,silent,corrupt_served,wrong_checksum,delay,drop_datagram,duplicate_datagram,reorder_datagram
1.210 operation_began operation=information
1.211 progress operation=information percent=0
...
5.730 operation_ended operation=information status=3 status_name=completed refused=false
5.731 stopped reason=operations operations=1
```

With `--json` an event is one JSON object on a line: The output is UTF-8. A line feed ends each line. On Windows, the
standard output is a text stream, so a carriage return comes before the line feed.

A reader that splits at the line feed and ignores a carriage return at the end reads the two. The first key is
`"event"` and the second is `"t"`. `"t"` is the seconds since the program started, as a number with three decimals. A
name that came off the wire is written as JSON. Bytes in it that are not UTF-8 are written as U+FFFD.

| `event` | When | Keys adjacent to `event` and `t` |
| --- | --- | --- |
| `started` | First: the ports are open | `program` (`adl_mock`), `version`, `events` (the number of this format, 1), `thw_id_pos`, `address`, `find_port`, `tftp_port`, `faults` (the fault options that are on, as written, without their values), `scenario_features` (the action words a scenario file can use in this version, as in `--scenario-actions`) |
| `operation_began` | A request was accepted | `operation`: `information`, `upload`, `download_media_defined` or `download_operator_defined` |
| `progress` | The percentage of the list it has got through changed | `operation`, `percent` (0 to 100) |
| `upload_received` | An upload completed, before it ends | `part_number`, `files` (the names, the header file first), `stored_in` (the load's folder, or `null` when nothing was kept) |
| `operation_ended` | The last status file went out, or the operation was refused and did not start | `operation`, `status` (the status code as a number, or `null` for an invalid initialization file), `status_name` (the name of the code: `completed`, `aborted_by_target`, `operation_denied`, `operation_not_supported`, ..., or `invalid_initialization_file`), `refused` |
| `scenario_step` | With `--scenario`: the trigger of a step occurred, before what the action causes | `step`, `trigger`, `at`, `operation`, `action`, `applied`. If the action has one, also `seconds`, `status`, `ms`, `copies` or `within_ms`. For an action on datagrams, also `count` and the `datagram`, `file` and `block` that the step names ([Scenarios](#scenarios)) |
| `scenario_datagram` | With `--scenario`: a step that acts on datagrams met one that agrees with it, before the datagram goes | `step`, `action`, `applied`, `datagram`, `file`, `block`, `to`, `size` |
| `stopped` | Last | `reason` (`operations`, `seconds` or `error`), `operations` (how many ended), and with `--scenario` `scenario_unused` (the numbers of the steps that did not fire) and `scenario_idle` (the numbers of the steps on datagrams that fired and met none) |

A reader refuses an `events` number that it does not know, and ignores a key that it does not know. A new key does not
change the number. If a key goes away, or gets a new name or a new meaning, the number changes. A target that has gone
silent does not end its operation and writes no `operation_ended` for it.

### Exit codes

| Code | Meaning |
| --- | --- |
| 0 | It stopped as asked (`--operations` served, `--seconds` passed), or printed `--help`, `--version` or `--scenario-actions` |
| 1 | The run failed: the platform did not start, or waiting on the network failed (`stopped` says `error`) |
| 2 | Incorrect usage |
| 3 | A folder cannot be used: `--holds` is not a folder or cannot be read, or `--storage` is not a folder and cannot be made |
| 4 | A port cannot be opened: it is in use, or must have a privilege |
| 5 | The scenario file given with `--scenario` cannot be read or is refused |

On exits 2, 3, 4 and 5 no event is written: the target did not start.

### Scenarios

A scenario is a file that says which fault the target shows and when, so that you can repeat a run with faults. It is
a list of steps and a seed that fixes each chance. Each step has a trigger and an action. The trigger is the nth
request, the nth status file, or a time since the operation started.

The action is one of the faults above, a delay, or a fault on the datagrams that the target sends. That fault loses a
datagram, sends it more than one time, sends it late, or holds it back so that the next one goes first.
`--scenario <file>` replaces the fault options, and you cannot give it with one. The program reads the file before it
opens anything. If it cannot read the file or refuses it, the program ends with exit code 5 and one sentence on the
standard error. The file, the triggers, the actions, the seed and each sentence are in the guide, [Scenarios for the
mock target](user-guide/mock-scenarios.md).

The engine knows nothing of scenario files. It asks a plan (`FaultPlan`, `adl/mock/fault_plan.hpp`) at each request
for an initialization file and at each status file. It also asks when the time of a step comes. It then does what the
answer says, with the faults that it has. For each datagram that it will send (`on_datagram`), it gives the plan the
type, the file and the block.

The plan answers: send it, drop it, send it more than one time, send it subsequently, or hold it until the next datagram
goes. `ScenarioPlayer` (`libs/mock_scenario`) is the plan that a scenario makes. It counts the occurrences of each
step and draws from the stream of the step (SplitMix64, `libs/scenario_base`). It tells an observer about each one,
and `adl_mock` writes this as the `scenario_step` and `scenario_datagram` events. With no plan the engine behaves as
it always did.

## Layout

```text
libs/mock_target_core/  adl_mock_target_core: the target without a window and without Qt
  engine                the 615A target behaviour: no Qt, no socket, one thread, driven by
                        datagrams and timers (like the loader's own engine, the other way round)
  link                  the seam the engine speaks through: RealTargetLink over adl::platform's
                        sockets, and the tests' FakeTargetLink on the fake network
  storage               the files it holds for a download and what an upload leaves on disk
  settings              the operator's settings turned into the engine's configuration
apps/mock/              adl_mock: the same target as a command (no window, no Qt)
  main.cpp              the call to run_command
  src/, include/        options, events, the JSON writer, and the run function
apps/mock_target/
  main.cpp              creates the QGuiApplication, one MockTargetModel and the QML engine
  qml/                  TargetWindow.qml (the window)
  core/                 adl_mock_core: the window's side, Qt Core only
    model               MockTargetModel: the worker thread, the properties and signals the
                        window binds to
tests/mock_target_core/ the engine against the loader's real engine on the fake platform
tests/mock_cli/         adl_mock: its writer, events and options, and the program against the loader
apps/mock_target/tests/ the model, and the window loaded offscreen
libs/ui/                 the shared design system (Theme, controls, header, footer, log)
```

The window (1280×900, a minimum of 1120×760) follows the desktop's light or dark scheme and remembers its size and
place. The header has the run state: a `SERVING` / `STOPPED` chip, Start and Stop. Start must have a hardware ID and
ports from 1 to 65535. The primary button is the one that applies: Start while stopped, Stop while serving.

Each field is disabled while the target is serving, so a configuration is changed by stopping, editing and starting
again. The left rail is the configuration, numbered (identity, ports, storage, behaviour, fault injection), and the
right is the evidence (the operation, the activity log and the stored files). Fault injection is its own block, with
an `N ACTIVE` / `BEHAVING` chip and `Reset all`. That block is below the fold at 1280×900. For this reason, an armed
injection also shows as a "N faults injected" chip in the header and the footer. A press on one of the two moves the rail to
the block, so a demo cannot quietly run with a stale fault.

The state is named one time, in the header. The operation panel says what the target is doing ("Waiting for a
request", the operation's name, "Not started") and the footer says if and where it listens. The progress bar moves
only while the target works on a request, and not while it only listens. An error from the target is an `AppBanner`.
The derived `THW_ID_POS` is shown and copyable. An unset storage folder is called out as "still serves, not kept".

## How it is put together

- **The engine is the loader's engine turned round.** `MockEngine` holds no socket, thread or
  clock. It gets datagrams and time, and it answers with datagrams and timers. This is the same
  as `adl::arinc615a::DataLoader` on the loader's side. It is event-driven and single-threaded.
  `run()` is the loop that adapts it to a real link (wait, give, fire timers), and with the fake
  link the world's events drive it directly.
- **Its TFTP is the second implementation.** Each transfer goes through
  `adl::arinc615a_mini::MiniTransfer` (the separate TFTP written for the tests, shared at this time from
  `libs/arinc615a_mini`), and each protocol file through `adl::arinc615a`'s codec. The mock
  target shares no transfer code with the loader's engine. Thus a dialogue that completes is a
  test of two implementations of the transfer. The two were written in this repository. Nobody
  used the two with a real target.
- **Uploads are compared, not only received.** The target compares each file that it reads with
  the check value in the header file (the header's check value, or the 16-bit CRC field). To know
  which files to read, it decodes the header file with `adl::arinc665::decode_header_file`. If a
  file does not agree, the target writes a warning in the log and stores the file. It does not
  mark a load as failed, and no upload status file says so. The upload ends 0x0003. A real target
  must refuse a load with a damaged file, and the mock target does not. The scenario
  action `wrong_checksum` is for the other direction, the check values the target writes in its
  own answers ([Scenarios](user-guide/mock-scenarios.md)).
- **The link owns the platform.** `RealTargetLink` makes an `adl::platform::Host` one time for
  each session, on the engine's thread (like the loader's `system_host_factory`). It binds the
  FIND and TFTP ports with `reuse_address` and a receive buffer. It opens one socket for each
  transfer port when it is first necessary. It waits on all of them, with a deadline from the
  earliest timer.
- **The model is the loader's worker pattern.** `MockTargetModel` lives on the window's thread, owns the engine's
  `QThread`, and everything the engine reports crosses as queued signals of copied Qt values. A stop gets to the
  session through the link's flag, which the run loop polls (a thread that is in the loop does not receive a queued call).
  The model counts the sessions that it queues. A stop covers the sessions in the queue at the moment of the stop. The
  same mutex guards this count and the link that gets the stop. A stop can come before the session starts, while its
  link is made, while it runs, or while it closes. In each case, the right session gets the stop one time, and a link
  that is being destroyed does not get it. A stop between two starts that are near in time is not lost. An earlier version had one
  flag that the next start removed. It lost such a stop, and the second session continued to serve while the window
  showed it as stopped. A load test starts and stops the model 300 times with a different gap each time.
- **What the target stores is named safely.** The target stores a file from the loader only with a plain name
  (letters, digits and `. _ -`) that `adl::arinc665::is_portable_file_name` also accepts. Thus it refuses a colon, a
  device name (`NUL`, `COM1`...) or a trailing dot on each platform. The load's folder is its part number with
  anything else turned into `_`, and a device name or trailing dot made harmless.
- **The target reads the files that a download serves when you press Start** (the session), not
  when a download starts. To serve a file that you put in `holds` after the start, stop and start the target.
- In **the window**, the operator sets the identity, the ports, the storage folder and the
  injections before Start. During the run, the window shows the operation, its progress,
  the log and the files that an upload stored.

## What has and has not been checked

Checked: the engine against the loader's real engine (`DataLoader` and `Runner` on the fake platform, the two ends on
one fake network): FIND, a full Information operation, an Upload in which each file arrives byte for byte, and the two
Download modes. They also include an operator abort with the target's confirmation, and each injection that the loader
has a path for. These are denied, DLP time-out, protocol error, checksum mismatch, a lost status file, a target-side
abort and WAIT. The same dialogues also run with a loader that is gone, or that sends ABORT with a code of its own.
They also run with a lost acknowledgement of an initialization file. These run on the fake network (`mock.engine`).
The first two also run through real sockets, with the real `adl_load` as the loader that follows (`load.system`).

The same dialogues through **real sockets**, through the loopback integration test (`loopback.integration`). The loader's
runner uses the real platform, and the engine uses `RealTargetLink` on 127.0.0.1. The test runs Information, an Upload
stored byte for byte, the two Download modes and an abort. The command `adl_mock`, started from its own run function
in a thread, against the same real runner through loopback sockets (`mock.command`): Information, an Upload stored byte
for byte, the two Downloads, a refused operation in the count, and `--seconds`. Also the exit codes for incorrect
usage, for a folder that the program cannot use and for a port that it cannot open.

`mock.cli` tests the JSON writer and the options without a network. Its JSON writer and options without a network
(`mock.cli`). These tests cover the model on its worker thread, and storage written to disk. They also load the window
offscreen with no QML complaints, in the light and the dark scheme. The platform-isolation check covers the new
sources.

The project also checked the three programs by hand on one Windows computer, with a script that drove the windows
([the screenshots](screenshots.md)). It did the full demonstration of [the user's guide](user-guide/demonstration.md):
Information, an Upload stored byte for byte and the two Downloads. It also tried a refused upload, a target that did
not run, WAIT, dropped status files and an abort by the target. The last case was a silent target with an abort
without confirmation.

The project did not check the window at scales other than 100%, or a screen reader other than for the accessible names.

FIND between the two applications on one computer does **not** work. On Windows, nothing answers the broadcast of the
loader ("0 targets answered"). The standard fixes FIND to port 1001 on the two ends, and two sockets that share a port
on one computer are not reliable. Thus, on one computer, type the address of the target.

On Linux and macOS, privileges can be necessary to bind ports 59 and 1001. The setting **This computer only** of the
window (`Config::bind_address`) binds 127.0.0.1 and not each interface. Then Windows shows no firewall prompt. On macOS,
root can be necessary for a low port on one address (see the user's guide, Installing). The loader also binds loopback when its
target is a loopback address (`RunOptions::local_address`).
