# The media set generator

`apps/media_gen` is the third Qt application, for the preparation of a load. An operator makes
an ARINC 665 media set from files on disk. The set has the load header, the data and support
files, and the members. The generator writes them as the folder tree (one folder for each
member) that the data loader opens and uploads to a target. It is the "second user interface":
one window runs the data loader, the other makes what the data loader loads.

`adl::arinc665` (`build_load`, `build_media_set`) and `adl::media_tree`
(`write_media_set_tree`) calculate all the data for the format. The generator requests the parts
of the standard that are a person's selection. Before it says that it is done, it reads the
set back to check its own work.

## What the window does

| What | How |
| --- | --- |
| Name the media set | The media set part number, the number of members (1 to 255) and the output folder. Also two check value types for the lists: one that `FILES.LUM` records for **each file it lists**, and one for **`FILES.LUM` itself**. The type is `adl::arinc665::CheckValueType` (none, 8-bit CRC, 16-bit CRC, 32-bit CRC, MD5, SHA-1). |
| Describe the load | The load part number, the header file name (defaulted to the part number's first three characters and `.LUH`, and following the part number until edited), the load type (none, or one of operational software, navigation database, aeronautical database and test software, with their codes), the load check value type, and the target hardware IDs the header file names (added and removed one at a time). |
| Choose the files | A multi-select file dialog fills a table, in the order that you added the files. Move up and Move down change the order. Clear and Remove remove files. Each row is a data file or a support file, with its size and its name on the media set. You can edit the name, and the default is the name of the file. The row also has the check value that the header file records. While you type, the window checks names against the standard's rules (`adl::arinc665`'s naming checks, which are different for data and support files). It also checks them against the stricter portable name rule of the folder tree (`is_portable_file_name`). That rule also refuses `* ? " < > |`, a trailing dot or space, and device names. The window refuses a name used two times (also with different capitals). The header file name and the batch file name are checked against the two rules too. A minimum of one data file is necessary. |
| A batch, optionally | A batch file naming the loads of the set (one target for each hardware ID, each naming the set's load), with its own part number. Its file name follows the same first-three-characters rule with `.LUB`. |
| Generate | Reads the files, builds the load and places it. The header and the support files go on the first member. If there is more than one member, it puts the data files on the members round-robin. Each file goes in a subfolder with the name of the load's part root directory. It then builds the members and writes the tree below the output folder. The tree is in a new folder with the name of the media set part number. If the folder is there, it adds a counter and does not overwrite. |
| Verify | Reads the set back from the disk it was written to (`read_media_set_tree`, `read_media_set`): an error fails the generation. Findings (where the set departs from the standard's recommendations) do not fail it. A set that reads back without an error is reported done. When there are findings, the result says how many differences from the standard's recommendations were found ("N difference(s) from the standard's recommendations"). The list itself is not shown in the window. |
| The outcome | The folder that the loader's "Choose folder..." opens (with an Open folder button), the file counts and sizes, and the number of findings, if any. The progress bar is the bytes read from the source files. Writing and reading back are not measured. |
| The language | A language box in the header, adjacent to About, offers the eight languages of the family (English, French, Spanish, German, Yiddish, Hebrew, Simplified Chinese, Japanese). The selection applies immediately and is kept. Hebrew and Yiddish mirror the window ([Hebrew picture](images/gen-hebrew.png)). The catalogues are `apps/media_gen/translations` and the shared `libs/ui/translations`. The translations are machine drafts no speaker has read ([translations](translations.md)). The findings of the ARINC 665 library stay in English. |

## Layout

```text
apps/media_gen/
  main.cpp                creates the QGuiApplication, one GeneratorModel and the QML engine
  qml/GeneratorWindow.qml the window
  core/                   adl_gen_core: everything but the window, Qt Core only
    source_file_model     the table of files the operator chose, with its validation
    generator_worker      the job on its own thread: calls libs/set_maker's make_set, and says in the window's words how it ended
    generator_model       what the QML talks to: properties and a few invokable functions
apps/media_gen/tests/          QtTest headless (including reading a generated set back through the
                          loader's own media set summary), and the window loaded offscreen
libs/set_maker/            the making of a set without Qt (shared with the command adl_make_set)
libs/ui/                   the shared design system (Theme, controls, header, footer, log)
```

The window (1280×900, a minimum of 1120×760) is a fixed left rail of numbered blocks (01 media set, 02 load, 03
batch) adjacent to the artefact: the file table, the result banner and the fixed action bar. The definition of the
set does not scroll away with the file table. The file table is the part that changes (the rail scrolls itself when
the window is short). The action is always the filled button at the bottom right (`Generate media set`, with
`Cancel` adjacent to it during a job).

The `NO CHECK VALUES` chip shows the check-value selection when there are files. It comes into view when the three
pickers (each listed file, `FILES.LUM` itself and the load) are all `none` and no row of the table has a check value
(`SourceFileModel::anyCheckValue`). The window follows the desktop's light or dark scheme, and remembers its size and
place.

### States and messages

The header chip is the one place the state is named: `NOT STARTED` (nothing entered), `INCOMPLETE` (something is
missing), `READY`, `GENERATING`, and then how the last job ended, `GENERATED`, `FAILED` or `CANCELLED`. None of the
pre-job states is an error, so none is red. The action bar and the footer say other things: what is not done (or how many files will be written), and what is left or what occurred.

A fresh form shows no field message. The message of a field comes into view when the operator was in that field.
All the messages of the necessary fields come into view when the operator presses `Generate media set` on an
incomplete form. The button continues to work then: it marks what is missing, and a warning banner lists it. The
outcome of a job is an `AppBanner` above the action bar: success (with `Open folder`), failure, or the neutral
note that the job was cancelled.

`GeneratorModel::resultState` is 0 (no job at this time), 1 (written and verified), 2 (failed) or 3 (the operator
cancelled it, and nothing was written). The window reads the state, not the text. A subsequent change to the form (a
field, a file, the output folder) sets the outcome back to 0. Thus the header and banner always agree with the form on
the screen. Changing the language is not a change to the form: the outcome stays, in the new language, with its
`Open folder` button.

The header and the rows of the file table share one column model, so they stay aligned at all window
widths. The name uses the space that is available. Type, check value, size and `Remove` have fixed
widths.

## How it is put together

- **One job at a time, on a worker thread.** Generation can be slow, because it reads all
  of each file into memory. For this reason, it runs on a `QThread` like the loader's engine. There is one queued
  call and one `finished` signal. The progress is the number of bytes read. A cancel is an
  atomic flag that the job polls between the steps.
- **Inputs are validated before anything is written.** The generator checks the part numbers, the header file name,
  the hardware IDs and the file names with the library's own functions. These report where a set departs from the
  standard. It also checks a file name with `is_portable_file_name`, the rule that `adl::media_tree` applies when it
  writes. Generate does not start while one of them is incorrect. The generator writes nothing until each input is
  valid, and it does not overwrite files. `write_media_set_tree` refuses a member folder that is not empty, and
  the generator selects a new folder.
- **The set gets its name in one step.** The generator writes the tree to `<part number>.writing` adjacent
  to the last folder, and reads and verifies it there. Only then does it give the folder its name. This is the first
  of `<part number>`, `<part number>_2`... that is free. It uses an empty folder, and does not touch one that is not
  empty. Until then nothing has the set's name. If there is a fault (a full disk, a name the file system
  refuses, a set that does not verify, a cancel, insufficient memory), the generator removes the temporary folder, and the receipt
  says so ("Nothing was kept: what had been written was removed", or, if the removal itself failed, where the files that stay
  are). A file too large to be held in memory ends the job with its name, not a crash. `write_media_set_tree` itself
  also removes what it made when a write fails before its end.
- **The window and the command make the set with the same code.** `adl::set_maker::make_set` (`libs/set_maker`, no Qt)
  reads the files, builds the loads, places the files, writes the tree, reads it back and moves it into place. The
  worker of the window and the command `adl_make_set` call it. The window keeps what is Qt's: the form, the
  thread, the cancel flag and its words in eight languages. The command uses the same rules for names and part
  numbers (`adl::set_maker::validate`, which a test holds to the window's form) and makes a set from a description
  file with no window ([Command line and exit codes](user-guide/command-line.md#adl_make_set)).
- **Generation is verification.** After the write, the generator reads the set back with the
  functions that the data loader uses (`read_media_set_tree`, `read_media_set`, and the loader's
  own summary in the tests). Thus a set that the generator calls good is a set that the loader
  can read. The number of findings is reported in the result. The findings themselves are held by
  the model (`validationFindings`) but the window does not show them.

## What has and has not been checked

The tests check these things:

- A generated set reads back with no findings, and its load verifies.
- The media set summary of the loader accepts the generated folder (the test links `adl_app_core`).
- The generator refuses invalid part numbers, bad file names and duplicates with named errors, and writes nothing.
- A set with more than one member places the data files as this page says.
- A cancel during the read of the files, or before the write of the tree, keeps nothing and ends as `CANCELLED`, not
  `FAILED`.
- A batch is on the set when the operator requests one.

The window loads offscreen with no QML complaints and generates through the model.

The tests use a hook (`GeneratorWorker::set_checkpoint_hook`) to cancel at each place where the job can stop. Before
the write, the receipt says that nothing was written, and the job ends as CANCELLED. After the tree is written, and
after it has been verified, it says what was removed. A failing write is made with a file name that no file system accepts. A
failing allocation by throwing `std::bad_alloc` from the hook.

A script also drove the window on a Windows desktop ([the screenshots](screenshots.md)). It filled in the form, added
files through the system file dialog and generated a set. Then the loader opened the set and uploaded it to the mock
target ([the demonstration](user-guide/demonstration.md)).

The project did not check media sets of many gigabytes, because the generator reads all
of each file into memory. It also did not check the window at scales other than 100%, or a screen reader other than for
the accessible names.
