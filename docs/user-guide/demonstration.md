# The demonstration

This page shows the whole job with the 3 programs on **one computer**. It goes from files on disk to a finished upload
and both kinds of download. It takes about 10 minutes and needs no hardware. Every window in the pictures is the real
program. [Installing](installing.md) has the commands to build the programs. This page assumes that you built the
programs and put them in one folder.

This picture shows what happens:

```text
  files on disk ──► Media Set Generator ──► media set (a folder tree)
                                                     │
                                                     ▼
     Mock Target ◄── FIND / Information / Upload / Download ──► Data Loader
     (pretends to be equipment, keeps what you upload, serves files to download)
```

Make a working folder, for example `C:\demo`. Make 3 empty folders in it: `sources`, `target` and `output`. Make one
more folder, `holds`, inside `target`. The mock target does not make this folder for you. You will put files in
`sources` and in `target\holds`.

## 1. Prepare some files

Put the files of the load in `sources`: 2 **data files** and 1 **support file**. Any files work. The screenshots use
`NAVDATA.LUP` (16 KB), `APPCODE.LUP` (8 KB) and a small text file `CONFIG.LDR`. Make the data files an even number of
bytes. The loader accepts an odd size, but it gives a warning later.

Put 2 or 3 small files in `target\holds`. The target can give these files back in a download, for example
`FLIGHT01.LOG`, `FAULTS.TXT` and `MAINT.DAT`.

## 2. Generate the media set

Start **ARINC Media Set Generator**. Fill in the form with these values:

| Where | Enter |
| --- | --- |
| Media set part number | `ACM-SET-0001` |
| Members | `1` |
| Each listed file | `32-bit CRC` |
| FILES.LUM itself | `16-bit CRC` |
| Choose folder... (under OUTPUT) | your `output` folder |
| Load part number | `ACM47-1234-5678` (the check characters `47` are correct for this number) |
| Header file | Keep `ACM47.LUH` |
| Load type | `Operational software (OPS, ID 0x0001)` |
| Load check value | `32-bit CRC` |
| Target hardware IDs | `HNPFMS`. Then press **Add** |
| Batch | Tick **Include a batch file**. Enter the batch part number `ACM4C-0100-0200` |

Then add the files:

1. Press **Add files...**.
2. Choose the 3 files from `sources`.
3. Set **CONFIG.LDR** to kind **support**.
4. Set the check value of each file to **32-bit CRC**.
5. When the header chip says **READY**, press **Generate media set**.

![The generator, ready to generate](../images/gen-ready.png)

When the header chip says **GENERATED**, the set is in `output\ACM-SET-0001`. The generator already read the set back
and verified it. A banner says "Media set ACM-SET-0001 written and verified." The banner also gives the number of
files, the bytes, the members and the folder.

![The generator, finished](../images/gen-complete.png)

[Make a media set](make-a-media-set.md) has more about every field. You can close the generator.

## 3. Start the mock target

1. Start **ARINC Mock Target**.
2. Press **Choose folder...**.
3. Pick your `target` folder. The mock target keeps uploads in this folder, and `holds` is in this folder.
4. Do not change the other settings. Press **Start**.

The chip turns to **SERVING**, and the log says `listening: FIND on port 1001, TFTP on port 59`.

![The mock target, serving](../images/mock-serving.png)

In the pictures of the mock target in this guide, **Think time** is 500 and **Status period** is 2. The defaults are
1000 and 4. You get the defaults if you do not change the settings.

