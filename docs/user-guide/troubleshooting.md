# Troubleshooting

The [activity log](log-and-receipt.md#the-activity-log) and the dialog that opens when an operation fails show most
problems. This page lists what the programs show and what to check. The most common problems are first.

## The target does not answer

The loader asks for the target's initialization file. It waits 2 seconds for each packet and tries once more. If
nothing comes back, the loader stops after about 8 seconds. The log says
`transfer failed: HNPFMS_L.LCI (timed out)` and `Finished: a file transfer failed.` The dialog says
**a file transfer failed** with no hint.

![A target that is not there](../images/app-error-no-answer.png)

Check these items in this order:

1. **Is the target running?** In the demonstration, make sure that the mock target is *SERVING*.
2. **Is the address right?** It is 4 numbers with dots. `127.0.0.1` means *this computer*. It is correct only if
   the target runs on the same machine. The loader does not check for a target at the address before it asks.
3. **Is `THW_ID_POS` right?** The loader asks for files named after it (`HNPFMS_L.LCI`). The mock target shows its
   own `THW_ID_POS` in its window. You can copy it.
4. **Can the two computers communicate?** Try the address with `ping`. A firewall on the loader's computer or on the
   target's computer can block UDP port **59**, the target's control port. During an upload or download, the target sends its replies to the loader's own control port.
   A firewall can block that port too. See
   [Installing](installing.md#what-the-firewall-asks).
5. **Is the target on port 59?** The loader window always sends its request to port 59 of the target's address. It
   cannot reach a target that listens on another port. The command `adl_load` can, with `--target-port`. The
   *control port* in Preferences is the loader's own port. It is not the target's port.
6. **Did the operation start and then stop answering?** If a target stops writing status files, the loader waits 13
   seconds. Then it reports **data load protocol time-out**. The mock target does this on purpose if you tick *Go
   silent after the first status file*.

## FIND finds nothing

"0 targets answered" means that no answer reached the loader within 3 seconds. FIND is a broadcast on the local
network. These are the causes:

- It **does not reach a target on the same computer**. This is normal in the demonstration. Type the address by hand.
- It **does not cross routers**. Some networks, for example AFDX, have no broadcast. Type the address by hand.
- A **firewall** on the loader's computer can drop the answer (UDP port 1001). A firewall on the target's computer can
  drop the request. A computer with several network adapters can send the broadcast out of the wrong adapter.
- The target must listen on port 1001. For the mock target, this is the *FIND port*.

To reach a target that does not answer FIND, type the address and `THW_ID_POS`. The target must listen on UDP port 59.
The identifier must be the one that the target expects.

## A port is in use, or not allowed

The loader's dialog says "The loader could not use the network or its port. Check that no other
copy of the loader is running, and that no other program holds the control port (Preferences)."

- **The target is on the same computer.** Two programs cannot both own UDP port 59. Set the loader's
  **Control port** to another number, for example 5900 (Preferences). The loader tells the target. The target then
  moves its file traffic to that port.
- **Another copy of the loader runs**, or an earlier copy is not closed yet.
- **The mock target does not start.** It stays *STOPPED*. An error banner under **OPERATION**
  says why. The banner says "The TFTP and FIND ports must each be between 1 and 65535" or
  `the FIND port could not be bound: port 1001: ...`. The activity log does not show this error.
  These are the causes and the cures:
    - Another program uses port 59 or 1001.
    - The error is *permission denied*. On Linux and macOS, a port below 1024 needs extra privilege. On Windows,
      the same error can come from a port that the system reserved.
    - On Linux, give the program `CAP_NET_BIND_SERVICE` or lower `net.ipv4.ip_unprivileged_port_start`. See
      [Installing](installing.md#linux).
- **The loader fails at the start of every operation on Linux** ("the loader's port could not be
  opened (permission denied)"). Its default control port is 59, which is below 1024. Set the
  *Control port* in Preferences to 5900, or give `adl_app` the capability as above.
- **A Windows or macOS firewall window is open in front of the other windows**, or an automated run stopped at the
  window. See [Installing](installing.md#what-the-firewall-asks).
    - For the demonstration, tick *This computer only (127.0.0.1)* in the mock target. It listens on no network, so
      the system does not ask about it.
    - For a target on the network, run `tools/network-access/windows/adl_firewall.ps1` once. The script is in the
      source tree. The release packages do not contain it.
- **The loader window always sends to port 59 of the target.** If you move the mock target to another TFTP port, the
  window cannot reach it. In a demonstration, keep the mock target on port 59. Move the *loader's* control port.

## The media set will not open, or says INVALID

- **You chose `member_001` itself, or a folder above the set.** The chip says **INVALID** and gives the reason
  `unexpected entry in the tree`, then the path of the first entry that is not a member folder. For an empty folder,
  the reason is `no media set members`. The dialog adds the hint "Choose
  the folder the media set was written to, ...". Choose the folder that *contains* `member_001`. The window shows
  "Choose a folder with one folder per member." only before you choose a folder.
- **Something else is in the folder.** The folder that you choose must hold only the `member_NNN`
  folders. Any other file or folder directly in it, for example `desktop.ini`, `Thumbs.db` or
  `.DS_Store`, makes the whole set unreadable. The reason is `unexpected entry in the tree` with the path of
  that entry. Move that entry out of the folder.
- **INVALID** with another reason: the loader read the set and found a problem. It found a missing file, a file
  with a wrong length or check value, or a list file that differs from the files. The reason shows in the rail and
  in the Upload view. Some reasons, such as "CRC mismatch", do not say which file. You cannot upload the set. Rebuild it with the
  generator, or restore the damaged file.

![A set that failed its check](../images/app-set-invalid.png)

- **Warnings** do not block the set. They say where the set departs from the standard's recommendations.
- **A file changed after the check**: the loader notices this when you press **Upload**, or when the target asks
  for the file. The loader does not send the changed file. The result says "the media set changed after it was
  checked" and names the file. The set goes back to unchecked. Press **Re-check**. Then upload
  again (see [Upload](upload.md#which-files-the-target-gets)).

## An upload or download that "completed" but failed

- **"completed, 1 load failed"**: the target accepted the operation. Then the target failed one load. The log
  line "The target failed load ... (<header file>): <reason>" gives the reason in the target's words.
- **"completed, 1 file missing"** (download): you asked for a file that the target did not send. Compare the name
  with the files that the target can give. The target's list shows in
  [operator defined mode](download.md#operator-defined-the-target-lists-you-pick). Also check the log.
- **"completed, 1 file with a wrong checksum"** (download): every file arrived, and the check value of the file named in
  the detail is not the one the target sent with it. The loader keeps the file. Download it again. If the check value
  is wrong again, compare the file with the target's own copy.
- **A refusal** ("denied by the target"): the target does not do the operation now. It can be busy
  with another operation, or it can refuse the operation. The log gives the reason after "The target answered: denied".

## Check values

- `checksum did not match` in the log (a **NOTE** line): a file arrived with a different check value from the one
  that the target sent. **The loader keeps the file and does not fail the transfer**, as the standard has it. The
  download ends as a failure all the same, with "completed, 1 file with a wrong checksum". Do not trust that file. The mock target does this
  on purpose with *Send a wrong checksum option*. *Corrupt served files* also damages the protocol files. This
  usually ends the operation at once with "unsupported protocol version".
- You can load a generated set whose chip says **NO CHECK VALUES**. The set still lists every file with
  a 16-bit CRC, and the load has a CRC of its own. The loader checks those. The set records no stronger
  check value. If you want a stronger check value, choose check values in the generator. Then generate the set again.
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
- **The colours are the reverse of what you expect.** The programs follow the desktop's setting. See
  [Languages and colour](languages-and-colour.md#colour).
- **The text is in another language.** In the loader, use **Preferences > Language**. In the generator
  and the mock target, use the language box in the header, beside **About**. The loader starts in the
  system's language if it has a translation for that language.
- **A button is dimmed.** The action bar and the banner above it say what is missing.
  For example, they say "Upload needs a checked media set, at least one ticked load and a target."
- **The window is too big for the screen**: you cannot make a window smaller than its minimum size. The minimum is
  1000 by 620 pixels for the loader and 1120 by 760 for the generator and the mock target. The sizes are pixels after
  the display's scaling. For example, a 1366 by 768 screen set to 125% has room for 1093 by 614. If the screen has
  fewer pixels than the minimum, part of the window is off the screen. Lower the display's scaling.
- **The window is short.** In a short window, the loader's rail and pages scroll. A scroll bar shows when they do.
  The activity dock of the loader starts folded. Press **Show** to open it.

## Building and running (developers)

- On Windows, a **Debug** build cannot open the system file dialogs. If you press "Choose...", AddressSanitizer
  reports an error inside Windows and the program exits with status 1. Build and use
  `windows-msvc-release` ([Building](../building.md#presets)).
- A Windows firewall prompt appears the first time a program with an unfamiliar path opens a port on
  the network. The person at the keyboard must answer it. It stops automated runs of the
  programs. Run `tools/network-access/windows/adl_firewall.ps1` as administrator for each build
  folder. Or bind loopback only, as the test suite does: use the mock target's *This computer only*, and use
  `127.0.0.1` as the target. See [Installing](installing.md#what-the-firewall-asks).

If none of this helps, report the problem. A bug report needs the log text, the dialog, the version (About) and the operating system.
