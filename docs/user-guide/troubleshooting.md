# Troubleshooting

The [activity log](log-and-receipt.md#the-activity-log) and the dialog that opens when an operation fails show most
problems. This page lists what the programs show and what to check. The most frequent problems are first.

## The target does not answer

The loader requests the target's initialization file. It waits 2 seconds for each packet and tries again. If
nothing comes back, the loader stops after about 8 seconds. The log says
`transfer failed: HNPFMS_L.LCI (timed out)` and `Finished: a file transfer failed.` The dialog says **a file
transfer failed** with no hint.

![A target that is not there](../images/app-error-no-answer.png)

Check these items in this order:

1. **Is the target running?** In the demonstration, make sure that the mock target is *SERVING*.
2. **Is the address right?** It is 4 numbers with dots. `127.0.0.1` means *this computer*. It is correct only if
   the target runs on the same machine. The loader does not check for a target at the address before it asks.
3. **Is `THW_ID_POS` right?** The loader requests files named after it (`HNPFMS_L.LCI`). The mock target shows its
   own `THW_ID_POS` in its window. You can copy it.
4. **Can the two computers communicate?** Try the address with `ping`. A firewall on the loader's computer or on the
   target's computer can block UDP port **59**, the target's control port. During an upload or download, the target sends its replies to the loader's own control port.
   A firewall can block that port too. See
   [Installing](installing.md#what-the-firewall-asks).
5. **Is the target on port 59?** The loader window always sends its request to port 59 of the target's address. It
   cannot communicate with a target that listens on a different port. The command `adl_load` can, with `--target-port`. The
   *control port* in Preferences is the loader's own port. It is not the target's port.
6. **Did the operation start and then stop answering?** If a target stops writing status files, the loader waits 13
   seconds. Then it reports **data load protocol time-out**. The mock target does this on purpose if you tick *Go
   silent after the first status file*.

## FIND finds nothing

"0 targets answered" means that no answer arrived at the loader in 3 seconds. FIND is a broadcast on the local
network. These are the causes:

- It **does not find a target on the same computer**. This is usual in the demonstration. Type the address by hand.
- It **does not cross routers**. Some networks, for example AFDX, have no broadcast. Type the address by hand.
- A **firewall** on the loader's computer can drop the answer (UDP port 1001). A firewall on the target's computer can
  drop the request. A computer with some network adapters can send the broadcast out of the incorrect adapter.
- The target must listen on port 1001. For the mock target, this is the *FIND port*.

To use a target that does not answer FIND, type the address and `THW_ID_POS`. The target must listen on UDP port 59.
The identifier must be the correct one for the target.

## A port is in use, or not allowed

The loader's dialog says "The loader could not use the network or its port. Check that no other
copy of the loader is running, and that no other program holds the control port (Preferences)."

- **The target is on the same computer.** Two programs cannot at the same time own UDP port 59. Set the loader's **Control
  port** to a different number, for example 5900 (Preferences). The loader tells the target. The target then moves
  its file traffic to that port.
- **A different copy of the loader runs**, or an earlier copy is not closed at this
  time.
- **The mock target does not start.** It stays *STOPPED*. An error banner in **OPERATION**
  says why. The banner says "The TFTP and FIND ports must each be between 1 and 65535" or
  `the FIND port could not be bound: port 1001: ...`. The activity log does not show this error.
  These are the causes and the cures:
    - A different program uses port 59 or 1001.
    - The error is *permission denied*. On Linux and macOS, more privilege is necessary for a port below 1024. On Windows,
      the same error can come from a port that the system reserved.
    - On Linux, give the program `CAP_NET_BIND_SERVICE` or lower `net.ipv4.ip_unprivileged_port_start`. See
      [Installing](installing.md#linux).
- **The loader fails at the start of all operations on Linux** ("the loader's port could not be
  opened (permission denied)"). Its default control port is 59, which is below 1024. Set the
  *Control port* in Preferences to 5900, or give `adl_app` the capability as above.
- **A Windows or macOS firewall window is open in front of the other windows**, or an automated run stopped at the
  window. See [Installing](installing.md#what-the-firewall-asks).
    - For the demonstration, tick *This computer only (127.0.0.1)* in the mock target. It listens on no network, so
      the system does not ask about it.
    - For a target on the network, run `tools/network-access/windows/adl_firewall.ps1` one time. The script is in
      the source tree. The release packages do not contain it.
- **The loader window always sends to port 59 of the target.** If you move the mock target to a different TFTP port,
  the window cannot communicate with it. In a demonstration, keep the mock target on port 59. Move the *loader's* control port.

## The media set will not open, or says INVALID

- **You chose `member_001` itself, or a folder above the set.** The chip says **INVALID** and gives the reason
  `unexpected entry in the tree`, then the path of the first entry that is not a member folder. For an empty folder,
  the reason is `no media set members`. The dialog adds the hint "Choose the folder the media set was written to,
  ...". Select the folder that *contains* `member_001`. The window shows "Choose a folder with one folder per
  member." only before you select a folder.
- **Something else is in the folder.** The folder that you select must hold only the `member_NNN` folders. All
  other files or folders directly in it, for example `desktop.ini`, `Thumbs.db` or `.DS_Store`, make the
  full set unreadable. The reason is `unexpected entry in the tree` with the path of that entry. Move that
  entry out of the folder.
- **INVALID** with a different reason: the loader read the set and found a problem. It found a missing file, a file
  with an incorrect length or check value, or a list file that is different from the files. The reason shows in the
  rail and in the Upload view. Some reasons, such as "CRC mismatch", do not say which file. You cannot upload the set.
  Make it again with the generator, or replace the damaged file with a good copy.

![A set that failed its check](../images/app-set-invalid.png)

- **Warnings** do not block the set. They say where the set departs from the standard's recommendations.
- **A file changed after the check**: the loader notices this when you press **Upload**, or when the target
  requests the file. The loader does not send the changed file. The result says "the media set changed after it
  was checked" and names the file. The set goes back to unchecked. Press **Re-check**. Then upload again (see
  [Upload](upload.md#which-files-the-target-gets)).

## An upload or download that "completed" but failed

- **"completed, 1 load failed"**: the target accepted the operation. Then the target failed one load. The log
  line "The target failed load ... (<header file>): <reason>" gives the reason in the target's words.
- **"completed, 1 file missing"** (download): you requested a file that the target did not send. Compare the name
  with the files that the target can give. The target's list shows in [operator defined
  mode](download.md#operator-defined-the-target-lists-you-pick). Also check the log.
- **"completed, 1 file with a wrong checksum"** (download): each file arrived. For the file in the detail, the check
  value is not the one that the target sent. The loader keeps the file. Download it again. If the check value is
  incorrect again, compare the file with the target's own copy.
- **A refusal** ("denied by the target"): the target does not do the operation. It can be busy with a different
  operation, or it can refuse the operation. The log gives the reason after "The target answered: denied".

## Check values

- `checksum did not match` in the log (a **NOTE** line): a file arrived with a different check value from the one that
  the target sent. **The loader keeps the file and does not fail the transfer**, as the standard has it. The download
  ends as a failure all the same, with "completed, 1 file with a wrong checksum". Do not trust that file. The mock
  target does this on purpose with *Send a wrong checksum option*. *Corrupt served files* also damages the protocol
  files. This usually ends the operation immediately with "unsupported protocol version".
- You can load a generated set that has the chip **NO CHECK VALUES**. The set continues to list each file with a
  16-bit CRC, and the load has a CRC of its own. The loader checks those. The set records no stronger check value. If
  you want a stronger check value, select check values in the generator. Then generate the set again.
- If the generator refuses a part number because of its check characters, see
  [the rules](make-a-media-set.md#load-and-batch-part-numbers).

## An abort that is not confirmed

**Abort** tells the target to stop. The loader then waits for the target to say that it stopped. If the target does
not say this (it is silent, or it is gone), the loader ends the operation after its 13 second time-out. Then the
loader shows a message and a hint. The message is "The target did not confirm that it stopped". The hint is "The target
may still be loading; ask it what it is doing before trying again."

![An abort the target did not confirm](../images/app-error-aborted.png)

## The windows

- **The window opens on the first-run screen again.** Its settings are gone. The program keeps settings
  [for each user](files-and-limits.md#where-files-go).
- **The colours are the opposite of what you want.** The programs follow the desktop's setting. See
  [Languages and colour](languages-and-colour.md#colour).
- **The text is in an incorrect language.** In the loader, use **Preferences > Language**. In the generator and the
  mock target, use the language box in the header, adjacent to **About**. The loader starts in the system's language
  if it has a translation for that language.
- **A button is dimmed.** The action bar and the banner above it say what is missing.
  For example, they say "Upload needs a checked media set, at least one ticked load and a target."
- **The window is too large for the screen**: you cannot make a window smaller than its minimum size. The minimum is
  1000 by 620 pixels for the loader and 1120 by 760 for the generator and the mock target. The sizes are pixels after
  the display's scaling. For example, a 1366 by 768 screen set to 125% has room for 1093 by 614. If the screen has
  fewer pixels than the minimum, part of the window is off the screen. Lower the display's scaling.
- **The window is short.** In a short window, the loader's rail and pages scroll. A scroll bar shows when they do.
  The activity dock of the loader starts folded. Press **Show** to open it.

## Building and running (developers)

- On Windows, a **Debug** build cannot open the system file dialogs. If you press "Choose...", AddressSanitizer
  reports an error in Windows and the program exits with status 1. Build and use `windows-msvc-release`
  ([Building](../building.md#presets)).
- Windows shows a firewall prompt the first time that a program at a new path opens a port on the network. The person
  at the keyboard must answer it. It stops automated runs of the programs. Run
  `tools/network-access/windows/adl_firewall.ps1` as administrator for each build folder. Or bind loopback only, as
  the test suite does: use the mock target's *This computer only*, and use `127.0.0.1` as the target. See
  [Installing](installing.md#what-the-firewall-asks).

If none of this helps, report the problem. A bug report must have the log text, the dialog, the version (About) and the operating system.
