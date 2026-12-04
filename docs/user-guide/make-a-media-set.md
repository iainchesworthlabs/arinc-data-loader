# Make a media set

The **ARINC Media Set Generator** makes a media set from files on your disk. It works out the
header file, the three list files and the check values. It writes the folder tree that the loader
opens. Then it checks the tree: it reads the tree back from disk. You decide the parts that are a
person's choice (names, part numbers and which check values to use). The generator enforces the rest.

![The generator, empty](../images/gen-empty.png)

The edition chip is at the right of the status bar. It says which edition this is and opens the
[Licence window](licence.md). A licence notice can show under the header. Neither changes what the generator does.

The window has a rail on the left with three numbered blocks to fill in. The table of files is on the
right, and an action bar is at the bottom. The button at the bottom right is always the main action:
**Generate media set**. If a required entry is missing or wrong, the bar says what. Then, if
you press the button, it marks those fields and does not start.

The header chip says **NOT STARTED** (nothing entered yet), **INCOMPLETE**, **READY** or
**GENERATING**, and after that **GENERATED**, **FAILED** or **CANCELLED**. **NOT STARTED**,
**INCOMPLETE** and **READY** are not errors, so they are not red. A field shows what is wrong with it
after you go into the field. If you press **Generate media set** on an incomplete form, all the fields
show what is wrong with them.

## 01 Media set