To stop the firewall from asking, tick **This computer only (127.0.0.1)** in the *Ports* block before you press
**Start**. This demonstration never leaves the computer. See [Installing](installing.md#what-the-firewall-asks).

## 4. Start the loader and set it up

Start **ARINC Data Loader**. The first-run screen explains the window. Press **Start loading**.

![The first-run screen](../images/app-first-run.png)

The workbench opens with nothing chosen.

![The empty workbench](../images/app-workbench-empty.png)

The mock target is on the same computer as the loader, and it already uses port 59. Because of this, the loader must use
another port.

1. Press **Preferences**.
2. Set **Control port** to `5900`.
3. If you want, set the **Download folder**.
4. Press **Save**.

![Preferences](../images/app-preferences.png)

## 5. Find the target

Press **Find**. On a single computer, the broadcast does not reach the mock target, and the loader reports
"0 targets answered". This is the expected result here. On a network with a real target on another computer, the loader
lists the target (see [Find a target](find-a-target.md)).

![FIND on one computer finds nothing](../images/app-find-results.png)

Type the target by hand. Type `127.0.0.1` in **Address** (this computer). Type `HNPFMS_L` in **THW_ID_POS** (the
identity that the mock target shows). The chip says **SET**.

## 6. Choose the media set

Press **Choose folder...**. Pick `output\ACM-SET-0001` (the folder that contains `member_001`). The loader reads and
checks the set. The chip changes to **CHECKED**, and the load appears in the rail. Tick the load (or press **All**).

![The media set is checked and the load is ticked](../images/app-workbench-ready.png)

**Properties...** next to the media set lists everything that the loader found.

![Media set properties](../images/app-media-set-properties.png)

## 7. Read the target's information

Press **Read information**. The log shows the request, the answer of the target ("accepted") and its status files. When
the operation ends, the **TARGET CONFIGURATION** tab of the dock shows what the target holds.

![The target's hardware and parts](../images/app-information.png)

The mock target reports a fixed sample here: the hardware "FMS LEFT", serial number `SN-0001`, and 2 parts,
`ACM47-1234-5678` and `ACM47-8765-4321 A`. The mock target does not read this sample from its storage. The sample does
not change when you upload. The first part number is the same as the part number of the load that you made in step 2.
For this reason, the part number in this list does not show that an upload happened.

## 8. Upload

The preflight tiles say Target SET, Media set CHECKED and Loads SET. The banner says **Ready to upload**. Press
**Upload**. The loader runs the operation. The target reads the header file, the data files and the support file one by
one. The target reports its progress in status files.

![An upload in progress](../images/app-upload-running.png)

When the operation ends, the header says **COMPLETE** and each load shows 100%.

![The upload has completed](../images/app-upload-complete.png)

Press **Hide** to hide the dock. Then you can see the **receipt** under the payload. The receipt gives the outcome and
the number of files that the target read. A last line gives the time when the operation ended, the target and the set
that the upload was for.

![The receipt](../images/app-upload-receipt.png)

In the mock target, the 4 files are now in its stored files and on disk in `target\ACM47-1234-5678\`.

![What the mock target stored](../images/mock-stored.png)

## 9. Download, media defined

Switch to **Download**. The mode is **Media defined**, so you name the files. Type `FLIGHT01.LOG` and press **Add**.
Then type `MAINT.DAT` and press **Add**.

![Two files named for a download](../images/app-download-ready.png)

Press **Download**. Each file arrives, and the header says **COMPLETE**.

![The download is complete](../images/app-download-complete.png)

The files are in a new folder, `DNLD_DATA_HNPFMS_L_1`, inside your download folder. **Open folder** opens this folder.

![The receipt of the download](../images/app-download-receipt.png)

## 10. Download, operator defined

Choose the mode **Operator defined**. Press **Download**. The target sends its list of files. The loader shows all the
files ticked. Untick one file. Press **Download selected**.

![The target's list, one file unticked](../images/app-download-choice.png)

The 2 ticked files arrive in a new folder, `DNLD_DATA_HNPFMS_L_2`.

## 11. Watch it go wrong

Press **Stop** to stop the mock target. In **05 Fault injection**, set **Refuse** to **Refuse Upload**. The chip says
**1 ACTIVE**. Press **Start** again.

![The mock target with a fault set](../images/mock-faults.png)

In the loader, switch back to **Upload**. (Step 10 left the loader on Download.) Press **Upload**. The target refuses
the upload, and the loader shows the dialog.

![The loader reports the refusal](../images/app-error-refused.png)

The receipt says **FAILED** and gives the outcome "denied by the target". The log has the answer of the target.
[The mock target page](mock-target.md#05-fault-injection) lists every fault and the expected result.

## What you did

You made a valid media set and had the loader check it. You ran every operation of the loader against a stand-in for
equipment, including a run that failed. With a real target, the steps are the same from step 4 onward, with the real address of
the target. If the target follows the standard, FIND in step 5 finds it. Remember that
[the project did not yet check the programs against a real target](files-and-limits.md#what-has-not-been-checked).

Next: [the loader, screen by screen](loader.md).
