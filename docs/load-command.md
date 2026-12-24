# The command adl_load

`adl_load` runs one ARINC 615A operation on one target, or looks for targets, with no window. It is for scripts and for other programs. It prints what the loader's log and receipt show, as lines of JSON that a program can read. Its exit code says how it ended. The loader's window ([the application](app.md)) does the same work for a person.

It has no Qt and no window, and it is English only. The program translates nothing that it writes, whatever language the window is in.

The user's guide has the options, the exit codes and each sentence it says ([Command line and exit codes](user-guide/command-line.md#adl_load)). This page is for the programs that start it and read what it writes. The source is in `apps/load`. The program is a thin `main` on the library `adl_load_cli`. The development package does not install that library. The work of an operation is `adl::loader_core` ([How to use the libraries](libraries.md)).

## Usage

```text
adl_load find         [--seconds <n>] [--local-address <ipv4>] [--json]
adl_load information  --target <ipv4> --position <THW_ID_POS> [common]
adl_load upload       --target <ipv4> --position <THW_ID_POS> --media-set <folder>
                      (--load <part number>... | --all-loads) [common]
adl_load download     --target <ipv4> --position <THW_ID_POS> --into <folder>
                      (--file <name>... | --pick <name>... | --pick-all) [common]
adl_load serve        [--local-address <ipv4>] [--control-port <n>] [--max-operations <n>]
adl_load --help
adl_load --version

common: [--local-address <ipv4>] [--control-port <n>] [--target-port <n>] [--json] [--record <file>]
        [--scenario <file>]
```

Write options as `--name value`, with a space. If an option accepts more than one value, give the option one time for each value (`--load A --load B`), not as a list with commas. The program accepts a value that starts with `--` as the next option. To give a folder or a name that starts with these characters, write `./--name`.

`--help` prints the usage and exits 0. `--version` prints one line, `adl_load <version> events 1`, and exits 0. The name has no `.exe` on all systems. The program acts on the two options when it finds them, before it reads the arguments after them.

