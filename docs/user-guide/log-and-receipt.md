# The log, the receipt and failures

## The activity log

The **ACTIVITY** tab of the dock records what the target said and what the loader noticed. The oldest
line is first, and each line has the time. The log follows the newest line until you scroll up. Each
line names its severity in a word: **INFO**, **NOTE**, **WARN** (with a warning triangle) or **ERROR**
(with a cross). A warning or an error also has its own ink, so a copied or printed log reads the same.

You can use the keyboard in the log. Press Tab to move to the log. Use the Up, Down and Page keys to
scroll. Press **Ctrl+C** to copy all of the log (**Cmd+C** on a Mac). **Clear** empties the log. The
loader keeps the log in memory only (see
[Where files go](files-and-limits.md#where-files-go)).

![The activity log after an upload](../images/app-activity-log.png)

### Lines you will see

| Line | Meaning |
| --- | --- |
| `Looking for targets (broadcast, three seconds)...` / `2 targets answered` | A FIND started, and how it ended |
| `Edition: Pro, licence ADL-2026-000123` / `Edition: Community` | Which edition the program ran as. It is the first line of every transfer (Read information, Upload, Download), before the line that says what the loader asks. It shows the licence in force when the transfer started. A licence that has ended is the Community edition, and the line then gives no number (see [Your licence and edition](licence.md)) |
| `Asking 127.0.0.1 (HNPFMS_L) for its configuration...` | An Information operation started |
| `Uploading 1 load to 127.0.0.1 (HNPFMS_L)...` / `Downloading 2 files from ...` | An upload or a media defined download started |
| `Asking 127.0.0.1 (HNPFMS_L) for the files it can download...` | An operator defined download started |
| `No target is selected; looking for one first.` | **Find the target automatically** is on and the loader had no usable target. A FIND runs before the operation (see [Find a target](find-a-target.md#find-a-target-find)) |
| `The target that answered cannot be used: its THW_ID_POS is "..."` | **Find the target automatically** is on and exactly one target answered. The loader cannot use the `THW_ID_POS` of that target (for a download, it cannot name a folder). The loader starts nothing (see [Find a target](find-a-target.md#find-a-target-find)) |
| `The target answered: accepted` | The target's answer to the request. *Accepted* is good. *Denied* or *not supported* is a refusal, and the target's reason is in brackets |
| `Status 3: in progress, 50% of the list, about 6 s left` | A status file. The *counter* grows by 1 with every file that the target writes. The percentage is the part of the target's list of loads or files that is done. The time is the target's own estimate. The loader shows it only when the target gives one |
| `The target read ACM47.LUH (220 bytes)` | A file that the target read from the loader during an upload |
| `Received FLIGHT01.LOG (1021 bytes)` | A file that arrived during a download |
| `The target failed load ACM47-1234-5678 (ACM47.LUH): <reason>` / `The target failed file X: <reason>` | The target failed 1 load or file and said why. The loader logs this once |
| `The target listed its configuration.` / `The target listed 3 files it can download.` | The target's answer to an Information request, or the list for an operator defined download |
| `Nothing was received, so the empty download folder <path> was removed.` | No file arrived in the download, so the loader removed the folder that it made for the download (see [Download](download.md#where-the-files-go)) |
| `Finished: completed.` | The operation ended, and how it ended (see the outcomes below) |
| `Reading the media set in ...` / `Read media set ACM-SET-0001: 1 load.` / `Checking the media set in ...` / `Checked media set ...: 1 load, 3 files.` | The media set read and check |

The loader also reports **notices**. A notice is something useful that the protocol engine saw. Notices are **NOTE** lines in the log. They have the ordinary ink of **INFO** lines, not
the ink of a warning or an error. A notice shows a name, then the file or detail, then a number if there
is one:

| Notice | It means |
| --- | --- |
| `status files lost` | The counter of the target's status files skipped a number, so some status files did not arrive. This is not an error by itself |
| `status file repeated`, `status file out of order` | A status file arrived twice, or an old status file arrived after a newer one. The loader ignores it |
| `status file transfer failed` | The transfer of 1 status file failed. The loader continues |
| `checksum did not match` | The check value of a file that the loader received is not the same as the check value that the target sent with it. The standard has the loader keep the file and not fail the transfer. The loader ends a download with the outcome "completed, 1 file with a wrong checksum". This is a failure, so that you do not use the download as a good one. Do not trust the file |
| `checksum algorithm not supported` | The target sent a check value of a kind that the loader cannot calculate. The loader cannot check the file. The line ends with `(algorithm <n>)`, where <n> is the kind's number in table 5.1 of ARINC 665-3. This does not fail the transfer or the operation |
| `file not available` (n s) | The target is not ready to give the file. It asks the loader to try again after n seconds |
| `request refused` | The target refused a request |
| `transfer failed` | A file transfer failed. The outcome says how |
| `target asked to wait` (n s) | The target answered WAIT: "not yet, ask again in n seconds" |
| `options refused, asked again without them` | The target did not accept the loader's transfer options (for example the block size), so the loader asked again without them |
| `port option not taken by the target` | The loader asked the target to use another port for the files that it serves, and the target ignored the request. This option lets the target and the loader share a computer |
| `requested files missing` | A download: some of the files that you asked for did not arrive |

## The outcome

The outcome of an operation is one of these. It shows in the receipt and in `Finished: ...`:

| Outcome | Meaning |
| --- | --- |
| completed | The target said that it finished without error. An *Upload* can have a failed load, or a *Download* can have a failed or missing file. Then the loader shows a failure: "completed, 1 load failed" or "completed, 1 file missing". A *Download* in which every file came and the check value of a file did not match is also a failure: "completed, 1 file with a wrong checksum". The detail names the files ("The checksum of these files did not match: A.BIN. The files were kept."), and the files are in the download folder |
| denied by the target | The target refused the operation (status 0x1000) |
| not supported by the target | The target does not do this operation (0x1002) |
| aborted by the operator | You pressed **Abort**. The detail says whether the target confirmed that it stopped |
| aborted by the data loader | The loader ended the operation because of an error in the loader |
| aborted by the target | The target stopped (0x1003) |
| unsupported protocol version | The target uses a version of the protocol that is not A4 |
| a file transfer failed | A file transfer failed after the retries |
| data load protocol time-out | No status file arrived for 13 seconds |
| the target was silent longer than its exception timer | The target said that it will be quiet for a while. It stayed quiet for longer |
| protocol error | A file had an invalid structure, or a file arrived out of turn |
| local error | The loader cannot read or write something that it needs (a file or the download folder) |
| the media set changed after it was checked | Upload only: a file of the set was edited, replaced or removed after the check, before it was sent or while it was being read. The detail names the file. See [Upload](upload.md#which-files-the-target-gets) |

## The receipt

After a transfer, the work area shows a **receipt**. The receipt has a chip (**COMPLETE** or
**FAILED**), the outcome, the detail and a last line. For an upload, the detail says how many files the
target read ("The target read 3 files."). For a download, the detail says how many files arrived, how
many files the loader requested and where the files went. For an abort, the detail says whether the target
confirmed that it stopped.

- The last line of an **upload** receipt shows the target, the media set and the number of ticked loads.
  It also shows the date and time that the operation ended. For example:
  `2026-10-21 20:03:51 · Target HNPFMS_L · ACM-SET-0001 · 1 load ticked`.
- The last line of a **download** receipt gives the target and the folder that received the files
  ("no folder" if the loader kept none). It has no time.
- A **Read information** run also ends with **COMPLETE** or **FAILED** in the header. It also shows a
  receipt in the Upload view, in the form of the upload receipt.

Every receipt has one more line under the last one. The line says which edition the program ran as, as the log
does at the start of the transfer: `Edition: Pro, licence ADL-2026-000123`, or `Edition: Community`. It names the
licence that was in force when the transfer started. It does not change if the licence ends while the transfer
runs. The line is words only. A licence does not switch off anything in the loader.

The receipt belongs to the last transfer. The next transfer replaces it. The log has the time of every
line.

If the target does not confirm an abort, the loader says:
"The target may still be loading; ask it what it is
doing before trying again."

## Failures

Every failed job opens **one dialog**. The dialog shows what happened and the detail. If the loader
knows what to do, the dialog also shows a hint in red. Press **OK** to close the dialog. The loader has
a hint for these failures:

| What happened | The hint |
| --- | --- |
| The loader could not open the network or its port | The loader could not use the network or its port. Check that no other copy of the loader is running, and that no other program holds the control port (Preferences) |
| The media set could not be read | Choose the folder the media set was written to, and make sure every file of the set is still in it |
| The media set changed after it was checked (an upload) | Something in the media set was edited, replaced or removed after it was checked, so the upload was refused or stopped. If it was stopped part way, the target may already have read some of the files. Check the media set again, then upload |
| The download folder could not be used | Choose a download folder that exists or can be created, and make sure it can be written (Preferences) |
| A download did not give back every file | The target did not give back every file that was asked for. Check the names against what the target can give, and ask it why a file failed |
| A file name for a media defined download is not safe | Name the file as the target knows it: a plain name of at most 254 characters, without a path |
| An abort that the target did not confirm | The target may still be loading; ask it what it is doing before trying again |

![A failure dialog](../images/app-error-refused.png)

Two things look like failures but do not open a dialog. First, if a target address is not four
numbers, the chip says **NOT SET**. The loader also dims the buttons (see
[Name a target by hand](find-a-target.md#name-a-target-by-hand)). Second, if **Find the target
automatically** is on and a FIND finds no target or several targets, no operation starts. The loader
lists the answers under **FOUND**, and the log says, for example, "2 targets answered."

Choose the target from the list, or type the target. Then start the operation again.

If the dialog has no hint, use the detail and the log. [Troubleshooting](troubleshooting.md)
lists the common causes.
