# Pro tools

A **Pro tool** is a separate program that the loader can start for you. The Pro tools are `adl_records` (keeps
operation records in an archive and compares them with a baseline) and `adl_rig` (checks a load plan and runs it). They
come in a Pro package, with their own guide. The loader does not contain them and does not change when they are there.
This page says what the loader shows when it finds Pro tools, and what it does not do.

Only the loader has this. The media set generator and the mock target start no Pro tool.

## What the loader never does

- It does not download, install, update or repair a Pro tool.
- It opens no connection to find, check or start one. It sends nothing and counts nothing.
- It does not start a Pro tool that you did not request. The one exception is a setting that you turn on
  ([keep the record of every operation](#keep-the-record)).
- It does not refuse a Pro tool because of a licence, and it does not grey or hide a button because of one. A tool that
  has no licence says so, in its own words, and the loader shows them ([When a tool says its licence does not cover
  it](#the-tools-licence)).
- It does not give a Pro tool a licence, a key, a password or a token. It gives file names and one word.
- It does not call a Pro tool "verified". It says which key signed it, and what the tool reported.

## Where the loader looks

When the loader starts, and when you ask, it looks in two folders for a folder that holds a Pro package. Nothing else is
searched: not the `PATH`, not other drives, not a network share, and not a place that a Pro tool names.

| Folder | Windows | Linux | macOS |
| --- | --- | --- | --- |
| Adjacent to the program | `companions` in the folder of `adl_app` | the same | the same |
| For you | `%LOCALAPPDATA%\ARINC Data Loader\companions` | `$XDG_DATA_HOME/arinc-data-loader/companions`, or `~/.local/share/arinc-data-loader/companions` | `~/Library/Application Support/ARINC Data Loader/companions` |

You install the Pro package by unpacking it into one of them. The loader makes no folder and writes nothing in them.
`ADL_SETTINGS_DIR` moves the second folder, as it moves the licence folders ([Your licence and
edition](licence.md#where-licence-files-go)). If you set it, the loader looks in `companions` in that folder and in
no other folder. Because of this, a test does not find a real Pro package.

The loader looks at 16 folders at most. A name that starts with a dot is skipped. If the same Pro package is in the
two folders, the loader uses the one adjacent to the program. It lists the other as not used.

It checks each Pro package. The key that made the signature must be in the list of signing keys that the loader uses
([the keys that sign Pro tools](#the-keys-that-sign-pro-tools)). Each file of the folder must have the size and the
SHA-512 that the signed list gives. The folder must have no other file. The loader checks again each time it starts a
tool, and it checks the tool's own file again before it starts it. A tool that was changed after it was signed is not
started. The loader runs each tool one time with `--version` and compares what it says with the list.

A release of the loader holds two keys that sign the list of signing keys. With no Pro package on the computer, the loader looks
for nothing and says nothing.

## The keys that sign Pro tools

A Pro package is signed with a key of the owner's. The loader does not have that key built in. Its code holds the
public keys that sign a **list of signing keys**, and it finds the list in a file. A new list adds a signing key, or
withdraws a key that is no longer trusted. You do not need a new release of the loader for this.

The list is two files, `companion-keys.json` and `companion-keys.sig`. The loader looks for it in two places:

- **In the folder of a Pro package**, adjacent to `companion.json`. The package contains the list that was current when it was built.
- **In your data folder**, the folder that holds `licence-clock.json`. This is `%LOCALAPPDATA%\ARINC Data Loader` on
  Windows. On Linux it is `$XDG_DATA_HOME/arinc-data-loader` or `~/.local/share/arinc-data-loader`. On macOS it is
  `~/Library/Application Support/ARINC Data Loader`. If you set `ADL_SETTINGS_DIR`, it is that folder. You, or an
  administrator, can put a newer list here when you have one. The loader does not write these two files.

The loader uses the list that has the highest number (its *serial*) of the lists that were signed by one of its own
keys. The loader does not use a list that is damaged or has no signature. It does not use a list that an unknown key
signed. The list of Pro tools says why. The loader also does not use a list with a lower number than one that it used
before. It keeps the highest number in `companion-keys-seen.json` in your data folder. Because of this, an old list
cannot get a key that was withdrawn. You can delete that file. It is not secret and not a licence. Deleting it takes
away that protection and nothing else.

The loader checks which list to use each time it looks for Pro tools and each time it starts one. A list can withdraw
a key from a date. The key is then withdrawn for each Pro package that was signed on or after that date. The package
says so ("The key that signed these tools was withdrawn."). If a list does not name a key, the loader does not know
that key. The loader then reads the package as one made for a newer version.

The list of Pro tools says which list is in use, in this sentence: The keys that sign Pro tools are in list number *n*, in *file*.
When the loader has a built-in key and finds no valid list, it says: No list of signing keys was found, or none is valid. A list
that was found and not used is listed with a sentence of its own:

| What the list says | When |
| --- | --- |
| *File* was not used. The list has no signature. | There is `companion-keys.json` and no `companion-keys.sig` |
| *File* was not used. The signature does not match the list. | The signature is damaged, or is for a different list |
| *File* was not used. It was made for a newer version of ARINC Data Loader, or signed with a key that this version does not know. | The list is of a newer format, or its signing key is not one that the loader has |
| *File* was not used. The key that signed the list was withdrawn. | A release of the loader withdrew that key |
| *File* was not used. The list cannot be read. | The list is damaged, too large, or is not a list this loader reads |
| *File* was not used. A newer list was seen before. | The number is lower than the highest one the loader used |
| *File* was not used. A file of the list could not be read. | A file cannot be read |
| *File* was not used. The list cannot be used. | A reason that this loader has no sentence for |

## The list of Pro tools

The list is reached from the **Licence** window, with the **Pro tools** button. The button is there when the loader found a
Pro package (a package that failed a check counts, so that the list can say why), and when the licence in force is a Pro or an
Enterprise licence (the list then says that nothing was found). With no Pro package and no paid licence the loader shows
nothing about Pro tools, and points to nothing.

The list says, for each tool, what it is for, in one of three sentences: Keeps the record of an operation in the archive. Compares the record of an operation with a baseline. Runs a load plan.

For each Pro package, the list gives the name and version, the key that signed it and the folder that it is in. It
also gives the tools in the package and what each tool is for. It also names the folders that were searched. **Check
again** looks again.

| What the list says | When |
| --- | --- |
| No Pro tools were found on this computer. | Nothing is in either folder |
| Found and checked | The Pro package passed each check. Its roles are offered |
| Signed with the key *name*. | The key that signed the package |
| These Pro tools need a newer version of ARINC Data Loader. This is version *n*. | The package, its signing key, or a tool's events number is newer than this loader knows. The loader does not offer a download |
| A file of these Pro tools was changed after it was signed, or is not there. Copy the Pro package again. | A file is different from the signed list, is missing, or a different file is in the folder |
| The signature does not match their files. | The signature is damaged, or is not for the list that is there |
| These Pro tools have no signature. | `companion.sig` is missing |
| The key that signed these tools was withdrawn. | The key is not valid any more |
| These Pro tools are for another system than this computer's (*system*). | The package was made for a different system |
| The list of the files of these Pro tools cannot be read. | `companion.json` is damaged or not a list this loader reads |
| A file or folder of these Pro tools could not be read. | The folder cannot be read |
| No list of signing keys was found, or none is valid, so these Pro tools cannot be checked. | The loader has a built-in key and found no valid list ([the keys that sign Pro tools](#the-keys-that-sign-pro-tools)). It does not try a Pro package without one |
| These Pro tools cannot be used. | A reason that this loader has no sentence for |
| Another copy of these tools, in *folder*, is used instead. | The same Pro package is in the two folders |
| Only the first *n* folder(s) were looked at. | More than 16 folders |

A Pro package that failed a check is not used, and there is no procedure to run it anyway from the loader. You can
continue to run the programs at a command line. **Show details** gives what was compared.

## What the loader can ask of a Pro tool

A button is offered only for what a Pro tool that was found and checked can do. The licence has no effect on it.

| Button | Where | What the tool does |
| --- | --- | --- |
| **Keep the record** | The activity panel, after an Information, Upload or Download operation | `adl_records keep` puts the record of the operation in the archive |
| **Compare with a baseline...** | The activity panel, after an Information operation | `adl_records audit` compares the record with one target of a baseline |
| **Run a plan...** | Adjacent to the Upload and Download switch | `adl_rig check` checks a load plan, and `adl_rig run` runs it |

### The record of an operation

The loader makes a record when an Information, Upload or Download operation ends. It is the file that
`adl_load --record` writes ([The operation record](../file-reference.md#the-operation-record)), made by the same code.
It holds the target, the loads or files, the log and how the operation ended. It also holds the edition that the
loader ran as. The loader writes no file for it. If you tell a Pro tool to keep it, the loader gives the tool a copy
in a temporary folder. The loader then removes this folder. A new operation takes the record away.

### Keep the record

1. Press **Keep the record**. The first time, the loader requests the **archive folder**.
2. The tool keeps the record there. The loader says how many records it kept, how many were there, and if the copies are
   signed.
3. **Open the folder** shows the archive.

The settings are in the list of Pro tools, under **Keeping records**, and are kept between runs.

| Setting | What it does |
| --- | --- |
| Archive folder | Where the records are kept. It is selected one time |
| Key file | The `.adlkey` file that signs the copies. With none, the copies are not signed. The loader gives the tool the name of the file and does not open it |
| Signed by | The text that goes with the signature. It is given only when there is a key file |
| Keep the record of every operation when it ends | Off. When on, each record is kept with no question and no dialog, and how it went is a line of the activity log |

The loader says if the copies are signed: The copies in the archive are not signed. Or: The copies in the archive are signed with the key file.

<a id="keep-the-record"></a>If the setting is on, the loader does not keep the record in two cases. In one case, there
is no archive folder. In the other case, a different Pro tool runs. The activity log says so: The record was not kept:
no archive folder is set in the Pro tools. Or: The record was not kept: a Pro tool was already running.

### Compare with a baseline

A baseline is the Pro tools' own file (`.adlbase`). The loader does not open it. **Compare with a baseline...** requests
the baseline file and for the **id of the target** in it: lower-case letters, digits and hyphens. The loader suggests an
id made from the THW_ID_POS. The tool compares the record of the Information operation that ended with that target and
touches no target. The loader says one of two things: The record matches the baseline. Or: *n* finding(s) against the
baseline. **Open the report** opens the report of the comparison.

### Run a plan

**Run a plan...** requests a load plan (`.adlplan`). The tool checks it first. A plan that is not valid is not run, and
the loader shows the tool's own errors with their line and column: The plan is not valid. If not, the tool runs it, and
the loader shows what the tool reports as it goes, and at the end: The plan ran. And how many steps completed, failed,
were skipped and were not done.

A plan uses the loader's port (59 unless you moved it, see [Preferences](preferences.md)), as an operation of the loader does. So:

- While a plan runs, the loader starts no operation of its own. The Read information, Upload and Download buttons wait, and the status
  line says: A Pro tool is running a plan, so operations wait until it ends.
- While an operation runs, the loader does not start a plan, and says: A plan cannot run while an operation is running.

When a plan ends, **Keep the records** keeps the records that the run made. For this, the loader must have a tool
that keeps records, and an archive folder. **Open the folder** shows the run's folder. If `adl_load` is in the same
folder as `adl_app`, the loader gives it to `adl_rig` with `--loader`.

What a tool writes goes to `ArincProRuns` in your documents folder.

### Stop, and closing the window

While a tool runs, the dialog has a **Stop** button. The first press asks the tool to stop, as Ctrl-C does at a
terminal. The button then says **End it now**, and a second press ends the program immediately. The `adl_load` programs
that it started end by themselves. The loader says: Stopped.

If you close the window while a tool runs, the loader asks first: A Pro tool is running. **Stop and close** asks the tool to stop,
and ends it if it does not. **Keep working** leaves everything as it is. One Pro tool runs at a time.

<a id="the-tools-licence"></a>
## What the loader says of a tool's result

The loader shows one sentence and, under it, what the tool wrote, in the tool's own words (English), quoted and marked as the tool's.
The exit code of a Pro tool is what decides.

| Exit code | What the loader says |
| --- | --- |
| 0 | The sentence of the role: Kept *n* record(s) in the archive. *n* of them were already there. The copies are signed (or: are not signed). The record matches the baseline. The plan ran |
| 1 | The same, with the outcome that is not good: *n* finding(s) against the baseline. The plan ran, and not every step went well. This is not a fault of the tool |
| 2 | The tool did not take the options that this window gave it. This is a fault of the window or of the tool. Copy the details and report it. |
| 3 | The tool read a file and found it not valid. For a plan: The plan is not valid. With the tool's sentence, which says which file and where |
| 4 | The tool could not find adl_load, or adl_load speaks an events number that the tool does not know. |
| 5 | The licence does not cover this tool. With the tool's own sentence, unchanged, and a **Show the licence** button that opens the Licence window |
| 6 | The tool could not read or make a file or folder. With the tool's sentence |
| another | The tool ended with exit code *n*, which this window does not know. |
| the system ended it | The tool was ended by the system. |

A tool can break its contract. It can give no event to start, or no `finished`, or an exit code that is not the one it
reported. The loader then says so. It shows the exit code and the last lines of the tool's standard error: The Pro
tool did not do what its contract says. It ended with exit code *n*. The loader does not try again.

Some other sentences:

| Sentence | When |
| --- | --- |
| Another Pro tool is already running. | A call was requested while one ran |
| There is no record to keep. | The call had nothing to keep |
| This window could not make a command for the tool. This is a fault of the window. | The loader could not make the tool's command line |
| The Pro tool could not be started (*reason*). | The system would not start the program |
| The Pro tool could not be started: *what*. | A folder or file for the call could not be made |
| Pro tool: *text* | A line that a tool wrote on standard error, in the activity log. A line about the licence (ends in 12 days, has ended, the clock looks incorrect) is one of these. It is not an error and the loader does nothing about it |

The progress shown while a tool runs reads: Checking the files of the Pro tools... Asking the tool for its version... Checking
the plan... Running... Starting...

## Languages

The words of this page are in the loader's eight languages like the remaining part of the window. The seven
translations are machine drafts, and nobody reviewed them ([Languages and colour](languages-and-colour.md)). A
sentence of a Pro tool stays in English, quoted.

## What is kept and sent

- **Kept**: the archive folder, the key file's name, the signed-by text and the setting for each operation, in the
  loader's settings. Nothing about a Pro tool is kept otherwise.
- **Sent**: nothing. The loader reads files on this computer and starts programs on it.

See also: [Your licence and edition](licence.md), [The log, the receipt and failures](log-and-receipt.md),
[Command line and exit codes](command-line.md).
