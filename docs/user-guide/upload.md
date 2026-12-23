# Upload

Upload sends the ticked loads of a media set to the target. The target reads the necessary files from the
loader, one at a time. The target checks the files and reports its progress in status files.

## Before you start

The **Upload** view of the workbench says what continues to be needed. It has 3 **preflight tiles**:

| Tile | In place when |
| --- | --- |
| **Target** | you set an address and a `THW_ID_POS` (chip **SET**), or **Find the target automatically** is on (**AUTO**). If not, the tile says **MISSING** |
| **Media set** | you selected a set and the loader checked it (**CHECKED**) |
| **Loads** | you ticked a minimum of one load (**SET**). If not, the tile says **NONE** |

A banner under the tiles says what to do next. The messages are "Choose a media set first", "The media set is not
valid", "Tick at least one load" and "Choose or find a target". The last 2 messages have the buttons **Tick all loads**
and **Find targets**. Each message has a button that does what the message says.

When everything is in place, the banner says "Ready to upload". Only then can you press **Upload** (bottom right). The
plan line above says what will occur: "Upload 1 load to HNPFMS_L".

![Ready to upload](../images/app-workbench-ready.png)

Below the tiles, the **payload** lists the ticked loads. For each load, it gives the part number, the contents and the status (**TICKED**). The contents are the header
file name, the number of data and support files, and the hardware that the load is for.

## While it runs

Press **Upload**. The window locks the ticks, the target and the switch. The button says "Uploading...". The action
bar shows a progress bar and a percentage. They show how far the target is through its list of loads, as the target
reports it.

Each ticked load shows its own percentage and status in the rail ("waiting", then what the target says). If the target
stops work on a load, the rail also shows the reason. The log shows what the target said and each file that the target
reads ("The target read ACM47.LUH (220 bytes)").

![An upload in progress](../images/app-upload-running.png)

**Abort** asks the target to stop. The operation ends when the target confirms, or after 13 seconds without an answer
from the target. The result says if the target confirmed.

## When it ends

The header says **COMPLETE** or **FAILED**, and a **receipt** comes into view under the payload. The receipt has these parts:

![A finished upload and its receipt](../images/app-upload-complete.png)

- the outcome, for example "completed", "completed, 1 load failed" or "aborted by the operator"
- the detail, for example "The target read 3 files." (and if the target confirmed an abort)
- a last line with the date and time that the operation ended, the target, the media set and the number of loads that
  you ticked

The outcome "completed, 1 load failed" means that the target accepted the operation but stopped work on a load. The
loader shows this outcome as a failure. A failure also opens a dialog one time. See [The log, the receipt and
failures](log-and-receipt.md).

## Which files the target gets

A media set can hold some files with the same name, in different folders or on different members. The target names the
file that it wants. The target can add to its request a 16-bit CRC of the file that it means. This CRC is the only
thing that the loader uses to select between files with one name. The loader serves the file that has that name and
that CRC.

If only one file has the name, the loader serves that file, whatever check value the request contains. If some files
have the name and the request contains no 16-bit CRC, the loader serves the first of them in `FILES.LUM`. If some
files have the name and none matches, the loader tells the target that the file is not found. The target then ends the
operation.

The loader reads the files from the media set folder when the target asks. It does not copy the files beforehand. The
loader sends what the check verified. When you press **Upload**, the loader compares each file of the set with what
the check saw. It does this before it contacts the target. It compares each file again when the target opens the file.

If a file changed after the check (edited, replaced or removed), the loader does not send it. If the loader finds the
change before it contacts the target, it sends nothing at all. If it finds the change when the target opens a file, the
loader refuses that file and the upload ends.

A file can also change after the target opened it, while the target is reading it. The loader cannot take back the bytes
that it has sent. It compares the file with the check again when the target's transfer of that file ends. If the file is
different, the upload counts as failed ("the media set changed after it was checked"), also when the target said that it
completed, and the result names the file. The target can have the file as it was when the transfer started, or part of a
changed file. Check the media set again and upload again.

In the two cases the result says "the media set changed after it was checked" and names the file. The media set goes
back to unchecked. Press **Re-check**. Then upload again. See [Re-checking](choose-a-media-set.md#re-checking).

Next: [download](download.md).
