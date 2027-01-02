# What ARINC 615A and ARINC 665 are

Two standards from the aviation world describe how to load software into aircraft equipment. This software follows the
two standards. ARINC Report 665-3 is *Loadable Software Standards* (published 12 August 2005). ARINC Report 615A-3 is
*Software Data Loader Using Ethernet Interface* (published 30 June 2007). It is not necessary to read the standards to
use these programs. You will see their words in the programs, so this page tells you about the words in plain terms.

## ARINC 665: how a load is packaged

ARINC 665 describes the *package*. The package is what a loadable piece of software looks like on disk, or on a disk
that you send with the software. A **load** is one loadable thing. A load has one **header file**, one or more **data
files** (the payload) and optional **support files** (for example configuration files).

The header file describes the load. It gives the part number of the load and the types of equipment that the load is
for. It also gives a list of the other files with a check value for each.

**Check values** show if a file is damaged. A check value is a small number that the software calculates from the
contents of a file. It is a CRC or a digest such as MD5 or SHA-1. If one byte changes, the check value does not agree
and the software refuses the load.

One or more loads travel together on a **media set**. A media set has **members**. A member is one disk of the set
(here, a folder). Each member has list files that say what is on that member. The list files are `LOADS.LUM` and
`FILES.LUM`, and `BATCHES.LUM` when the set has a batch file.

A **batch file** names the loads that belong to each target hardware ID. The generator can write a batch file. The loader reads and counts batch files, but it does not use them (see [the limits](files-and-limits.md#limits)).

**Part numbers** identify parts. Part numbers have strict shapes. For this reason, the generator checks them while you
type ([the rules](make-a-media-set.md#the-rules-the-generator-enforces)).

## The data model

The diagram shows the relation between the things in this guide:

```text
media set        part number, 1 to 255 members
  member         a folder, member_001 ... member_255; holds LOADS.LUM and FILES.LUM,
                 and BATCHES.LUM when the set has a batch file
    load         a part number; one header file, at least one data file, any number of
                 support files; the target hardware IDs it is for
batch file       optional; names, for each target hardware ID, the loads that belong to it
```

- `FILES.LUM` lists each file of a media set but not `FILES.LUM`. For each file, it gives the member, the folder, the
  name and the check values. The loader finds each file through that list. It is not necessary for the loader that the
  set has the layout of the generator.
- The `THW_ID_POS` addresses a **target**. It is the hardware ID, an underscore and the position. The loader uses it in
  the name of each file that it requests.
- The 3 operations work on different things. *Information* requests the configuration of the target (its hardware and
  the parts in it). *Upload* sends loads from a media set. *Download* fetches files that the target holds.

[Files the programs read and write](../file-reference.md) has the full layouts. [Limits and known issues](limits.md#limits)
has the limits.

## ARINC 615A: how a load gets into the equipment

ARINC 615A describes the *conversation* through a network between a **data loader** and a **target**. The data loader is
this program, which the operator uses. The target is the equipment that the loader loads.

The loader and the target exchange small files with a simple file-transfer protocol (TFTP, here over UDP). The loader writes a request file. The
target answers with **status files** that report the progress of the operation. Files move in the correct direction for the
job. There are 3 **operations**:

- **Information**: ask the target what it is and what it holds (its hardware and its software parts).
- **Upload**: send one or more loads from the loader to the target. The standard calls this loading. The program uses
  the word Upload.
- **Download**: fetch files from the target, for example logs or maintenance data. In the *media defined* mode, the
  operator names the files. In the *operator defined* mode, the target lists the files that it can give, and the
  operator picks the files.

A loader can also look for targets. **FIND** broadcasts a question to the network. Each target that hears the question
answers with its identity (hardware ID, type name, position, literal name, manufacturer code).

## Words this guide uses

| Word | Meaning |
| --- | --- |
| Media set | The folder tree that holds one or more loads. It has one folder for each member, and each folder has its list files |
| Member | One disk of a media set. Here it is a folder with a name such as `member_001` or `member_002` |
| Load | One loadable thing. It is a header file with its data files and support files |
| Part number | The identity of a load, a batch or a media set. The part number of a load looks like `ACM47-1234-5678` |
| Check value | A number that the software calculates from the contents of a file. It proves that the file arrived unchanged |
| Finding | Something in a media set that is different from what the standard recommends. The loader can read the media set. The loader shows findings as warnings |
| Target | The equipment that the loader loads (or the mock target that replaces it) |
| `THW_ID_POS` | The address of a target in file names. It is the hardware ID, an underscore and the position, for example `HNPFMS_L` for hardware `HNPFMS` at position `L`. For a target with no position, it is the hardware ID only |
| Control port | A UDP port for the file transfers. The target listens for the requests of the loader on port 59, which is the number in the standard. The mock target calls this port its *TFTP control port*. The loader has its own control port. It is 59 unless you change it in Preferences. During an operation, the target contacts the loader at this port. The loader and the target can share one computer if you change the control port of the loader to a different number. The loader window always sends its requests to port 59 of the target. `adl_load` can use a different port, with `--target-port` |
| FIND port | The UDP port that FIND uses (1001) |
| Activity log | The loader's list of what the target said and what the loader noticed. Each entry has the time |
| Receipt | The summary that the loader shows after a transfer |

## What these programs are, and are not

The generator and the loader are on the **source side**. They run on the operator's computer. The mock target is a
**stand-in** for a target. It is for demonstrations and tests.

None of the programs in a release runs *on* the equipment. The source code has a library for that side, an example
command (`adl_target`) and examples for Zephyr, FreeRTOS and ESP32 boards. The development package of a release has the
library. The command and the examples are in the source only. See
[The ARINC 615A target](../arinc615a-target.md). See [the limits](files-and-limits.md#what-has-not-been-checked)
for what the project did and did not check.

Next: [installing and starting the programs](installing.md).
