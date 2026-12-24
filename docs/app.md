# The application

`apps/app` is the Qt 6.12 application: a window on the libraries, and nothing else. It holds no protocol logic and
no file format. For ARINC 615A and 665, it uses `adl::arinc615a`, `adl::arinc615a_runner`, `adl::arinc665` and
`adl::media_tree`. For the operating system, it uses `adl::platform`. Qt is used here and nowhere else.

FIND, the Information, Upload and Download operations are built. What the window does today:

| What | How |
| --- | --- |
| Choose a media set | A directory with one directory for each member (what `adl::media_tree` writes and `adl_write_payloads` makes). The loader reads it with `read_media_set_tree` and `read_media_set`. The window shows the part number, the number of members and each load. For each load, it shows the header file and the number of data and support files. It also shows each finding, which is a place where the set is different from what the standard says. Each load has a check box. An Upload sends the ticked loads. |
| Check a media set | The validation gate: to read the set **is** to check it, because the read verifies each file and its check values. If a set reads, its structure is valid and you can upload it. If a set does not read, the loader refuses it with the reason, and Upload stays disabled. The check runs when you select the set (a preference can turn this off) and again when you request it. It makes the index again, so it finds files that changed on disk after the first read. Findings are deviations from the standard's recommendations: they are listed as warnings and do not block an upload. |
| Media set properties | A dialog with the set's identity (part number, members, batches), its loads, each file of `FILES.LUM` (name, member, pathname, CRC) and the findings. |
| Find targets | FIND (Attachment 3): broadcast, three seconds. The window lists the targets that answered. Your selection fills in the address and the `<THW_ID_POS>`. Target properties shows the answer's fields (hardware identifier, type name, position, literal name, manufacturer code). |
| Name a target by hand | An IPv4 address and a `<THW_ID_POS>` can be typed, for a target that does not answer FIND (or through AFDX, which has no broadcast). |
| Read information | The Information operation (5.4.2): the target's status files and its list of hardware and parts, with an abort button. |
| Upload | The Upload operation (5.4.3): the ticked loads of the media set are loaded to the target. The target reads the header, data and support files from the media set on disk. The window shows the progress of the target's list. Adjacent to each ticked load, it shows the percentage and the status of that load, from the upload status files. If the target stopped a load, the window shows the reason. With the abort button. See [what the Upload operation needs](#what-the-upload-operation-needs-from-the-application). |
| Download | The Download operation (5.4.4), in the two modes. Media defined: the operator names the files the target is to send. Operator defined: the window shows the target's list of files, and you tick the files that you want. The selection goes back through the engine's deferred-selection route. "Choose none" cancels the operation as the standard tells you. The files go into a new `DNLD_DATA_<THW_ID_POS>_<number>` directory in the download directory (Preferences): the number is the lowest free one. A download that receives no file does not keep a directory. This occurs when the target denies it or does not answer, the operator cancels or aborts, or the loader cannot run. A download that received anything keeps its directory. The row of each file has its own status and progress. The abort button also works for downloads. See [what the Download operation needs](#what-the-download-operation-needs-from-the-application). |
| Preferences | Persistent settings, in a two-column modal page from the Preferences button of the header. They are: the last media set directory (which the loader opens again at start-up), a default target address and `<THW_ID_POS>`, and the control port of the loader. If the port is not 59, the loader sends it to the target as the `port` option. Thus the loader and a target can share one computer. Other settings are the download directory, the capacity of the activity log and the language. There are two more preferences. One sets if FIND runs automatically before an operation with no target. One sets if the loader checks a media set when you select it. FIND uses one answer automatically. If there is no answer, or more than one, the operator makes the selection. The dialog edits a working copy: Save writes it, Cancel and Esc do not change the stored values. |
| About | The `ADL` mark, the purpose of the window, and the licence and repository link. It also has the build provenance, which the configure step makes: version, git describe, full commit, branch, build target, Qt version and a dirty-tree marker. |
| The window's look | The shared design system in `libs/ui` (taken from ICL Forge, a separate application, with code that is not in this repository): `Theme.qml` is the only source for colour (Signal light and dark), type, spacing and geometry. The shared controls use it (`AppButton`, `AppCheckBox`, `AppTextField`, `AppComboBox`, `AppSpinBox`, `SegmentedControl`, `FocusRing`). The header and footer, the chips, the log and the dialogs use it also. The three applications compile the same source ([the design system](design-system.md)). |
| The first launch | A first-run page before the workbench. It has the purpose of the window, one primary button that opens the workbench and an optional button to select a media set. The defaults are in a closed section. Passing it one time is stored (its fields are the preferences), so each subsequent launch goes straight to the workbench. |
| The language | All text goes through `qsTr`/`tr`. The three programs offer the same eight languages: English (the source), French, Spanish, German, Yiddish, Hebrew, Simplified Chinese and Japanese. They share one `adl::ui::LanguageManager` and its picker, which the loader has in Preferences. It installs the catalogues for the saved language. On a first run, it uses the language of the system, then English. It sets the layout direction and the typeface, and translates the open window again, **which includes what the engine said before**. Results, failures, log lines and the details of the checks are `Message`s, and the window translates them when it reads them. Hebrew and Yiddish **mirror the full window** (`LayoutMirroring` on the window root) and are set in the bundled Noto Sans Hebrew. Counts are real plurals (`%n`, with numerus forms). **Each message has a translation in each language. All seven translations are machine-drafted first versions, and no speaker reviewed them.** These are not translated: the findings of the ARINC 665 library, the names of its errors, and platform error codes. The text that the target sends and the engine log of the mock target are also not translated. [Translations](translations.md) has the details. |
| The target that was used | The loader keeps the address and the `<THW_ID_POS>` of the last operation. At start-up, it puts them back into the window. The Preferences defaults fill the fields on a first run, and again when the operator deletes the text in one. |
| The activity log | What the target said (its answer, each status file) and the engine's notices (a lost or repeated status file, a refused request, a checksum that did not agree, a WAIT), with the time, oldest first. |
| The outcome | The end of the operation (the engine's `OutcomeCode`). For an abort, it also shows if the target confirmed the stop. A failure also opens a dialog one time, with the outcome and the detail. If the application knows a hint, the dialog shows it. Examples are a bad address, a media set that does not read, or an abort that the target did not confirm. A status bar has the current state, the target and the media set. |

## The window

The window is one of three instruments on a shared design system (`libs/ui`, given in [the design
system](design-system.md)). The workbench is a fixed context rail adjacent to a work area:

- **The rail** is target (01) then media set (02). The target fields and the FIND results are
  always above the set, and the loads and their check boxes live in the media set block. The
  rail scrolls by itself, and the action is not in it.
- **The work area** has a fixed `Upload` / `Download` switch. `Upload` shows the plan, the three
  preflight checks (target, set, loads), the payload table of the ticked loads and the receipt of
  the last transfer. `Download` shows the mode and its result, the file list and the
  destination directory. The activity log and the target's configuration share a collapsible dock
  below it.
- **The action bar** stays at the bottom. The current state and the progress are on the left.
  Then come `Read information`, the one primary button (`Upload` or `Download`) and, during a
  job, `Abort`.
- **The header** contains the `ADL` mark, the product and its scope, a readiness chip,
  Preferences and About. The footer contains the state, the target, the media set and the
  version.

The loader reads and checks a media set when you select it, and `Re-check` does it again. If a set
reads, it is valid. The window shows its findings as warnings, one time, below the set.
Immediately above the action, the preflight shows the target, the set and the number of ticked
loads again.

The payload table names each load that the loader will send. If you close the window during a job,
it asks if you want to continue or to stop and close. The second selection asks the target to
abort and waits for it.

## Layout

```text
apps/app/
  main.cpp            creates the QGuiApplication, one LoaderModel, the QML engine and the language manager
  frame_profiler      the window's frame loop for a profiling build (docs/profiling.md)
  qml/                Main.qml (the shell), UploadPanel.qml, DownloadPanel.qml, ActivityDock.qml,
                      FirstRunScreen.qml, the preferences, media set properties and target
                      properties dialogs, and the Pro tools dialogs (ProToolsDialog.qml, ProToolRunDialog.qml,
                      ProToolAuditDialog.qml) (the About and Licences dialogs are in libs/ui)
  translations/       the catalogues (adl_app_<code>.ts for the seven languages, adl_app_en.ts for the
                      English plural forms), compiled into the window's module; the shared
                      components' are in libs/ui/translations. LanguageManager is libs/ui's.
  core/               adl_app_core: everything but the window, Qt Core only
    engine_worker     the engine on its own thread, the abort and the deferred download choice (the run and the gate are adl::loader_core's)
    loader_model      what the QML talks to: properties and a few invokable functions
    settings          the persistent preferences (QSettings), read at start-up
    models            the list models (the loads carry the operator's ticks and the progress)
    media_set_summary reading a media set from a directory, as plain values (adl::loader_core does the check)
    download_directory the download folder's errors in the operator's words (adl::loader_core makes the folder)
    notice_text       an engine notice as a line for the operator
    events, address   plain values, and the IPv4 parser's Qt strings (adl::loader_core has the parser)
    host_access       where the worker gets the platform from
    companion_model   the Pro tools (the companion seam): the list, the three roles, the settings, one call at a time on a
                      thread of its own (companion_worker), over adl::companion
libs/loader_core/     adl_loader_core, no Qt: the media set's files and their index (media_source), the media
                      set check, the download folder, the target's address, the operation plan, the run and the
                      operator's gate (architecture.md)
apps/app/tests/            QtTest, and the window loaded offscreen
tests/ui/             the window driven through Qt Quick Test (testing.md)
libs/ui/               the shared design system: Theme, the controls, the header and footer, the
                      log, the dialogs, Archivo, the version and licence text and the window
                      geometry helper
```

`core` has no QML and no GUI, so it is tested headless. The QML is a view: it binds to `LoaderModel`'s properties and
the six models (`targets`, `events`, `configuration`, `loads`, `files` and `downloads`) and calls its functions. The
window gets the model as a necessary initial property (`app`), so there is no global and no singleton.

The only context properties are the language manager (`languageManager`), the licence model (`licence`), the Pro tools
(`companions`), the About text (`appVersionDetails`) and the licence notices (`appLicenceNotices`). They belong to the
process and not to the loader. The QML is a static library of its own (`adl_app_qml`). The application and the test of
the window link all of it, so the test loads the same compiled module as the application.

## The engine and the window: threads

The 615A runner is **blocking and single-threaded**: `Runner::run` does not return before the end of the operation.
`Runner::find` does not return before the end of its three seconds. So the window does not call it.

```text
   window's thread                           engine thread (QThread "engine")
   ---------------                           --------------------------------
   LoaderModel  --- queued call ---------->  EngineWorker::find / read_information / upload / download / ...
        ^                                         |  Runner::run(loader, op, {controller = &gate})
        |                                         |    the listener (JobListener) copies what
        +------ queued signals, in order ---------+    it is handed into Qt values and emits them
        |         log_line, targets_found,                
        |         configuration_read, finished           OperationGate::on_poll (every 100 ms)
        |                                                       ^
        +--- OperationGate::request_abort() (an atomic flag) --+
```

- **A job is one queued call and ends with only one `finished` signal**, whatever occurred (the engine
  refused the request, the host could not be started, the address was not an address). While one runs
  `busy` is true and `LoaderModel` refuses a second one: there is one engine thread, and the operation owns the
  loader's control port. While one runs the ticks adjacent to the loads cannot be changed.
- **All that the engine reports is copied immediately.** An `OperationListener` is handed views that are
  valid during the call only, so `JobListener` (one for each job, for each operation) turns each into
  `QString`s and sends a signal. Qt supplies the signals to the window's thread in the order that they were
  sent, so the log reads in the order things occurred.
- **The abort cannot be a queued call**, because the worker's thread is in the runner, not in its event loop. It is an
  atomic flag (`OperationGate`), which is also the `RunController` of the runner. The runner polls it, each 100 ms by
  default. The first poll that sees the flag calls `DataLoader::abort` one time, with `aborted_by_operator`. All four
  jobs that run an operation use it: Information, Upload and the two modes of Download (`LoaderModel::canAbort`). A
  FIND and the reading of a media set have no abort. They end by themselves in some seconds. The flag is cleared by
  `LoaderModel` before it queues a job, so an abort from an earlier job cannot stop the next. The engine
  tells the target, with an `ABORT` on each open transfer and in answer to the next status request. The operation ends
  when the target confirms, or after the 13 second data load protocol time-out.
- **A deferred file choice** (an operator defined download) uses the same route: `OperationGate::on_poll` is where
  `DataLoader::provide_selection` is called from, with the selection posted by the window (`post_selection`) and
  taken from a flag in the same way. If the operator requested an abort, the abort wins.
- **Closing the window** while a job runs asks first (`An operation is running`: `Keep working` or `Abort and close`).
  The second selection aborts the job and waits for the engine's thread. For an operation that the target must
  confirm, that can be a maximum of the 13 second time-out. For a FIND, it is three seconds.
- **The engine thread makes the platform's `Host`, one time for each job** (`system_host_factory`), and releases it at
  the end of the job. Thus Winsock (on Windows) starts and stops with each job, and the loader holds nothing between
  jobs. The factory is a constructor argument of `LoaderModel`, which is how the tests give it a host that runs in
  memory.

## What the Information operation needs from the application

`LoaderConfig` must have the endpoint of the target, its `<THW_ID_POS>` and a workspace. The engine allocates nothing.
The worker gives it a `std::vector<std::byte>` of `DataLoader::workspace_bytes` and keeps the `DataLoader` on the
heap. An Information operation has no `FileSource` or `FileSink`.

In this application, `<THW_ID_POS>` is the hardware identifier from the FIND answer, an underscore and the position.
For example, `HNPFMS` at `L` is `HNPFMS_L`. If a target gave no position, it is the identifier alone. That reading
comes from the examples in the standard, and **the project did not check it against a real target**. If it is
incorrect for your target, edit the field.

## What the Upload operation needs from the application

The Upload operation (`UploadOperation`) names the loads to send by `LoadReference`, which is the name of the header
file and the part number of the load. `LoadSummary` has these for each load of the set. The operator ticks loads in
the window (the writable `checked` role of `LoadModel`), and `LoaderModel::uploadSelected` gives the ticked loads to
the worker. The worker builds the request, runs it through the same runner as Information, and reports through the
same `JobListener`.

Each upload status file becomes a line in the log. The line has the counter, the status and the percentage of the
list. If the target sends it, the line also has the time left. It also becomes a progress report, with the percentage
of the list, and the percentage, status and description of each load. `LoaderModel` turns the report into the
`progress` property and the `ratio`, `loadStatus`, `failed` and `problem` roles of the loads. Each file the target
reads is a line in the log (`on_file_sent`). The button is disabled, and the loader refuses the operation, unless
`canUpload` is true. This must have a media set that was read, a ticked load, and a valid address and `<THW_ID_POS>`.

**During an upload the files come from the media set on disk through `adl::platform`'s file system, not from memory.**
When the loader reads the media set, it makes `MediaSetIndex` (`adl::loader_core`) from `FILES.LUM`. The index has the
name, member, directory and 16-bit CRC of each file, and a path below the directory that the operator selected (member
directory, then the file's own directory: `adl::media_tree`'s layout). The loader keeps only the index. During the
upload, it reads the bytes at the offsets that the target requests, when the target asks.

To select and check a set is different: `read_media_set_tree` returns the bytes of each file of the set. Thus the
full set is in memory during the read, and you can only select a set that fits in memory. `MediaTreeSource` is the
`FileSource` on the index. It reads through the `FileSystem` of the host, so the tests can run an upload against
files in memory.

**Finding the file the target means.** A media set can hold more than one file with the same name, in different
directories of a load or on different members. The target uses the checksum option of its request to select one
(5.3.2.3.8.5). This is the CRC that the load header gives for that file. `MediaSetIndex::find` selects the file of that
name that has the requested CRC in `FILES.LUM`. Two decisions, the two application's own selections and unchecked
against a target:

- With **one** file of the name, it is served whatever CRC the request contains (and whatever type of checksum). The
  header ends in its own CRC. Thus the CRC of the header file that a target knows can be different from the one in
  `FILES.LUM`. The target also checks what it received against what it requested.
- If **more than one** file has the name and none has the CRC, there is no such file (`not_found`, and the target ends
  the operation). If more than one has the name and the request has no CRC, the source serves the first in the list.

The engine's `DirectoryFileSource` (one flat directory) was not used because a media set is not one:
it has a directory for each member and directories in them.

**What was checked is what is uploaded.** The index is made when the media set is read, and kept by the worker. At
that moment each file's bytes are in memory (the read verifies them), so the index also keeps a *fingerprint* of each:
its size and its SHA-1. The loader uses a hash of the content, and not the size and the modification time of the file.
The `FileSystem` interface of the platform has no modification time.

A person can set a time back, and a time can be too coarse to show a second edit. A changed byte always changes the
hash. No more reads are necessary for the hash, because the bytes are there. The fingerprint is checked two times.

When an upload starts, before it contacts the target, the worker reads the full set again and compares it. It reads
through the `FileSystem` of the host, file by file, in blocks of 64 KiB, so the set is not in memory. The time for this is the same as
for the first check. A difference ends the job immediately with "The media set changed after it was checked:
DATA.LUP (member 1, \LOAD\)", the hint to check the media set again, and the check no longer stands (the upload stays
refused until it is run again).

Each time the target opens a file, `MediaTreeSource::open` compares that file again before it serves a byte. Thus the
loader also refuses a file that a person edited during the transfer. The target gets an access violation. The operator
sees that the set changed, not that the target failed. A media set that cannot be read gives no index, and there is nothing to
upload. An index made without the bytes (the tests that only map names to paths) contains no fingerprints and verifies
nothing.

**How the operation is judged.** `success` is the engine's `completed`, with no load that the target reported as
failed (`items_failed`). The window shows a completed operation with a failed load as a failure ("completed, 1 load(s)
failed"). The detail gives the number of files that the target read. A load that failed is named in the log one time,
with the target's reason.

## What the Download operation needs from the application

A Download has no `FileSource`. It has a **`FileSink`**: `DirectoryFileSink` (`adl::arinc615a_runner`) writes the
target's files into one directory.

A file has a temporary name until all of it arrives, and the sink does not overwrite a file. This is what 5.4.4.3 asks
of the `DNLD_DATA_<THW_ID_POS>_<number>` directory. The application makes that directory when the download starts,
below the download directory of the preferences (`download_directory.hpp` of `adl::loader_core`). The number is the
lowest free one from 1. The application makes the parent directories if they are not there. It uses the `FileSystem`
of the platform, so the fake storage of the tests receives the bytes.

- **Nothing is made for an id that cannot be used.** The loader checks the `<THW_ID_POS>` before it makes the first
  directory, in the model (`canDownload`) and again in the worker. It uses the engine's own predicate
  (`is_valid_thw_id_pos`: 1 to 240 characters, no control character, slash or backslash). The id becomes part of a
  directory name, so `DNLD_DATA_<id>_1` must also be a name that each platform can make. The loader refuses a colon
  (which names a stream on NTFS), an asterisk or a trailing dot. For the model, an id that the engine refuses is also the same as no
  target. "Find the target automatically" can be on, and only one target can answer the FIND. The loader then
  checks its id in the same way before it starts the operation again (`run_pending_after_find`). If it cannot use the
  id, the operation stops with a failure dialog and a log line. For a download, this includes an id that cannot name
  the directory. The loader does not start a different FIND.
- **A download that received nothing does not keep a directory.** When the runner returns, the loader removes the directory
  if it is empty, and the summary then names no directory. This is so when the target denied the operation or did
  not answer, when the operator cancelled or aborted, and when the loader did not run. The loader keeps and reports a
  directory that has anything in it (a file, a part file, or a file from a different program). `remove_if_empty` does
  not touch anything else. The download directory itself, which the operator selected, stays.
- **Two loaders can look for a number at the same time.** To look for a free number and to make the directory are two
  calls. If a different copy uses the number between them, `make_directory` returns `already_exists`. This is not an
  error here, and the loader tries the next number. If a file system returns this for each number, the search ends
  after 10 000 with a message.
- `DirectoryFileSink` checks **the names that the target selects** with `adl::arinc615a::is_safe_file_name`. This is
  `adl::arinc665::is_portable_file_name`, the predicate that the media tree also uses, plus two rules. A name has 254
  characters at most, and it does not end in `.part`, which is the temporary name of the sink. `is_portable_file_name`
  is the same on each platform. It accepts printable ASCII only, with no separator, no colon (an NTFS stream) and no
  trailing dot or space. It refuses a device name (`CON`, `NUL`, `COM1`, `CONIN$`...), with or without an extension.
  It sets no limit on the length. The mock target adds the 254 characters itself (and accepts only letters, digits and
  `. _ -`). The media defined mode refuses such a name before the operation starts.

**The operator's selection is a deferred engine call.** For an operator defined download the target
writes its list of files (`<THW_ID_POS>.LNL`), and the standard lets the loader decide when the selection is
made. The listener copies the list into Qt values immediately and defers. The
window shows all the files ticked.

The operator ticks the files to download and presses "Download selected", which the engine sends
back as `.LNA`. If the operator presses "Choose none", the operation is cancelled as
`SelectionDecision::cancelled` does it: an abort with the target's confirmation. The selection
goes to the engine as the abort does: `OperationGate` is the one `RunController` that
the runner polls. It checks the abort first and then a posted selection. It gives each one time
at most for each job, and the worker removes it before the next job.

**In the media defined mode**, the operator names the files. Before the operation starts, the
loader checks each name with `is_safe_file_name`, as the sink does. Thus it refuses a name
that is not in the download directory before it sends anything.

**Progress and judgment.** The overall progress is the ratio of the target's list, from the
download status files. The ratio of a row is 0 until its file arrives and then 100, because
the protocol has no figure for each file. The row also has the target's status word and
description.

`success` is `completed` with no failure and with each file that the operator requested. If
not, the failure names the failed or missing files and has a hint. The detail says how many
files arrived of how many requested, and where.

## The Pro tools and the record of an operation

The loader can start the Pro programs that are adjacent to it or in the user's data folder (`adl_records` and
`adl_rig`). They are the companions of `docs/plan/companion-seam.md`, which is not published. The page of the guide
is [Pro tools](user-guide/pro-tools.md). `CompanionModel` (`apps/app/core`) is the window's side of it, and
`adl::companion` (`libs/companion`, no Qt) does the work.

```text
   window's thread                           companion thread (QThread "companion")
   ---------------                           ----------------------------------------
   CompanionModel --- queued call ---------> CompanionWorker::scan / run
        ^                                         |  companion::search, companion::Runner::run:
        |                                         |  the checks, `--version`, the program through
        +------ queued signals, in order ---------+  adl::platform::Processes, its lines and its exit code
        |         scanned, phase, line, finished
        +--- CompanionModel::stop() -> Runner::stop()  (the first press asks, the second ends)
```

- **A search is made when the window starts and when the person asks.** A release holds the two keys of the purpose
  `companion-root` (`builtin_root_keys()` in `libs/licence/src/trusted_keys.cpp`), and with no Pro tools on the computer
  the search finds nothing and says nothing. The worker finds the signed list of signing keys
  (`companion::choose_key_list`: a companion's folder and the user's data folder, the highest serial), gives its keys to
  the search and to the runner, and selects again for each call. It remembers the highest serial in
  `companion-keys-seen.json`, as the licence clock is kept. With no valid list the companions that are there are listed
  as `keys_unavailable`. `CompanionEnvironment::keys` is used only when there is no root key, which is how a test gives
  its test key.
- **A call is one queued request and ends with one `finished` signal.** The three roles are `keep_record`,
  `audit_record` and `run_plan`. A button for a role is there only where `canKeepRecord`, `canAuditRecord` or
  `canRunPlan` says that a tool that was found and checked fills it. The model does not read a licence.
- **The window's record.** `EngineWorker` gives the reports of the engine to the listener of the window and to an
  `OperationRecorder` (`adl::loader_core`). `adl_load --record` uses the same code. Thus the end of an Information,
  Upload or Download operation gives the same record as `adl_load` (`LoaderModel::recordText`). `main.cpp` gives the
  program, its version and the licence for the record. The window writes no file of it. The worker writes a copy into
  a folder of the call, so that the tool can read it, and removes the copy afterwards.
- **The loader's port.** A plan that a tool runs uses the control port of the loader.
  `CompanionModel::holdsLoaderPort` sets `LoaderModel::externalBusy`, which stops each operation from starting while
  the plan runs. The window does not start a plan while an operation runs.
- **Closing** while a tool runs asks first (`A Pro tool is running`). The model's destructor ends a tool that continues to be running.

The Pro tools' keys in the settings (`AppSettings`):

| Key | Default | What it holds |
| --- | --- | --- |
| `pro/archiveFolder` | empty | the folder for the records of `keep_record`, which you select when it is first necessary for the loader |
| `pro/keyFile` | empty | the key file that signs the copies (its name, not its content). If it is empty, the copies have no signature |
| `pro/signedBy` | empty | the text for `--signed-by`, used only with a key file |
| `pro/keepAfterOperation` | false | keep the record of each operation when it ends, with no question |

## Where the settings are kept

The preferences, the language, and the size and place of each window are `QSettings` of the organisation
`iainchesworthlabs` and the name of the program. They are where the platform keeps such data. This is the registry key
`HKCU\Software\iainchesworthlabs\<name>` on Windows, a property list on macOS and a configuration file on Linux.
**`ADL_SETTINGS_DIR` moves them.**

If you set the variable to a directory, all three programs read and write an ini file below it
(`<directory>/iainchesworthlabs/<name>.ini`, on each platform). They write nothing to the usual place. It is read
one time, at start-up, by `adl::ui::redirect_settings_from_environment()` (`libs/ui/settings_location.cpp`), which
each `main` calls straight after naming the application. The tests set it so that a program in a test does not
change the settings of an operator or of a different run. You can also use it to keep two configurations apart, or to
run a program from a USB stick.

The keys of the loader (`apps/app/core/src/settings.cpp`, `AppSettings`) and their defaults are in the table. The
program writes each change immediately.

| Key | Default | What it holds |
| --- | --- | --- |
| `app/firstRunComplete` | false | the user completed the first-run screen |
| `mediaSet/lastDirectory` | empty | the media set folder last selected, opened again at start-up |
| `mediaSet/validateOnOpen` | true | if a selected set is checked at the same time |
| `target/defaultAddress`, `target/defaultThwIdPos` | empty | the defaults that prefill the target fields |
| `target/lastAddress`, `target/lastThwIdPos` | empty | the target the last operation started against, put back at start-up |
| `target/autoFindBeforeOperation` | false | if FIND runs by itself before an operation with no selected target |
| `loader/controlPort` | 59 | the control port of the loader. The program ignores a value that is not in 1 to 65535 |
| `download/directory` | `<Documents>/ArincDownloads` (the home folder stands in when the platform gives no Documents folder) | the download directory |
| `log/capacity` | 2000 | the maximum number of lines in the activity log. The program ignores a value that is not in 100 to 1,000,000 |

Two keys are not the loader's own: `adl::ui::LanguageManager` writes `language/code`. If there is no
value, the program uses the language of the system if it is one of the eight, and English if not.
`adl::ui::install_window_state` writes `window/x`, `window/y`, `window/width`, `window/height`,
`window/maximized` and `window/placed` when the window closes and when the application quits. The
generator and the mock target store only these two groups.

`--smoke-test` makes a program draw its window's first frame, print `smoke-test: first frame drawn` and exit with code
0 (`adl::ui::install_smoke_test`, `libs/ui/smoke_test.cpp`). The system tests start the programs with it
([testing](testing.md)). A program that cannot make its window exits with an error or does not draw the frame.

## Qt in this repository

- **Qt is the prebuilt kit, not vcpkg.** `cmake/FindQt6.cmake` finds it through `QT_ROOT_DIR` or the aqtinstall layout
  that each platform fragment lists. Set `QT_ROOT_DIR` to the directory of the kit, as CI does
  ([building](building.md#building-the-application)).
- **`ADL_BUILD_APP` is on by default on a desktop that has the Qt kit**, and off if there is no kit. Thus the
  libraries continue to build on a computer without Qt. With `-DADL_BUILD_APP=ON`, a missing kit is an error.
  `-DADL_BUILD_APP=OFF` builds the libraries only ([building](building.md#building-the-application)).
- **Qt's keyword macros are off** (`QT_NO_KEYWORDS`): `emit`, `signals`, `slots` and `foreach` are `Q_EMIT`,
  `Q_SIGNALS`, `Q_SLOTS` and `Q_FOREACH`. `forever` is one of Qt's macros. It is also the name of "no time limit" in
  the platform layer. With the macros on, the platform headers do not compile.
- **`apps/app` also has no `#if`, OS header or `QSysInfo`/`Q_OS_*`/`Qt.platform`** ([platform
  isolation](platform-isolation.md)). The differences between desktops are in the platform fragments.
  `adl_platform_configure_app` makes the Windows program a GUI-subsystem one and the macOS program a bundle.
  `adl_platform_deploy_qt_runtime` uses windeployqt to copy Qt's DLLs, the plugins and the QML modules that the window
  imports.
- **The style is Fusion**, which Qt Quick draws itself, so the window looks the same on the three desktops.
  `QT_QUICK_CONTROLS_STYLE` overrides it.
- **Do not use a role with the name `display` in a delegate that is an `AbstractButton`**, because the button has a
  `final` property of that name. The test that loads the window reports it ("Cannot override FINAL property"). The role
  of the target list is `summary`.

## What has and has not been checked

The tests check these things:

- **The logic**, through `LoaderModel` on its engine thread, against the simulated target on the fake platform. It
  covers Information, FIND, and an Upload with its progress and its end. It also covers a load that the target cannot
  read and a second job that is refused. It also covers a host that cannot start and a media set directory that is not
  there. The last case is a model that is destroyed while a job is queued.
- **Downloads.** The files of a media defined Download arrive byte for byte in the
  `DNLD_DATA_<THW_ID_POS>_<number>` directory of the fake storage. An operator defined Download runs with some
  files ticked and with "Choose none". Other tests have a failed item, and a dangerous file name that the loader
  refuses before it sends anything.
- **An abort in the middle** of an Upload and of a Download, in the model and with the button of the window.
  The test holds the engine in a file call and checks the target's confirmation and the error dialog.
- **The download directory** (`download_directory_test`): the numbers, and two loaders that want one number. The test
  also covers each file system call that can fail, and the removal of an empty directory only.
- **The jobs of the worker**, with a host that fails on purpose (`engine_worker_test`). The cases are an id that
  cannot name a directory, and a target that denies or is silent. They are also a refused request, a port in use and a wait that fails.
  None of them keeps a directory.
- **A set that changed after the check.** The loader refuses it at the start of an upload and when the target
  opens the file.
- **The gate.** A selection is posted one time and removed for each job. The abort has priority over a selection. A
  selection that comes too early stays for the next poll.
- **`MediaTreeSource` and the index**: two files of one name that the CRC tells apart, the rules above,
  offsets and the limit on open files.
- **The models** (ticks, locks, progress, the files of `FILES.LUM`), the address parser, the notice texts and
  the failure hints.
- **The preferences**: the round trip through `QSettings`, the control port as the `port` option, and the values at the next
  start-up. The tests also cover FIND before an operation with no answer, one answer and more than one.
- **The validation gate.** A set with a corrupted byte or a missing file does not upload, and the window gives
  the reason. Findings warn but do not block. A re-check finds files that changed on disk, and the ticks stay.
- **The window**, loaded offscreen with each QML warning as an error, in the light and the dark scheme. The
  test uses the window's own items to run a FIND, an Information operation, a media set check, an Upload and a
  media defined Download.
The tests also check these things:

- The first-run screen opens the workbench only one time (a stored preference).
- The target of the last operation comes back in a new model with the same settings.
- The language manager starts in English and installs each of the seven catalogues. It translates the open
  window and the phrases of the model, and sets the layout direction and the typeface. Only Hebrew and Yiddish
  are right to left.
- `tst_right_to_left.qml` checks that the rail, the header and the controls mirror.
  `tests/unit/translations_test.cpp` and the `translations.current.*` tests hold the catalogues to the sources
  ([Translations](translations.md)).
The project did not check these things:

- Which checksum a target sends for each file of an Upload (see above).
- An Upload, end to end, of files that are in two directories of one name. The tests check the source for
  this, but not the operation.
- A set larger than memory. The selection and the check of a set read all of it into memory, and only
  the transfer reads by block. The test sets are some kilobytes.
- The window through a real network. The loopback integration test runs the runner through real sockets against the
  [mock target](mock-target.md), without the window.
- The window at scales other than 100%. A script drives the window on a Windows desktop in the two schemes,
  against the mock target on the same computer ([the screenshots](screenshots.md)). FIND finds nothing there,
  but the operations work.
- A screen reader. The tests check the accessible names of the controls and the keyboard only.
- The words of the translations. The tests prove that each message has a translation of the correct form, and
  that the window changes language and mirrors. They do not prove that a speaker accepts the text.
- The directory picker of the first-run screen, which is a Qt `FolderDialog`. The tests cover the picker of
  the media set.
