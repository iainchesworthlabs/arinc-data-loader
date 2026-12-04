# Files the programs read and write

This page is for engineers and technicians who prepare media sets or look at what the programs leave on disk. It is also for programmers who write or read the same files. It describes the folder tree of a media set, the 12 ARINC 615A protocol files and the folders that the programs create. It also describes the operation record, shows where each check value or CRC is recorded, and describes the sample writer `adl_write_payloads`.

The standard describes media, not a folder of members. For this reason the folder layout of a media set is this project's own ([ARINC 665-3 coverage](arinc665-coverage.md#not-yet-verified)). No other tool read a tree that these programs wrote ([what has been checked](status.md#what-is-not-done)).

## The media set on disk

A media set is a folder that holds one folder for each member and nothing else. The generator writes it. `adl_write_payloads` writes the samples in the same form. The loader opens it. `adl::media_tree` ([`media_tree.cpp`](../libs/media_tree/src/media_tree.cpp)) writes and reads the folders. `build_media_set` ([`media_set.cpp`](../libs/arinc665/src/media_set.cpp)) decides which file goes on which member.

### One member

The generator writes this for one load, one member and a batch. The file names other than the list files are examples:

```text
ACM-SET-0001/                  the media set folder, named after the media set part number
  member_001/
    LOADS.LUM
    FILES.LUM
    BATCHES.LUM                only if the set has a batch
    ACM.LUB                    the batch file, only if the set has a batch
    ACM4712345678/             the load's folder
      ACM47.LUH                header file
      NAVDATA.LUP              data files
      APPCODE.LUP
      CONFIG.LDR               support file
```

- A member folder has the name `member_` and three digits, from `member_001` to `member_255`. The loader refuses the media set folder if it has any other entry (a stray file, a folder with another name, `member_000`, `member_256`).
- The loader also refuses the media set folder if a file or a folder inside a member has a name that not every system accepts. A name can use printable ASCII only (no accented letter, no Japanese, no emoji). It cannot have any of the characters `/ \ : * ? " < > |`. It must not end in a dot or a space. It must not be a device name such as `CON`.
- The loader does not skip such an entry or load the rest. It refuses the folder and names the entry, whatever the entry's name is made of. It also refuses a name that is not valid text (Windows and Linux let a file have such a name).
- The root of every member holds `LOADS.LUM` and `FILES.LUM`. A member has `BATCHES.LUM` only when the set has a batch. Then every member has it. To read a tree, the code needs the first two files on each member. It treats `BATCHES.LUM` as optional.
- The files of a load are in the folder of the load, the part root directory. Its name is the part number of the load without the hyphens (`ACM47-1234-5678` gives `ACM4712345678`). The standard recommends this name (3.2.4.1.1).
- The generator puts the header file, the data files and the support files of a one-member set in that folder.
- The generator puts the batch file in the root of member 1. Its name is the first three characters of the batch part number and `.LUB`.

### More than one member

If a set has more than one member, the generator keeps the header file, the support files and the batch file on member 1. It puts the data files on the members in turn (round-robin). The first data file goes to member 1 and the second goes to member 2. After the last member, the next data file goes back to member 1. The generator puts every data file in a folder that has the load's name, inside the load's folder. The path of a data file is then `member_00N/<load>/<load>/<file>`, also on member 1.

The next example is a set of 3 members with 4 data files and a batch:

```text
ACM-SET-0001/
  member_001/
    LOADS.LUM
    FILES.LUM
    BATCHES.LUM
    ACM.LUB
    ACM4712345678/
      ACM47.LUH                header file
      CONFIG.LDR               support file
      ACM4712345678/
        FIRST.LUP              data file 1
        FOURTH.LUP             data file 4
  member_002/
    LOADS.LUM
    FILES.LUM
    BATCHES.LUM
    ACM4712345678/
      ACM4712345678/
        SECOND.LUP             data file 2
  member_003/
    LOADS.LUM
    FILES.LUM
    BATCHES.LUM
    ACM4712345678/
      ACM4712345678/
        THIRD.LUP              data file 3
```

Each member has its own list files. A member that gets no data file has only its list files.

