# Limits and known issues

This page lists the limits of the programs and the known problems. The project reviewed it on 19 November 2026 against the version at the top of the page. If a limit comes from a standard, the page names the standard. [What has been checked](../status.md) says what the project tried and what it did not try. [Safety of use](safety-of-use.md) says what you must not rely on.

## Limits

| Thing | Limit | Where it comes from |
| --- | --- | --- |
| Members in a media set | 1 to 255 | ARINC 665-3 |
| File name in a media set | 255 characters | ARINC 665-3, section 2.2.2 |
| File name you ask a target for in a download | 254 characters | The loader |
| Folders deep inside a member | 4 (a deeper file is a finding) | ARINC 665-3 |
| Part number of a media set | 15 characters | ARINC 665-3 |
| Part number of a load or a batch | Exactly `MMMCC-SSSS-SSSS` | ARINC 665-3 |
| Loads per media set the generator makes | 1 (the loader reads sets with more) | The generator |
| File size in the generator | The size that fits in memory. The generator reads each file whole | The generator |
| Media set size in the loader | If you choose or re-check a set, the loader reads every file of it whole into memory. During an upload, the loader reads the files again from disk, in blocks, when the target asks | The loader |
| Files the loader keeps open at once | 8 | The loader |
| Targets one FIND lists | 64 | The loader |
| Files named in one media defined download | 256 | The loader |
| `THW_ID_POS` | 1 to 240 characters. No character is a control character, a slash or a backslash. For a download, every character must also be printable ASCII. No character can be a colon, an asterisk, a question mark, a quote, an angle bracket or a bar. The reason is that the download folder has the name of the `THW_ID_POS` | The loader |
| Mock target FIND answer | Hardware ID 15 characters, type name 8, position 8, literal name 20, manufacturer code 3 | ARINC 615A-3, Attachment 3 |
| Activity log lines | 100 to 1 000 000 (default 2000) | The loader |
| Licence files | At most 64 KiB each, and 64 files read from each of the two licence folders, in name order | The licence code ([where licence files go](licence.md#where-licence-files-go)) |
| Ports | 1 to 65535 | UDP |
| Time-out for a packet | 2 seconds, and one retry | ARINC 615A-3, Attachment 4 |
| Wait for a status file | 13 seconds | ARINC 615A-3, Attachment 4 |
| FIND listens for | 3 seconds | ARINC 615A-3, Attachment 3 |
| Jobs at a time | One. While the loader runs a FIND, an operation or the reading of a media set, it refuses another job | The loader |
| Batch files | The loader reads and counts them. It does not use them. An upload sends only the loads that you tick | The loader |

The project reviewed this page. It checked the numbers in the 8, 64, 240, 256, FIND-answer, time-out and port rows against the code (`libs/arinc615a/include/adl/arinc615a/`, `libs/arinc615a_runner/include/adl/arinc615a/`). [Where files go, and limits](files-and-limits.md) has more detail.

## What the programs cannot do

- They do not run on the equipment. There is no program for the target side. The mock target is not a target.
- FIND does not reach a target on the same computer. It does not cross routers. It cannot work on a network with no broadcast, such as AFDX. A firewall can block it. If FIND does not work, type the address ([Find a target](find-a-target.md)).
- They do not authenticate a target or encrypt anything. ARINC 615A over TFTP has neither.
- They use IPv4 and UDP only.

## Known problems

Each problem has a way to avoid it. The dates are the dates of the source, not the dates of a fix.

| Problem | How to avoid it | Source |
| --- | --- | --- |
| If the loader and the mock target run on one computer, FIND reports "0 targets answered". The reason is not known. | Type the target's address and `THW_ID_POS`. The [demonstration](demonstration.md) does this. | [Troubleshooting](troubleshooting.md#find-finds-nothing) and the 0.1.0 changelog (22 October 2026) |
| In a Debug build that you make from source on Windows, the system's folder chooser ("Choose folder...") does not work. The reason is that Debug builds run under AddressSanitizer. A release package does not have this problem. | Build a Release configuration, or use a package. | The 0.1.0 changelog (22 October 2026) |
| On Linux, the mock target's ports (59 and 1001) and the loader's default control port (59) are below 1024. The system does not give them to an ordinary program. | Set the loader's control port to 5900 in Preferences. Or give the program the capability. Or lower `net.ipv4.ip_unprivileged_port_start` ([Installing](installing.md#linux)). | The 0.1.0 changelog (22 October 2026) |
| No speaker read 7 of the 8 translations. They are machine drafts. The ARINC 665 findings, the platform's error codes, what a target itself sends and the mock target's protocol log lines stay in English. Chinese and Japanese use the system's fonts. A system without those fonts shows empty boxes. | Use English, or report the wording that is wrong ([Languages and colour](languages-and-colour.md)). | The 0.1.0 changelog (22 October 2026) |
| The loader reads a batch file and counts it. It does nothing more with it. | Tick the loads to send. | [Where files go, and limits](files-and-limits.md#limits) |
| A nightly CodeQL run for the C++ code did not build or did not complete on 14 November 2026. This is an analysis run. It is not a fault in a program. | You do not need one to use the programs. | The project's issue 77 on GitHub |

## Not checked

[What has been checked](../status.md) has the full list. These points matter most often:

- The project did not check the programs against real equipment, another vendor's loader or target, or another tool's media sets.
- If the standards are unclear, the choices are the project's own. The choices most likely to differ from a real device are in these places. In ARINC 665, it is the order of the files in the Load CRC. In the codec, they are the text length of a protocol file, the status codes, the checksum option's value and the FIND manufacturer code. In the engine, they are the time-outs for the `.LNO`, `.LCL` and `.LNL` files. The coverage pages have the lists ([ARINC 665-3](../arinc665-coverage.md#places-the-standard-is-unclear), [ARINC 615A codec](../arinc615a-codec.md#places-the-standard-is-unclear), [ARINC 615A-3](../arinc615a-coverage.md#places-the-standard-is-unclear)).
- The way a target's hardware ID and position become its `THW_ID_POS` follows the standard's examples. The project did not confirm it with a real target. You can edit the field.
- The project did not check which check value a real target asks for each file of an upload.
- The project did not check a media set of many gigabytes or a very slow or lossy network. It did not check a target that is busy with another loader.
- The project did not check FIND with more than one network adapter or across routers.
- Windows is the only system where anyone used the programs by hand. Continuous integration builds and tests the programs on Linux and macOS. Nobody used the windows on those systems.
- The project did not check where the programs keep the settings on Linux and macOS.
- The project did not check screen readers or display scales other than 100 percent ([Accessibility](../accessibility.md)).
