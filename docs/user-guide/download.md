# Download

Download fetches files from the target into a folder on your computer. To switch the work area to **Download**, use the
**Upload / Download** switch. A media set is not necessary for Download.

![The download view](../images/app-download-ready.png)

## Where the files go

Each download writes into a **new folder** named `DNLD_DATA_<THW_ID_POS>_<number>` in the **download folder**.
**Destination** shows the download folder. Set it with **Choose folder...** (or in [Preferences](preferences.md)). The
number is the lowest free number, starting at 1.

A download that gets no file does not keep a folder, so its number is free again. This applies if the target refuses
the download or does not answer, if you cancel or abort it, or if the loader cannot run it. A download that got one file or more keeps its folder.

You cannot download from a target if its `<THW_ID_POS>` cannot be part of a folder name. A name like this has one of
these characters: a colon, an asterisk, a question mark, a quote, an angle bracket or a bar. It can also have a
character that is not in printable ASCII. **Download** stays dimmed with the usual text in the action bar ("Download
needs a target, a destination and ..."). No message names the identifier. (The other rules for an identifier are in
[the limits](files-and-limits.md#limits).)

The loader writes a file with a temporary name. It renames the file when all of the file has arrived. It does not
overwrite a file that is there. **Open folder** opens the folder of the last download.

## The two modes

The standard has 2 procedures to select what to fetch. Pick one with the **Mode** selection.

### Media defined: you name the files

1. Type a file name in **File name** (for example `FLIGHT01.LOG`).
2. Press **Add**.
3. Repeat steps 1 and 2 for each file.
4. Press **Download**.

Each file that you add is in the list with a **Remove** button. The loader requests only these files. The list
holds at most 256 names. The loader ignores a name that is in the list.

A name must be a plain name of at most 254 characters, without a path or a slash, and it must not end in `.part`. If a
name does not follow this rule, the loader refuses it before it sends anything. The refusal comes with a message that
says how to name the file. If you switch between **Media defined** and **Operator defined**, the loader empties the list.

### Operator defined: the target lists, you pick

Press **Download** when you have named no file. The loader asks the target for the list of files that it can give. The
view changes to **The target's list**. It shows each file with a check box, all ticked. Untick the files that you do
not want. Then press **Download selected** to send your selection back.

While you tick nothing, **Download selected** stays dimmed.

**Choose none** cancels. It stops the operation, as the standard says, and the target confirms. For the loader, this
is a failure and not a usual cancel. The operation ends **FAILED** with the outcome "aborted by the operator", and the
failure dialog opens. The loader keeps no folder, because it received no file.

![The target's list, one file unticked](../images/app-download-choice.png)

## While it runs and when it ends

Each file shows its own status and a progress bar. A file shows 0 until it arrives and 100 after it arrives, because the
protocol reports no figure in between. The action bar shows the progress of the target through its list. **Abort** stops
the download.

When the download ends, the header says **COMPLETE** or **FAILED**. A receipt says how many files arrived, how many files
the loader requested, and where the files are.

![A finished download](../images/app-download-complete.png)

A download counts as **failed** if the target reports a failed file. It also counts as **failed if fewer files arrived
than the loader asked for** ("completed, 1 file missing"). The loader shows the hint "The target did not give back every file that was asked for. Check the names against what the target can give, and ask it why a file failed."

A download in which the check value of a file did not agree with the one the target sent is also **failed**
("completed, 1 file with a wrong checksum"). The standard has the loader keep such a file, and the loader keeps it in
the folder. The receipt names the files, and the log has a "checksum did not match" line for each. Do not trust those
files until you have compared them with the target's copy.

Next: [the log, the receipt and failures](log-and-receipt.md).
