# Command line and exit codes

Five of the programs run from a command line. `adl_write_payloads` writes sample media sets. `adl_mock` is a mock target with no window. `adl_make_set` makes a media set from a description file and says what a media set holds. `adl_load` runs one operation on one target. `adl_licence` shows and manages the licence on the computer.

A build from the current source also has `adl_target`, an example of a target. No release package holds it. [The command adl_target](../target-command.md) describes it.

The three programs with windows (`adl_app`, `adl_media_gen` and `adl_mock_target`) accept one option and no other option.

## `adl_write_payloads`

It writes the sample media sets of the libraries to a folder. You can use them to try a different loader. The program also reads each set back and verifies it. The release packages hold it adjacent to the other programs ([Installing](installing.md#getting-the-programs)).

```text
usage: adl_write_payloads [--scenario <name>]... <output-directory>
       adl_write_payloads --list

Writes sample ARINC 665 media sets to <output-directory>/<scenario>/member_NNN.
With no --scenario, every scenario is written. A scenario directory that exists
and has files in it is never overwritten.
```

| Argument | What it does |
| --- | --- |
| `<output-directory>` | The folder to write into. The program makes it if it is not there. Each scenario goes into its own folder, with the name of the scenario. That folder holds one `member_NNN` folder for each member. Give this argument one time. The name can have all characters, on Windows and on other systems (accented letters, Japanese, an emoji). The program prints the folder as UTF-8. A Windows console shows UTF-8 correctly when you set it to UTF-8 (`chcp 65001`). |
| `--scenario <name>` | Write only this scenario. You can give this option more than one time. The program writes a scenario that you name two times only one time. |
| `--list` | Print the name and a one-line description of each scenario. The program prints nothing else. This option accepts no other argument. |

If you give no `--scenario`, the program writes each scenario.

### The scenarios

`--list` prints this text. [Files the programs read and write](../file-reference.md#scenarios) describes the same four scenarios.

```text
two-member
    two members, a load across both, a batch and a stray file; CRC-32 and SHA-1 check values
arinc615
    an ARINC 615 part with a directory for each disk (Appendix F-1)
boeing777
    a Boeing 777 load with DISK.DIR and NON_LOAD.CRC (Appendix F-2)
arinc615-boeing777
    a load both kinds of loader can use (Appendix F-3)
```

### An example

This example ran on Windows with the Release build. The folder had no `samples` folder in it:

```text
> adl_write_payloads --scenario two-member --scenario boeing777 samples
two-member: 2 members, 12 files, 1 load, 1 batch, 1 finding -> samples\two-member
    2.2.3.2: the data file DATA.LUP is not a whole number of 16-bit words
boeing777: 1 member, 9 files, 1 load, 0 batches, 2 findings -> samples\boeing777
    2.1.3: the check characters are not the ones worked out from the rest of the part number
    2.1.3: the check characters are not the ones worked out from the rest of the part number
> echo %ERRORLEVEL%
0
```

For each scenario the program prints one line:

```text
<name>: <n> members, <n> files, <n> loads, <n> batches, <n> findings -> <folder>
```

For a count of one, the program prints `1 member`, `1 file`, `1 load`, `1 batch` or `1 finding`. After that line, the program prints one indented line for each *finding*. The line gives the standard's clause and what departs from its recommendations.

The samples have findings on purpose. Some samples follow the standard's own examples (Appendix F). Those examples do not satisfy each recommendation. A finding is a warning. It does not make the program fail.

### Exit codes

| Code | Meaning |
| --- | --- |
| 0 | The program wrote, read back and verified each scenario that you requested. `--list` also ends with 0. |
| 1 | The program could not build, write, read back or verify a scenario. It wrote the scenarios before that scenario. |
| 2 | The program could not use the command line. It wrote nothing. It prints the usage text after the reason, on the error output. |

### Messages

The program prints errors on the error output. It prints the report and the list on the standard output.

| Message | Exit code | What to do |
| --- | --- | --- |
| `--scenario needs a name` | 2 | Put a scenario name after `--scenario`. |
| `unknown option <option>` | 2 | The only options are `--scenario` and `--list`. |
| `more than one output directory given` | 2 | Give one folder. |
| `no output directory given` | 2 | Give the folder to write into, or use `--list`. |
| `no scenario called <name> (see --list)` | 2 | Use a name that `--list` prints. |
| `<scenario>: cannot build: <reason>` | 1 | This is a defect in the program. It could not build the sample. Report it ([Support](../support.md)). |
| `<scenario>: cannot write <path>: <reason>` | 1 | The folder is not writable, or a `member_NNN` folder that is not empty is there. The program does not write into a folder that holds something. Remove that folder or select a different output folder. |
| `<scenario>: cannot read back <path>: <reason>` | 1 | The program could not read back what it wrote. Check the disk. If it occurs again, report it. |
| `<scenario>: does not verify: <reason>` | 1 | The program wrote the set, and the set does not pass the check. This is a defect in the program. Report it. |

This example shows the second to last case. It occurs when you run the same command two times:

```text
> adl_write_payloads --scenario arinc615 samples
arinc615: cannot write samples\arinc615\member_001: member directory exists and is not empty
> echo %ERRORLEVEL%
1
```

A different implementation of ARINC 665 reads the trees that the program writes ([What has been checked](../status.md#checked-against-another-implementation)).

## `adl_mock`

It is the mock target as a command, with no window and no Qt. [Run the mock target](mock-target.md) describes the mock target with a window. Test rigs and CI jobs use the command. A job starts it, points a data loader at its address and reads what it writes. It is a simulated target, not a real one. It has not run against real equipment.

It answers the data loader's FIND request and serves the initialization files. It runs the Information, Upload and Download operations as the window's target does. It has the faults that the window has. It has two more faults that the window has no control for: refusing with status 0x1002 and serving an initialization file of an invalid structure. The release packages hold it adjacent to the other programs ([Installing](installing.md#getting-the-programs)).

```sh
adl_mock --storage out/kept --operations 1 --json
```

It runs until it has served `--operations` operations, until `--seconds` have passed, or until you kill it. It handles no signal. When you kill it, it stops what it was doing. A loader that was in the middle of an operation times out by itself.

```text
usage: adl_mock [options]

A simulated ARINC 615A target, with no window, for test rigs and CI jobs. It is not a real
target. It listens until it has served --operations operations or --seconds have passed, or
until it is killed.

identity
  --hardware-id <text>      THW_ID, at most 15 characters (default HNPFMS)
  --position <text>         POS, at most 8 characters; THW_ID_POS is the two joined by _ (default L)
  --type-name <text>        type name in the FIND answer, at most 8 (default FMS)
  --literal-name <text>     literal name in the FIND answer, at most 20 (default "FMS LEFT")
  --manufacturer <text>     manufacturer code in the FIND answer, at most 3 (default HNP)
  --part <hardware>:<part number>[:<amendment>[:<designation>]]
                            a part to report in the configuration, repeated for more

files
  --holds <folder>          the files it holds for a download (default: one demonstration file)
  --storage <folder>        where uploads are stored (default: served and not kept)

network
  --address <ipv4>          the local address (default 127.0.0.1; 0.0.0.0 is every interface)
  --tftp-port <n>           (default 59)
  --find-port <n>           (default 1001)

pace
  --think-time-ms <n>       0 to 60000 (default 1000)
  --status-period <seconds> 0 to 3600 (default 4)

faults (all off by default)
  --wait-first <seconds>    answer the first request with WAIT
  --wait-every <seconds>    answer every request with WAIT
  --refuse <operation>      refuse information, upload, download-media or download-operator
  --refuse-code <code>      refuse with 0x1000 (default) or 0x1002; needs --refuse
  --invalid-init-file       serve an initialization file of an invalid structure
  --drop-status-every <n>   lose every nth status file
  --corrupt-served          flip a bit in the files it serves
  --wrong-checksum          write a wrong check value option
  --abort-after <n>         abort (0x1003) after n status files
  --silent                  say nothing after the first status file; needs --seconds
  --scenario <file>         take the faults from a scenario file, which says which happens when
                            (instead of the fault options above); see the guide
  --scenario-actions        print the actions a scenario file may use, one for each line, and exit

stopping
  --operations <n>          stop after n operations (a refused one counts)
  --seconds <n>             stop after n seconds

output
  --json                    one JSON object a line, for a program to read
  --help, --version

exit codes: 0 stopped as asked, 1 the run failed, 2 wrong usage, 3 a folder cannot be used,
4 a port cannot be opened, 5 a scenario file cannot be used
```

### The options

Write an option as `--name value`. A value is not a list with commas. If an option accepts more than one value (`--part`), give the option one time for each value.

| Option | Meaning | Default |
| --- | --- | --- |
| `--hardware-id <text>`, `--position <text>` | The target's identity. `THW_ID_POS` is the two values joined by `_`. It names the protocol files. Use letters, digits, `.`, `_` and `-` only. The limits are 15 and 8 characters. | `HNPFMS`, `L` |
| `--type-name <text>`, `--literal-name <text>`, `--manufacturer <text>` | The remaining part of the FIND answer. The limits are 8, 20 and 3 characters. | `FMS`, `FMS LEFT`, `HNP` |
| `--part <hardware>:<part number>[:<amendment>[:<designation>]]`, repeatable | The hardware and parts that the Information operation reports. The parts of one piece of hardware share its name. The serial numbers are `SN-0001`, `SN-0002` and so on, in the order in which the hardware is first named. A part with no designation has its hardware as designation. | The engine's own list |
| `--holds <folder>` | The files it holds for a download. These are the files directly in the folder. The program reads them one time, when it starts. | A demonstration file, `DEMO.TXT` |
| `--storage <folder>` | Where uploads are stored, as `<folder>/<load part number>/<file name>`. The program makes the folder if it is not there. | None: uploads are served and not kept |
| `--address <ipv4>` | The local address it listens on. `0.0.0.0` is all interfaces | `127.0.0.1` |
| `--tftp-port <n>`, `--find-port <n>` | The ports | 59, 1001 |
| `--think-time-ms <n>`, `--status-period <seconds>` | The pace. The first is 0 to 60000 ms before it starts work. The second is 0 to 3600 s between status files. | 1000, 4 |
| `--wait-first <seconds>`, `--wait-every <seconds>` | Answer the first request, or each request, with WAIT for that many seconds (1 to 65535) | Off |
| `--refuse <operation>` | Refuse that operation: `information`, `upload`, `download-media` or `download-operator` | Off |
| `--refuse-code <code>` | Refuse with `0x1000` (denied) or `0x1002` (not supported). Use it with `--refuse` | `0x1000` |
| `--invalid-init-file` | Serve an initialization file of an invalid structure | Off |
| `--drop-status-every <n>` | Lose each nth status file (not the first or the last) | Off |
| `--corrupt-served` | Flip a bit in the files it serves | Off |
| `--wrong-checksum` | Write an incorrect check value option | Off |
| `--abort-after <n>` | Abort (0x1003) after n status files | Off |
| `--silent` | Say nothing after the first status file, so the loader waits until its 13 second time-out. The operation does not end, so it must have `--seconds`. | Off |
| `--scenario <file>` | Get the faults from a scenario file, which says which fault occurs when. It replaces the fault options, and you cannot give it with one of them. [Scenarios for the mock target](mock-scenarios.md) describes the file. A scenario with a step that goes silent must have `--seconds`. | Off |
| `--scenario-actions` | Print the words that `action` can have in a scenario file, one for each line, and end with exit code 0. It starts nothing and opens nothing. The first of `--help`, `--version` and `--scenario-actions` decides. | |
| `--operations <n>`, `--seconds <n>` | Stop after n operations (a refused one counts), or after n seconds | Run until killed |
| `--json` | One JSON object a line | One plain line an event |
| `--help`, `--version` | `--help` prints the usage. `--version` prints `adl_mock <version> events 1`. | |

Write a folder as the system writes it, with all characters that the system accepts. The program gets its arguments as UTF-8. It does not lose a letter that is not in the system's code page.

If you give no folder with `--holds`, the one file it holds says: *The mock target serves the files it holds from the folder given with --holds in a download. Put files there and ask for them by name.*

### What it writes

Standard output contains the events and nothing else. Standard error contains everything that is not a result. These are a usage error, a file that the program failed to store, and the reason that a run failed. The program writes each event as one line and flushes it when the event occurs.

By default a line is for a person: the seconds since the program started, the name of the event and `key=value` pairs.

```text
0.003 started program=adl_mock version=1.0.0 events=1 thw_id_pos=HNPFMS_L address=127.0.0.1 find_port=1001 tftp_port=59 faults=none scenario_features=wait,refuse,invalid_init_file,drop_status_file,abort,silent,corrupt_served,wrong_checksum,delay,drop_datagram,duplicate_datagram,reorder_datagram
1.210 operation_began operation=information
1.211 progress operation=information percent=0
5.730 operation_ended operation=information status=3 status_name=completed refused=false
5.731 stopped reason=operations operations=1
```

With `--json`, a line is one JSON object in UTF-8, for a program to read. `"event"` is the first key. `"t"` is the second key, the seconds with three decimals. On Windows the standard output is a text stream, and each line ends in a carriage return and a line feed. A reader that splits at the line feed and ignores a carriage return at the end of a line reads the two types of line.

The events are `started`, `operation_began`, `progress`, `upload_received`, `operation_ended`, `scenario_step` and `scenario_datagram` (only with `--scenario`, see [Scenarios for the mock target](mock-scenarios.md#running-adl_mock-with-a-scenario)) and `stopped`. [The mock target](../mock-target.md#output) lists the keys of each event. It also says what a reader does with a key or a format number that it does not know.

### Exit codes

| Code | Meaning |
| --- | --- |
| 0 | It stopped as asked (`--operations` served, `--seconds` passed), or printed `--help`, `--version` or `--scenario-actions` |
| 1 | The run failed: the platform did not start, or waiting on the network failed (`stopped` says `error`) |
| 2 | Incorrect usage. Nothing was started |
| 3 | A folder cannot be used: `--holds` is not a folder or cannot be read, or `--storage` is not a folder and cannot be made |
| 4 | A port cannot be opened: it is in use, or must have a privilege |
| 5 | The scenario file given with `--scenario` cannot be read or is refused. The sentence on standard error says why ([the page of scenarios](mock-scenarios.md#a-file-that-is-refused)) |

On exits 2, 3, 4 and 5 the program writes no event, because the target did not start.

### Messages

Each message is one line of standard error, after `adl_mock: `. A usage error ends with the line `try 'adl_mock --help'`.

| Message | Exit code | What to do |
| --- | --- | --- |
| `unknown option <option>` | 2 | The options are the ones the usage text lists |
| `unexpected argument <argument>` | 2 | Each option starts with `--`, and a value follows its option |
| `<option> is given twice` | 2 | Give each option one time. Only `--part` can be repeated |
| `<option> needs a value` | 2 | Put the value after the option |
| `<option> takes a whole number from <low> to <high>` | 2 | Give a number in the range the option has in the table above |
| `--hardware-id takes 1 to 15 printable ASCII characters` | 2 | The same type of message for `--type-name`, `--literal-name` and `--manufacturer`, and `--position` (0 to 8), with their own limits |
| `<option> takes letters, digits, '.', '_' and '-' (it is part of file names)` | 2 | Use only those characters in `--hardware-id` and `--position` |
| `--part takes <hardware>:<part number>[:<amendment>[:<designation>]]` | 2 | Write the part in that form |
| `the hardware of --part takes 1 to 254 printable ASCII characters` | 2 | Give the hardware a name of that length |
| `the part number of --part takes 1 to 254 printable ASCII characters` | 2 | The same for the part number |
| `the amendment of --part takes 0 to 254 printable ASCII characters` | 2 | The same for the amendment. It is optional |
| `the designation of --part takes 1 to 254 printable ASCII characters` | 2 | The same for the designation. If you leave it out, the designation is the hardware's name |
| `the parts given with --part do not fit in a configuration list` | 2 | Give fewer parts, or shorter names |
| `<option> needs a folder` | 2 | `--holds` and `--storage` take a folder, not an empty text |
| `--address takes an IPv4 address such as 127.0.0.1` | 2 | Write four numbers from 0 to 255 with dots between them |
| `--refuse takes information, upload, download-media or download-operator` | 2 | Name one of the four operations |
| `--refuse-code takes 0x1000 or 0x1002` | 2 | Use one of the two codes |
| `--refuse-code needs --refuse` | 2 | Say which operation to refuse |
| `--wait-first and --wait-every cannot both be given` | 2 | Give one of them |
| `--silent needs --seconds, because the operation never ends` | 2 | Say for how many seconds it runs |
| `--scenario needs a file` | 2 | `--scenario` takes the path of a file, not an empty text |
| `--scenario cannot be used with <option>: the scenario sets the faults` | 2 | Take the fault option out, or put the fault in the scenario |
| `--scenario with a step that goes silent needs --seconds, because the operation never ends` | 2 | Say for how many seconds it runs, as `--silent` needs |
| `--scenario <file>: <sentence>` | 5 | The file cannot be read, or it is not a scenario this version can use. The sentence says which step and what is incorrect: [A file that is refused](mock-scenarios.md#a-file-that-is-refused) lists them |
| `the hardware ID and position make <name>, which is not a name every system can use for a file` | 2 | Select a different `--hardware-id` or `--position`. The protocol files take their names from them |
| `--holds <folder>: <reason>` | 3 | The folder is not there, is not a folder, or cannot be read. The reason is the system's reason. The program says `not a folder` when the path is a file |
| `--storage <folder>: <reason>` | 3 | The folder cannot be made or is not a folder |
| `the FIND port could not be bound: <reason>` | 4 | The port is in use, or must have a privilege. The reason is `port <n>: ` and the system's name for the error. When that name is `permission denied`, the reason ends `(a port below 1024 may need extra privilege; see Troubleshooting)`. On Linux and macOS, give `--find-port` a high port, and give the loader the same port |
| `the TFTP port could not be bound: <reason>` | 4 | The same, for `--tftp-port` |
| `the platform could not start (<reason>)` | 1 | The system did not give the program the necessary services. Report it ([Support](../support.md)) |
| `waiting on the network failed` | 1 | The run ended in the middle: `stopped` says `error`. Start it again |

These come while it runs, and do not end it:

| Message | What to do |
| --- | --- |
| `there is no storage folder` | A defect in the program: report it |
| `the storage folder could not be made: <reason>` | The folder given with `--storage` is gone or cannot be written. The upload is not kept |
| `the load's folder could not be made: <reason>` | The same, for the folder of the load under it |
| `<file> was not stored: not a safe file name` | The loader sent a name that is not plain ASCII letters, digits, `.`, `_` and `-`, or is not a portable name. The other files of the upload are kept |
| `<file> could not be written to the storage folder` | The disk is full or not writable. The other files are kept |
| `an upload could not be stored` | Report it, with the lines before it |

### On one computer

FIND always uses port 1001. Two programs on one computer cannot share that port reliably. So a loader on the same computer names the target by its address, as the window's loader does. On Linux and macOS, privileges can be necessary for ports below 1024 (59 and 1001). Give `--tftp-port` and `--find-port` high ports, and tell the loader the TFTP port.

The default address, `127.0.0.1`, listens on this computer only. It causes no firewall prompt. A rig that uses the network gives `--address 0.0.0.0` (or the address of one interface).

Some targets can run on one computer. The engine writes some of its datagrams from ports of its own. These ports start at 40000, on the address that the target listens on. So two targets on one address use the same ports, and this causes problems.

Give each target its own address (`127.0.0.2`, `127.0.0.3` and so on). Each address has port 59 and port 1001. The program loses a datagram that it cannot send because its port is in use. UDP lets this occur. The loader's operation then times out.

## `adl_make_set`

`adl_make_set` makes a media set from a description file, with no window, and says what a media set holds. It is for a build or a script that makes the same media set again from a file. It is also for a program that uses the facts of a set. It is in the release packages adjacent to the other programs ([Installing](installing.md#getting-the-programs)). It has three commands, which are separate on purpose:

```text
usage: adl_make_set make <description> --output <folder> [--source-root <folder>] [--json]
       adl_make_set verify <folder> [--json]
       adl_make_set inspect <folder> [--json]
       adl_make_set --help
       adl_make_set --version

make reads a description file and writes the media set it describes to --output, reads it back and
verifies it, and only then puts it in place. verify checks a media set folder, and inspect says
what one holds. With --json the result is JSON on standard output.
```

| Command | What it does | What it writes |
| --- | --- | --- |
| `make <description> --output <folder>` | Reads the description file ([the description](../file-reference.md#the-media-set-description)) and the files it names. Builds the set and writes it adjacent to `--output`. Reads it back and checks it with the loader's own check. Then moves it into place | The media set folder |
| `verify <folder>` | Runs the loader's own check on a media set folder, the check that the loader runs when you select a folder | Nothing |
| `inspect <folder>` | Reads a media set. It can be a set that `make` did not write. Gives all the data for a comparison or a list of its contents ([the inspection](../file-reference.md#the-media-set-inspection)) | Nothing |

It does what the media set generator's window does, without the window. It makes the sets with the same procedure and the same rules for names and part numbers. The loader reads what it makes. The output for a description is the same bytes on each run and each desktop.

### The options

| Option | Commands | What it does |
| --- | --- | --- |
| `<description>` | `make` | The description file. Give it one time |
| `<folder>` | `verify`, `inspect` | The media set folder: the one that has `member_001` in it. Give it one time |
| `--output <folder>` | `make`, required | The folder that becomes the media set. The program makes it, with its parents, if it is not there. If it is there, it must be empty. The program uses an empty folder that is there. It refuses a folder with anything in it and does not touch it. The generator's window adds `_2` to a name that is taken. This command does not, so that a program knows where the set is |
| `--source-root <folder>` | `make` | The folder that a file's `source` in the description is relative to. The default is the folder that holds the description file |
| `--json` | all | Write the result as JSON on standard output ([below](#what-adl_make_set-writes)). Without it, some plain lines |
| `--help` | | Print the usage and exit with 0 |
| `--version` | | Print `adl_make_set <version> events 1` and exit with 0 |

A path or a name in an argument can have all characters in it, on Windows as elsewhere (accented letters, Japanese, an emoji). The program gets its arguments as Unicode. It prints a path as UTF-8. A Windows console shows UTF-8 correctly when you set it to UTF-8 (`chcp 65001`).

No command handles a signal. If you stop `make`, it stops its work and a folder `<output>.writing` stays adjacent to the output. You can delete that folder. The next run uses `<output>.writing_2` and so on.

### What `make` does

1. It reads the description. It checks the description's limits and each rule before it reads anything from the disk. It says each thing that is incorrect, with its place in the file.
2. It checks that `--output` is free. A folder with anything in it ends the run with exit code 4. This occurs before the program reads the files.
3. It reads all of each source file and counts the bytes.
4. It builds each load and the set, and writes the members to `<output>.writing` adjacent to the output.
5. It reads that folder back and checks it as the loader does. It checks each file, each CRC and each check value. If the set does not read, or is not the one described, the program removes it. The run ends with exit code 1.
6. It moves the set into place. The set is in `--output`, complete and checked, or it is not there. A failure after step 4 removes what the program wrote. The program tells you if a file stays there.

### What `adl_make_set` writes

Without `--json`, `make` and `verify` write one line for the set. The line has the form that `adl_write_payloads` uses: `<part number>: <n> members, <n> files, <n> loads, <n> batches, <n> findings -> <folder>`. Then they write one indented line for each finding ([Findings of the media set check](findings.md)). For a count of one, the program writes `1 member`, `1 file`, `1 load`, `1 batch` or `1 finding`.

`inspect` writes that line. Then it writes one line for each load, `load <part number> (<header file>, member <n>): <n> data files, <n> support files`, and one line for each finding. These lines are for a person and are not a format.

A failure is one sentence on the error output: `adl_make_set: ` and the sentence. The program writes nothing on standard output.

With `--json`, `make` and `verify` write JSON lines on standard output and nothing else. Each line is one object in UTF-8, ended by a line feed. The program writes each line when the event occurs. On Windows a carriage return can come before the line feed, and a reader accepts the two.

Each event has `event` first and `t` second. `t` is the seconds since the program started, with milliseconds. A reader ignores a key that it does not know. The first event is `started` and the last is `finished`. The `exit_code` of `finished` is the program's exit code.

| `event` | Command | When | Keys adjacent to `event` and `t` |
| --- | --- | --- | --- |
| `started` | the two | First | `program`, `version`, `events` (the number of this format of events, 1), `command` (`make` or `verify`), `description` and `output` for `make`, or `folder` for `verify`. These three keys are as they were given. A reader refuses an `events` number that it does not know |
| `description_read` | `make` | The description is valid | `media_set_part_number`, `members`, `loads` (the count), `files` (the count of source files), `batch` (`true` or `false`) |
| `progress` | `make` | While the source files are read | `percent`: full percent of the bytes read. There is at most one event for each value. The value does not go down |
| `set_written` | `make` | The members are on disk, before they are checked | `members`, `files` (each file on each member, the lists included), `bytes` (the size of all of them) |
| `media_set_checked` | the two | The loader's check found the set good | `path` (`--output` or the folder given), `part_number`, `members`, `loads` (the count) and `batches` (the count). `files` is each file on each member. `findings` is a list of sentences `clause: message` |
| `log` | the two | Any time | `severity` (`info`, `note`, `warning` or `error`) and `text`. `make` writes a `note` when it uses an empty output folder that is there, and an `error` for each thing that is incorrect in a description |
| `finished` | the two | Last | `result` (`completed` or `failed`), `reason`, `detail` (one English sentence), `exit_code`, `output`, `members`, `files` and `finding_count`. For `make`, `output` is the folder when it completed, and `null` otherwise. `members`, `files` and `finding_count` are `null` when no set was read |

For `make`, the program writes `media_set_checked` before it moves the set into place. **The set is in `--output` only when `finished` says `completed`.** Incorrect usage writes no events. It writes one sentence and the usage on the error output, and the exit code is 2.

`inspect --json` does not write events. It writes one JSON object on one line. The object has its own `format`, `kind`, `result`, `reason` and `exit_code`, and it holds the facts of the set. A folder that is not a media set gives the same object with the failure in it. [The media set inspection](../file-reference.md#the-media-set-inspection) gives each key.

### Exit codes of `adl_make_set`

| Code | `reason` | Meaning |
| --- | --- | --- |
| 0 | `completed` | Done. A finding, a place where the set departs from the standard's recommendations, does not stop it |
| 1 | `set_invalid` | The set does not read or does not verify. For `make`, this is the set that the program wrote, and the program keeps nothing. For `verify` and `inspect`, it is the folder given. For these two commands, this is the result that they must report |
| 2 | `usage` | The command line cannot be used. Nothing was written and there are no events |
| 3 | `description_invalid`, `source_unreadable`, `folder_unreadable` | An input cannot be used: the description file, a source file that it names, or the folder given to `verify` or `inspect` |
| 4 | `output_exists` | `--output` is there and is not an empty folder. Nothing was touched |
| 5 | `local_error` | One of these occurred. The computer ran out of memory, or the disk is full. The program could not make or write a folder, move the set into place, or write standard output |

`reason` is one word for a program to read. `detail` is the sentence for a person. The `exit_code` in `finished` is the exit code that the program ends with.

### Messages of `adl_make_set`

The program prints a sentence on the error output (or in `detail` and in a `log` event with `--json`) for each of these. `<where>` is a place in the description, written as the reader found it: `loads[1].files[0].source`. The places are `format`, `kind`, `media_set.part_number`, `media_set.members`, `media_set.files_check`, `media_set.files_list_check`, `loads[n].part_number`, `loads[n].header_file`, `loads[n].type`, `loads[n].target_hardware_ids`, `loads[n].check`, `loads[n].files`, `loads[n].files[n].source`, `loads[n].files[n].name`, `loads[n].files[n].kind`, `loads[n].files[n].check`, `batch.part_number`, `batch.file_name`, `batch.comment` and `batch.targets`. `[n]` stands for the number of an entry of a list, counted from 0.

**Wrong usage (exit code 2)**

| Message | What to do |
| --- | --- |
| `no command given (make, verify or inspect)` | Start with the command. |
| `unknown command <word>` | The commands are `make`, `verify` and `inspect`. |
| `unknown option <option>` | The options are `--output`, `--source-root`, `--json`, `--help` and `--version`. |
| `<option> needs a value` | Put the folder after `--output` or `--source-root`. |
| `--output is given twice`, `--source-root is given twice` and `--json is given twice` | Give each of these options one time. |
| `make takes one description file` | Give `make` the description file, one time. |
| `verify takes one folder` and `inspect takes one folder` | Give the media set folder, one time. |
| `make needs --output` | Say where to make the set. |
| `--output is not for verify` and the like (`--source-root is not for inspect`) | These two options are for `make`. |

**The description (exit code 3, `description_invalid`)**

| Message | What to do |
| --- | --- |
| `Cannot read <path>.` | The description file is not there or cannot be read. |
| `<path> is larger than 4 MiB.` and `The text is larger than 4 MiB.` | A description is at most 4 MiB. |
| `The text is not JSON that this program reads: a key given twice, a comment, a trailing comma, a byte order mark, text after the value, a control character in a string, bytes that are not UTF-8 or a value nested more than eight deep are refused.` | The text is not JSON, or it has one of the things that are refused. The reader says no more than that, and not where. |
| `The description is not an object.` | The file holds a list, a string or a number. It must be an object. |
| `<where>: this key is not known.` | The key is mistyped or is not in the format ([the keys](../file-reference.md#the-keys)). |
| `<where>: this key is missing.` (for the top level: `format: this key is missing.`, `kind: this key is missing.`, `media_set: this key is missing.` and `loads: this key is missing.`) | A key that is necessary is not there. |
| `<where>: expected an object.` and `<where>: expected a list.` | The value is of a different type. |
| `<where>: expected a list of <a> to <b> entries.` | A list is empty or too long. |
| `<where>: expected a string of 1 to <n> bytes.` | A text is empty or too long, or is not text. |
| `<where>: expected a whole number from <a> to <b>.` | A number is a fraction, is not in its range, or is not a number. |
| `<where>: expected one of none, crc8, crc16, crc32, md5, sha1.`, `<where>: expected one of data, support.` and `<where>: expected one of OPS, NDB, ADB, TST, or an object with description and id.` | A word is not one of those the format has: a check type, a type of file, or a load type. |
| `<where>: expected printable ASCII characters.` | A load type description or a batch comment has a character that is not printable ASCII. |
| `<where>: this source path is not a relative path written with /.` | A `source` is absolute, has a `\` or a `:`, has an empty part or a part `.`, or ends in `/`. Write it relative, with `/` between its parts, and use `--source-root` to say where it starts. |
| `format <n> is not one this program reads (it reads format 1).` | The description is of a different format. |
| `format: expected a whole number.` | `format` is not a number. |
| `kind: expected one of adl-media-set-description.` | The file is not a media set description. |
| `More than 20000 files in all.` | A description names at most 20000 files. |
| `<where>: <clause>: <what the standard recommends>` | A name or a part number breaks a rule that the generator's window marks too. The message gives the clause of ARINC 665-3 and what it asks, as in [Findings of the media set check](findings.md). |
| `<where>: this name will not work on every system.` | A name has a character that a folder name cannot hold on each system. Or it ends in a dot or a space. Or it is a device name such as `CON`. |
| `<where>: another file of this load has this name.` | Two files of a load have names that are different only in capitals. |
| `<where>: another load has this part number.` and `<where>: another load has this header file name.` | Two loads have the same part number or header file name. |
| `<where>: this hardware id is given twice.` | A target hardware ID is repeated in a load. |
| `<where>: the load has no data file.` | A load has only support files. |
| `<where>: the media set part number is empty` and the like (`the load part number is empty`, `the header file name is empty`, `the batch part number is empty`, `the batch file name is empty`, `the name is empty`) | A text that must be given is empty. |
| `<where>: the number of members is not from 1 to 255.` and `<where>: the set has no load.` | The set is not in the limits of a media set. |
| `<where>: the batch names no target.` and `<where>: the target gets no load.` | A batch must name a target, and each target must name a load. |
| `<where>: no load of the set has this part number.` | A batch target names a load that the description does not have. |
| `The load could not be built: <reason>.` and `The media set could not be built: <reason>.` | The ARINC 665 library refused what was described, for the reason it gives. |

**The files and the folders (exit codes 3, 4 and 5)**

| Message | Exit code | What to do |
| --- | --- | --- |
| `Cannot read <path>.` | 3 (`source_unreadable`) | A file the description names is not there, is a folder, or cannot be read. |
| `<path> is too large to be read into memory.` | 3 (`source_unreadable`) | The file is too large for this computer to hold, with the others, while the set is made. A set must have about three times the size of its files in memory. |
| `<folder> is not a folder, or cannot be read.` | 3 (`folder_unreadable`) | The folder given to `verify` or `inspect` is not there or is a file. |
| `<folder> is there already and is not an empty folder.` | 4 (`output_exists`) | `--output` is taken. Give a different folder, or remove what is there. |
| `The media set could not be written below <folder> (<what the system said>).` | 5 (`local_error`) | A folder could not be made or written, or the disk is full. |
| `The media set could not be written below <folder>: <reason> (<path>).` | 5 (`local_error`) | A file could not be written. What had been written is removed. |
| `Too many unfinished sets (<name>.writing...) are beside the output.` | 5 (`local_error`) | There are a hundred folders `<output>.writing` and so on adjacent to the output. Runs that were stopped left them. Delete them. |
| `The media set could not be put in place at <folder> (<what the system said>).` | 5 (`local_error`) | The completed set could not be moved to `--output`. |
| `Nothing was kept: what had been written was removed.` | | Said after a failure that came after the writing started: nothing is left of the set. |
| `What had been written could not be removed, and is still in <folder>.` | | Said when the folder `<output>.writing` could not be removed. Remove it. |
| `The computer ran out of memory while the media set was being made.` | 5 (`local_error`) | Make a smaller set, or close other programs. |
| `The media set could not be made: <reason>.` and `The job was stopped.` | 5 (`local_error`) | An unusual condition. Report it. |
| `The empty folder <folder> was taken over.` | | A `note`: `--output` was an empty folder, and the set is in it. |
| `Standard output could not be written.` | 5 (`local_error`) | The program that reads standard output has gone. |

**The set (exit code 1, `set_invalid`)**

| Message | What to do |
| --- | --- |
| `The written media set could not be read back: <reason> (<path>).` | The set that `make` wrote could not be read from the disk. Nothing is kept. Try again, and check the disk. |
| `The written media set does not verify: <reason>.` | The set that `make` wrote has a file or a check value that does not verify. Nothing is kept. This is a fault of the program or the disk: report it. |
| `The written media set is not the one described: <what>.` | What was read back is not what the description says (a part number, a number of members or loads or files). Nothing is kept. Report it. |
| `The media set could not be read: <reason> (<path>).` and `The media set could not be read: <reason>.` | `verify` or `inspect` could not read the folder as a media set, or the set does not verify. The reason is the loader's: the same as when it refuses the folder. |

These are the plain lines of success. `Media set <part number> written and verified: <n> members, <n> files, <n> findings.` is the `detail` of a `make` that completed. `Media set <part number> verified: ...` is the `detail` of `verify`. `Media set <part number> read: ...` is the `detail` of `inspect`.

### An example

A description and its files are in `sets/`, as in [the description](../file-reference.md#the-media-set-description). In this example, `make` runs with `--json` on Windows, with the Release build. Then `verify` checks the same set:

```text
> adl_make_set make sets\acm.json --output out\ACM-SET-0001 --json
{"event":"started","t":0.000,"program":"adl_make_set","version":"1.0.0","events":1,"command":"make","description":"sets\\acm.json","output":"out\\ACM-SET-0001"}
{"event":"description_read","t":0.010,"media_set_part_number":"ACM-SET-0001","members":2,"loads":2,"files":4,"batch":true}
{"event":"progress","t":0.014,"percent":82}
{"event":"progress","t":0.014,"percent":87}
{"event":"progress","t":0.015,"percent":91}
{"event":"progress","t":0.015,"percent":100}
{"event":"set_written","t":0.059,"members":2,"files":13,"bytes":2444}
{"event":"media_set_checked","t":0.086,"path":"out\\ACM-SET-0001","part_number":"ACM-SET-0001","members":2,"loads":2,"batches":1,"files":13,"findings":["2.2.3.2: the data file APPCODE.LUP is not a whole number of 16-bit words","2.2.3.2: the data file NAVDATA.LUP is not a whole number of 16-bit words"]}
{"event":"finished","t":0.090,"result":"completed","reason":"completed","detail":"Media set ACM-SET-0001 written and verified: 2 members, 13 files, 2 findings.","exit_code":0,"output":"out\\ACM-SET-0001","members":2,"files":13,"finding_count":2}
> echo %ERRORLEVEL%
0
> adl_make_set verify out\ACM-SET-0001
ACM-SET-0001: 2 members, 13 files, 2 loads, 1 batch, 2 findings -> out\ACM-SET-0001
    2.2.3.2: the data file APPCODE.LUP is not a whole number of 16-bit words
    2.2.3.2: the data file NAVDATA.LUP is not a whole number of 16-bit words
```

The two findings come from a recommendation of the standard: the size of a data file must be a whole number of 16-bit words. The two files have 81 and 5 bytes. A finding does not stop anything.

Running `make` again with the same `--output` ends with exit code 4, because the set is there:

```text
> adl_make_set make sets\acm.json --output out\ACM-SET-0001
adl_make_set: out\ACM-SET-0001 is there already and is not an empty folder.
> echo %ERRORLEVEL%
4
```

## `adl_load`

It runs one ARINC 615A operation on one target, or looks for targets, with no window. It is for scripts and other programs. It writes what it does as lines of JSON that a program can read. Its exit code says how the operation ended. It does what the loader's window does for one target (an Information operation, an upload, a download, FIND).

The release packages hold it adjacent to the other programs ([Installing](installing.md#getting-the-programs)). Its text is English only, in each language. [The command adl_load](../load-command.md) is the page for programmers. It lists each event, each key of the record and how the tests hold them.

```text
usage:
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

Runs one ARINC 615A operation on one target, or looks for targets, with no window.
Options are written "--name value"; an option that takes several values is given
several times (--load A --load B).

  find          Broadcasts a FIND request and lists the targets that answer
                (--seconds, default 3, is how long it listens).
  information   Asks the target for its configuration.
  upload        Reads and checks the media set, then sends the loads: --load names
                them by part number, --all-loads takes every load of the set.
  download      Fetches files into a new folder inside --into. --file names the files;
                --pick and --pick-all let the target list its files first and choose
                from the list (--pick-all takes all of them).
  serve         Holds the loader's port once and runs operations on several targets at
                once, for a program to drive. Requests are lines on standard input, with
                the fields separated by one tab: "run <id> <command and its options>",
                "cancel <id>" and "stop". Events are JSON lines, each with the id of its
                operation. --max-operations (1 to 64, default 8) is how many run at once.
                It listens on every interface unless --local-address says which.

  --json        Write one JSON object per line on standard output, one for each event,
                instead of a line for a person to read.
  --record      Write the operation record, a JSON file, when the operation ends.
  --scenario    Do something wrong on purpose, as a scenario file says (a file of JSON), so
                that the way a target reacts can be seen. The file is read and checked first,
                and a file that is refused is an exit code 5. The events say what the loader
                did and when. Without the option the loader does nothing of the kind.
  --control-port, --target-port, --local-address
                The port the loader listens on (default 59), the port the target
                listens on for the request that starts an operation (default 59;
                another is for a simulated target that cannot have 59) and the
                interface the sockets use (default: the loopback address for a
                target on this computer, every interface otherwise).

Exit codes: 0 completed, 1 the operation ran and failed, 2 wrong usage, 3 the media set
could not be read or changed after it was checked, 4 the target did not answer, 5 a
local error (a port, a folder, the record file or the scenario file). serve: 0 it
stopped as asked, whatever happened to its operations, 2 wrong usage, 5 the port could not
be opened or standard output could not be written.
The text is English. Killing the program abandons the operation and the target times
out by itself.
```

Write an option as `--name value`, with a space. If an option accepts more than one value, give the option one time for each value. The program accepts a value that starts with `--` as the next option. So write a folder or a name that starts with these characters as `./--name`.

| Option | What it does |
| --- | --- |
| `--target <ipv4>` | The target's address, four numbers of 0 to 255 separated by dots. |
| `--position <THW_ID_POS>` | The target's `THW_ID_POS` as it names itself, for example `HNPFMS_L`. It has 1 to 240 characters. None of the characters is a control character, a slash or a backslash. For a download, no character is one that a folder name cannot hold. The download folder gets its name from the `THW_ID_POS`. |
| `--media-set <folder>` | An upload: the folder of the media set, as the media set generator writes it. The program reads and checks it before it asks the target anything. The read of a large set is slow. The program writes nothing until it has read the set. |
| `--load <part number>` | An upload: a load of the media set, by part number. Give it one time for each load. They are sent in the order given. |
| `--all-loads` | An upload: each load of the media set. |
| `--into <folder>` | A download: the folder to write into. The program makes a folder of its own, `DNLD_DATA_<THW_ID_POS>_<number>`, in it. |
| `--file <name>` | A download in which you name the files. Give it one time for each file. A name is a plain file name, without a path. |
| `--pick <name>` | A download in which the target lists the files it holds, and the command selects from that list. Give it one time for each file to download. A name that the target does not list is a failure. The command continues to download the files that the target does list. |
| `--pick-all` | The same, but it downloads each file that the target lists. |
| `--seconds <n>` | `find`: how long to listen, 1 to 3600 seconds. The default is three, as in the window. |
| `--local-address <ipv4>` | The interface the sockets use. By default the loopback address for a target on this computer, and each interface for a different target. |
| `--control-port <n>` | The port the loader listens on for what the target sends, 1 to 65535. The default is 59. A target on this computer holds port 59 itself, so the loader must have a different port. |
| `--target-port <n>` | The port the target listens on for the request that starts an operation, 1 to 65535. The default is 59, the standard's port. A real target uses it. Use a different port for a simulated target that cannot have 59. An example is a system that keeps low ports for privileged programs, or some targets on one address. The loader tells the target its own port in the request when one of the two ports is not 59. So `--target-port` alone is sufficient. `--control-port` is only for moving the loader's port. `find` does not have it. |
| `--max-operations <n>` | `serve`: how many operations run at the same time, 1 to 64. The default is 8. |
| `--json` | Write one JSON object on a line for each event on the standard output, and nothing else there. Without it each event is one plain line for a person to read. |
| `--record <file>` | Write the operation record, a JSON file, when the operation ends, whatever the outcome ([Files the programs read and write](../file-reference.md#the-operation-record)). The folder it goes into must be there. `find` writes no record. |
| `--scenario <file>` | `information`, `upload` and `download`: the loader does something incorrect on purpose, as a scenario file says. This shows how a target reacts ([the loader's scenario file](../file-reference.md#loader-scenario-file)). The program reads and checks the file before it opens a port or a folder or writes an event. A file that cannot be used gives exit code 5. `find` and `serve` do not have the option, and a `serve` request does not accept it. Without the option the loader does not do this. |

`--help` prints the usage and `--version` prints one line, `adl_load <version> events 1`, and the two end with 0.

Each event has `event` first and `t` second. `t` is the seconds since the program started. The events are `started` (first), `target_found`, `media_set_checked`, `log`, `configuration`, `progress`, `file_list`, `file_received` and `finished` (last). With `--scenario` there is also `scenario_step`.

`finished` contains the `result` (`completed` or `failed`), the `reason`, the `status_code` that the target last reported (or `null`), a `detail` sentence and the `exit_code`. The reasons are `completed`, `target_refused`, `target_aborted`, `load_failed`, `missing_files`, `checksum_mismatch`, `protocol_error`, `aborted`, `usage`, `media_set_unreadable`, `media_set_changed`, `no_answer` and `local_error`.

If you kill `adl_load`, it stops the operation. A target that was in an operation times out by itself. One `adl_load` is one operation on one target, with no retries. [`adl_load serve`](#adl_load-serve-one-loader-several-targets) runs some operations from one process.

### `adl_load --scenario`: faults on purpose

A supplier of a target can make the loader misbehave. The loader does this at the moments that the file says, and the same on each run. This shows how the target reacts.

The loader's side of a session is the datagrams that it sends. A scenario file says which datagrams to lose, repeat, delay, hold, damage or replace. It also says when the loader is to stop sending or to abort. [The loader's scenario file](../file-reference.md#loader-scenario-file) describes the file and what each action does. The file is the sibling of the file that `adl_mock --scenario` reads ([Scenarios for the mock target](mock-scenarios.md)). It has the same top level, the same moments and the same random numbers.

The commands do not say that a target is correct or incorrect. They say what the loader did and when, and how the operation ended. The person who reads them judges what the target did.

With `--scenario` the program reads and checks the file first, and also writes these:

| Event | What it says |
| --- | --- |
| `started` | `scenario` is the file as it was given. `scenario_steps` is how many steps it has. `scenario_seed` is a number, or `null` when the file has none. The program writes these keys after the others. |
| `scenario_step` | A step of the file did its action. `step` is its number in the file, from 1. `trigger` (`request`, `status_file` or `after_ms`) and `at` (the number of the request or status file, or the milliseconds) say what put the step in effect. `operation` is `information`, `upload`, `download_media_defined` or `download_operator_defined`. `action` is the step's action. `applied` is `true`. `datagram` (`request`, `option_ack`, `ack`, `data` or `error`), `file`, `block` and `to` say which datagram the step acted on. `to` is the address and port that the datagram was for. Each of the four is `null` where it does not apply. All four are `null` for `abort` and `silent`. Then the event has the one number that the action used. It has the key that the file has for it. `copies` is for duplicate. `ms` is for delay. `within_ms` is for reorder. `for_ms` is for silent, and it is `null` for a silence to the end of the operation. `delta` is for length. `code` is for error. `seconds` is for wait. `status` is for abort_message and abort. Drop, corrupt and check_value have none. The program writes the event when the step acts, before the events of what follows from it. |
| `finished` | The key `scenario_unused` is a list of step numbers. These steps were in effect for this operation but did nothing. The list is empty when each step acted. A step for a different operation is not in it. A run that did not do what the file says shows here. |

For a trigger that counts requests and status files, the same scenario file against the same target gives the same `scenario_step` events on each run. The exceptions are `t` and the port in `to`, which come from the clock and the target. The accuracy of a trigger in milliseconds is the accuracy of the clock and the target.

### Exit codes of `adl_load`

| Code | Reason | Meaning |
| --- | --- | --- |
| 0 | `completed` | The operation completed. For an upload, each load completed. For `find`, the command ran. It can end with 0 when it found no target. `--help` and `--version` also end with 0. |
| 1 | `target_refused`, `target_aborted`, `load_failed`, `missing_files`, `checksum_mismatch`, `protocol_error`, `aborted` | The operation ran and ended in a failure. The target refused the operation or ended it. Or the target failed a load, or a download ended with fewer files than were requested. Or each file of a download came and the check value of a minimum of one did not agree. The loader keeps the file all the same. Or the loader could not understand what the target sent. |
| 2 | `usage` | The command line could not be used. Nothing was sent and no event was written. The reason is on the error output, with the usage after it. |
| 3 | `media_set_unreadable`, `media_set_changed` | The media set could not be read or checked, or a file of it changed after it was checked. Not a byte of a file that changed before the target requested it is sent. A file that changes after the target opened it is found when its transfer ends. |
| 4 | `no_answer` | The target did not answer. |
| 5 | `local_error` | The program could not open a port, make a folder or write the record. Or the program could not read the scenario file, or refused it. In this last case the program writes no event. |

### Messages of `adl_load`

The program refuses a command line with a sentence on the error output. The exit code is 2. The sentence names the argument that is incorrect.

| Message | What to do |
| --- | --- |
| `No command given: find, information, upload, download or serve.` | Start with one of the commands. |
| `The first argument has to be a command (find, information, upload, download or serve), not <argument>.` | Put the command first. |
| `Unknown command <word>: find, information, upload, download or serve.` | Use one of the commands. |
| `Unexpected argument <word>: a value belongs to the option before it.` | Put the word after the option it is the value of. |
| `Unknown option <option>.` | Use an option of the command in the usage above. |
| `Unknown option <option> (write --name value, with a space).` | Write the option and its value as two arguments. |
| `<option> is not an option of <command>.` | The option belongs to a different command. |
| `<option> is given twice.` | Give it one time. |
| `<option> <value> is given twice.` | Name each load or file one time. |
| `<option> needs a value.` | Put the value after the option. |
| `<option> takes a whole number from <low> to <high>, not <value>.` | Write the number in digits. |
| `<option> takes an IPv4 address (four numbers of 0 to 255 separated by dots), not <value>.` | Write four numbers separated by dots. |
| `--target is missing.`, `--position is missing.`, `--media-set is missing.`, `--into is missing.` | The command must have that option. |
| `--position <value> is not a THW_ID_POS: 1 to 240 characters, none of them a control character, a slash or a backslash.` | Use the target's `THW_ID_POS`. |
| `--position <value> is not a THW_ID_POS a download can be made for: 1 to 240 characters, none of them a control character, a slash, a backslash or a character a folder name cannot hold.` | The download folder gets its name from it, so the program does not accept a colon, an asterisk and equivalent characters. |
| `--load and --all-loads cannot be given together.` | Give one of them. |
| `Name the loads to send with --load, or give --all-loads.` | An upload must say which loads. |
| `Name the files to download with --file or --pick, or give --pick-all.` | A download must say which files. |
| `--file, --pick and --pick-all cannot be given together.` | Give one type of selection. |
| `The media set has no load with the part number "<part number>".` | Use a part number that the media set holds ([Select and check a media set](choose-a-media-set.md)). |
| `The part number "<part number>" names more than one load of the media set.` | A part number must name one load. |
| `The media set holds no load to send.` | The set has nothing to upload. |
| `"<name>" is not a safe file name.` | Name the file as the target knows it: a plain name of at most 254 characters, without a path. |

The program tells you about a scenario file that it cannot use on the error output, with code 5. It does this before it opens or writes anything:

| Message | What to do |
| --- | --- |
| `adl_load: --scenario <file>: <why>` | The file was refused. Nothing was written to standard output, and no port or folder was opened. `<why>` is one of the sentences below. |
| `the file cannot be read (<code>)` | The file is not there (`not found`) or cannot be opened. |
| `the file is larger than <n> bytes` | A scenario file is at most 262144 bytes. |
| `scenario files are not used by this program on this system` | This build of the program has no scenario libraries. This occurs only on a platform with no file system for them. The desktop programs have them. |
| `step <n>: <sentence about a key>` | The sentence names the step and the key, as `step 3: "seconds" must be a whole number from 1 to 65535`. [When the file is refused](../file-reference.md#when-the-file-is-refused) has the others. |

With `--json` the sentences of what occurred are in the events. In a `finished` event the `detail` is one of these, and the same words are the last lines of the log in the record:

| Message | Reason | What it means |
| --- | --- | --- |
| `The operation completed.` | `completed` | An Information operation, or a download of nothing that was requested. |
| `The operation completed. The target read <n> file(s).` | `completed` | An upload. |
| `The operation completed. Received <n> file(s).` | `completed` | A download. |
| `The target refused the operation: <how it ended> (<the target's reason>).` | `target_refused` | The target said no: `denied by the target`, with the reason it gave, or `not supported by the target`. |
| `The target ended the operation: <how it ended> (<the target's reason>).` | `target_aborted` | `aborted by the target`, or `a file transfer failed` for a transfer that the target ended. |
| `The upload ended and the target failed <n> load(s): <part numbers>.` | `load_failed` | The upload ended and a minimum of one load did not go. |
| `Received <n> of <n> requested file(s).` | `missing_files` | A download ended with fewer files than were requested. |
| `The target failed <n> file(s).` | `missing_files` | Added to the one above when the target said that files failed. |
| `Received <n> of <n> picked file(s). The target does not list <names>.` | `missing_files` | A name that `--pick` gave and the target does not list. The files that it lists were taken. |
| `The target listed no file to download.` | `missing_files` | `--pick-all` or `--pick` found no file to download in the target's list. |
| `Received <n> file(s). The checksum of <n> file(s) did not match: <names>. The files were kept.` | `checksum_mismatch` | Each file of a download came, and the check value of the files named did not agree with the one the target sent with them. The files are in the folder. The same sentence is added to the `missing_files` ones above when that occurs in a download that is short also. |
| `The target's protocol version is not supported.` | `protocol_error` | The target's files are not the version this loader speaks. |
| `What the target sent could not be understood: <how it ended>.` | `protocol_error` | A file of an invalid structure, or one sent out of turn. |
| `The operation was aborted: <how it ended>.` | `aborted` | Ended from this side: by a `cancel` request to `serve`, or by an `abort` step of a scenario file. |
| `The target did not answer: a file transfer timed out.` | `no_answer` | A request got no reply. |
| `The target did not answer: <how it ended>.` | `no_answer` | `data load protocol time-out`, or `the target was silent longer than its exception timer`. |
| `The media set could not be read: <why>.` | `media_set_unreadable` | The folder is not there. Or a file of the set is damaged or missing. Or a file or folder in a member has a name that a media set cannot hold (anything but printable ASCII). The sentence names it. |
| `The media set changed after it was checked: <file>.` | `media_set_changed` | A file was edited, replaced or removed after the check, before it was sent or while it was being sent. A file that changes while it is being read is found when its transfer ends. |
| `The download folder could not be used: <why>.` | `local_error` | The folder named is a file, or cannot be made. |
| `The operation could not run: the request was refused (<why>).` | `local_error` | The loader did not make the request. |
| `The operation could not run: the loader's port could not be opened (<code>).` | `local_error` | A different program holds the port. Select a different with `--control-port`. |
| `The operation could not run: waiting for the network failed (<code>).` | `local_error` | The network could not be waited on. |
| `The loader could not carry out the operation: <how it ended>.` | `local_error` | A file could not be read or written here. |
| `The operation record could not be written: <why>. The operation had ended with the reason <reason>.` | `local_error` | The folder of `--record` is not there, or the file cannot be replaced. The `<why>` is `cannot create <file> (<code>)`, `cannot write <file> (<code>)` or `cannot replace <file> (<code>)`. |
| `No target answered.`, `<n> target answered.`, `<n> targets answered.` | `completed` | The end of `find`. |
| `FIND could not run: the port could not be opened (<code>).` | `local_error` | A different program holds port 1001 without sharing it, or `--local-address` is not an address of this computer. |
| `FIND could not run: waiting for the network failed (<code>).` | `local_error` | The network could not be waited on. |

`adl_load` adds log lines to what the target says. The target's own log lines are in [The log, the receipt and failures](log-and-receipt.md). The lines that `adl_load` adds are:

| Message | When |
| --- | --- |
| `Asking <address> (<THW_ID_POS>) for its configuration...` | An Information operation starts. |
| `Uploading <n> load(s) to <address> (<THW_ID_POS>)...` | An upload starts. |
| `Downloading <n> file(s) from <address> (<THW_ID_POS>)...` | A download in which you name the files starts. |
| `Asking <address> (<THW_ID_POS>) for the files it can download...` | A download in which the target lists its files starts. |
| `Nothing was received, so the empty download folder <folder> was removed.` | A download received nothing, so no folder is left. |
| `Finished: <how it ended>.` | The last line. The texts that can follow `Finished: ` are listed below the table. |

The text after `Finished: ` is one of these:

- `completed`
- `completed, <n> load(s) failed`
- `completed, <n> file(s) missing`
- `completed, <n> file(s) with a wrong checksum`
- `the target listed no file to download`
- `the target did not answer`
- `the media set could not be read`
- `the media set changed after it was checked`
- `the download folder could not be used`
- `the operation could not run`
- how the engine ended, for example `denied by the target`, `aborted by the target` or `a file transfer failed`

Without `--json` each event is one line, and the words are for a person, not a format to read:

```text
adl_load <version>: upload, target <address> (<THW_ID_POS>), scenario <file> (<n> steps, seed <n>)
Checked media set <part number> in <folder>: <n> members, <n> loads, <n> findings: <finding>; <finding>
info: Uploading 1 load(s) to <address> (<THW_ID_POS>)...
Progress: <n>%; <part number> <status> <n>%
Configuration: <n> hardware items; <name> (serial number <serial number>): <part number> <amendment>, <part number>
The target lists <n> files: <name>, <name>
Received <name>, <n> bytes, in <path>
Found <address>: <THW_ID_POS> (type <type name>, "<literal name>", manufacturer <code>)
Finished: failed, <reason> (exit code <n>): <detail> [<n> targets] [files in <folder>] [record in <file>] [scenario steps that never acted: <n>, <n>]
Scenario step <n>: <action> <key> <value>, <kind> datagram of <file> block <n> to <address>:<port> (<trigger> <n>, <operation>)
```

A line that starts with a word and a colon (`info:`, `note:`, `warning:`, `error:`) is a log line. The program shows a control character in what a target sent as `?`. For a count of one, the program writes `1 member`, `1 load`, `1 finding`, `1 file`, `1 byte` or `1 target`. A configuration item with no parts says `no parts`.

### `adl_load serve`: one loader, several targets

Each `adl_load` listens on the loader's port, 59. Two of them on one computer cannot have it at the same time. Of three operations started at the same time, the second and the third end with `The operation could not run: the loader's port could not be opened`. A real target writes to port 59. So a port of its own for each loader helps only with simulated targets.

`adl_load serve` holds the port one time. It runs operations on some targets at the same time from that port. It is for a program to drive. It has no plan, no retries, no schedule and no report. It runs the operations that a program requests and says what occurred to each.

```text
adl_load serve [--local-address <ipv4>] [--control-port <n>] [--max-operations <n>]
```

It opens the control port and writes `started`. Then it reads requests from standard input and writes events to standard output. The output is always JSON lines.

For operations on targets that are on this computer, `--local-address 127.0.0.1` is necessary. The loader does not know the targets when it opens its port. Without the option, it listens on each interface. `--max-operations`, 1 to 64 and 8 by default, is how many operations run at the same time. The program accepts `--json` and it changes nothing.

The loader finds the operation of a datagram from the address that the datagram comes from. So **one address has one operation at a time**. If there is more than one target on one computer, each must have an address of its own (`127.0.0.2`, `127.0.0.3`). A target selects the ports that it sends from. Thus two targets on one address can use the same port.

**Requests.** One request is one line of UTF-8, ended by a line feed. The program also accepts a carriage return before the line feed. One tab character separates the fields. The program uses a field as it is, with no quoting. So a path can have spaces, and it cannot hold a tab or the end of a line.

The program reads the bytes as they arrive, and no code page changes them. A line has at most 1048576 bytes. (On Windows standard input is a text stream. A byte 0x1A ends the input there, and UTF-8 text does not hold that byte.)

| Request | Fields | What it does |
| --- | --- | --- |
| `run` | `run`, an id, a command and its arguments, one argument in a field | Starts the operation. The command is `information`, `upload` or `download`, with the options of the command line above. The options `--local-address`, `--control-port` and `--json` belong to the program, so a request does not accept them. A request does not accept `--help` or `--version`. `find` is not a request. |
| `cancel` | `cancel`, an id | Aborts that operation from this side. It ends with the reason `aborted`. |
| `stop` | `stop` | The program accepts no new operation. The operations that are running complete, and the program ends. The end of the input does the same. After a `stop`, the program refuses a `run`. It continues to accept a `cancel`, so that a caller that must end can stop the operations. A second `stop` changes nothing. |

An id is 1 to 64 of the characters `A` to `Z`, `a` to `z`, `0` to `9`, `.`, `_` and `-`. The caller selects the id. The caller can use it again when its operation has completed. `--record` works as for one operation, with a file for each. In this example, `→` stands for a tab:

```text
run→fms-left.1→upload→--target→192.168.10.21→--position→HNPFMS_L→--media-set→E:\sets\FMS STD14→--all-loads→--record→E:\runs\fms-left.1.json
```

**The start of an operation does not delay the other operations.** A thread of its own reads and checks an upload's media set. It reads one request at a time, in the order in which the requests came. The program does this because the time to read a set of a gigabyte is longer than a target waits for an answer.

Until the program has read the set, it writes nothing for the request's id. The id and its address are in use, and the request is one of the operations that run at the same time. Then the program writes the `started` event and the others. Sometimes the selection does not fit the set, for example a part number that the set does not hold. Then the program refuses the `run`. The refusal has the number of the line that the request was on.

The program accepts a `cancel` for it in that time. The operation starts when the program has read its set. It then ends immediately with the reason `aborted`, and the program asks the target nothing.

**Events.** Each event has `event` first and `t` second, as above.

- The first is `started`, with `program`, `version`, `events`, `command` (`serve`), `address` (the interface, `0.0.0.0` for each one), `control_port` and `max_operations`. The program writes it when it holds the port, so it means that the program is ready for requests. The last is `stopped`, with `reason` (`stop`, `end_of_input` or `error`) and `operations`, the count of operations that it started.
- An event with an `id` belongs to that operation. The events of one id are the events of that command on its own, from `started` to `finished`, each with `id` after `t`. The `exit_code` of a `finished` is the code that `adl_load` ends with when it runs that operation alone. The program writes full lines one at a time and flushes them, so events of different operations are not mixed.
- `request_refused` is a request that the program did not do. It has `id`, `request`, `line` and `detail`. `id` is `null` when the line had no id that the program can read. `request` is `run`, `cancel` or `stop`, or `null` when the line has no request that the program can read. `line` is the number of the input line, from 1. `detail` is one sentence. Each `run` has only one `finished`, or one `request_refused` with `run` as its `request`. A refused `cancel` has `cancel` in its `request`.

The program refuses a line that it cannot read. The line is empty, is not UTF-8, names no request, has a NUL in it, or has more than 1048576 bytes. Or it is the last line, and the input ends in the middle of it with no line feed. In this case a `run` that was cut off does not start.

The program refuses a `run` in these cases: its arguments are incorrect, its id is in use, or its target's address is in an operation. It also refuses a `run` when `--max-operations` operations are running, and after `stop`. Some incorrect usage shows only after the program has read a media set, for example a part number that the set does not hold. The program refuses the `run` in this case too, and it writes nothing of that operation. The program refuses a `cancel` for an id with no current operation.

**Exit codes of `serve`:**

- 0: it stopped as asked. The exit code is 0 whatever occurred to the operations, because the outcome of each operation is in its `finished`.
- 2: incorrect usage.
- 5: the program failed to open the control port, to read the requests or to write standard output.

A program can find that `serve` is not there. An `adl_load` from before `serve` answers `adl_load serve` with code 2. Then the program can fall back to one `adl_load` for each operation. It runs one at a time for each place that a loader listens.

The loader drops a datagram on the control port from an address that has no operation. A loader with one operation drops a datagram that is not from its target in the same way.

| Message | Where | What to do |
| --- | --- | --- |
| `adl_load: the loader's port could not be opened (<code>).` | Error output, code 5 | A different program holds the port. Select a different with `--control-port`, or an interface with `--local-address`. No event was written. |
| `Give --local-address <ipv4> to listen on one interface only.` | Error output, after the one above, when the port is in use | If a program holds the port on one interface, the system does not let you listen on all interfaces. On Linux, simulated targets on port 59 on this computer do hold it. The system does not refuse listening on one interface. |
| `adl_load: the media sets could not be prepared (<code>).` | Error output, code 5 | The system could not start the thread that reads media sets. |
| `adl_load: the requests could not be read (<code>).` | Error output, code 5 | The system could not start the reading of standard input. |
| `The line is longer than <n> bytes.` | `detail` | The line was skipped. |
| `The input ended in the middle of a line, which is not a request.` | `detail` | The last line has no line feed, so the program did not use it. The line can be incomplete. |
| `The line is not valid UTF-8.` | `detail` | Write the request in UTF-8. |
| `The line has a NUL character in it.` | `detail` | |
| `The line is empty.`, `The line does not begin with a request: run, cancel or stop.` | `detail` | A request starts with its word. |
| `Unknown request "<word>": run, cancel or stop.` | `detail` | The words are lower case. |
| `stop takes no fields.`, `cancel takes an id and nothing else.` | `detail` | Write the request with the fields it has. |
| `<run or cancel> needs an id.` | `detail` | Put an id after the word. |
| `<run or cancel> needs an id of 1 to 64 of the characters A to Z, a to z, 0 to 9, dot, underscore and hyphen, not "<field>".` | `detail` | Select an id of those characters. |
| `run needs a command after the id: information, upload or download.` | `detail` | |
| `A run request names a command: information, upload or download.` | `detail` | |
| `Unknown command "<word>": a run request takes information, upload or download.` | `detail` | |
| `"<word>" is not an operation on one target, and is not a request.` | `detail` | `find` and `serve` are not requests. |
| `<option> is not taken in a request: it belongs to the program.` | `detail` | `--json`, `--local-address`, `--control-port`, `--help` and `--version` are not written in a request. |
| `--scenario is not taken in a request: serve does not do anything wrong on purpose.` | `detail` | A scenario file is for one command line. |
| `An operation with this id has not finished.` | `detail` | Use a different id, or wait for the operation's `finished`. |
| `The target <address> has an operation that has not finished (id <id>).` | `detail` | One address has one operation at a time. |
| `The program runs <n> operations at once, and that many have not finished.` | `detail` | Wait for one to complete, or start the program with a larger `--max-operations`. |
| `No operation with this id is running.` | `detail` | A `cancel` for an id that is not running, or has completed. |
| `The program has been told to stop and starts no more operations.` | `detail` | A `run` after `stop` is refused. |

A `run` request with incorrect usage gets the same sentence that a command line of its own gets. These are `--position is missing.`, `--target takes an IPv4 address ...`, and the remaining part of the table above. The sentence is the `detail` of the refusal.

## `adl_licence`

It shows the licence on this computer. It copies a licence file into your licence folder, removes one again, and checks a file but does not keep it. It has no window, so it is for a computer with no display and for scripts. [Your licence and edition](licence.md) says what a licence is, what the editions are and what the windows show of it. The release packages hold it adjacent to the other programs ([Installing](installing.md#getting-the-programs)).

```text
usage: adl_licence show
       adl_licence import <file>
       adl_licence remove <name>
       adl_licence verify <file>
       adl_licence --help
       adl_licence --version

Shows and manages the ARINC Data Loader licence on this computer. Every program of ARINC Data Loader reads the
same licence files. show and verify change nothing. A licence file is a record of what was bought: no program
needs one to work.

commands:
  show           the edition and the licence in force, and each licence file the programs find
  import <file>  check a licence file, or a list of withdrawn licences, and copy it to your licence folder
  remove <name>  remove a file from your licence folder, by the name show prints
  verify <file>  judge a file as a program would, and copy nothing

Exit codes: 0 done, 1 could not be done, 2 the command line is wrong.
ADL_SETTINGS_DIR moves the licence folders and the clock file, as it moves the settings of the programs.
```

It reads and writes the same files, in the same folders, as the three programs with windows ([Where licence files go](licence.md#where-licence-files-go)). `ADL_SETTINGS_DIR` also moves them. It uses no network and sends nothing.

`show` and `verify` change nothing at all. `import` and `remove` change your licence folder. `import` also changes the clock file when the licence that it copies contains a clock reset ([The date](licence.md#the-date)). The program does not change or remove the file that you import.

Each name on the command line can have all characters in it, on Windows as elsewhere (accented letters, Japanese, an emoji). The program prints what came from a file or a folder (a name, a licence number, the name of the licensee). It replaces each control character, and each character that sets the direction of text, with `?`. So a file cannot change what your terminal shows. The program does not print a key, a signature or the contents of a file.

The examples below use a throwaway key that no release accepts. They also use licence files made for the tests (`tests/licence/data/licences`). They ran on Windows. A release that contains ARINC Data Loader's own keys prints the same lines for a licence made with them.

### `adl_licence show`

It judges each licence file in your licence folder and in the folder of the computer. It prints the licence that the programs use, and then the files.

```text
> adl_licence show
Edition: pro
State: valid
Licence: ADL-2026-900001
Kind: annual
Licensed to: Example Lab Pty Ltd
Term: 2026-01-01 to 2027-01-01
Days left: 214
Seats: 1
Features: support
Computers: any
Files:
  ADL-2026-900001.adllic (user, valid, in use)
```

With no licence file it prints the Community edition and no files:

```text
> adl_licence show
Edition: community
State: none
Reason: there is no licence
Files: none
```

The words before the colon are the same in each release, so that a script can read them. A release can add a line. It does not rename a line. Dates are UTC dates, not the computer's local dates.

| Line | What it says |
| --- | --- |
| `Edition:` | `community`, `pro` or `enterprise`. A licence that has ended, has not started or is not valid is `community` |
| `State:` | One of these words: `none` (no licence file), `valid`, `expiring`, `grace`, `expired`, `not_yet_valid`, `clock_suspect` or `invalid`. `expiring` means 30 days or fewer left, or 3 or fewer for a trial. `clock_suspect` means that the date of this computer looks incorrect |
| `Reason:` | Why the state is what it is, in some words. Not printed when the licence is in force |
| `Licence:` | The licence number. The program prints this line and the lines down to `Computers:` when it read a licence, even one that has ended or was withdrawn |
| `Kind:` | `trial`, `annual` or `enterprise` |
| `Licensed to:` | The name of the licensee. The program does not print the email address or the contact that a licence can hold |
| `Term:` | The first and the last day of the licence |
| `Days left:` | Full days to the end of the term. 0 is the last day. The program prints this line when the licence is in force and not in its grace period |
| `Grace ends:` | The last day of the grace period, in the state `grace` |
| `Seats:` | The number of seats, or `site licence` |
| `Features:` | What the licence includes, such as `support`, or `none` |
| `Computers:` | The computers the licence names, or `any`. A name that ends in `*` stands for each name that starts the same way |
| `Updates until:` | The end of the version window, when the licence has one |
| `Files:` | The files found, one on each line below it. Each line has the name and where the file is: `user` (your licence folder) or `machine` (the folder of the computer). It then has the state of the file, and the reason when the state is `invalid`. The file that the programs use has `in use`. The line says `none` when there is no file |
| `Revocation lists:` | How many signed lists of withdrawn licences were read and accepted, and how many were refused. Printed when there is one |
| `Note:` | A line that tells you about something about what was found |

`show` prints a `Note:` line in three cases. The first is when there are licence files and this build has no key in its list to check them with. A release has ADL's four keys, so it does not print this note. The second is when a folder holds more than 64 files. The program does not read the others. The third is when the program fails to read a folder.

### `adl_licence import <file>`

It checks the file as a program does. If a program accepts the file, it copies the file into your licence folder with the licence number (`ADL-2026-900001.adllic`). The file can be a licence file or a signed list of withdrawn licences (`.adlrev`).

An import does not replace a file. A name that a different file has gets `-2`, `-3` and so on. If you import the same file two times, the program copies it one time. The import accepts a licence that has ended or has not started, because it is your file. The answer says what state the licence is in.

The import writes nothing and refuses a licence in these cases. The licence was withdrawn. It names other computers or a different product. It must have a newer version. Its signature does not verify.

A licence that contains a clock reset sets the time that the program remembers back to the licence's issue day. This occurs one time.

```text
> adl_licence import C:\licences\valid.adllic
Imported licence ADL-2026-900001 as ADL-2026-900001.adllic.
This is now the Pro edition.
```

The second line of the answer gives the state, for example when a licence has ended:

| Second line of the answer | When |
| --- | --- |
| This is the *Pro* or *Enterprise* edition. | The licence is in its term, or ends soon |
| This licence ended on *date*. It was imported, but it includes nothing now. | The licence has ended and its grace period too |
| This licence ended on *date*. It was imported, and its grace period lasts until *date*. | The licence is in its grace period |
| This licence starts on *date*. | The licence has not started |
| The date on this computer looks wrong, so the licence cannot be judged yet. It was imported. | The clock of this computer is behind the latest time the program has seen |

### `adl_licence verify <file>`

It does what `import` does with the file, and it stops before it writes anything. It prints a summary of the file and says if a program accepts it. It takes the signed lists of withdrawn licences in your folders into account. It says that the folder is full when an import fails for that reason. It does not try to write, so it does not find a folder that has no write access. Its exit code is 0 when `import` copies the file or finds it in your licence folder, and in no other case.

```text
> adl_licence verify C:\licences\expired.adllic
Edition: community
State: expired
Reason: the licence has ended
Licence: ADL-2026-900004
Kind: annual
Licensed to: Example Lab Pty Ltd
Term: 2025-03-01 to 2026-03-01
Seats: 1
Features: support
Computers: any
A program would accept this licence file.
```

For a signed list of withdrawn licences, it prints `Sequence:`, `Licences withdrawn:` and `Keys withdrawn:`. `Sequence:` is the number of the list, and a program keeps the list with the highest number. The other two lines give the numbers of each. Then it prints that a program accepts the list. For a file that a program refuses, it prints what it can say about the file, and it prints the reason on the error output. The exit code is 1:

```text
> adl_licence verify C:\licences\machines.adllic
Edition: community
State: invalid
Reason: the licence does not name this computer
Licence: ADL-2026-900011
Kind: annual
Licensed to: Example Lab Pty Ltd
Term: 2026-01-01 to 2027-01-01
Seats: 1
Features: support
Computers: BENCH-*, lab-pc-01
verify: This licence is for other computers. This computer is OFFICE-PC. Ask your administrator for a licence that names it.
```

### `adl_licence remove <name>`

It removes one file from your licence folder. Give the name that `show` prints. A name is the name of a file and nothing more. The program refuses a folder, a path, and a file that is not a licence file or a list.

The folder of the computer is not yours to change. The program leaves a file there alone, and the answer says so. The program does not touch the file that you imported, so you can import the licence again.

```text
> adl_licence remove ADL-2026-900001.adllic
Removed ADL-2026-900001.adllic from your licence folder. The file it was imported from was not touched.
```

### `adl_licence --version`

It prints one line with the program's name and its version (`adl_licence v1.0.0-rc.1`).

### Exit codes

| Code | Meaning |
| --- | --- |
| 0 | It was done. `show` looked, whatever it found, and that includes no licence at all. `import` copied the file, or found it in your licence folder. `remove` removed the file. `verify` says that a program accepts the file. `--help` and `--version` also end with 0 |
| 1 | It could not be done. `show` did not judge, because the clock of this computer cannot be read or the computer has no licence folder. `import` copied nothing. `remove` removed nothing. `verify` says that a program refuses the file. The reason is printed on the error output, after the name of the command |
| 2 | The command line could not be used. Nothing was done. The reason and then the usage text are printed on the error output |

### Messages

The program prints errors on the error output as `<command>: <sentence>`. For a command line that it cannot use, it prints `adl_licence: <sentence>`, followed by the usage text. It prints the report on the standard output.

| Message | Exit code | What to do |
| --- | --- | --- |
| give a command | 2 | Say what to do: `show`, `import`, `remove` or `verify` |
| unknown command *word* | 2 | Use one of the four commands |
| unknown option *word* | 2 | There are no options but `--help` and `--version`, and they stand alone |
| *command* takes no argument | 2 | `show` takes nothing after it |
| *command* needs the name of one file | 2 | Give one file to `import` or `verify` |
| remove needs the name of one licence file, as show prints it | 2 | Give one name, as `show` prints it |
| *option* cannot be given with anything else | 2 | Use `--help` or `--version` alone |
| the files and the clock of this computer could not be opened | 1 | The program could not start the system services it needs. Try again, and report it if it occurs again ([Support](../support.md)) |
| the clock of this computer cannot be read, so a licence cannot be judged | 1 | The computer has no clock the program can read. Nothing can be said about a licence |
| this computer has no folder for licence files | 1 | The system gave no place to keep a licence. Set `ADL_SETTINGS_DIR` to a folder |
| cannot read *file*: it does not exist | 1 | Check the name and the folder |
| cannot read *file*: it is not a file, or it could not be read | 1 | The name is a folder, or you are not permitted to open the file |
| cannot read *file*: it is larger than 65536 bytes, which no licence file is | 1 | It is not a licence file |
| This licence needs a newer version of ARINC Data Loader. Install the latest version, then import the licence again. | 1 | The licence was made for a newer version than this one, or with a key this one does not know |
| This licence was withdrawn. Contact support. | 1 | The owner withdrew the licence, or a list in one of your folders does |
| This licence is for other computers. This computer is *name*. Ask your administrator for a licence that names it. | 1 | The licence names computers, and this is not one of them |
| This licence is for another product. Ask for an ARINC Data Loader licence. | 1 | The file is a licence for something else |
| This file is not a valid ARINC Data Loader licence. It may be damaged or incomplete. Ask for the file again. | 1 | The file is damaged, cut short or not a licence |
| This version of ARINC Data Loader cannot check licence files yet, so it accepts none. The Community edition works as it always did. | 1 | This build has no key in its list to check a licence with, which a release does not have ([A licence the program cannot check](licence.md#a-licence-the-program-cannot-check)) |
| The licence folder already holds 64 files. Remove one, then import again. | 1 | Remove a file you do not need |
| The licence could not be saved in *folder*. Check that the folder can be written. | 1 | The disk is full or the folder is read only |
| *name* is in the licence folder of this computer, which only an administrator can change. | 1 | Ask the administrator, or leave it |
| there is no file called *name* in your licence folder; show prints the names | 1 | Use a name that `show` prints, with `user` after it |
| *name* is not the name of a licence file: give a name as show prints it, with no folder | 1 | Give a name and not a path |
| the file *name* could not be removed | 1 | The file is in use, or you are not permitted to remove it |
| unexpected failure: *reason* | 1 | A defect in the program: report it ([Support](../support.md)) |

What a command prints when it works:

| Message | Command |
| --- | --- |
| Imported licence *number* as *name*. | `import` of a licence |
| Imported the list of withdrawn licences as *name*. A licence on it is shown as withdrawn. | `import` of a list |
| That file is already in the licence folder as *name*. Nothing was copied. | `import` of a file that is there |
| A program would accept this licence file. | `verify` of a licence |
| A program would accept this list of withdrawn licences. | `verify` of a list |
| It is in the licence folder already as *name*. | `verify` of a file that is there |
| Note: This version of ARINC Data Loader cannot check licence files yet, so it accepts none. The Community edition works as it always did. | `show`, when there are licence files and this build has no key in its list |
| Note: A licence folder holds more than 64 files; the rest were not read. | `show` |
| Note: A licence folder could not be read. | `show` |

## The windows programs

`adl_app`, `adl_media_gen` and `adl_mock_target` have one command-line option and the exit codes below:

| Option | What it does |
| --- | --- |
| `--smoke-test` | Opens the window, draws one frame, prints `smoke-test: first frame drawn` and exits with code 0. Use it to check that a package starts. |

| Exit code | Meaning |
| --- | --- |
| 0 | You closed the window, or `--smoke-test` drew its frame. |
| 1 | The program could not make the window. The program ends immediately. |

The programs' code sets no other exit code, and this guide documents none. If a different program or the system stops a program, the system gives the exit code.
