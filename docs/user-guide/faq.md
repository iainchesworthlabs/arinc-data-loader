# Questions and answers

This page is for engineers and technicians who start to use these programs, and for programmers who evaluate the code. It answers the questions that the repository can answer. Each answer is a short paragraph with a link to the page that has more detail.

## What it is and what has been checked

### Has it been used with real equipment?

No. The programs work together. The project tested them against simulated and mock targets. The project did not check them against real equipment or another vendor's tools.

The programs did not exchange the ARINC 615A dialogues with a real target or a third-party loader. No other tool read the media sets that the generator writes. See [What has been checked](../status.md) and [Where files go, and limits](files-and-limits.md#what-has-not-been-checked).

### Is there a program that runs on the equipment being loaded?

No. The loader, the generator, `adl_write_payloads` and `adl_licence` are for the operator's computer, the source side. `adl_mock_target` acts as a target in demonstrations and tests. It is not a real target.

The libraries build for a target's platform. No program answers a loader and writes status files on real equipment. See [What these programs are, and are not](concepts.md#what-these-programs-are-and-are-not) and [Building](../building.md#what-cmake-builds).

### Which standards does it follow, and are they needed to use it?

The code follows ARINC Report 665-3 (Loadable Software Standards) and ARINC Report 615A-3 (Software Data Loader Using Ethernet Interface). It cites them by section. For TFTP, the code also follows RFC 1350 with the options of RFCs 2347 to 2349.

You do not need the standards to use the programs. The user's guide explains the words that you will see. You need the standards to check the code's citations. The standards are not in the repository, because they are documents of the publisher, Aeronautical Radio, Inc., under the publisher's terms. You cannot redistribute most such standards. `.gitignore` excludes the PDFs.

Anyone who wants the standards puts their own copies in `docs/specs/`. See [Licensing](../licensing.md#the-standards), [Where the standards go](../specs/README.md) and [coverage of ARINC 665-3](../arinc665-coverage.md) and [of ARINC 615A-3](../arinc615a-coverage.md).

### What does the loader send on the network, and does anything go to the internet?

The user's guide says that the programs send nothing except to the target and the FIND broadcast on the local network. They have no telemetry, no update check and no account. A web page opens only when the operator clicks the licence or repository link in About. The network traffic is UDP over IPv4.

The code agrees. The programs name only the Qt modules Core, Gui, Qml, Quick and QuickControls2. No code of the programs uses a Qt network class. The Qt Qml module links Qt Network itself, and nothing here calls it. The only sockets are the UDP sockets of the platform layer. The only addresses that the windows' code opens are the two About links and local folders.

Tracy is a profiler whose client opens a network listener. It is off by default and never in a release. See [Where files go, and limits](files-and-limits.md#where-files-go) and [Releasing](../releasing.md#what-is-not-shipped-and-why).

### What is a media set, and what is a load?

A load is one loadable item. It has a header file that describes it, its data files (the payload) and optional support files. A media set is the folder tree that holds one or more loads. It has one folder for each member and the list files that say what is on each member. See [What ARINC 615A and 665 are](concepts.md) and [The media set on disk](../file-reference.md#the-media-set-on-disk).

### What are the limits?

A media set has 1 to 255 members. The generator makes one load for each media set. It reads each file whole into memory. The loader reads sets with more than one load. If you choose or re-check a set, the loader reads every file of the set whole into memory. The check needs memory for the whole set.

During an upload, the loader reads the files from disk again, in blocks, when the target asks. The loader does one job at a time.

The standard fixes the time-outs. A TFTP packet has 2 seconds and one retry. The loader waits 13 seconds for a status file. FIND listens for 3 seconds. See [Where files go, and limits](files-and-limits.md#limits).

## Installing and running

### Which operating systems and packages are there?

The project builds the three programs for Windows, Linux and macOS with Qt 6.12. Windows is the platform that the project used by hand. Linux and macOS build and run their tests in CI. Nobody tried macOS by hand.

The release workflow builds these packages:

- A zip for Windows (x86-64).
- A tar.gz for Linux (x86-64).
- A disk image for macOS (Apple silicon, macOS 14.4 or later).

Each of these also has a development package. There is no installer, `.deb` or AppImage. The packages have no code signature for the operating system, so Windows and macOS warn you the first time. You can also build the programs from source. See [Operating systems and RTOS ports](../status.md#operating-systems-and-rtos-ports), [Releasing](../releasing.md#what-a-release-contains) and [Installing](installing.md).

### How do I check a download?

Every release has `SHA512SUMS`, a PGP signature for every file, and a GitHub build-provenance attestation for every file that the sums list. Import the project's release key. Compare its fingerprint with the one in `SECURITY.md` and in [Verifying a release](../verifying-releases.md#the-release-key). The key is not on a keyserver. Then check the signatures, the SHA-512 sums and the attestation.

`tools/release/verify_release.sh` does all three checks. It needs `gpg`, `sha512sum` and `gh`. If a check fails, do not run the file. See [Verifying a release](../verifying-releases.md).

### Why do the loader and the mock target ask the firewall for access, and which ports do they use?

The programs use UDP. The first time a program listens on a network interface, the operating system can ask whether to allow it. The programs do not change a firewall setting. The mock target listens on UDP 1001 (FIND) and on port 59 (the loader's requests). For each transfer, it also listens on a port from 40000 up.

The loader listens on port 1001 during a FIND. It also listens on its own control port (59 unless you change it in Preferences). For each transfer, it listens on a port that the system picks. The loader always sends its requests to port 59 of the target. The generator listens on nothing.

If the loader and the mock target run on one computer, tick "This computer only (127.0.0.1)" in the mock target. Use 127.0.0.1 as the target's address. Then nothing listens on the network, and Windows does not ask. On Linux, ports below 1024 need extra privilege. See [What the firewall asks](installing.md#what-the-firewall-asks) and [A port is in use, or not allowed](troubleshooting.md#a-port-is-in-use-or-not-allowed).

### How does the loader find a target, and what if FIND finds nothing?

FIND broadcasts one request on UDP port 1001. It listens for 3 seconds. It lists every target that answers, with its identity.

Click a target to fill in its address and `THW_ID_POS`. If nothing answers, type the address and `THW_ID_POS` by hand. This reaches a target that does not answer FIND. The target must listen on UDP port 59. The identifier must be the one that the target expects.

FIND does not reach a target on the same computer. It does not cross routers. A firewall can block it. You cannot use it on AFDX, which has no broadcast. A computer with several network adapters can send the broadcast out of the wrong adapter. See [Find a target](find-a-target.md) and [FIND finds nothing](troubleshooting.md#find-finds-nothing).

### Where do the programs put files?

The generator writes a media set in `<output folder>/<media set part number>/member_NNN`. It does not overwrite anything. A download goes in a new `DNLD_DATA_<THW_ID_POS>_<number>` folder inside the download folder. The loader does not overwrite an existing file.

The mock target keeps an upload in its storage folder. It serves downloads from `holds` inside the storage folder. The loader does not write its log to a file. See [Files the programs read and write](../file-reference.md#folders-and-files-the-programs-create).

### Is there a command-line version of the loader?

The documents describe none. The loader, the generator and the mock target each open a window. `adl_write_payloads` is a command-line program that writes sample media sets, and `adl_licence` is one that shows and manages the licence. A program that needs the protocol without a window can use the libraries. See [Installing](installing.md#getting-the-programs), [`adl_write_payloads`](../file-reference.md#adl_write_payloads) and [Using the libraries](../libraries.md).

## The libraries and the ports

### Can the libraries be used in another program?

Yes. Each release has a development package. It has the headers, static libraries and a CMake package called `adl`. The CMake package holds `adl::arinc665`, `adl::arinc615a`, `adl::arinc615a_runner`, `adl::media_tree` and `adl::platform`. The code is C++23.

Before 1.0, the interfaces are not stable. `find_package(adl 0.1 ...)` accepts the same minor version only. The ARINC 615A codec and engine hold no socket, thread, clock or file system. A program can drive them with its own transport. See [Using the libraries](../libraries.md) and [ARINC 615A engine](../arinc615a-engine.md#sans-io).

### What are the Zephyr and FreeRTOS ports?

They are ports of `adl::platform` (files, memory, threads, clock, UDP and queues) to those two operating systems. They are experimental. CI builds them. The platform conformance suite and the 615A engine tests run on simulators (FreeRTOS's POSIX simulator port, Zephyr's `native_sim`, and Zephyr on QEMU). The ports did not run on a board, a real network link or flash.

A project of its own builds each port. The top-level build and the development package do not build them.

QNX, the two Green Hills INTEGRITY ports and VxWorks are at an earlier stage. They are unbuilt code, or only a design. See [Operating systems and RTOS ports](../status.md#operating-systems-and-rtos-ports), [The FreeRTOS and Zephyr ports](../platform-abstraction.md#the-freertos-and-zephyr-ports) and [Building](../building.md#zephyr-and-freertos).

## Licence, languages and reports

### What is the licence?

The project is GPL-3.0-or-later (`LICENSE`, `vcpkg.json`). The project states no separate licence for the libraries. The programs also carry these parts:

- Qt 6.12, linked dynamically under the LGPL 3. The GPL 3 covers one module that the deployment places.
- The Archivo and Noto Sans Hebrew typefaces, under the SIL Open Font License 1.1.
- On Windows, the runtime files that Qt's deployment tool places beside Qt.

About, Licences and `NOTICES.txt` list each part with its terms. The project does not link Catch2 (a test framework) or vcpkg (a build tool) into anything that it distributes. The standards are not under this licence. The licensing page is an inventory. It is not legal advice. See [Licensing](../licensing.md) and the [LICENSE](../../LICENSE).

### Why are the translations marked as unreviewed?

The loader, the generator and the mock target offer 8 languages. Machines drafted the first versions of 7 of them, without a translator. No speaker of French, Spanish, German, Yiddish, Hebrew, Chinese or Japanese read them.

The tests check that every message has a translation of the right shape (placeholders, plural forms, markup). They do not check if the wording is good. Hebrew and Yiddish have no established avionics vocabulary, so they need review most. A review is a pull request that edits the `.ts` file of the language. See [Languages and colour](languages-and-colour.md#language) and [Translations](../translations.md).

### Which edition do I have, and does a licence change what the programs do?

The edition chip at the right of the status bar says which edition this is: Community, Pro or Enterprise. A licence file
records that a paid edition was bought, and nothing in a program is switched off by one: every function works with no
licence. A paid edition adds support, supported versions and data packs, which are a service and documents. See
[Your licence and edition](licence.md).

### Where do I report a bug?

Open an issue on the project's GitHub repository with the bug report form. The form asks for the version (from About), the platform, what happened, what you expected, the steps to reproduce, and logs. A report needs the log text and the dialog. The smallest load or header file that shows the problem helps most.

The project is maintained by one person, so there is no guaranteed response time. Feature requests have a form of their own. For more than a small change, it is better to open an issue before you open a pull request. See [Troubleshooting](troubleshooting.md), the [bug report form](../../.github/ISSUE_TEMPLATE/bug_report.yml) and [CONTRIBUTING.md](../../CONTRIBUTING.md).

### Where do I report a security problem?

Report it privately. Do not report it as a public issue. Open the repository's Security tab and choose "Report a vulnerability". If you have no GitHub account, open an issue that says only that there is a security matter, with no details. The maintainer will arrange a private channel. Do not attach a load, media set or capture taken from a real aircraft or a customer's equipment.

The policy counts these as security problems:

- Crashes and memory faults from crafted data.
- Crashes and memory faults from a message that someone sends to the loader's control port.
- A file name or path that makes the loader read or write outside its folder.
- Flaws in the build and release files.

The programs do not authenticate a target or encrypt anything, because ARINC 615A over TFTP has neither. A report that depends on that is a limit of the protocol. See [SECURITY.md](../../SECURITY.md).
