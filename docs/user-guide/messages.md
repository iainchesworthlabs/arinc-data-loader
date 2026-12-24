# Messages and errors

This page lists the messages that the programs show. It gives the meaning of each message and what to do. The texts are the English ones. `%1`, `%2` and so on stand for a name, a number or a reason that the program fills in. `%n` stands for a count. In a different language the words are different, but the meaning is the same.

Other pages have the other messages:

- The lines of the loader's activity log, the notices, the outcomes and the failure dialogs: [The log, the receipt and failures](log-and-receipt.md).
- The messages of the media set check, the *findings*: [Findings of the media set check](findings.md). Related pages are [Select and check a media set](choose-a-media-set.md) and the coverage page for [ARINC 665-3](../arinc665-coverage.md).
- The command line and exit codes: [Command line and exit codes](command-line.md). The messages of `adl_make_set` are in [its section of that page](command-line.md#messages-of-adl_make_set). `adl_make_set` makes a media set from a description file and says what a set holds. The messages are the sentences about a description, with the place in the file. They are also the sentences about a source file, an output folder and a set that does not verify.
- The sentences about the Pro tools. The loader shows them when it finds, checks and starts the tools: [Pro tools](pro-tools.md#the-list-of-pro-tools) and [what the loader says of a tool's result](pro-tools.md#what-the-loader-says-of-a-tools-result).
- Causes and cures by symptom: [Troubleshooting](troubleshooting.md).

A test (`docs.messages`) checks that this guide holds each message of the programs' code that reports a problem or a condition. The test fails if a new message has no description.

## The data loader

### Fields and checks before a job starts

| Message | When | What to do |
| --- | --- | --- |
| `"%1" is not an IPv4 address.` | The **Address** field holds something other than four numbers of 0 to 255 with dots between them. The chip says NOT SET and the buttons are dimmed. | Type the address as four numbers, for example `10.0.0.2`. The hint says: `Enter the target's IPv4 address as four numbers of 0 to 255 separated by dots, for example 10.0.0.2.` |
| `A THW_ID_POS is 1 to 240 characters, none of them a control character, a slash or a backslash.` | The **THW_ID_POS** field is empty, is too long, or holds a character that is not permitted. | Type the identifier as the target names it. |
| `A download goes into a folder named for the THW_ID_POS, so the name cannot hold a colon, an asterisk, a question mark, quotes, angle brackets or a bar.` | You selected Download, and the identifier has a character that a folder name cannot hold. | Use the target's identifier as it names itself. |
| `"%1" is not a THW_ID_POS a download can be made for.` | A download started with an identifier that cannot name its folder. | The hint says: `Use the target's THW_ID_POS as it names itself: 1 to 240 characters, none of them a control character, a slash, a backslash or a character a folder name cannot hold (a colon, an asterisk, a question mark, quotes, angle brackets or a bar).` |
| `No media set has been read, so there is nothing to upload.` | You pressed **Upload** before you selected and checked a media set. | Select a media set ([Select and check a media set](choose-a-media-set.md)). |
| `No load was chosen.` | You pressed **Upload** and no load is ticked. | Tick at least one load. |
| `No file was named.` | You pressed **Download** in the media defined mode with no file name in the list. | Type a file name. Press **Add**. |
| `"%1" is not a safe file name.` | A file name for a media defined download is not a plain name. | Give the file the name that the target knows. Use a plain name of at most 254 characters, without a path. |
| `Choose the target from the list, then run the operation again.` | **Find the target automatically** is on, and more than one target answered or no target answered. | Select a target from the list in **FOUND**, or type a target. Then start the operation again. |
| `FIND could not run (%1).` | The loader could not open the network for FIND. `%1` says why. | Make sure that no other program uses UDP port 1001. Make sure that the system lets the loader use the network ([Troubleshooting](troubleshooting.md#a-port-is-in-use-or-not-allowed)). |

### While a job runs

| Message | When |
| --- | --- |
| `Looking for a target at %1 (three seconds)...` | A FIND started and you typed an address. If you typed no address, the FIND goes to the broadcast address. Then the log line is the one in [The log, the receipt and failures](log-and-receipt.md#lines-you-will-see). |
| `Reading the target's configuration...` | The header while an Information operation runs. |
| `Uploading to the target...` | The header while an upload runs. |
| `Downloading from the target...` | The header while a download runs. |
| `Stopping the operation...` | You pressed **Abort**. The loader waits for the target to confirm. |
| `Files received: %1 of %2 requested.` | A download ended. This message is part of the receipt. It says how many files arrived, of the files that the loader requested. |
| `%1, %2, all check values verified` | The summary of a media set that the loader read without an error. It gives the loads and the files, and says that the loader checked each check value. |
| `; %n warning(s) against the standard's recommendations` | The loader adds this text to that summary when the check finds departures from the standard's recommendations (see **Properties...**). The departures do not stop an upload. |
| `no target ID` | It shows in a media set's list of loads, for a load that names no target hardware ID. |

### When a job cannot start or fails

| Message | When | What to do |
| --- | --- | --- |
| `The operation could not run: %1.` | The loader could not start the operation. `%1` is one of the two reasons below or a reason from the system. | Read the reason in the message. |
| `the request was refused (%1)` | This is a reason in the message above. The target or the system refused the request. `%1` says which. | Check the address, the identifier and the target. |
| `waiting for the network failed (%1)` | This is a reason in the message above. The loader could not wait for the network. | Check the network and the firewall. Then try again. |
| `The media set changed after it was checked: %1. (The upload ended: %2.)` | Someone edited, replaced or removed a file of the media set after the check, and the loader refused or stopped the upload. `%1` names the file. | Check the media set again (**Re-check**). Then upload ([Upload](upload.md#which-files-the-target-gets)). |
| `The media set could not be checked: %1.` | The loader could not read the media set. `%1` says why. | Select the folder that holds the `member_001` folders. Make sure that each file of the set continues to be there. |
| `The system services could not be started (%1).` | The loader could not start the layer that gives the loader files, the clock and the network. | Close the loader. Start it again. If it occurs again, report it ([Support](../support.md)). |
| `%1 is not a folder` | The download folder in Preferences is a file. | Choose a folder. |
| `cannot look at %1 (%2)` | The loader could not look at the download folder. `%2` says why. | Select a folder that you can read. |
| `cannot create %1 (%2)` | The loader could not make the download folder or the folder for a download. | Select a folder that is there or that the loader can make. You must be able to write to the folder. |
| `there are already %1 download folders for %2 in %3` | The loader looked for a free `DNLD_DATA_<THW_ID_POS>_<number>` name and each number was in use. | Move or delete the old download folders, or select a different download folder. |

### Words for what the target or a transfer reported

These words are in the log and in the detail of a failure, for example `Status 3: completed` or `transfer failed: HNPFMS_L.LCI (timed out)`.

The words for a status code that the target sent:

| Code | Word | Meaning |
| --- | --- | --- |
| 0x0001 | accepted | The target accepted the operation. The operation has not started |
| 0x0002 | in progress | |
| 0x0003 | completed | The operation completed without an error |
| 0x0004 | in progress, with details | The operation is in progress, and the target's description gives more detail |
| 0x1000 | denied | The target did not accept the operation and gives the reason |
| 0x1002 | not supported | The target does not do the operation |
| 0x1003 | aborted by the target | The target stopped and gives the reason |
| 0x1004 | aborted by the data loader | The target received an ABORT from the protocol |
| 0x1005 | aborted by the operator | The target received an ABORT from the operator |
| 0x1007 | failed | One load or one file failed, and the description gives the reason |
| any other | unknown status code | A code that this version does not know |

The words for how one file transfer ended:

| Word | Meaning |
| --- | --- |
| succeeded | The transfer completed |
| timed out | No answer came after the time-out and the retry |
| the peer sent an error | The other end answered with an error |
| the peer aborted | The other end aborted the transfer |
| the peer asked to wait | The other end answered WAIT. The loader asks again |
| options refused | The other end did not take the transfer options (for example the block size) |
| protocol error | A packet arrived that did not belong |
| transfer size mismatch | The size that the other end announced is not the same as the size that arrived |
| local file error | The loader could not read or write a file that it needed |

A notice can end with a number. `target asked to wait` and `file not available` end with ` (%1 s)`. This is the number of seconds that the target requested. `port option not taken by the target` ends with ` (port %1)`. This is the port that the loader asked the target to use. `transfer failed` and `status file transfer failed` end with one of the words above in brackets.

## The media set generator

### In the form

| Message | When | What to do |
| --- | --- | --- |
| `Enter the media set part number, for example ACM-SET-0001.` | The media set part number is empty or not valid. | Enter it. |
| `Enter the load part number, for example ACM47-1234-5678.` | The load part number is empty or not valid. | Enter it in the form `MMMCC-SSSS-SSSS` ([the rules](make-a-media-set.md#the-rules-the-generator-enforces)). |
| `Enter the header file name, for example ACM47.LUH.` | The header file name is empty or not valid. | Enter a name that starts with the manufacturer's code and ends in `.LUH`. |
| `Enter the batch part number, for example ACM4C-0100-0200.` | **Include a batch file** is ticked and its part number is empty or not valid. | Enter it, or untick the box. |
| `Choose an output folder.` | No output folder is selected. | Press **Choose folder...**. |
| `The output folder does not exist.` | The folder you selected is not there. | Make the folder or select a different folder. |
| `Choose at least one data file.` | No data file is in the list. | Press **Add files...**. A load must have a minimum of one data file. |
| `Fix the marked files.` | A file in the list has a problem. The problem shows on its row. | Correct the row. |
| `Cannot generate: fix the marked fields first.` | You pressed **Generate media set** while a field is marked. | Correct the marked fields. |
| `The name is empty.` | A file's name in the list is empty. | Give it a name. |
| `Another file has this name.` | Two files in the list have the same name. | Rename one of them. |

### When it generates

| Message | When | What to do |
| --- | --- | --- |
| `No data files chosen.` | The job started with no data file. | Add a data file. |
| `The load could not be built: %1.` | The generator could not make the load from the files and fields. `%1` says why. | Correct what `%1` names. If the reason is not clear, report it. |
| `The media set could not be built: %1.` | The generator could not make the media set from the load. | As above. |
| `The media set could not be written below %1.` | The generator could not write the folder. | Make sure that you can write to the folder and that the disk is not full. |
| `Nothing was kept: what had been written was removed.` | The generator stopped before the end and removed what it wrote. | Correct the cause above. Then generate again. |
| `What had been written could not be removed, and is still in %1.` | The generator stopped and could not remove its temporary folder. The folder name is `<part number>.writing`. | Delete that folder. |
| `Too many unfinished sets (%1.writing...) are there already.` | The output folder holds many folders from earlier runs that could not complete. | Delete the folders that have names like `<part number>.writing` and `.writing_2`. |
| `%1 is too large to be read into memory.` | A source file is too large for the generator to read into memory. | Choose smaller files. |
| `The computer ran out of memory while the media set was being made.` | There was not sufficient memory. | Choose smaller files, or close other programs. Then try again. |
| `Nothing was kept. Choose smaller files, or close other programs and try again.` | The hint that goes with the two messages above. | As it says. |
| `The media set could not be made.` | The generator failed for a reason that it could not name. | Try again. If it occurs again, report it. |
| `Nothing was written. Choose smaller files, or close other programs and try again.` | The hint that goes with it. | As it says. |
| `The written media set could not be read back: %1 (%2).` | The generator wrote the set and could not read it back. | Check the disk. If it occurs again, report it. |
| `The written media set does not verify: %1.` | The generator wrote the set, and the set does not pass the check. | This is a defect in the program. Report it. If you can, add the files that caused it. |
| `%1, %2, %3 bytes in %4, in %5.` | This line says that the generator wrote and verified the set. It gives the counts, the bytes, the members and the folder. | Nothing. This is the success banner. |

## The mock target

| Message | When | What to do |
| --- | --- | --- |
| `The storage folder is not set, so the upload is not stored.` | A load arrived in an upload, and no storage folder is selected. The mock target continues to answer. | Select a storage folder before you start it. |
| `The storage folder could not be made: %1.` | The mock target cannot make the folder. | Select a folder that is there or that the mock target can make. |
| `The load's folder could not be made: %1.` | The mock target cannot make the folder for the load in the storage folder. | Make sure that you can write to the storage folder. |
| `%1 was not stored: not a safe file name.` | The name of the uploaded file is not a plain name, so the mock target did not keep the file. | None. The mock target keeps only letters, digits, `.`, `_` and `-` in a name. |
| `%1 could not be written to the storage folder.` | The mock target could not write a file. | Make sure that you can write to the folder and that the disk is not full. |
| `Scenario %1: %n step(s)` | The mock target loaded a scenario file ([the window](mock-target.md#a-scenario-file)). The message gives the name of the scenario, or the name of the file if the scenario has none, and the number of steps. | Nothing. The mock target does not use the faults above it while the scenario is loaded. |
| `The scenario file was refused: %1` | The mock target cannot use the file that you selected. `%1` is the sentence that says why. | Read the sentence in [A file that is refused](mock-scenarios.md#a-file-that-is-refused). Correct the file and select it again. |
