---
template: marketing.html
title: Privacy
title_tag: "Privacy: ARINC Data Loader"
description: What the ARINC Data Loader programs send on the network, what they keep on your computer, and what they do not collect.
layout: prose
---
# Privacy

## In one minute

The programs collect nothing. They have no account, no telemetry, no update check and no crash reporting. The data loader sends data to the target that you select. It also sends a FIND request on your local network or to the address that you typed. The programs keep some settings on your computer, and the files that you ask them to write where you ask. The programs' own code sends nothing to Iain Chesworth Labs or to anyone else.

These pages describe what the code does. The source is open. [How to check this](#how-to-check-this) says where to look.

## What the programs send

**The media set generator** does not use the network.

**The data loader** uses the network only when you press a button that uses it: Find, Read information, Upload or Download. The loader sends nothing when it starts.

- FIND is a request of 4 bytes on UDP port 1001. If you type no address, the request goes to the broadcast address 255.255.255.255, which is for the local network. If you type an address, the request goes to that address. The loader listens for answers for 3 seconds.
- Information, Upload and Download are TFTP over UDP, to the one target that you typed or selected, on port 59. The loader sends the target's identifier (`THW_ID_POS`) in file names, as you typed it. In an upload, the loader sends the files of the loads that you ticked, and the file names and part numbers of those loads. In a download, it sends the names of the files that you requested.
- The loader also answers the target on 2 ports. The first is a port of its own, which is 59 unless you change it in Preferences. The second is a port that the system selects for each transfer.
- The loader reads and sends no computer name, user name, operating system, network adapter address or program version. As with all network traffic, the target can see the address and ports that the loader sends from.

**The mock target** listens only after you press Start. It answers FIND and the loader's requests on UDP ports 1001 and 59 (you can change the two). It sends sample information and the 5 FIND fields that you set in its window. In a download, it sends the files in the `holds` folder of its storage folder, or a sample file if there are none. If you tick "This computer only (127.0.0.1)", it listens on no network.

**The command-line programs.** `adl_load` sends what the data loader sends. `adl_mock` and `adl_target` answer a data loader on the network, as the mock target does. They keep files in the folders that you name. `adl_make_set`, `adl_write_payloads` and `adl_licence` do not use the network.

**The programs do not encrypt or authenticate this.** ARINC 615A over TFTP has no encryption and no authentication. So anything on the path between the loader and the target can read or change the data that the loader and the target send. The loader does not decide that a target is what it says it is.

**Web pages.** A program opens a web page only when you click the licence link or the repository link in its About dialog. Then your browser makes the request. That request is between you and that site.

## What the programs keep on your computer

| What | Where | Until |
| --- | --- | --- |
| Settings. All 3 programs keep the position and size of the window and the language. The loader also keeps these items. It keeps if you passed the first-run screen and the folder of the last media set. It keeps the default and the last target address and identifier, the control port and the download folder. It keeps if FIND runs before an operation and if it checks a media set when you select it. It keeps the number of lines that the log keeps. | The system's per-user settings store. On Windows this is the registry key `HKEY_CURRENT_USER\Software\iainchesworthlabs\` and the program's name. On Linux and macOS the place is the one that Qt uses. The project did not check where that is. If the environment variable `ADL_SETTINGS_DIR` names a folder when a program starts, the programs keep their settings in an ini file in that folder. | You delete them. |
| Licence files, the clock file and a notice that you dismiss | The program copies a licence file that you import into your licence folder (`licences` below the system's per-user data folder, or below `ADL_SETTINGS_DIR`). The file holds the licensee's name, perhaps a contact and an email address, the licence number, the edition and the dates. The clock file, `licence-clock.json` adjacent to that folder, holds the latest time that the program saw. The program writes the clock file only when there is a licence file. A notice that you dismiss is a line in the program's settings. The loader's log and receipt stay in memory. `adl_load` writes an operation record when you request one. The log, the receipt and the operation record say which edition the program ran as and the number of the licence in force. They say nothing else of the licence. [Your licence and edition](user-guide/licence.md) says where. | You remove the licence in the Licence window or with `adl_licence remove`. You can also delete the files. The clock file and the settings stay until you delete them |
| Media sets the generator writes | The folder that you select. The generator writes into a temporary folder in it first. Then it renames that folder. | You delete them. |
| Files a download gets | A new folder, `DNLD_DATA_<THW_ID_POS>_<number>`, in the download folder. The default download folder is `ArincDownloads` in your Documents folder. The loader makes it at the first download. | You delete them. |
| What an upload puts in the mock target | The storage folder that you select. The mock target does not remember it between runs. | You delete it. |
| The activity log and the receipt | In the program's memory only. The program does not write them to a file. It loses them when it closes. The Copy button puts the log on the clipboard when you press it. | The program closes. |

The settings hold paths and the last target's address. They do not hold file contents, the log or a receipt. The programs' own code writes no cache and no temporary file, but not the generator's temporary folder. Qt and your operating system can keep files of their own, for example a list of recent files for a file dialog. These pages do not cover them.

## What the programs do not collect

The programs have no account, no telemetry or analytics, no crash reports, no check for updates and no advertising. They make no licence check through the network. A program reads a licence file on this computer, if there is one, and sends nothing. The only command-line option of the 3 programs with windows is `--smoke-test`, which draws a window one time and exits. `adl_licence` has no window and uses no network. It reads and writes licence files on this computer and nothing else ([the command line](user-guide/command-line.md#adl_licence)).

A profiling build that you make from source with `ADL_ENABLE_TRACY` switched on opens a listener on the network. This option is off by default. The project builds no release with it. Its licence notice is only in such a build. See [Profiling](profiling.md).

## This website

The company's own website serves these pages. The site sets no cookies and runs no analytics. The front pages load nothing from other sites. The pages of the guide and the pages for programmers ask GitHub for facts about the source repository, for example the number of stars. Your browser sends that request, so GitHub sees your network address. The company's own statement is on its <a href="/privacy/">privacy page</a>. The contact form on the [Support](support.md#talk-to-us) page is the one place where the website collects what you type. <a href="/privacy/#contact-form">The privacy page</a> says what the website keeps and for how long.

## How to check this

- The only sockets in the programs are the IPv4 UDP sockets of the platform layer (`libs/platform/`). No code of the programs uses a Qt network class. The windows use Qt's QML module. The module links Qt's network library itself, and nothing in this project calls it.
- Each program's settings keys are in `apps/app/core/src/settings.cpp` and `libs/ui/window_state.cpp`.
- [The ARINC 615A codec](arinc615a-codec.md) and [the file reference](file-reference.md) describe the messages. [The security page](security.md) says what untrusted data the programs read.

## Questions

Use [Support](support.md). Use GitHub issues for a problem or a question. Use the contact form for the paid editions.
