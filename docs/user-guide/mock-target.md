# Run the mock target

The **ARINC Mock Target** behaves as this project reads ARINC 615A. It uses real network sockets, so
you can use the loader without hardware. It answers FIND and serves the Information, Upload and
Download dialogues. It keeps what an upload sends to it. You can tell it to misbehave on purpose, to
see how the loader reacts.

It is **for practice, demonstrations and testing. It is not a real target**. It does not load
anything into anything. The command [`adl_mock`](command-line.md#adl_mock) is the same target with no window. The project
ran [one other implementation](../status.md#checked-against-another-implementation) of a data loader against `adl_mock`.

![The mock target, stopped](../images/mock-stopped.png)

The edition chip is at the right of the status bar. It says which edition this is and opens the [Licence
window](licence.md). A licence notice can show below the header. These two do not change what the mock target does.

The window has the numbered settings on the left. On the right, it shows what the target does: the
current operation, its activity log and the files that it stored. The header chip says **STOPPED** or
**SERVING**. **Start** and **Stop** are the two buttons adjacent to the chip. The window dims each
setting while the target serves.

To change a setting:

1. Stop the target.
2. Change the setting.
3. Start the target again.

## 01 Identity

What the target answers when a loader asks FIND, and how a loader addresses the target.

| Field | Default | Meaning |
| --- | --- | --- |
| **Hardware ID** | `HNPFMS` | The target's hardware ID, at most 15 characters. Required. **Start** is dimmed without it |
| **Type name** | `FMS` | The type of equipment, at most 8 characters |
| **Position** | `L` | Where the equipment is fitted (for example left or right), at most 8 characters. Can be empty |
| **Literal name** | `FMS LEFT` | A readable name, at most 20 characters |
| **Manufacturer code** | `HNP` | The manufacturer's code, at most 3 characters |
| **THW_ID_POS** | (shown) | The hardware ID, an underscore and the position, here `HNPFMS_L`. Type this in the loader to address the target. **Copy** puts it on the clipboard |

The window does not check those lengths. If one of the five fields is longer than the limit, the
target cannot build its answer to FIND, so it sends no answer. Then the loader's FIND lists nothing
from this target, and the mock target's activity log continues to say "answered FIND". An operation
that names the target by hand does not use the FIND answer.

## 02 Ports

| Field | Default | Meaning |
| --- | --- | --- |
| **TFTP control port** | 59 | The port that the loader's requests go to. The standard says 59. The loader asks the target to use a port of its own for the files that it serves. The target and the loader can share a computer if the loader's control port (in its [Preferences](preferences.md)) is not 59 |
| **FIND port** | 1001 | The port on which FIND requests arrive |
| **This computer only (127.0.0.1)** | off | The target listens on the loopback address only, and not on each network interface. A loader on the same computer can communicate with the target. No other computer can communicate with it. The firewall of the operating system does not ask about it. Do not tick this for a loader on a different computer |

The two ports must be between 1 and 65535. On Linux and macOS, more privilege can be necessary for ports below 1024. On Windows, the firewall can ask the first time (see
[Installing](installing.md#what-the-firewall-asks)).

## 03 Storage

**Choose folder...** names a folder. The target keeps in this folder what an upload sends to it, and
gets from it the files that it can give in a download. **Open folder** opens the folder.

- The target stores an **upload** in `<storage>/<load part number>/<file name>`. There is 1 folder for
  each load, with the header file, the data files and the support files as the target read them.
- A **download** serves the files in `<storage>/holds`. You make the `holds` folder in the storage folder,
  because the mock target does not make it. The target reads the list of files **one time, when you press
  Start**. If you put a file in the folder while the target serves, the target does not offer it. Stop the
  target and start it again to offer it. If there is no storage folder, no `holds` folder or an empty `holds`
  folder, the target holds 1 file, `DEMO.TXT`.
- If there is no storage folder, the target continues to work, but it does not keep an upload. The
  window says so ("No storage folder chosen. The target still serves; an upload is not kept.").

## 04 Behaviour

| Field | Default | Meaning |
| --- | --- | --- |
| **Think time** | 1000 ms (0 to 60 000) | The time that the target waits before it answers a request, to simulate slow equipment |
| **Status period** | 4 s (0 to 3600) | How frequently the target writes a status file while it works. A shorter period makes a demonstration faster |

In the pictures of the mock target in this guide, **Think time** is 500 and **Status period** is 2.

## 05 Fault injection

Each setting here has the default *behaving*. The chip of the block says **BEHAVING** or **N ACTIVE**.
**Reset all** puts each fault back, so a demonstration cannot run with a fault left on without your
knowledge.

In a short window, you cannot see this block without scrolling. While a fault is set, the header
and the footer show a chip (**2 faults injected**). Press the chip to scroll the rail to this
block. Use the faults to see what the loader does when the target does not operate correctly.

| Fault | What the target does | What you see in the loader |
| --- | --- | --- |
| **Answer WAIT** (seconds) | Answers the loader's first request with WAIT for that number of seconds (the standard's procedure to say "not yet") | The log notes that the target asked to wait. The operation starts after that time |
| **Answer WAIT every request** | Does the same for each request | The loader waits each time |
| **Refuse** | Refuses the selected operation (*Information*, *Upload*, *Download (media defined)*, *Download (operator defined)*) with "operation denied" | The operation ends **FAILED**, the outcome is "denied by the target", and a dialog opens |
| **Drop every Nth status file** | Does not send each Nth status file | The log reports status files lost |
| **Corrupt served files** | Flips a bit in the middle of each file that it serves. This includes the **protocol files**: the initialization file that each operation (Information, Upload and the two Downloads) starts with, and each file that a download gives | The operation usually ends immediately with **FAILED**, for example with "unsupported protocol version" (the damaged protocol file), before the data transfer starts |
| **Send a wrong checksum option** | Attaches an incorrect check value to the files that it serves | The log shows `checksum did not match: <file>` as a **NOTE** line. The loader continues to receive and keeps the file, and the operation **completes**. The mismatch is only a note, so read the log |
| **Abort after N status files** | Stops by itself after N status files, and says that it aborted | The outcome is "aborted by the target" |
| **Go silent after the first status file** | Stops all answers | The loader waits for its 13 second time-out, then reports "data load protocol time-out". The target stays silent until the next operation request arrives. That request wakes the target (its log says "wakes for a new operation"). It is not necessary to stop and start the target |

![The mock target with a fault set](../images/mock-faults.png)

### A scenario file

At the top of the block, **Scenario file...** opens a file that you select on the computer. This is a scenario file. It says which of these faults the target shows, and when, so that you can do a run again. [Scenarios for the mock target](mock-scenarios.md) describes the file, and `adl_mock --scenario` accepts the same file.

While a scenario is loaded, the line adjacent to the button says its name and the number of its steps. The faults above are not used and you cannot change them. They keep what they were set to, and come back when you remove the scenario. The chip counts the scenario as one fault. The button then reads **Remove the scenario**. Each step that fires is a line in the activity log, in the words of the file: `scenario step 2 (request 2, upload): delay 495`.

A file that cannot be used loads nothing. The line adjacent to the button says why, in the sentences listed in [A file that is refused](mock-scenarios.md#a-file-that-is-refused). You cannot select or remove a scenario while the target runs.

## What Read information shows

When the loader runs **Read information**, the mock target always reports the same fixed sample: the
hardware "FMS LEFT", serial number `SN-0001`, and 2 parts. The parts are `ACM47-1234-5678` ("FMS 1
OPS") and `ACM47-8765-4321 A` ("FMS 1 DATA"). The target does not get the sample from the identity
settings or from the storage folder. The sample does not change when the target stores an upload. The
first part number is also the part number of the load that [the demonstration](demonstration.md)
makes. Because of this, you cannot use it to see that an upload occurred.

## The right-hand side

- **Operation** shows what the target does (Information, Upload, Download (media defined), Download
  (operator defined), *Waiting for a request* or *Not started*). For an operation that has progress,
  it also shows the percentage "of the target's list". The bar moves only while the target works on
  a request. The chip in the header says if the target serves. The footer says where the target
  listens.
- **Activity** lists each status file, each file read or written, each WAIT and each abort. Each
  entry has its time and a colour for its seriousness. **Clear** empties the list.
- **Stored files** lists the files that an upload left, with their sizes.

![The mock target after an upload](../images/mock-stored.png)

## Stopping

**Stop** ends the session immediately. While the target serves, **Stop** is the primary button. While the target is
stopped, **Start** is the primary button. If an operation runs when you press **Stop**, the loader notices that the
target went quiet and reports it (see [Troubleshooting](troubleshooting.md#the-target-does-not-answer)).

Next: [the loader](loader.md).