| Field | What to enter |
| --- | --- |
| **Part number** | The media set's part number, for example `ACM-SET-0001`. The rules are [below](#media-set-part-number) |
| **Members** | The number of members (disks) in the set, 1 to 255. 1 member is right for a small load. If there are more, the generator spreads the data files over the members (see [How the files are placed](#how-the-files-are-placed)) |
| **Each listed file** | The check value that `FILES.LUM` keeps for every file that it lists: none, 8-bit CRC, 16-bit CRC, 32-bit CRC, MD5 or SHA-1 |
| **FILES.LUM itself** | The check value for the `FILES.LUM` list file itself. The choices are the same |
| **Choose folder...** (under OUTPUT) | The folder in which the generator writes the set. The folder must exist. The set goes into a new folder inside it, and the media set part number is the name of the new folder |

The demonstration uses **32-bit CRC** for each listed file and **16-bit CRC** for `FILES.LUM`.

## 02 Load

| Field | What to enter |
| --- | --- |
| **Part number** | The load's part number, for example `ACM47-1234-5678`. The rules are [below](#load-and-batch-part-numbers) |
| **Header file** | The header file's name. The window makes it from the load part number (the first three characters plus `.LUH`, so `ACM47.LUH`) until you type a name of your own |
| **Load type** | *None*, or one of *Operational software* (OPS), *Navigation database* (NDB), *Aeronautical database* (ADB) or *Test software* (TST). The generator writes the choice with its code into the header file |
| **Load check value** | The check value the header file carries for the whole load: none, 8-bit CRC, 16-bit CRC, 32-bit CRC, MD5 or SHA-1 |
| **Target hardware IDs** | The kinds of equipment that the load is for. Type an identifier and press **Add**. **Remove** takes an identifier away. The rules are [below](#target-hardware-ids) |

## 03 Batch

Tick **Include a batch file** to add one batch file. The batch file names the load for every target
hardware ID that you listed. The batch file needs its own part number (for example `ACM4C-0100-0200`).
The batch file's name is the first three characters of that part number and `.LUB`. The window shows
the name ("Written as ACM.LUB").

If you do not need a batch, leave the box unticked. The loader reads and counts batch files, but does
not use them (see [Limits](files-and-limits.md#limits)).

## The files

**Add files...** opens a file chooser. In the chooser, you can choose several files at once. Each file
becomes a row of the table, in the order that you added the files.

**Move up** and **Move down** move the row that you clicked. **Clear** empties the table. **Remove** on a
row takes that file out. The table has these columns:

| Column | Meaning |
| --- | --- |
| **Name on the media set** | The file's name inside the set. It starts as the file's own name. You can edit it. The generator checks it as you type |
| **Kind** | **data** for the load's payload, and **support** for files that go with the payload, for example `CONFIG.LDR`. Every file starts as *data*. Change the files that are support files. A load needs at least 1 data file |
| **Check value** | The check value that the *header file* records for this file |
| **Size** | The file's size (read-only) |

A row with a problem shows the reason under it. **Generate media set** marks what is missing until
every row is right. The generator refuses the same name twice (in any capitals), because it cannot tell
apart two files with one name in one place.

![A name used twice is refused](../images/gen-file-error.png)

The chip **NO CHECK VALUES** appears when all of these are true:

- You chose files.
- The three choices *Each listed file*, *FILES.LUM itself* and *Load check value* are all *none*.
- No file has a check value in the **Check value** column of the table.

If you generate the set in this case, it has no check value. Every file still has a 16-bit CRC in the
list, and the load carries a CRC of its own. The loader checks those CRCs, but the set records nothing
stronger. Choose a check value, unless the format that you use requires none.

![The generator with the form filled in and three files chosen](../images/gen-ready.png)

## Generate

Press **Generate media set**. The generator does these steps:

1. It reads every file. The progress bar counts the bytes that the generator reads, and a **Cancel**
   button is there while the generator reads.
2. It builds the load: the header file, with the check values.
3. It builds the members and the three list files.
4. It writes the tree to a temporary folder next to the output. The name of the temporary folder is
   the media set part number, with `.writing` added.
5. It **reads the tree back from disk**, as the loader does, and verifies every file and check value.
6. It gives the folder its name, the media set part number. If a folder with that name already holds
   anything, the generator adds `_2` to the name. If that name is also in use, it adds `_3` instead,
   then `_4`, in the same way. Nothing is ever overwritten.

When the generator ends, the header chip says **GENERATED**. A banner above the action bar says "Media
set ... written and verified." The banner also shows the numbers of data and support files, the bytes,
the members and the folder. The banner has an **Open folder** button.

If the read-back finds a difference from what the standard *recommends*, the banner adds the number of
differences ("1 difference from the standard's recommendations."). The loader can still read the set
with these differences, and they do not stop you from using it. The generator does not list the
differences. To see them, choose the set in the loader, which lists them as warnings.

If something is wrong, the chip says **FAILED** and the banner says why. After a **Cancel**, the chip
says **CANCELLED**. If a failure or a **Cancel** happens at any point, no half-written set remains. The
generator removes the temporary folder, and the banner says so. If the generator cannot remove the
folder, the banner says where the folder is. A set appears under its own name only when it is whole and
verified.

If you change anything in the window afterwards (a field, or the files), the banner and the **Open
folder** button disappear. The chip goes back to **READY** or **INCOMPLETE**.

![A finished generation](../images/gen-complete.png)

The folder that you give to the loader's **Choose** button is the folder that the banner names, for
example `.../generated/ACM-SET-0001`.

## How the files are placed

A set of 1 member is the usual case. In this case, the member folder holds `LOADS.LUM` and
`FILES.LUM`. It also holds 1 folder with the load's part number, without its hyphens, as its name
(`ACM4712345678`). This folder holds the header file, the data files and the support files. If the set
has a batch file, the member folder also holds `BATCHES.LUM` and the batch file (`ACM.LUB` here).
They are next to the other two list files:

```text
ACM-SET-0001/
  member_001/
    LOADS.LUM
    FILES.LUM
    BATCHES.LUM         (only with a batch file)
    ACM.LUB             (only with a batch file)
    ACM4712345678/
      ACM47.LUH
      NAVDATA.LUP
      APPCODE.LUP
      CONFIG.LDR
```

If the set has more than 1 member, every member has its own `LOADS.LUM` and `FILES.LUM` (and
`BATCHES.LUM` if there is a batch file). The header file, the support files and the batch file stay on
member 1, in the same places as above.

The generator puts the data files on the members in turn (round-robin). It puts the first file on
member 1 and the second file on member 2. Each next file goes on the next member. After the last member,
the next file goes back to member 1. On every member, member 1 included, the data files go into a second
folder of the same name inside the load's folder. This is the tree for 2 members and the 3 files above:

```text
ACM-SET-0001/
  member_001/
    LOADS.LUM
    FILES.LUM
    ACM4712345678/
      ACM47.LUH
      CONFIG.LDR
      ACM4712345678/
        NAVDATA.LUP
  member_002/
    LOADS.LUM
    FILES.LUM
    ACM4712345678/
      ACM4712345678/
        APPCODE.LUP
```

## The rules the generator enforces

The generator uses the same checks that the loader uses to judge a set. A form with no red text makes a
set that the loader accepts (two rules check the names, see [File names](#file-names)). The read-back
can still find differences from the standard's recommendations (an odd-sized data file, for example).
The loader shows those differences as warnings, and they do not stop an upload. Most rules are from
ARINC 665-3, and the section is in brackets.

### Media set part number

A media set part number (3.1) has at most 15 characters and has no blanks. It does not end in a
hyphen. It contains none of the letters `I`, `Q` and `Z` (the standard recommends against them).

### Load and batch part numbers

A load part number (2.1.1, 2.1.3) has the form `MMMCC-SSSS-SSSS`. Batches also use this form. It has 15
characters, with a hyphen after the fifth and the tenth character.

- `MMM` is the manufacturer's code: 3 upper-case letters or digits.
- `CC` are 2 **check characters**: 2 upper-case hexadecimal digits that must be correct for the rest of
  the number. They are the exclusive-or of the ASCII codes of the manufacturer's code and the product
  identifier (without the hyphens), shown as 2 hexadecimal digits. For `ACM` and `1234-5678`, they are
  `47`, which gives `ACM47-1234-5678`. If you type the wrong characters, the window says so.
- `SSSS-SSSS` is the product identifier: upper-case letters and digits, without `I`, `O`, `Q` or
  `Z`.

![Errors shown as the fields are typed](../images/gen-errors.png)

### File names

A name (2.2.2) must meet these rules:

- It has at most 255 characters.
- It has no blank or control character, and nothing outside printable ASCII.
- It has none of the characters `~ / : \`.
- It is not `.` or `..`.

Some names have an extra rule:

| Name of | Extra rule |
| --- | --- |
| The header file | Ends in `.LUH`, and begins with a manufacturer's code (3 upper-case letters or digits) |
| A data file | Must not use an extension that the standard keeps for itself, except `.LUP`, the recommended extension |
| A support file | The same rule, but `.LDR` and `.HDR` are allowed, because `CONFIG.LDR` and a Boeing header file are support files |
| The batch file | Ends in `.LUB` (the window makes the name for you) |

The reserved extensions are `CRC`, `DIR`, `HDR`, `LDR`, `LCI`, `LCL`, `LCS`, `LNA`, `LND`, `LNL`,
`LNO`, `LNR`, `LNS`, `LUB`, `LUH`, `LUI`, `LUM`, `LUP`, `LUR` and `LUS`. The generator refuses, for
example, a data file called `REPORT.LUM`.

The generator writes the set as a folder tree that must be usable on every system. This rule is stricter
than the standard's rule. When the generator writes the tree, it refuses a name if the name:

- holds one of `* ? " < > |`
- ends in a dot or a space
- is a device name (`CON`, `PRN`, `AUX`, `NUL`, `COM1` to `COM9`, `LPT1` to `LPT9`, in any case, with or
  without an extension)

The form checks every name against both rules, as you type. It checks the names in the table, the header
file name and the batch file name. The generator makes the batch file name from the first three characters of the
batch part number. For this reason, you cannot use a manufacturer's code such as `NUL` for a batch.

The form marks a name that breaks the second rule like any other name, under its field. The message is *This name will not work on every system: avoid * ? " < > |, a dot or a space at the end, and device names such as CON or NUL.* The generator cannot generate the set until you change the name. If a name breaks both rules, the message is the standard's message. The second message appears after you correct that problem.

If the manufacturer's code of the load part number is a device name, the form marks the header file name in the same way. For example, `CON4A-1234-5678` gives `CON.LUH`. Type another header file name, for example `CO1.LUH`.

### Target hardware IDs

A target hardware ID (1.5) has 4 to 15 characters. It is one of these:

- 4 hexadecimal characters (an ARINC 429 equipment code such as `2A4F`)
- a name that begins with a manufacturer's code (3 upper-case letters or digits, as in `HNPFMS`)

### Pathnames inside the set

You do not type these. The generator and the loader check them. A file's pathname starts at the root of
the member with a backslash, and ends with a backslash. It has no empty directory name. It is at most 4
directories deep.

## What the generator does not do

- It writes 1 load for each media set. This window does not make a set with several loads, or a load
  that is spread over the members in another pattern. The library underneath can make them, but the
  window does not offer them yet. The command `adl_make_set` makes a set with several loads from a description
  file, with no window ([Command line and exit codes](command-line.md#adl_make_set)).
- It reads each file completely into memory, so the computer's memory limits the size of the files.
- It does not change the files that you give it, and it never writes over anything.

## The About box

**About** shows the version, the build that the program came from, the licence and a **Licences**
button. The **Licences** button lists the third-party components inside the program.

Next: [run the mock target](mock-target.md), or go straight to [the demonstration](demonstration.md).