| Option | Meaning |
| --- | --- |
| `--target <ipv4>` | The target's address, four numbers of 0 to 255 separated by dots. |
| `--position <THW_ID_POS>` | The target's `THW_ID_POS`, as it names itself (`HNPFMS_L`): 1 to 240 characters. It cannot hold a control character, a slash or a backslash. For a download, it also cannot hold a colon, an asterisk, a question mark, quotes, angle brackets or a bar. The download folder gets its name from it. |
| `--media-set <folder>` | An upload: the folder of the media set, with one folder for each member, as the generator and `adl_write_payloads` write it. |
| `--load <part number>` | An upload: a load of the set to send, by its part number. Give the option one time for each load. The loader sends the loads in the order given. A part number that the set does not hold is incorrect usage. A part number that names two loads of the set is incorrect usage too. |
| `--all-loads` | An upload: each load of the set. |
| `--into <folder>` | A download: the folder to write into. The loader makes a folder of its own in it, `DNLD_DATA_<THW_ID_POS>_<number>`, with the lowest number that is free, as the window does. It makes `--into` itself if it is not there. |
| `--file <name>` | A download in which the loader names the files (the media defined download). Give the option one time for each file. A name must be a plain file name, without a path. |
| `--pick <name>`, `--pick-all` | A download in which the target lists the files it holds and the command selects from the list (the operator defined download). `--pick` names the files to download, one time for each. `--pick-all` downloads all of them. |
| `--seconds <n>` | `find`: how long to listen, 1 to 3600. The default is three, as in the window. |
| `--local-address <ipv4>` | The interface that the sockets bind to. By default it is what the window does. When the target is on this computer (an address of `127.0.0.0/8`), the loader uses the loopback address. If not, it uses each interface. For `find`, it is each interface. |
| `--control-port <n>` | The port the loader listens on for what the target sends, 1 to 65535. The default is 59. The loader sends the `port` option in its request when its own port is not 59 or the target's port is not 59. The option tells the target which port to write to. Without it, a target on a different port writes to its own port, where the loader is not. A loader and a target that are the two on 59 exchange no option. Use a different loader port when the target is on this computer and holds port 59 itself. |
| `--target-port <n>` | The port the target listens on for the request that starts an operation, 1 to 65535. The default is 59, the standard's. A different port is for a simulated target that cannot have 59. One cause is a system that keeps low ports for privileged programs. A second case is more than one target on one address. A real target is on 59. `find` does not have this option. |
| `--max-operations <n>` | `serve`: how many operations run at the same time, 1 to 64. The default is 8. |
| `--json` | Standard output contains JSON lines and nothing else. |
| `--record <file>` | Write the operation record when the operation ends, whatever its outcome. `find` writes no record. |
| `--scenario <file>` | `information`, `upload`, `download`: do something incorrect on purpose, as the file says ([below](#--scenario-faults-on-purpose)). `find` and `serve` refuse it. |

The program reports incorrect options on standard error, with the usage after the report, and the exit code is 2. It writes no event, and also no `started`. This holds for a fault that only the media set shows. One example is a part number that the set does not hold. A second case is a part number that names two of its loads. A third is `--all-loads` for a set with no load.

Incorrect usage gives no event. So an upload reads and checks the media set **before** it writes `started`. With a large set, `started` comes after the time of the read, and its `t` is then not 0.

The loader uses port 59 of the target, the standard's, unless `--target-port` gives a different port. On Linux and macOS, privileges can be necessary to bind a port below 1024. `--control-port` is the loader's own port. `--target-port` is for a simulated target that also cannot have 59.

## What the output is

Standard output contains the result. Standard error contains incorrect usage and nothing else. Without `--json`, each event is one plain line for a person to read. Its words are not a format, so do not use them as one. With `--json`:

- Each event is one object on a line, in UTF-8, ended by a line feed. The program writes it out and flushes it immediately, so that a reader sees each event when it occurs. On Windows, a carriage return can come before the line feed. A reader accepts the two. If text from a target is not valid UTF-8, the program writes U+FFFD for each byte that is not.
- `event` is the first key of each event and `t` is the second. `t` is the seconds since the program started, as a number with milliseconds (`12.345`).
- The first event is `started`. It contains the program's name and version, and `events`, the number of this format, which is 1. A reader refuses a number it does not know.
- The last event is `finished`. The program writes it one time. Its `exit_code` is the exit code of the process.
- A reader ignores a key it does not know. Adding a key does not change the number. Removing a key, renaming one or changing what one means changes the number.

| `event` | When | Keys adjacent to `event` and `t` |
| --- | --- | --- |
| `started` | First | `program`, `version`, `events`, `command`. For an operation, also `target` and `position`. With `--scenario`, also `scenario`, `scenario_steps`, `scenario_seed` |
| `target_found` | `find`, one time for each answer, as it comes | `address`, `hardware_id`, `type_name`, `position`, `literal_name`, `manufacturer_code`, `thw_id_pos` |
| `media_set_checked` | `upload`, after the check | `path`, `part_number`, `members`, `loads` (the count), `findings` (a list of sentences) |
| `log` | Any time | `severity` (`info`, `note`, `warning` or `error`), `text` |
| `configuration` | `information`, when the program reads the target's list | `hardware`: a list of `literal_name`, `serial_number` and `parts`, a list of `part_number`, `amendment`, `designation` |
| `progress` | `upload`, on each status file from the target | `percent`, `loads`: a list of `part_number`, `header_file`, `status`, `percent` |
| `file_list` | `download` with `--pick` or `--pick-all`, when the program reads the target's list | `files`: a list of `name`, `description` |
| `file_received` | `download`, one time for each file | `name`, `size`, `path` |
| `scenario_step` | With `--scenario`, each time a step acts on a datagram or on the operation | `step`, `trigger`, `at`, `operation`, `action`, `applied`, `datagram`, `file`, `block`, `to`, and the parameter of the action, with its own key ([listed below](#--scenario-faults-on-purpose)) |
| `finished` | Last | `result`, `reason`, `status_code`, `detail`, `exit_code`. Where they apply, also `count` (`find`), `download_folder` (a download), `record` (when `--record` was given) and `scenario_unused` (when `--scenario` was given) |

The `log` events are the lines of the record's log, one for each. They are what the window's log shows, in English. The `status` of a load is the name of its status in lower case with underscores (`accepted`, `in_progress`, `completed`, `item_failed` and so on). It is the same word in each version, not a sentence. The program writes each path as the operating system writes it: the path that the caller gave, or a path joined to it.

`result` is `completed` or `failed`. `reason` is one word for a program to read. `detail` is one English sentence for a person. `status_code` is the last ARINC 615A status code that the target reported, as a decimal number (4096 for 0x1000), or `null`. It includes the target's answer to the request that starts the operation. So a refused operation contains the refusal's code.

`download_folder` is the folder that the program wrote the files into. It is `null` when the program kept no folder (a download that received nothing does not keep an empty folder). `record` is the path that the program wrote the record to. It is `null` when the caller passes `--record` and the program cannot write the record.

## Reasons and exit codes

| `reason` | Meaning | Exit code |
| --- | --- | --- |
| `completed` | The operation completed. For an upload, each load completed. For `find`, the command ran, and `count` can be 0 | 0 |
| `target_refused` | The target refused the operation, or does not do it | 1 |
| `target_aborted` | The target ended the operation | 1 |
| `load_failed` | The upload ended and the target failed a minimum of one load | 1 |
| `missing_files` | The download ended with fewer files than the command requested, or a file failed. A `--pick` name that the target does not list gives this reason. The command continues to download the files that are listed, and the name is in `detail`. For `--pick-all`, a list with no file to download gives this reason too | 1 |
| `checksum_mismatch` | The download received each file, and the check value of a minimum of one did not agree with the one the target sent. The loader keeps the files and the transfer is not failed, as the standard has it. The command ends with this reason so that a script does not use the download as a good one. `detail` names the files | 1 |
| `protocol_error` | The loader cannot understand what the target sent, or does not support the target's protocol version | 1 |
| `aborted` | This side aborted the operation. A `cancel` request of [`serve`](#serve-one-loader-several-targets) does this, and so does the `abort` action of a [scenario](#--scenario-faults-on-purpose) | 1 |
| `usage` | Incorrect options. The program writes no events | 2 |
| `media_set_unreadable` | The loader cannot read or check the media set | 3 |
| `media_set_changed` | A file changed after the loader checked the set | 3 |
| `no_answer` | The target did not answer | 4 |
| `local_error` | The loader cannot open a port, make a folder or write the record. Or it cannot read the scenario file, or it refuses the file. For the scenario file, the program writes no event | 5 |

An upload reads and checks the media set before it asks the target anything, as the window does. For an unreadable set, the program writes `started`, a `log` event with the reason and `finished`, with no `media_set_checked`. If the name of a file or folder in a member is not printable ASCII, the program cannot read the set. The sentence names the file or folder. (A media set can hold nothing else.)

The loader refuses a set if its files are different from the files that it checked. It refuses before it contacts the target. If a file changes before the target requests it, the loader refuses when the target requests that file. It sends no byte of the changed file. If a file changes after the target has opened it, the loader cannot cancel the bytes that it sent. When the transfer of that file ends, the loader compares the file with the set again. If the file is different, the command ends with `media_set_changed` and exit code 3, and `detail` names the file. This is also true when the target said that the upload completed.

A set that reads is structurally valid. The `findings` of `media_set_checked` are where the set departs from the standard's recommendations. They do not stop an upload.

## The operation record

With `--record`, the program writes the operation record, one JSON file, when the operation ends, whatever the outcome. It is what the window's receipt and log show, as data. A program that keeps, signs or compares records can read it. [The operation record](file-reference.md#the-operation-record) has its keys in their fixed order. The same events give the same bytes.

Its text is English. Its times are UTC (`2026-11-19T10:15:30Z`, or `null` where the platform has no wall clock). Each key is in each record, `null` or empty where it does not apply.

The program writes the record with its name with `.part` after it, and then renames it, so a reader does not see half of one. The folder for the file must be there. If the program cannot write the record, the reason is `local_error`, with exit code 5, in the `finished` event. The reason that the operation had ended with is in its `detail`. For an upload that stopped at an unreadable media set, the record's `media_set` holds the path, an empty part number and 0 members.

The record also says which edition the program ran as. `licence` holds the edition, the state of the licence and its number. The program reads them one time, when the operation starts, from the licence files of the computer (the folders the programs read, which `ADL_SETTINGS_DIR` moves).

The program judges them against the keys of the release. It writes nothing back, and this includes the clock file. `licence` does not change an operation, an event or an exit code, and the events do not contain it. [The licence in a record](file-reference.md#the-licence-in-a-record) says what it holds.

## `--scenario`: faults on purpose

You can make the loader do something incorrect at selected moments. It does the same in each run. A supplier of a target can then see how the target reacts. The loader can drop, repeat, delay, hold, damage or replace a datagram, or go silent, or abort.

The faults act on the datagrams that the loader sends, through a small interface of the engine (`adl::arinc615a::FaultHook`, [the engine](arinc615a-engine.md#the-fault-hook)). Without `--scenario`, the engine has no hook. An operation, its events and its record are then what they are without this section. [The loader's scenario file](file-reference.md#loader-scenario-file) is the file. It is the sibling of the one that `adl_mock --scenario` reads, and it says what each action does.

- **The program reads the file first.** Before the program opens a port or a folder or writes an event, it reads the file. It reads at most 256 KiB, through the platform layer, so the name can have all characters. It uses the strict JSON reader of the licence library and checks the file as [the file's page](file-reference.md#when-the-file-is-refused) says. If the program cannot read the file, or refuses it, it ends with exit code 5. It writes one sentence on standard error, `adl_load: --scenario <file>: <why>`, and nothing on standard output. If the program cannot read the media set in the file, the exit code is 3, as for all such media sets.
- **`started`** has `scenario` (the path as given), `scenario_steps` and `scenario_seed` (a number, or `null`).
- The program writes **`scenario_step`** when a step acts, before the loader's own events for what follows. `step` is the number of the step in the file, from 1. `trigger` and `at` say what put the step in effect. `trigger` is `request`, `status_file` or `after_ms`. `request` is the target's nth request. `status_file` is the nth status file that the target started to write. `after_ms` is milliseconds since the loader's first datagram. `operation` is `information`, `upload`, `download_media_defined` or `download_operator_defined`. `action` is the file's word.

    `applied` is `true`. The program writes the event only when the step acts. If the chance of a step gave no action, the program writes nothing for it.

    `datagram`, `file`, `block` and `to` say which datagram the step acted on. `datagram` is the type. `file` is the file that its transfer is for. `block` is the block of a `data` or `ack` datagram. `to` is `address:port`.

    Each of the four is `null` where it does not apply. All four are `null` for `abort` and `silent`, which act on the operation.

    The parameter of the action follows, with the key that the action has for it. The keys are:

    - `copies`
    - `ms` (delay)
    - `within_ms` (reorder)
    - `for_ms` (silent, `null` for a silence of the remaining part of the operation)
    - `delta` (a negative number for a shorter datagram)
    - `code` (error)
    - `seconds` (wait)
    - `status` (abort_message and abort, as a decimal number)

    Drop, corrupt and check_value have no parameter.
- **`finished`** has `scenario_unused`: the numbers of the steps that were in effect for this operation but did not act. The list is empty when each step acted. A step for a different operation (`"operation": "upload"` in an Information run) is not in it.
- **The commands do not say that a target passes or fails.** They say what the loader did and how the operation ended (`reason`, `status_code`). What the target did about it is for a program that reads the two ends, such as a conformance kit.
- **The same events each time.** One scenario file against one target gives the same `scenario_step` events from run to run. Compare the events without `t` and without the port in `to`, because a target selects that port. This holds for triggers that count requests and status files. The loader draws each chance and each range from a stream of the file's `seed`. A trigger in milliseconds has only the accuracy of the clock and the target. `serve` accepts no scenario: it refuses a `run` request with `--scenario`.
- **The events number stays 1.** The format adds an event and keys, and removes or changes none. They are there only with `--scenario`.

## `serve`: one loader, several targets

Each `adl_load` listens on the loader's port, and a real target writes to port 59. So two of them on one computer cannot have it at the same time. If operations start together, all but the first end with `local_error` and this sentence: "the loader's port could not be opened (address in use)". `adl_load serve` is one process that holds the port one time and runs operations on some targets at the same time from it. A different program can drive it.

It has no plan, no retries, no schedule and no report. It runs the operations that a caller requests and says what occurred. The user's guide has its sentences ([`adl_load serve`](user-guide/command-line.md#adl_load-serve-one-loader-several-targets)). This page says how it works.

```text
adl_load serve [--local-address <ipv4>] [--control-port <n>] [--max-operations <n>]
```

It opens the control port, writes `started`, and reads requests from standard input until a `stop` request comes or the input ends. The output is always JSON lines. `--local-address` is the interface for the control socket and for each transfer socket. The program does not know the targets when it opens the port. So, unlike one operation, it does not select loopback for a target on this computer. Without the option, it listens on each interface.

`--max-operations` is how many operations run at the same time, 1 to 64 and 8 by default. `serve` accepts `--json`, and the option changes nothing.

**One address has one operation at a time.** That is what tells the operations apart. The loader library's `OperationPool` (`adl/loader_core/operation_pool.hpp`) holds the control socket and gives each datagram on it to the operation of the target that sent it. Each operation is its own engine object, with its own workspace and its own transfer sockets on ports that the system selects. The pool drops and counts a datagram from an address that has no operation. A loader with one operation does the same with a datagram that is not from its target.

A mock target sends from ports that it selects itself, so two on one address collide. Each target of a rig must have an address of its own. On one computer, the addresses are `127.0.0.2`, `127.0.0.3` and so on.

**Requests** are lines of UTF-8 on standard input. A line feed ends each line (the program also accepts a carriage return before it). One tab separates the fields. The program uses a field as it is, with no quoting, so a path can have spaces. A field cannot hold a tab or the end of a line.

The requests are lines of arguments and not JSON, so the command has no JSON reader. No code page changes the bytes. The program reads a line as UTF-8 as it arrives, and it refuses a line with a byte that is not UTF-8. (On Windows, standard input is a text stream. So a byte 0x1A, which UTF-8 text does not hold, ends the input.)

| Request | Fields | What it does |
| --- | --- | --- |
| `run` | `run`, an id, then a command and its arguments as above, one argument in a field | Starts the operation. The command is `information`, `upload` or `download` only. The request does not accept `--local-address`, `--control-port`, `--json`, `--help` and `--version`, because they belong to the program. `find` is not a request. `--record` works as above, with a file for each operation. |
| `cancel` | `cancel`, an id | Aborts that operation from this side. The operation ends with the reason `aborted` when the target confirms. |
| `stop` | `stop` | The program accepts no new operation. The operations that are running complete, and then the program ends. The end of the input does the same. After a `stop`, the program refuses a `run` and continues to accept a `cancel`, so that a caller can end what is running. That can be a target in a long WAIT. A second `stop` changes nothing. |

An id is 1 to 64 of the characters `A` to `Z`, `a` to `z`, `0` to `9`, `.`, `_` and `-`. The caller selects it. The caller can use it again when its operation has completed. A line holds at most 1048576 bytes. The program refuses a last line that has no line feed, and does not run it, because the line was perhaps cut short.

**Events.** The first is `started`, with `program`, `version`, `events`, `command` (`serve`), `address`, `control_port` and `max_operations`. The program writes it when it holds the port, so it means that the program is ready for requests. The last is `stopped`. It has `reason` (`stop`, `end_of_input` or `error`) and `operations`, the count of operations that started. Between them:

| `event` | When | Keys adjacent to `event` and `t` |
| --- | --- | --- |
| an event of an operation | From the operation's `started` to its `finished` | Those of that event above, with `id` after `t` |
| `request_refused` | A request that the program did not do | `id`, `request` (`run`, `cancel` or `stop`), `line` (the input line number, from 1), `detail` |

`id` is `null` when the line has no readable id. `request` is `null` when the program cannot read the line that far.

The events of one id are what one `adl_load` writes for that operation, with `id` added. Only one `finished` answers each `run`, or only one `request_refused` with a `request` of `run`. A refused `cancel` has `cancel` in `request`. A `cancel` that comes after its operation completed is then not a refused `run` of the same id. The `exit_code` of a `finished` is equal to the exit code of `adl_load` for that operation alone. The program writes each event as a full line, in one step, from one thread, so lines of different operations do not mix.

The program refuses a `run` in these cases:

- Its arguments are incorrect.
- Its id is in use.
- Its target's address is in an operation.
- `--max-operations` operations are running.
- A `stop` came before it.

Incorrect usage that only the media set shows is a refusal of the `run` also, and the program writes nothing of that operation. The program refuses a `cancel` for an id that is not running. The program also refuses a line that it cannot read. The cases are:

- an empty line
- a line that is not UTF-8
- a line with a NUL
- a line that names no request
- a line more than 1048576 bytes
- a last line with no line feed

The end of an operation does not end the program, whatever the result. Each outcome is in its `finished`. The exit codes are 0 (it stopped as asked), 2 (incorrect usage) and 5. Code 5 means that the program cannot open the control port, cannot read the requests or cannot write standard output.

The program reports a port that it cannot open on standard error, with no event, because `started` means that the program holds the port. When the port is in use, the sentence says to give `--local-address`. The reason is that listening on each interface fails when anything holds the port on one of them. Listening on one interface does not fail. (On Linux, this occurs with simulated targets that hold port 59 on the same computer.)

The loop reads requests, steps the pool for 20 milliseconds, and writes what completed, on one thread. A thread of its own reads standard input, because reading blocks. It gives what it reads to the other thread with a lock. So the program accepts a request a maximum of about 20 milliseconds after it arrives.

After a `stop`, the pipe can be open and the thread blocked in its read, which nothing can end. The program writes and flushes its last event and ends the process there (`quick_exit`). A usual exit waits for that thread on some systems.

**Starting an operation does not delay the operations that run.** The program reads and checks an upload's media set away from the loop. For a set of a gigabyte, the time is longer than the 13 seconds that a target waits for the loader's next word. (Checking one of 1 GB took 17 seconds in a release build on the development machine.) A `Preparer` (`apps/load/include/adl/load/preparer.hpp`) does the work of a request. It runs the work on a thread of its own, one request at a time and in the order the requests came.

The `Preparer` gives the result back to the loop when the loop asks, and the loop does not wait. The tests give it an interface that works by the fake clock.

The loop writes nothing for the id until the preparation ends. Until then, the id is in use and the operation holds the address. The operation is one of the operations that run at the same time. When the preparation ends, the program writes the operation's `started`, `media_set_checked` and the others, and the operation goes to the pool. If the selection does not fit the set, the program refuses the `run`. An example is a part number that the set does not hold. The refusal has the number of the line that the `run` was on.

The program accepts a `cancel` that comes during the preparation, and remembers it. The operation then starts when the program has read its set, and ends immediately with the reason `aborted`, with no datagram sent. The caller then sees the same events as for a cancel after the start. For an operation that is not an upload, the preparation is trivial. The loop does it itself and finds an incorrect selection immediately. If you close the program, it waits for the set that it is reading, which nothing can interrupt.

An `adl_load` from before there was a `serve` does not know `serve`. It gives incorrect usage, exit code 2. A program that starts `adl_load serve` can then use one `adl_load` for each operation. It starts one at a time for each place where a loader listens.

## Stopping, and what it does not do

No command handles a signal. Killing `adl_load` stops what it was doing, and a target that was in an operation times out by itself. There are no retries, no plan file, and no procedure to read a description from a file. One `adl_load` is one target and one operation. A program that must do some at the same time runs `adl_load serve`. This is because two loaders on one computer cannot at the same time have port 59.

A firewall on the computer can ask about the program the first time it listens on the network. `tools/network-access/windows/adl_firewall.ps1` makes the rule beforehand. The firewall asks nothing when the target is on the same computer and the loader's sockets stay on the loopback address. They do that by default.

The program reads the arguments as UTF-8 text on each system (`adl::platform::arguments`). So a folder can have all characters in its name, on Windows too, and the paths in the events and the record are UTF-8.

## Examples

```sh
adl_load find --seconds 5 --json
adl_load information --target 10.0.0.2 --position HNPFMS_L --json --record info.json
adl_load upload --target 10.0.0.2 --position HNPFMS_L --media-set sets/one --all-loads --json
adl_load download --target 10.0.0.2 --position HNPFMS_L --into out --pick-all --json
```

A run of the second, with `--json`, writes lines of this type (shortened):

```text
{"event":"started","t":0.000,"program":"adl_load","version":"1.0.0","events":1,"command":"information","target":"10.0.0.2","position":"HNPFMS_L"}
{"event":"log","t":0.000,"severity":"info","text":"Asking 10.0.0.2 (HNPFMS_L) for its configuration..."}
{"event":"configuration","t":2.001,"hardware":[{"literal_name":"FMS LEFT","serial_number":"SN-0001","parts":[...]}]}
{"event":"finished","t":4.002,"result":"completed","reason":"completed","status_code":3,"detail":"The operation completed.","exit_code":0,"record":"info.json"}
```

## Tests

The options, the events and the reasons have unit tests (`tests/load`). These tests run full commands on the fake platform against the simulated target, with no socket. The cases are:

- an Information operation
- uploads of one load and of all loads
- the two types of download
- a refusal
- a target that ends the operation
- a load that the target fails
- a target that does not answer
- a media set that the loader cannot read, and one that changes
- `find`
- the records, which the tests compare byte for byte with files in `tests/load/golden`

The same commands run on the real host through sockets on 127.0.0.1 against the mock target's engine on high ports (`tests/loopback`). The tests use `--target-port` and `--control-port`, so an account that cannot bind port 59 runs them too. The tests start the built program as a process for `--version`, `--help`, incorrect usage and an unreadable media set.

`adl_load` also runs against [`adl_target`](target-command.md) through loopback sockets (`tests/loopback/target_command_test.cpp`). In CI, it loads the [target examples](arinc615a-target.md#what-has-been-run) on the Zephyr and FreeRTOS simulators.

`serve` has its own tests:

- On the real host, `serve` runs against eight mock targets at the same time. Each target has a loopback address of its own. The test uses a cancel and a record for each operation.
- On the fake platform, `serve` runs with two and with eight simulated targets at the same time.
- The fake-platform tests also cover a cancel and each refusal. They cover the end of the input while operations run. They cover an operation that fails adjacent to one that completes.
- The library's pool has its own tests.

`--scenario` has its own tests. On the fake platform (`tests/load/scenario_test.cpp`), the tests check these points:

- A file with no step changes nothing but the keys it adds.
- After the file drops a request one time, the request comes again. If the file drops a request each time, the operation ends as `no_answer`.
- A step that did not act is in `scenario_unused`, and a step for a different operation is not.
- Each of the four operations has the name that the record gives it.
- The loader's abort ends the operation as `aborted`.
- The same file gives the same events two times.
- A file that is missing, is not JSON, requests something that the loader cannot do, or is too large ends with exit code 5. The program writes one sentence and no event. This occurs before the program reads the media set.

On the real host (`tests/loopback/load_scenario_test.cpp`), the loader uploads to the mock target's engine with one action to a test. The actions are:

- a block dropped, repeated three times, delayed, held back, changed in one byte, cut short, or replaced by an ERROR
- a WAIT before the loader requests the file again
- an ABORT in place of the answer to a status file
- the loader's own abort
- a silence of three seconds
- a changed check value

The tests look at what the mock target logged and stored. A test reads a scenario file in a folder with characters in its name that no Windows code page holds. The same file gives the same steps two times.

The fault interface and the player have their own tests ([The fault hook](arinc615a-engine.md#the-fault-hook)). The options and the request lines have [fuzz harnesses](fuzzing.md), and so has the scenario file. See [Testing](testing.md) for the labels.
