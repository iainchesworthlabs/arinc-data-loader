# Choose and check a media set

To the loader, a media set is a **folder that holds one folder for each member** (`member_001`, ...). The generator
writes exactly this layout, and `adl_write_payloads` writes it for its samples (see
[Sample media sets](#sample-media-sets)).

The chosen folder can hold only the `member_NNN` folders. Any other file or folder directly in it makes the whole set
unreadable. Examples are `desktop.ini`, `Thumbs.db` and `.DS_Store`. If you choose the wrong level (a member folder, or
a folder above the set), the chip says **INVALID**. See
[Troubleshooting](troubleshooting.md#the-media-set-will-not-open-or-says-invalid).

Press **Choose folder...** in the **02 Media set** block. Pick the folder. The loader **reads and checks** the set
immediately, unless you turned this off in [Preferences](preferences.md). Reading **is** checking. The loader opens
every file and verifies its length and its check values. The loader compares the 3 list files of every member with each
other and with what is on the disk.

The check reads every file of the set whole into memory, so it needs memory for the whole set (see
[the limits](files-and-limits.md#limits)). The chip changes to **CHECKING**, then to **CHECKED** or **INVALID**.

![A media set that has been checked](../images/app-workbench-ready.png)

## A set that passes

The rail shows the part number of the set and the number of members and loads. It shows "Every file and check value was
read and verified." It also shows each load with a check box. Tick the loads that you want to upload (**All** ticks every load).

**Warnings.** Findings are places where the set differs from what the standard *recommends*. The loader can still read
the set. An example is a data file whose size is not a whole number of 16-bit words.

The loader lists the first 3 findings under a **WARNING** chip. **Show all warnings** shows the rest. The properties of
the set list the findings too. Findings do not stop an upload.

![A set with a warning](../images/app-set-warnings.png)

## A set that fails

If a file is missing, has the wrong length or does not match its check value, the chip says **INVALID**. The chip also
says **INVALID** if a list file is damaged. The rail and the Upload view show the reason. An example is "CRC mismatch" for
a data file with a changed byte (this reason does not say which file).

A dialog opens once. It gives the reason and this hint:
"Choose the folder the media set was written to, and make sure every file of the set is still
in it". **Upload stays dimmed**, because the loader cannot send anything from a set that does not check.

![A set whose check failed](../images/app-set-invalid.png)

Fix the set (or choose another set). Then press **Re-check**.

## Re-checking

**Re-check** reads the whole set again. The loader finds changes that you made on disk after the first read. The loader
sends what the check verified. When you press **Upload**, the loader first reads the whole set once more and compares it
with what the check saw. The loader compares again when the target asks for each file. The loader does not send a file
that you edited, replaced or removed *after* the check.

If the loader finds the change before it contacts the target, nothing goes to the target. If it finds the change when
the target asks for the file, the loader refuses that file and the upload ends. In both cases the result says "the media
set changed after it was checked" and names the file. The set is again not checked. Press **Re-check**, then
upload.

## Sample media sets

`adl_write_payloads` is a command-line program. It is in the same folder as the 3 programs. It writes sample media sets
to a folder. The loader (or another loader) can open these sets. It has 2 forms:

```text
adl_write_payloads --list
adl_write_payloads [--scenario <name>]... <output-folder>
```

`--list` prints the name of each sample and a line about it. If you give no `--scenario`, the program writes every
sample. Each `--scenario <name>` writes only the samples that you name.

The program writes a sample into `<output-folder>/<name>/member_NNN`. Then it reads the sample back from the disk and
verifies it. It prints one line for the sample (members, files, loads, batches and findings, then the folder). It never
writes into a sample folder that already has files in it. In that case the sample fails and the program stops.

## Properties

**Properties...** lists everything. See [Media set properties](preferences.md#media-set-properties).

Next: [upload](upload.md).