The source is `GeneratorWorker::run` in [`generator_worker.cpp`](../apps/media_gen/core/src/generator_worker.cpp). [Make a media set](user-guide/make-a-media-set.md#how-the-files-are-placed) describes the same placement in words.

### What a program may choose

The library is more general than the generator. For each load, `build_media_set` takes a part root directory and the member of the header file. The default part root directory is the part number without hyphens. For each data or support file, it takes a member and a folder below the part root, such as `disk001\`.

A batch file and other files (such as `NON_LOAD.CRC` and `DISK.DIR`) can go on any member and in any folder. The sample sets use this ([Scenarios](#scenarios)). `adl::media_tree` refuses two files of one name in one folder of one member.

A pathname inside a set starts with a backslash at the root of the member and ends with a backslash, for example `\ACM4712345678\`. `adl::media_tree` turns each pathname into native folders. A file that is more than 4 directories deep is a finding.

The loader does not assume the generator's layout. It finds each file through `FILES.LUM`, which gives the file's member, folder, name and CRC. A file on a member that `FILES.LUM` does not list is a finding.

### The list files

| File | Where | What it holds |
| --- | --- | --- |
| `LOADS.LUM` | Root of every member | The media set part number, the number of this member and of all members. For each load: its part number, header file name, the member that holds the header file, and its target hardware IDs. It ends with a 16-bit CRC |
| `FILES.LUM` | Root of every member | For every file on the set except itself: name, folder, member, 16-bit CRC and, if chosen, a check value. It ends with its own check value (if chosen) and a 16-bit CRC |
| `BATCHES.LUM` | Root of every member, only if the set has a batch | For each batch: its part number, file name and member. It ends with a 16-bit CRC |

The copies on different members are the same, except for the member number and the CRC. `FILES.LUM` lists the `LOADS.LUM` and `BATCHES.LUM` of every member, each with its member. It records the CRC of those two files as 0x0000.

### What reading a tree requires

- The folder holds only `member_NNN` folders. Below a member there are only folders and ordinary files. The code refuses a link or any other kind of entry.
- Every file and folder name passes the portable name test ([File names](#file-names)).
- Each member has `LOADS.LUM` and `FILES.LUM`, and the lists agree between members.
- Each file that `FILES.LUM` lists is there, with the CRC and check value that `FILES.LUM` records.
- The code finds each load in `LOADS.LUM` through `FILES.LUM` and verifies it from end to end. It verifies the header file, data files, support files, Load check value and Load CRC.
- If the standard says "must" and the set departs from it, the departure is an error and the code does not read the set. If the standard says "should" and the set departs from it, the departure is a finding and the code reads the set.

When the code writes a tree, it refuses a member folder that has anything in it. It writes nothing if anything is invalid. It removes what it made if a write fails before the write is complete.

## The twelve ARINC 615A protocol files

The loader and the target exchange these files by TFTP during an operation. They are not part of a media set. The loader holds each file in memory while the loader decodes it. The loader writes none of them to disk. Each name is `<THW_ID_POS>` followed by the extension, for example `HNPFMS_L.LCI`. The extensions are case sensitive.

| Extension | Section | Operation | Written by | How it moves | What it holds |
| --- | --- | --- | --- | --- | --- |
| `.LCI` | 6.4.1 | Information | The target | The loader reads it from the target | Load configuration initialization: the target's answer to the start of the operation (accepted, denied with a reason, or not supported) |
| `.LCL` | 6.4.2 | Information | The target | The target writes it to the loader | Load configuration list: the target's hardware, each item with its parts |
| `.LCS` | 6.4.3 | Information | The target | The target writes it to the loader | Load configuration status: the progress of the operation |
| `.LUI` | 6.4.1 | Upload | The target | The loader reads it from the target | Load uploading initialization: as `.LCI` |
| `.LUR` | 6.4.4 | Upload | The loader | The loader writes it to the target | Load uploading request: the loads to upload, each by header file name and load part number (at least one) |
| `.LUS` | 6.4.5 | Upload | The target | The target writes it to the loader | Load uploading status: the progress of the operation and of each load |
| `.LND` | 6.4.1 | Download, media defined | The target | The loader reads it from the target | Load downloading initialization: as `.LCI` |
| `.LNR` | 6.4.6 | Download, media defined | The loader | The loader writes it to the target | Load downloading request: the files to fetch |
| `.LNO` | 6.4.1 | Download, operator defined | The target | The loader reads it from the target | Load downloading initialization: as `.LCI` |
| `.LNL` | 6.4.8 | Download, operator defined | The target | The target writes it to the loader | Load downloading list: the files that the target can give |
| `.LNA` | 6.4.9 | Download, operator defined | The loader | The loader writes it to the target | Load downloading answer: the files that the operator chose |
| `.LNS` | 6.4.7 | Download, both modes | The target | The target writes it to the loader | Load downloading status: the progress of the operation and of each file |

The order of the files in each operation:

- **Information.** The loader reads `.LCI`. The target writes `.LCS` status files and `.LCL`. The status 0x0003 completes the operation. If the target sends no status file, the operation is complete when `.LCL` arrives.
- **Upload.** The loader reads `.LUI`. The target writes a `.LUS` that says "accepted, not yet started". The loader writes `.LUR` only after that. The target reads the header and data files from the loader and continues to write `.LUS` files. The status 0x0003 completes the operation.
- **Download, media defined.** The loader reads `.LND`. When the status is 0x0001, the loader writes `.LNR`. The target writes the files, and `.LNS` status files.
- **Download, operator defined.** The loader reads `.LNO`. The target writes `.LNL`. The loader writes `.LNA`. The target writes the chosen files, and `.LNS` status files.

The loader starts a transfer with a TFTP read request for an initialization file. The loader starts a transfer with a write request for its own lists. The target starts a transfer with a write request to the loader's control port for its status files and lists. In an upload, the target also reads the load's files from the loader. In a download, the target writes the requested files to the loader. Those files are data files and not protocol files.

Every protocol file starts with its length (32 bits, counting itself) and the Protocol Version, the two characters `A4`. Numbers are big endian. The loader's default buffer for a protocol file is 32 KB. The loader refuses a larger file. [ARINC 615A codec](arinc615a-codec.md#the-protocol-files-section-64) has the layouts, and [ARINC 615A engine](arinc615a-engine.md#an-operation-dataloader) has the operations.

## Folders and files the programs create

### The loader's download folder

Every download writes into a new folder, `<download folder>/DNLD_DATA_<THW_ID_POS>_<number>/`.

- **The download folder** is a setting in [Preferences](user-guide/preferences.md). The default is `ArincDownloads` in the user's Documents folder. If there is no Documents folder, the default is in the home folder. If the download folder does not exist, the loader makes it with its parents.
- **The number** is the lowest one, from 1, for which no file or folder of that name exists. The loader refuses the download after 10 000 numbers.
- **The loader makes the folder before the operation starts.** If the folder is still empty when the operation ends, the loader removes it. This can happen, for example, when the target refused, did not answer or sent no file. The number is then free again. A folder that holds anything stays.
- **`THW_ID_POS` must be usable as part of a folder name.** It must be 1 to 240 characters long. It must have no control character, `/` or `\`. `DNLD_DATA_<THW_ID_POS>_1` must pass the portable name test. If `THW_ID_POS` does not meet these rules, the loader refuses the download before it makes anything.
- **The loader writes only the files that the operation asked for, once each.** In the media defined mode, these are the names that the operator typed. The operator can type up to 256 names. Each name is a plain name of at most 254 characters, with no path. In the operator defined mode, these are the names that stay ticked in the target's list. The loader refuses a request to write any other file.
- **The loader writes each file as `<name>.part`** and renames it when the whole file arrives. The loader deletes a file that fails. The loader never overwrites a file that exists. The loader refuses a name that ends in `.part`. The loader keeps at most 8 files open at once.
- **The loader keeps a file whose check value does not match.** The log says so.
- **The loader does not write** the protocol files and the `DNLD_INFO_...` folder that the standard also lists (5.4.4.3).

Sources: [`download_directory.cpp`](../libs/loader_core/src/download_directory.cpp), [`engine_worker.cpp`](../apps/app/core/src/engine_worker.cpp) and [`directory_files.cpp`](../libs/arinc615a_runner/src/directory_files.cpp). The operator's view is [Download](user-guide/download.md#where-the-files-go).

### The generator's output

The generator writes `<output folder>/<media set part number>/member_NNN/...`.

- The output folder must exist. If it does not, the window says so.
- The generator writes the set to `<part number>.writing` beside its final folder (for example `.writing_2` if another folder has that name). It reads the set back from disk and verifies it. Only then does it rename the folder. If anything fails or the operator cancels, the generator removes the `.writing` folder. If it cannot remove the folder, the banner says where the folder is.
- The final folder has the name of the media set part number. If a folder of that name holds anything, the generator uses the next free name from `<part number>_2` to `<part number>_100`. The generator uses an empty folder of that name. It never overwrites anything.
- The generator reads each source file whole into memory.
- The generator writes one load per media set.

Source: [`generator_worker.cpp`](../apps/media_gen/core/src/generator_worker.cpp). The operator's view is [Make a media set](user-guide/make-a-media-set.md#generate).

### The mock target's storage and `holds`

The operator chooses the storage folder in the mock target's window. If there is no storage folder, the target still serves, and it does not keep an upload.

- **An upload** goes into `<storage folder>/<load folder>/<file name>`. The load folder is the load part number. The target replaces every character other than a letter, a digit, `.`, `_` and `-` with `_`. A part number such as `ACM47-1234-5678` does not change. The target replaces a file of the same name from an earlier upload.
- **The target stores only a plain file name.** A plain file name has at most 254 characters and is a portable name. It uses only letters, digits, `.`, `_` and `-`. The log reports any other file as "not a safe file name".
- **A download** serves the ordinary files directly inside `<storage folder>/holds`. The target skips folders inside `holds`. It reads the list once, when the operator presses Start. If the operator adds a file later, the target serves it after a stop and a start. The program does not make `holds`.
- **With no storage folder, or nothing in `holds`,** the target holds one text file, `DEMO.TXT`.

Source: [`storage.cpp`](../libs/mock_target_core/src/storage.cpp) (the folders) and [`model.cpp`](../apps/mock_target/core/src/model.cpp) (the log lines the window shows). The operator's view is [Run the mock target](user-guide/mock-target.md#03-storage).

### Settings and the log

Each program keeps its settings, language and window size and position in the system's per-user settings store. On Windows that is the registry key `HKEY_CURRENT_USER\Software\iainchesworthlabs\<program name>`. On macOS it is a property list, and on Linux it is a configuration file.

If the environment variable `ADL_SETTINGS_DIR` names a folder, all three programs use an ini file `<folder>/iainchesworthlabs/<name>.ini` instead. They write nothing to the usual place. See [Where files go](user-guide/files-and-limits.md#where-files-go) and [the application](app.md#where-the-settings-are-kept).

The loader keeps its activity log in memory only. It does not write the log to a file.

## The operation record

An operation record is one JSON file about one ARINC 615A operation (an Information, an Upload or a Download). It holds what the loader's receipt and log show, as data, for a program that keeps the records, signs them, or compares what a target reported with what it should hold. The command `adl_load` writes the file when it is given `--record` ([the command](load-command.md)); the window does not write it yet. The library `adl::loader_core` has the record ([`record.hpp`](../libs/loader_core/include/adl/loader_core/record.hpp)), the recorder that fills it from what the engine reports ([`recorder.hpp`](../libs/loader_core/include/adl/loader_core/recorder.hpp)) and the writer of the file ([`record_json.hpp`](../libs/loader_core/include/adl/loader_core/record_json.hpp)), which `adl_load` uses. [Using the libraries](libraries.md) says how to link it. Nothing in this project reads the file back.

The layout is fixed, so that a program can rely on it:

- **UTF-8**, with no byte order mark. Lines end in a line feed, the text ends in one, and each level is indented two spaces. Every member and every list entry is on a line of its own, and an empty list is `[]`.
- **The keys are in the order of the table below, and every key is in every record.** A key that does not apply to the operation is `null` or `[]`, so that all records have the same keys. The same record gives the same bytes on every system.
- **Text is English**, whatever language the window is in. A text that came from the target is written as the target sent it, except that each byte that is not valid UTF-8 is written as U+FFFD.
- **A time is UTC**, written `2026-11-19T10:15:30Z`, or `null` where the system has no wall clock or the year is outside 0000 to 9999.
- **A number is written in decimal.**
- **A reader refuses a `format` it does not know and ignores a key it does not know.** A key can be added without changing `format`. Removing one, renaming one or changing what one means changes it.

The files in `tests/loader_core/golden/` are examples, one for each kind of operation, one for text that has to be escaped and one with a licence; the tests compare what the writer writes with them byte for byte.

### The keys of the record

A key inside a list or an object is written with the key that holds it, so `loads.header_file` is the `header_file` of an entry of `loads`.

| Key | Value |
| --- | --- |
| `format` | The number of this layout: `1` |
| `kind` | `adl-operation-record`, so that a program can tell the file from another JSON file |
| `program` | The program that wrote the record |
| `program.name` | Its name |
| `program.version` | Its version |
| `operation` | `information`, `upload`, `download_media_defined` (the loader names the files to fetch) or `download_operator_defined` (the target lists its files and the operator chooses) |
| `target` | The target the operation was for |
| `target.address` | Its IPv4 address in dotted decimal |
| `target.position` | Its `THW_ID_POS`: the hardware identifier, an underscore and the position, as the target's protocol files are named (`HNPFMS_L`) |
| `started_at` | When the operation began |
| `ended_at` | When it ended |
| `result` | `completed` or `failed` |
| `reason` | One word that says how it ended, for a program to read: see [the words of `reason`](#the-words-of-reason) |
| `status_code` | The last ARINC 615A status code the target reported, as a number (`3` is completed, `4096` is 0x1000, denied), or `null` if it reported none |
| `detail` | One English sentence for a person that says how the operation ended |
| `media_set` | For an upload, the media set the loads were read from. `null` for any other operation |
| `media_set.path` | The folder of the set, as the operating system writes a path |
| `media_set.part_number` | The media set part number |
| `media_set.members` | How many members the set has |
| `loads` | For an upload, one entry for each load the target reported, in the order it first reported them, with what it said last. `[]` for any other operation |
| `loads.part_number` | The load's part number |
| `loads.header_file` | Its header file |
| `loads.status` | The target's last status for the load, by the name of the status in lower case with underscores: `accepted`, `in_progress`, `in_progress_with_text`, `completed`, `item_failed` (the target failed the load), `operation_denied`, `operation_not_supported`, `aborted_by_target`, `aborted_by_data_loader` or `aborted_by_operator`, the statuses of ARINC 615A-3 Table 6.4.10-1. The name is the same in every language and every version of the program. It is not a sentence |
| `loads.percent` | How far the load is, 0 to 100 |
| `configuration` | For an Information operation, the hardware the target listed. `null` for any other operation, and for an Information operation in which the target never sent its list |
| `configuration.literal_name` | The piece of hardware's literal name |
| `configuration.serial_number` | Its serial number |
| `configuration.parts` | Its parts |
| `configuration.parts.part_number` | The part's part number |
| `configuration.parts.amendment` | Its amendment, or an empty text when it has none |
| `configuration.parts.designation` | Its designation |
| `files` | For a download, one entry for each file received, in the order they arrived. `[]` for any other operation |
| `files.name` | The file's name |
| `files.size` | Its size in bytes |
| `files.path` | Where it was written, as the operating system writes a path, or an empty text when that is not known |
| `download_folder` | For a download, the folder the files were written into, as the operating system writes a path. `null` for any other operation, and when no folder was kept (the loader removes the one it made if nothing arrived) |
| `licence` | The licence the program ran under when the operation started: see [the licence in a record](#the-licence-in-a-record). `null` when the program that wrote the record did not say, which `adl_load` always does |
| `licence.edition` | The edition the program ran as: `community`, `pro` or `enterprise`. A licence that is not in force (ended, not started, withdrawn, for another computer, or a clock that looks wrong) is `community` |
| `licence.state` | The state of the licence: `none` (no licence file), `valid`, `expiring`, `grace`, `expired`, `not_yet_valid`, `clock_suspect` or `invalid`. It says why a record is `community` |
| `licence.number` | The licence number of the licence in force, or `null` when none is in force |
| `log` | The lines of the log, in the order they were made |
| `log.at` | When the line was made |
| `log.severity` | `info`, `note`, `warning` or `error` |
| `log.text` | The line, as the window's log says it in English |

#### The licence in a record

A program that reads the licence stamps what it ran as, the way the loader's window does in its log and receipt. `adl_load` reads the licence once, when an operation starts, in the folders the programs read ([Your licence and edition](user-guide/licence.md#where-licence-files-go)), and writes nothing back, not even the clock file. It never stops or changes an operation because of the licence: a licence that cannot be read is the Community edition. The licensee's name and address are not written.

```json
  "licence": {
    "edition": "pro",
    "state": "expiring",
    "number": "ADL-2026-000123"
  },
```

With no licence file it is `{"edition": "community", "state": "none", "number": null}`, and for a licence that has ended `{"edition": "community", "state": "expired", "number": null}`: the number of a licence that is not in force is not written. A computer whose system gives no date cannot judge a licence, and the record says `null`. The commands' events do not carry the licence: it is in the record only. `tests/loader_core/golden/information_licensed.json` is an example.

#### The words of `reason`

The program that ran the operation sets `result`, `reason` and `detail`. The library does not check them, because the engine cannot tell all of them from what it is told: that the target never answered, that a port could not be opened, that the media set changed after it was checked.

| `reason` | `result` | Meaning |
| --- | --- | --- |
| `completed` | `completed` | The operation completed, and for an upload every load did |
| `target_refused` | `failed` | The target refused the operation |
| `target_aborted` | `failed` | The target ended the operation |
| `load_failed` | `failed` | The upload ended and the target failed at least one load |
| `missing_files` | `failed` | The download ended with fewer files than were asked for, or a file failed |
| `protocol_error` | `failed` | What the target sent could not be understood, or its protocol version is not supported |
| `aborted` | `failed` | The operation was aborted from this side. A window can do that; a command with no window cannot |
| `media_set_unreadable` | `failed` | The media set could not be read or checked |
| `media_set_changed` | `failed` | A file of the media set changed after the set was checked |
| `no_answer` | `failed` | The target did not answer |
| `local_error` | `failed` | A port could not be opened, a folder could not be made, or the record could not be written |

The text of the log lines is the window's: each sentence is a source string of the window's translation catalogue, with its numbers and names filled in, and a test holds them to it ([`recorder_wording_test.cpp`](../tests/loader_core/recorder_wording_test.cpp)). The recorder decides what is a line the way the window does: every status file the target sends is a line, a load or a file the target fails is a line the first time and not again, and the description that goes with a status is added only for the statuses whose description the standard says carries a reason.

## File names

Three tests apply to file names. All three are in the code.

| Test | Where | What it requires |
| --- | --- | --- |
| The standard's rules for a name in a media set (ARINC 665-3, 2.2.2) | `check_file_name`, `check_header_file_name` and the checks for data, support and batch files in `adl::arinc665`. The generator's form applies them, together with the next test | At most 255 characters. Printable ASCII with no blank. None of `~ / : \`. Not `.` or `..`. A header file name starts with a manufacturer's code and ends in `.LUH`. A batch file name ends in `.LUB`. A data file does not use an extension that the standard reserves, except `.LUP`. A support file does not use one either, except `.LDR` and `.HDR` |
| `is_portable_file_name` | `adl::arinc665`. `adl::media_tree` applies it to every file and folder name that it writes or reads. The generator's form applies it to the names of the files in its table, to the header file name and to the batch file name. The loader applies it to the download folder name. The mock target applies it before it stores a file | One name that is the same file on every platform. Printable ASCII (0x20 to 0x7E). None of `/ \ : * ? " < >` and not the vertical bar. Not `.` or `..`. Not ending in a dot or a space. Not a device name (`CON`, `PRN`, `AUX`, `NUL`, `COM1` to `COM9`, `LPT1` to `LPT9`, `CONIN$`, `CONOUT$`, in any case, with or without an extension). The length is not limited |
| `is_safe_file_name` | `adl::arinc615a_runner`. The loader applies it to the file names that an operator types for a media defined download, and `DirectoryFileSink` applies it to every name a target sends | `is_portable_file_name`, at most 254 characters, and not ending in `.part` |

A name can pass the first test and fail the second, for example a name with `*` or `?`, or `CON.LUP`. The generator's form applies both tests. It marks such a name on its row (or under the header file or batch part number field). The generator does not generate the set until the operator changes the name.

If a name fails both tests, the form shows the message of the first test. After the operator corrects the name, the form shows the message of the second test. The second test refuses a tree that something other than the generator wrote, when the code writes or reads it.

[Make a media set](user-guide/make-a-media-set.md#file-names) describes both rules, as the generator applies them. [ARINC 615A engine](arinc615a-engine.md#download-544-633-634) describes `is_safe_file_name` and the download sink. [Testing](testing.md#what-there-is) describes `portable_name_test.cpp`. The operator's rule for a download is in [Download](user-guide/download.md#media-defined-you-name-the-files).

## Check values and CRCs

ARINC 665 gives a number to each check value type (Table 5.1). The file holds this number. The TFTP option `checksum_<n>` carries it as `<n>`.

| Number | Type | Length in a file |
| --- | --- | --- |
| 1 | 8-bit CRC | 2 bytes |
| 2 | 16-bit CRC | 2 bytes |
| 3 | 32-bit CRC | 4 bytes |
| 4 | MD5 | 16 bytes |
| 5 | SHA-1 | 20 bytes |

A file stores a check value in whole 16-bit words, most significant byte first. For this reason an 8-bit CRC takes 2 bytes. A file with no check value has the length 0x0000 and nothing more. The operator does not choose the CRCs that the standard fixes (the 16-bit CRC of a file, the Header File CRC, the Load CRC). The operator chooses the check values. The generator offers these choices: none, the three CRCs, MD5 and SHA-1.

| Where | What is recorded | Type | Chosen by |
| --- | --- | --- | --- |
| Header file, each data file | Its length (in words and in bytes), a CRC and a check value | CRC: 16-bit, always. Check value: none or any of the five | The operator, per file (the Check value column of the generator) |
| Header file, each support file | Its length in bytes, a CRC and a check value | As for a data file | As for a data file |
| Header file, the whole load | The Load check value | None or any of the five | The operator (Load check value) |
| Header file, the whole load | The Load CRC | 32-bit CRC, always | Fixed by the standard |
| Header file, itself | The Header File CRC | 16-bit CRC, always | Fixed by the standard |
| `FILES.LUM`, each listed file | A CRC of the whole file, and a check value | CRC: 16-bit, always (0x0000 for `LOADS.LUM` and `BATCHES.LUM`). Check value: none or any of the five | The operator (Each listed file) |
| `FILES.LUM`, itself | A check value, and a CRC at the end of the file | Check value: none or any of the five. CRC: 16-bit | The operator (`FILES.LUM` itself) |
| `LOADS.LUM`, `BATCHES.LUM` and a batch file | A CRC at the end of the file | 16-bit CRC | Fixed by the standard |

The Load check value and the Load CRC cover the whole load. The standard does not say in what order the calculation takes the files. The library takes the header file first, then the data files, then the support files, each in the order that the header file lists them. This is the project's reading. The project did not check it against another tool's files ([ARINC 665-3 coverage](arinc665-coverage.md#places-the-standard-is-unclear)).

In the TFTP exchange, `checksum_<n>` carries the check value of one file as hexadecimal characters:

- **When the target reads a file from the loader** (an upload), the option names the file. This happens when a load holds two files of one name. The value is the 16-bit CRC that the header file records. The loader serves the file of that name with the matching CRC. If only one file has the name, the loader serves it, for any value of the option. If several files have the name and none matches, the loader tells the target that the file is not found.
- **When the target writes a file to the loader** (a download), the option gives the check value for the loader to verify. If the check value does not match, the loader reports it in the log, keeps the file and continues the operation.

The project did not check which check value a real target asks for in an upload ([Where files go, and limits](user-guide/files-and-limits.md#what-has-not-been-checked)).

## `adl_write_payloads`

`adl_write_payloads` writes sample media sets to a folder. The samples are for trying other loaders. It is a command-line program. The other three programs open a window.

```text
adl_write_payloads [--scenario <name>]... <output-directory>
adl_write_payloads --list
```

- `--list` prints each scenario's name and a one-line description. It takes no other argument.
- If you give no `--scenario`, the program writes every scenario. You can repeat `--scenario`. A name that is not a scenario is an error.
- Each scenario goes to `<output-directory>/<scenario>/member_NNN/...`. If the output directory does not exist, the program makes it.
- The program never writes into a `member_NNN` folder that holds anything. It reports "cannot write" and stops.
- The program reads each scenario back from disk and verifies it before it reports it. The report is one line, `<name>: <n> members, <n> files, <n> loads, <n> batches, <n> findings -> <folder>`, followed by one indented line for each finding.
- The exit status is 0 if the program wrote and verified every scenario. It is 1 if one scenario failed to build, write, read back or verify. It is 2 for a usage error.

The program is in [`main.cpp`](../apps/write_payloads/main.cpp) and the scenarios are in [`scenarios.cpp`](../libs/samples/src/scenarios.cpp). The release packages carry the program. It is beside the other programs in the Windows zip, in `bin/` in the Linux archive, and in `tools/` in the macOS disk image ([Releasing](releasing.md#what-a-release-contains)). [Building](building.md#writing-sample-payloads) shows the commands. No other loader read the trees that it writes.

### Scenarios

| Scenario | Media set | Members | What it holds |
| --- | --- | --- | --- |
| `two-member` | `ACM-SET-0001` | 2 | One load (`ACM47-1234-5678`, header file `ACM47.LUH`, for the hardware IDs `ACME` and `0A2B`). The data file `APP.LUP` is in the load's folder on member 1. The data file `DATA.LUP` is in `disk001` below it on member 2. The support file `CONFIG.LDR` is on member 1. The batch file `ACM47.LUB` is on member 2. `NON_LOAD.CRC` is in the root of member 1 and in no header file. `FILES.LUM` records a CRC-32 for each listed file and has a SHA-1 of its own. The header file records a CRC-32 for `APP.LUP`, an MD5 for `CONFIG.LDR` and a CRC-16 for the whole load |
| `arinc615` | `ACM-615-SET` | 1 | An ARINC 615 part (Appendix F-1) with a folder for each disk. Two data files have the name `LOAD.BIN` and differ in content. One is in `disk001` and one is in `disk002`. The support files `CONFIG.LDR` and `EXCONFIG.LDR` are in `disk001`. The header file is `ACM60.LUH` |
| `boeing777` | `ACM-777-SET` | 1 | A Boeing 777 load (Appendix F-2). The data files are `ACM12345.001` and `ACM12345.002`. The legacy header `ACM12345.HDR` and `CONFIG.LDR` are support files. `DISK.DIR` and `NON_LOAD.CRC` are in the root of the member and in no header file. The header file is `ACM61.LUH` |
| `arinc615-boeing777` | `ACM-ALL-SET` | 1 | A load that both kinds of loader can use (Appendix F-3). The data file is `ACM12345.001`. The support files are `ACM12345.HDR`, `CONFIG.LDR` and `EXCONFIG.LDR`. The header file is `ACM62.LUH` |

The three Appendix F sets record no check value beyond the 16-bit CRCs, which are always written.

## The media set description

`adl_make_set make` makes a media set from a description file: a JSON file that names the files to put in the set, their part numbers, the number of members, the check value types and the batch file. The same description and the same files give the same set, byte for byte, on every run and on every desktop, because a description holds nothing of the computer it was written on: no output path, no time, and no path of its own (a `source` is relative). [Command line and exit codes](user-guide/command-line.md#adl_make_set) says how the program is run. The window of the media set generator makes one load; a description can make several.

The file is UTF-8 without a byte order mark. It is read with the strict JSON reader of the licence library (`adl/licence/json.hpp`), which refuses what a plain parser lets through, so that no two readers can disagree about what a file says: a key given twice in one object, a comment, a trailing comma, text after the value, a control character in a string, bytes that are not UTF-8, a lone surrogate in an escape, and a value nested more than eight levels deep (a description needs five). The reader says only that the text is not JSON it reads, and does not say where. A key that is not in the tables below is refused, with its place in the file, so that a mistyped key cannot make a set other than the one meant. A new key that changes what a set is will come with a new `format`.

### An example

Two loads, two members and a batch. The files it names are in a folder `payloads` beside it. The first load is for two targets and the second is for one of them, so the batch that is derived names both loads for `ACME` and the first for `ACMEFMS`.

```json
{
  "format": 1,
  "kind": "adl-media-set-description",
  "media_set": {
    "part_number": "ACM-SET-0001",
    "members": 2,
    "files_check": "sha1",
    "files_list_check": "crc32"
  },
  "loads": [
    {
      "part_number": "ACM47-1234-5678",
      "header_file": "ACM47.LUH",
      "type": "OPS",
      "target_hardware_ids": ["ACME", "ACMEFMS"],
      "check": "sha1",
      "files": [
        { "source": "payloads/app.bin", "name": "APPCODE.LUP", "kind": "data", "check": "crc32" },
        { "source": "payloads/nav.bin", "name": "NAVDATA.LUP", "kind": "data", "check": "md5" },
        { "source": "payloads/CONFIG.LDR", "kind": "support" }
      ]
    },
    {
      "part_number": "ACM4C-0100-0200",
      "type": { "description": "Test software", "id": 4 },
      "target_hardware_ids": ["ACME"],
      "files": [
        { "source": "payloads/selftest.bin", "name": "SELFTEST.LUP", "check": "crc16" }
      ]
    }
  ],
  "batch": {
    "part_number": "ACM4D-0100-0300",
    "comment": "Both loads for the unit"
  }
}
```

### The keys

A key marked required has to be there. Any other key may be left out, and then the default applies. A JSON `null` is the same as leaving the key out. A string that is there has to hold at least one character, so to say "no comment" leave `comment` out.

**The whole file**

| Key | Value |
| --- | --- |
| `format` | Required. The whole number 1. Any other number is refused: "format 2 is not one this program reads (it reads format 1)" |
| `kind` | Required. The text `adl-media-set-description` |
| `media_set` | Required. An object, below |
| `loads` | Required. A list of 1 to 100 objects, below, in the order they are listed in `LOADS.LUM` |
| `batch` | An object, below. No batch when it is left out |

**`media_set`**

| Key | Value | Default |
| --- | --- | --- |
| `part_number` | Required. The media set part number. The rules of ARINC 665-3 section 3.1 that the generator's window applies: at most 15 characters, no blank, not ending in a hyphen, without I, Q and Z | |
| `members` | The number of members, 1 to 255 | 1 |
| `files_check` | The check value that `FILES.LUM` records for each file it lists: a check type | `none` |
| `files_list_check` | The check value that `FILES.LUM` records for itself: a check type | `none` |

A **check type** is one of `none`, `crc8`, `crc16`, `crc32`, `md5` and `sha1`: the types of ARINC 665-3 table 5.1.

**Each of `loads`**

| Key | Value | Default |
| --- | --- | --- |
| `part_number` | Required. The load part number, in the form `MMMCC-SSSS-SSSS` with the right check characters (section 2.1). Two loads cannot have the same one | |
| `header_file` | The header file's name: a manufacturer's code, then the rest, ending in `.LUH`, and a name every system accepts. Two loads cannot have the same one | The first three characters of the part number, then `.LUH` |
| `type` | The load type: `null` for none, one of `OPS`, `NDB`, `ADB` and `TST` (the window's four: operational software 0x0001, navigation database 0x0002, aeronautical database 0x0003 and test software 0x0004, with the English words the window writes into the header file), or an object `{"description": ..., "id": ...}` for a type that the system designer assigned: the description is 1 to 255 printable ASCII characters and the id is 0 to 65535 | none |
| `target_hardware_ids` | A list of 0 to 64 target hardware IDs, each 4 to 15 characters or an ARINC 429 equipment code (section 1.5). One twice is refused | empty |
| `check` | The load check value that the header file records: a check type | `none` |
| `files` | Required. A list of 1 to 2000 objects, below, in the order of the header file's lists. At least one is a data file | |

At most 20000 files are named in all.

**Each of `files`**

| Key | Value | Default |
| --- | --- | --- |
| `source` | Required. The file to read: a relative path with `/` between its parts, 1 to 1024 bytes. It has no `\`, no `:`, no control character, no part that is empty or is `.`, and does not start with `/`. A part `..` is allowed. It is read from the folder that holds the description, or from `--source-root`. The path is never written into the set | |
| `name` | The name on the media set. The rules of the window: ARINC 665's rules for a data file or for a support file (a data file cannot have an extension that table 3.2.2-1 reserves, such as `LDR`), and a name every system accepts (no `* ? " < > |`, no dot or space at the end, no device name such as `CON`). Two files of one load cannot have names that differ only in capitals | The last part of `source` |
| `kind` | `data` or `support`. A support file is for a file such as `CONFIG.LDR` | `data` |
| `check` | The check value that the header file records for this file: a check type | `none` |

**`batch`**

| Key | Value | Default |
| --- | --- | --- |
| `part_number` | Required. The batch part number, in the form `MMMCC-SSSS-SSSS` | |
| `file_name` | The batch file's name, ending in `.LUB` and a name every system accepts (`NUL.LUB` is refused) | The first three characters of the batch part number, then `.LUB` |
| `comment` | 1 to 255 printable ASCII characters | none |
| `targets` | A list of 1 to 64 objects `{"id": ..., "loads": [...]}`: the `THW_ID_POS` of a target, and 1 to 100 load part numbers of this set | Each target hardware ID of the loads, in the order they are first met, with the loads that name it, in the order of the loads |

A batch that names no target (no `targets`, and no load has a hardware ID) is refused.

The strings of the text keys above are at most 255 bytes, before the rule of the standard that applies to them.

### How the set is laid out

This is the layout of the generator's window, and the description does not change it.

- A load's folder is named for its part number without the hyphens (`ACM4712345678`) and is in the root of the member that holds its header file, which is member 1. The header file and the support files are in it.
- With one member, the data files are there too. With more than one, a load's data files are dealt out round-robin starting at member 1, each into a folder of the same name inside the load's folder (`ACM4712345678/ACM4712345678`), on member 1 as on the others. Each load starts again at member 1.
- Two loads can each have a file of one name: they are in folders of their own.
- The batch file is in the root of member 1. `BATCHES.LUM` is on every member when there is a batch.
- Every member has `LOADS.LUM` and `FILES.LUM`. The tree is written as `member_001`, `member_002` and so on ([The media set on disk](#the-media-set-on-disk)).

What a description leaves out: user defined data, part flags, target positions in the header file, files that belong to no load (such as `DISK.DIR`), a `member` for a file, and a description on standard input. They can be added as keys.

## The media set inspection

`adl_make_set inspect <folder> --json` reads any media set, not only one that `adl_make_set` made, and writes **one JSON object on one line** that says what a comparison, a manifest or a rule about a site's own part numbers and layout needs. It is not an event: it has no `event` and no `t`, and no `started` or `finished`. It carries its own outcome, so a folder that is not a media set is a document too, with the lists empty. It is written once, when the work is done, and nothing else is written to standard output.

It is UTF-8, written by hand, with the keys in the order of the tables below, no spaces, and a line feed at the end (on Windows a carriage return may come before it). A reader accepts both. Every string is valid UTF-8: a byte that is not part of a well-formed sequence is written as U+FFFD. A reader refuses a `format` it does not know and ignores a key it does not know. A key can be added without changing `format`; removing one, renaming one or changing what one means changes it. The order of every list is the order in the media set's own files, so the same set always gives the same document.

The set is read with `read_media_set`, which verifies every file and every check value, so a set that can be inspected is a set that verifies.

### The keys

**The whole document**

| Key | Value |
| --- | --- |
| `format` | 1 |
| `kind` | `adl-media-set-inspection` |
| `program` | `{"name": "adl_make_set", "version": ...}` |
| `result` | `completed` or `failed` |
| `reason` | `completed`, `set_invalid` or `folder_unreadable`: the words of the table in [Command line and exit codes](user-guide/command-line.md#exit-codes-of-adl_make_set) |
| `detail` | One English sentence |
| `exit_code` | The exit code of the program |
| `folder` | The folder as it was given |
| `media_set` | The header fields, below; `null` when `result` is `failed` |
| `loads` | The loads, below; empty when it failed |
| `batches` | The batches, below; empty when it failed |
| `files` | Every file that `FILES.LUM` lists, below; empty when it failed |
| `unlisted_files` | Files that are on a member and that `FILES.LUM` does not list (it never lists itself), by member, then folder, then name: `name`, `pathname`, `member`, `size`; empty when there are none |
| `findings` | Where the set departs from the standard's recommendations, as sentences `clause: message`; empty when there are none |

**`media_set`**

| Key | Value |
| --- | --- |
| `part_number` | The media set part number |
| `members` | The number of members the lists say |
| `members_present` | The member numbers that were read, in order |
| `format_versions` | `{"loads_list": ..., "files_list": ..., "batches_list": ...}`: the file format version of each list, as text such as `0xA004`; `batches_list` is `null` when the set has no batch |
| `user_defined_data` | `{"loads_list": ..., "files_list": ..., "batches_list": ...}`: the user defined data of each list as upper-case hexadecimal, an empty string for none; `batches_list` is `null` when the set has no batch |
| `files_list_check_type` | The check type word of the check value that `FILES.LUM` records for itself |
| `files_list_check_value` | Its value, or `null` |
| `member_sizes` | A list with one entry for each member read, in order: `{"member": ..., "files": ..., "size": ...}`, the number of the member, how many files are on it and their size in bytes. It counts every file on the member: the lists, `FILES.LUM` (which is in neither `files` nor `unlisted_files`) and any file that `FILES.LUM` does not list. So the sum of `size` over the members is what the set takes on disk, which the sizes in `files` and `unlisted_files` do not give |

**Each of `loads`** (from `LOADS.LUM` and the header file)

| Key | Value |
| --- | --- |
| `part_number`, `header_file` | The part number and the header file's name |
| `header_member`, `header_pathname` | The member that holds the header file, and its folder as `FILES.LUM` writes it (`\ACM4712345678\`) |
| `format_version` | The file format version of the header file, such as `0x8004` |
| `type` | `{"description": ..., "id": ...}`, or `null` |
| `is_download` | The part flag, `true` or `false` |
| `target_hardware_ids` | A list of text |
| `target_hardware_ids_with_positions` | A list of `{"id": ..., "positions": [...]}`; empty when the load is for every position |
| `check_type`, `check_value` | The load check value: a check type word and its value, or `none` and `null` |
| `load_crc` | The Load CRC, 8 upper-case hexadecimal digits |
| `user_defined_data` | Upper-case hexadecimal, an empty string for none |
| `data_files`, `support_files` | Lists of load files, below, in the order of the header file |

**Each load file** (what the header file records for a file, joined with where `FILES.LUM` has it)

| Key | Value |
| --- | --- |
| `name`, `part_number` | As in the header file. The file's own part number is usually an empty string |
| `size` | The size in bytes of the file on its member |
| `crc16` | The 16-bit CRC, 4 upper-case hexadecimal digits |
| `check_type`, `check_value` | The check value that the *header file* records for the file: a check type word and its value, or `none` and `null` |
| `member`, `pathname` | Where the file is, found as ARINC 665-3 section 3.2.4.2 says: the file of that name below the load's folder, then the one with the CRC the header records, then the first |

**Each of `batches`**

| Key | Value |
| --- | --- |
| `part_number`, `file_name` | The batch part number and the batch file's name |
| `member`, `pathname` | Where the batch file is |
| `format_version`, `comment` | The file format version, such as `0x9004`, and the comment (an empty string for none) |
| `targets` | A list of `{"target_hardware_id_position": ..., "loads": [{"header_file_name": ..., "load_part_number": ...}]}` |

**Each of `files`** (what `FILES.LUM` lists, `LOADS.LUM` and `BATCHES.LUM` of every member included)

| Key | Value |
| --- | --- |
| `name`, `pathname`, `member` | The file and where it is |
| `size` | The size in bytes of the file on its member |
| `crc16` | The 16-bit CRC, 4 upper-case hexadecimal digits |
| `check_type`, `check_value` | The check value that *`FILES.LUM`* records for the file: a check type word and its value, or `none` and `null` |

A check type word is `none`, `crc8`, `crc16`, `crc32`, `md5` or `sha1`, and `type_<n>` for a number that is none of them (`type_9`). A check value is the bytes as the file stores them, in 16-bit words with the most significant byte first, as upper-case hexadecimal: an 8-bit CRC is four digits, a zero byte and the CRC.

### An example

The set of the example above, made by `adl_make_set make` and read by `adl_make_set inspect --json` (the document is one line; it is wrapped here, and the list of `files` is cut after its first two entries):

```json
{
  "format": 1,
  "kind": "adl-media-set-inspection",
  "program": { "name": "adl_make_set", "version": "0.1.2" },
  "result": "completed",
  "reason": "completed",
  "detail": "Media set ACM-SET-0001 read: 2 members, 13 files, 2 findings.",
  "exit_code": 0,
  "folder": "out/ACM-SET-0001",
  "media_set": {
    "part_number": "ACM-SET-0001",
    "members": 2,
    "members_present": [1, 2],
    "format_versions": { "loads_list": "0xA004", "files_list": "0xA004", "batches_list": "0xA004" },
    "user_defined_data": { "loads_list": "", "files_list": "", "batches_list": "" },
    "files_list_check_type": "crc32",
    "files_list_check_value": "347489EF",
    "member_sizes": [
      { "member": 1, "files": 9, "size": 1545 },
      { "member": 2, "files": 4, "size": 899 }
    ]
  },
  "loads": [
    {
      "part_number": "ACM47-1234-5678",
      "header_file": "ACM47.LUH",
      "header_member": 1,
      "header_pathname": "\\ACM4712345678\\",
      "format_version": "0x8004",
      "type": { "description": "Operational software", "id": 1 },
      "is_download": false,
      "target_hardware_ids": ["ACME", "ACMEFMS"],
      "target_hardware_ids_with_positions": [],
      "check_type": "sha1",
      "check_value": "FA115FD351D82BBA22114E26D601900A77EECF58",
      "load_crc": "ED82CAFF",
      "user_defined_data": "",
      "data_files": [
        {
          "name": "APPCODE.LUP", "part_number": "", "size": 81, "crc16": "F283",
          "check_type": "crc32", "check_value": "2FDA8452",
          "member": 1, "pathname": "\\ACM4712345678\\ACM4712345678\\"
        },
        {
          "name": "NAVDATA.LUP", "part_number": "", "size": 5, "crc16": "49D6",
          "check_type": "md5", "check_value": "EB61EEAD90E3B899C6BCBE27AC581660",
          "member": 2, "pathname": "\\ACM4712345678\\ACM4712345678\\"
        }
      ],
      "support_files": [
        {
          "name": "CONFIG.LDR", "part_number": "", "size": 4, "crc16": "BFFA",
          "check_type": "none", "check_value": null,
          "member": 1, "pathname": "\\ACM4712345678\\"
        }
      ]
    }
  ],
  "batches": [
    {
      "part_number": "ACM4D-0100-0300",
      "file_name": "ACM.LUB",
      "member": 1,
      "pathname": "\\",
      "format_version": "0x9004",
      "comment": "Both loads for the unit",
      "targets": [
        {
          "target_hardware_id_position": "ACME",
          "loads": [
            { "header_file_name": "ACM47.LUH", "load_part_number": "ACM47-1234-5678" },
            { "header_file_name": "ACM.LUH", "load_part_number": "ACM4C-0100-0200" }
          ]
        }
      ]
    }
  ],
  "files": [
    {
      "name": "LOADS.LUM", "pathname": "\\", "member": 1, "size": 132, "crc16": "0000",
      "check_type": "sha1", "check_value": "4A49883D21A91B38D3F5036CA9FE7367E14D2C12"
    }
  ],
  "unlisted_files": [],
  "findings": [
    "2.2.3.2: the data file APPCODE.LUP is not a whole number of 16-bit words",
    "2.2.3.2: the data file NAVDATA.LUP is not a whole number of 16-bit words"
  ]
}
```

The second load, the second batch target and the other files are cut from this copy. A folder that is not a media set gives the same keys with the failure in them:

```json
{"format":1,"kind":"adl-media-set-inspection","program":{"name":"adl_make_set","version":"0.1.2"},"result":"failed","reason":"folder_unreadable","detail":"nothing is not a folder, or cannot be read.","exit_code":3,"folder":"nothing","media_set":null,"loads":[],"batches":[],"files":[],"unlisted_files":[],"findings":[]}
```

## Loader scenario file

A scenario file makes the loader do something wrong on purpose, at a chosen moment, and the same way every run, so that a supplier of a target can see how the target reacts. It is read by `adl_load` (`--scenario <file>`, [the command line](user-guide/command-line.md)) and by nothing else. It is the loader's side of the file the mock target reads (`adl-mock-scenario`): the same top level, the same `when`, the same `per_mille` and the same random numbers, and its own `on`, `count` and `do`, because what the loader can do wrong is what it sends.

The commands never say that a target is right or wrong. They say what the loader did and when (`scenario_step`), and how the operation ended. What a target should do, in the table below, is how this project reads the standard; nothing here has been run against real equipment ([what has been checked](status.md)).

```json
{
  "kind": "adl-loader-scenario",
  "format": 1,
  "name": "A block lost twice, then a wrong abort code",
  "description": "Block 2 of LOAD1.BIN is lost twice after the third request. The fourth status file is answered with an ABORT of a code the loader does not use. Twenty seconds in the loader goes silent for five. One data block in fifty is damaged.",
  "seed": 7,
  "steps": [
    { "when": { "request": 3 }, "on": { "datagram": "data", "file": "LOAD1.BIN", "block": 2 }, "do": { "action": "drop" }, "count": 2 },
    { "when": { "status_file": 4 }, "on": { "datagram": "reply" }, "do": { "action": "abort_message", "status": "0x7777" } },
    { "when": { "after_ms": 20000 }, "do": { "action": "silent", "for_ms": 5000 } },
    { "comment": "random damage", "when": { "after_ms": 0, "operation": "upload" }, "on": { "datagram": "data" }, "do": { "action": "corrupt", "offset": 4, "xor": 1 }, "count": "all", "per_mille": 20 }
  ]
}
```

The file is UTF-8 JSON, read by the strict reader of the licence library: no comment, no trailing comma, no repeated key, nested at most eight levels, whole numbers only (a number written with a fraction or an exponent is refused wherever a number is wanted). It is at most 256 KiB. A key that this version does not know is refused, not ignored, so that a misspelt `per_mile` cannot silently leave a fault out.

### The top level

| Key | Value | Limits |
| --- | --- | --- |
| `kind` | `adl-loader-scenario` | required. A file with `adl-mock-scenario` is for `adl_mock` and is refused with a sentence that says so |
| `format` | 1 | required. A larger number is refused as "made for a newer version" |
| `name` | text | optional, 1 to 64 characters, no control character |
| `description` | text | optional, 1 to 1000 characters |
| `seed` | whole number | optional, 0 to 9007199254740991. Required when a step has `per_mille` or a delay range |
| `steps` | list of steps | required, 0 to 1000 steps. An empty list changes nothing |

### A step

A step says when it is in effect (`when`), which of the datagrams the loader sends it acts on (`on`) and what it does to them (`do`). Steps are counted from 1 in the events and the sentences.

| Key | Value |
| --- | --- |
| `when` | required, below |
| `do` | required, below |
| `on` | optional, below. Not for `abort` or `silent`, which act on the operation |
| `count` | optional: 1 to 1000000, or `"all"`. Each time the trigger occurs the step acts on this many of the next datagrams that match `on` (default 1), or on every one that matches from then on. Not for `abort` or `silent` |
| `per_mille` | optional, 1 to 1000. The chance, in thousandths, that the step acts on a datagram it could act on; drawn from the step's own random numbers (below). The mock target's file draws once for each occurrence of the trigger; the loader's unit is the datagram, so it draws for each datagram |
| `comment` | optional, 1 to 200 characters, never used |

When more than one step could act on a datagram the first in the list does, and the others wait for the next. A step whose chance says no does not take the datagram.

**`when`** has exactly one trigger. The loader counts what it receives: a request is a request the target sends to it.

| Key | Meaning |
| --- | --- |
| `request` (1 to 1000000) | the nth request the target has sent (a read or write request arriving on the loader's control port) |
| `status_file` (1 to 1000000) | the nth status file (`.LCS`, `.LUS`, `.LNS`) the target has started to write |
| `after_ms` (0 to 86400000) | this many milliseconds after the operation began, which is when the loader sent its first datagram. `0` is from the start |
| `every` (1 to 1000000; with `after_ms` 10 to 86400000) | after the first time, again each so many requests, status files or milliseconds. Not for `abort` or `silent` |
| `times` (1 to 1000000) | at most so many times in all. Not for `abort` or `silent` |
| `operation` | `information`, `upload`, `download_media_defined` or `download_operator_defined`: the step is in effect only in a run of that operation, and is not counted as unused in another |

**`on`** names the datagrams a step acts on; a datagram has to match every key that is given.

| Key | Meaning |
| --- | --- |
| `datagram` | `request`, `option_ack`, `ack`, `data`, `error` (WAIT and ABORT included), `reply` (the first datagram the loader sends in answer to a request of the target, whatever it is) or `any` (the default). For `wait` the default is `reply` |
| `file` | the file the datagram's transfer is for: a name (letters of either case), or an extension from its dot (`".LUS"`) for every file with it |
| `block` | a `data` or `ack` datagram of this block number, 0 to 65535. A block sent again matches again |

### What the steps do

| `action` | Keys | What the loader sends | What a target should do (this project's reading of the standard) |
| --- | --- | --- | --- |
| `drop` | none | the datagram is not sent | send its own last datagram again after its time-out (2 s, one retry), and carry on when the loader sends again |
| `duplicate` | `copies` 2 to 16 (2) | the datagram is sent that many times in a row. Several copies of a request are a burst | answer a repeated request with its first answer; acknowledge a repeated block again and write it once; never send a block again because it saw a duplicate acknowledgement |
| `delay` | `ms` 1 to 60000, or `min_ms` and `max_ms` 0 to 60000 (the time is drawn from the step's random numbers; it needs a `seed`) | the datagram is sent later. Past the 2 s time-out the target has already sent its own datagram again, so the late one arrives as a duplicate | as for a duplicate; a late block of a transfer that has moved on is ignored |
| `reorder` | `within_ms` 1 to 60000 (1000) | the datagram is held and sent after the next datagram the loader sends, to anyone. One transfer is lock-step, so this shows between two transfers; if none follows within `within_ms` the datagram is sent then | a block or an acknowledgement that is not the one expected is ignored or answered with the last acknowledgement, never written out of place |
| `corrupt` | `offset` 0 to 65535 (4), `xor` 1 to 255 (1) | one byte of the datagram is changed: byte `offset`, counted from the datagram's first byte (4 is the first byte of a block's data), is exclusive-or'ed with `xor`. Past the end it is the last byte | find the damage with the check value the load's header file holds for the file, and fail that load in its status file |
| `check_value` | none | in the next option acknowledgement that carries a `checksum_<n>` option, the value's first hexadecimal digit is changed. The loader has such an option only when it echoes one the target sent in a read request | the option is the target's own value coming back; one that is not what it sent is not what it asked for: note it, and go by the header file's check value |
| `length` | `delta` -65535 to 65535, not 0 | the datagram is made `delta` bytes longer (zeros) or shorter (cut). A last block that is cut makes the file shorter than the `tsize` announced; a block cut in the middle is a short block, which ends a file | a file whose length is not the size announced fails the transfer; a block longer than the block size is an illegal operation (error 4) |
| `error` | `code` 0 to 65535, `text` 1 to 64 characters (none) | the datagram is replaced by an ERROR packet | end that transfer; the operation goes on if it can |
| `wait` | `seconds` 1 to 65535 | the datagram, which is meant to be the answer to a request, is replaced by `WAIT:seconds`. With `count` more than 1 each request is answered with it | stop that transfer, ask again after the seconds, and give up after a number of tries of its own (the loader's is 10) |
| `abort_message` | `status`: `"0x"` and four hexadecimal digits | the datagram is replaced by `ABORT:XXXX`. The loader goes on as if its own answer had been sent. This is how the loader answers a status file with a code it should not use | end the operation and say so in its last status file. 0x1004 and 0x1005 are the loader's two codes; what a target does with another is not defined by the standard as this project reads it, and the report says what it did |
| `abort` | `status`: `"0x1004"` or `"0x1005"` (`"0x1005"`) | the loader's own abort at that moment (the operator's abort): the open transfers get `ABORT`, and the next status file is answered with it | stop its transfers and confirm with a status file that carries the loader's code. The loader then ends as `aborted` with the abort confirmed |
| `silent` | `for_ms` 1 to 86400000 (none) | nothing the loader would send leaves it, for `for_ms` or, with none, for the rest of the operation | give up on its transfers after its retries and end the operation or time it out; never hang. The loader's own time-out is 13 seconds |

The loader goes on as it would if the datagram had been lost or damaged on the network: its time-outs and retries are its own and are not changed by a step.

### Random numbers

A scenario that uses `per_mille` or a delay range has a `seed`, and the same scenario against the same target gives the same history. The generator is SplitMix64, with integer arithmetic only, so that any program can reproduce it. The seed starts a first generator, and its nth output seeds the generator of step n, so that what one step draws never depends on what another did. A chance draws one number from [1, 1000] and the step acts when it is at most `per_mille`; a delay range draws one number from [`min_ms`, `max_ms`]; both by rejection, so that every number is as likely as any other. A step with an `after_ms` trigger is as repeatable as the clock and the target's own timing.

### When the file is refused

`adl_load` refuses the file before it opens a port or writes anything, with one sentence that names the file and the step and the key (`step 3: "seconds" must be a whole number from 1 to 65535`), and exits with 5. The strict reader says only that a file is not valid JSON, with no place in it. A step that was in effect and never acted (the datagram it waited for did not come) is not an error: the last event lists the steps that never acted, so that a run that did not do what the file says can be seen.
