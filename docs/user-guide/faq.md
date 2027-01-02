# Questions and answers

This page is for engineers and technicians who start to use these programs, and for programmers who evaluate the code. It answers the questions that the repository can answer. Each answer is a short paragraph with a link to the page that has more detail.

## What it is and what has been checked

### Has it been used with real equipment?

No. The programs work together. The project tested them against simulated and mock targets, and against [one other implementation](../status.md#checked-against-another-implementation) of the standards. The project did not check them against real equipment.

See [What has been checked](../status.md) and [Where files go, and limits](files-and-limits.md#what-has-not-been-checked).

### Is there a program that runs on the equipment being loaded?

The source code has one, as an example to start from. It has these parts:

- The library `adl::arinc615a_target`, which is the equipment side of ARINC 615A.
- The command `adl_target`, an example target that uses a folder as its flash.
- Examples of that target for Zephyr, FreeRTOS and [ESP32 boards](../esp32.md). CI loads them with `adl_load` in simulators.

The development package of release 1.0.0-alpha.2 and newer has the library. The command and the examples are in the source only. See [The ARINC 615A target](../arinc615a-target.md).

The programs in a release are for the operator's computer, the source side. `adl_mock_target` and `adl_mock` operate as a target in demonstrations and tests. They are not real targets. See [What these programs are, and are not](concepts.md#what-these-programs-are-and-are-not).

### Which standards does it follow, and are they needed to use it?

The code follows ARINC Report 665-3 (Loadable Software Standards) and ARINC Report 615A-3 (Software Data Loader Using Ethernet Interface). It cites them by section. For TFTP, the code also follows RFC 1350 with the options of RFCs 2347 to 2349.

The standards are not necessary to use the programs. The user's guide tells you about the words that you will see. You must have the standards to check the code's citations. The standards are not in the repository, because they are documents of the publisher, Aeronautical Radio, Inc., with the terms of the publisher. You cannot redistribute most such standards. `.gitignore` keeps the PDFs out of the repository.

Anyone who wants the standards puts their own copies in `docs/specs/`. See [Licensing](../licensing.md#the-standards), [Where the standards go](../specs/README.md) and [coverage of ARINC 665-3](../arinc665-coverage.md) and [of ARINC 615A-3](../arinc615a-coverage.md).

### What does the loader send on the network, and does anything go to the internet?

The user's guide says that the programs send data only to the target, and send the FIND broadcast on the local network. They have no telemetry, no update check and no account. A web page opens only when the operator clicks the licence or repository link in About. The network traffic is UDP over IPv4.

The code agrees. The programs name only the Qt modules Core, Gui, Qml, Quick and QuickControls2. No code of the programs uses a Qt network class. The Qt Qml module links Qt Network itself, and nothing here calls it. The only sockets are the UDP sockets of the platform layer. The only addresses that the windows' code opens are the two About links and local folders.

Tracy is a profiler, and its client opens a network listener. It is off by default and not in a release. See [Where files go, and limits](files-and-limits.md#where-files-go) and [Releasing](../releasing.md#what-is-not-shipped-and-why).

### What is a media set, and what is a load?

A load is one loadable item. It has a header file that describes it, its data files (the payload) and optional support files. A media set is the folder tree that holds one or more loads. It has one folder for each member and the list files that say what is on each member. See [What ARINC 615A and 665 are](concepts.md) and [The media set on disk](../file-reference.md#the-media-set-on-disk).

### What are the limits?

A media set has 1 to 255 members. The generator makes one load for each media set. It reads each file fully into memory. The loader reads sets with more than one load. If you select or re-check a set, the loader reads each file of the set fully into memory. The check must have memory for the full set.

During an upload, the loader reads the files from disk again, in blocks, when the target asks. The loader does one job at a time.

The standard fixes the time-outs. A TFTP packet has 2 seconds and one retry. The loader waits 13 seconds for a status file. FIND listens for 3 seconds. See [Where files go, and limits](files-and-limits.md#limits).

## Installing and running

### Which operating systems and packages are there?

The project builds the three programs for Windows, Linux and macOS with Qt 6.12. Windows is the platform that the project used by hand. Linux and macOS build and run their tests in CI. Nobody tried macOS by hand.

The release workflow builds these packages:

- An installer and a zip for Windows (x86-64).
- A `.deb`, an `.rpm` and a tar.gz for Linux (x86-64).
- A disk image for macOS (Apple silicon, macOS 14.4 or newer).

The installer, the `.deb` and the `.rpm` start with 1.0.0-rc.2. Each system also has a development package. There is no AppImage. The packages have no code signature that the operating system trusts, so Windows and macOS warn you the first time. You can also build the programs from source. See [Operating systems and RTOS ports](../status.md#operating-systems-and-rtos-ports), [Releasing](../releasing.md#what-a-release-contains) and [Installing](installing.md).

### How do I check a download?

Each release has `SHA512SUMS`, a PGP signature for each file, and a GitHub build-provenance attestation for each file that the sums list. Import the project's release key. Compare its fingerprint with the one in `SECURITY.md` and in [Verifying a release](../verifying-releases.md#the-release-key). The key is not on a keyserver. Then check the signatures, the SHA-512 sums and the attestation.

`tools/release/verify_release.sh` does all three checks. It must have `gpg`, `sha512sum` and `gh`. If a check fails, do not run the file. See [Verifying a release](../verifying-releases.md).

### Why do the loader and the mock target ask the firewall for access, and which ports do they use?

The programs use UDP. The first time a program listens on a network interface, the operating system can ask you if you accept it. The programs do not change a firewall setting. The mock target listens on UDP 1001 (FIND) and on port 59 (the loader's requests). For each transfer, it also listens on a port from 40000 up.

The loader listens on port 1001 during a FIND. It also listens on its own control port (59 unless you change it in Preferences). For each transfer, it listens on a port that the system picks. The loader window always sends its requests to port 59 of the target. The generator listens on nothing.

If the loader and the mock target run on one computer, tick "This computer only (127.0.0.1)" in the mock target. Use 127.0.0.1 as the target's address. Then nothing listens on the network, and Windows does not ask. On Linux, more privilege is necessary for ports below 1024. See [What the firewall asks](installing.md#what-the-firewall-asks) and [A port is in use, or not allowed](troubleshooting.md#a-port-is-in-use-or-not-allowed).

### How does the loader find a target, and what if FIND finds nothing?

FIND broadcasts one request on UDP port 1001. It listens for 3 seconds. It lists the targets that answer, 64 at most, with their identity.

Click a target to fill in its address and `THW_ID_POS`. If nothing answers, type the address and `THW_ID_POS` by hand. Then you can use a target that does not answer FIND. The target must listen on UDP port 59. The identifier must be the correct one for the target.

FIND does not find a target on the same computer. It does not cross routers. A firewall can block it. You cannot use it on AFDX, which has no broadcast. A computer with some network adapters can send the broadcast out of the incorrect adapter. See [Find a target](find-a-target.md) and [FIND finds nothing](troubleshooting.md#find-finds-nothing).

### Where do the programs put files?

The generator writes a media set in `<output folder>/<media set part number>/member_NNN`. It does not overwrite anything. A download goes in a new `DNLD_DATA_<THW_ID_POS>_<number>` folder in the download folder. The loader does not overwrite a file that is there.

The mock target keeps an upload in its storage folder. It serves downloads from `holds` in the storage folder. The loader does not write its log to a file. See [Files the programs read and write](../file-reference.md#folders-and-files-the-programs-create).

### Is there a command-line version of the loader?

Yes. `adl_load` runs one operation on one target with no window: Information, Upload or Download. It can also run FIND. With `serve`, it runs some operations at the same time. It writes lines of JSON for a script or a different program.

The release packages also hold `adl_make_set`, which makes and checks a media set, and `adl_mock`, a mock target with no window. See [Installing](installing.md#getting-the-programs) and [`adl_load`](command-line.md#adl_load).

## The libraries and the ports

### Can the libraries be used in another program?

Yes. Each release has a development package. It has the headers, static libraries and a CMake package called `adl`. In release 1.0.0-alpha.1, the CMake package holds `adl::arinc665`, `adl::arinc615a`, `adl::arinc615a_runner`, `adl::media_tree`, `adl::loader_core` and `adl::platform`. The package of release 1.0.0-alpha.2 and newer also has `adl::arinc615a_target`. The code is C++23.

The interfaces can change. `find_package(adl 1.0 ...)` accepts the same minor version only. The ARINC 615A codec and engine hold no socket, thread, clock or file system. A program can drive them with its own transport. See [How to use the libraries](../libraries.md) and [ARINC 615A engine](../arinc615a-engine.md#sans-io).

### What are the Zephyr and FreeRTOS ports?

They are ports of `adl::platform` (files, memory, threads, clock, UDP and queues) to those two operating systems. They are experimental. CI builds them. The platform conformance suite and the 615A engine tests run on simulators (FreeRTOS's POSIX simulator port, Zephyr's `native_sim`, and Zephyr on QEMU).

A project of its own builds each port. The top-level build and the development package do not build them. Each of the two systems also has an example target ([The ARINC 615A target](../arinc615a-target.md)).

QNX, the two Green Hills INTEGRITY ports and VxWorks are at an earlier stage. See [Operating systems and RTOS ports](../status.md#operating-systems-and-rtos-ports), [The FreeRTOS and Zephyr ports](../platform-abstraction.md#the-freertos-and-zephyr-ports) and [Building](../building.md#zephyr-and-freertos).

## Licence, languages and reports

### What is the licence?

The project is GPL-3.0-or-later (`LICENSE`, `vcpkg.json`). This includes the libraries. One part, the licence library (`libs/licence`), is also available under the BSD 2-Clause licence. The programs also contain these parts:

- Qt 6.12, linked dynamically under the LGPL 3. The GPL 3 covers one module that the deployment places.
- The Archivo and Noto Sans Hebrew typefaces, under the SIL Open Font License 1.1.
- Monocypher, under the BSD 2-Clause licence or CC0 1.0.
- On Windows, the runtime files that Qt's deployment tool places adjacent to Qt.

About, Licences and `NOTICES.txt` list each part with its terms. The project does not link Catch2 (a test framework) or vcpkg (a build tool) into anything that it distributes. The standards are not under this licence. The licensing page is an inventory. It is not legal advice. See [Licensing](../licensing.md) and the [LICENSE](../../LICENSE).

### Why are the translations marked as unreviewed?

The loader, the generator and the mock target offer 8 languages. Machines drafted the first versions of 7 of them, without a translator. No speaker of French, Spanish, German, Yiddish, Hebrew, Chinese or Japanese read them.

The tests check that each message has a translation of the right shape (placeholders, plural forms, markup). They do not check if the wording is good. Hebrew and Yiddish have no agreed avionics vocabulary, so a review of these two is the most important. A review is a pull request that edits the `.ts` file of the language. See [Languages and colour](languages-and-colour.md#language) and [Translations](../translations.md).

### Which edition do I have, and does a licence change what the programs do?

The edition chip at the right of the status bar says which edition this is: Community, Pro or Enterprise. A licence file
records the purchase of a paid edition. It switches nothing off in the programs that this guide describes. Each function
of these programs works with no licence. A paid edition adds support, data packs and paid tools. The paid tools are
separate programs, in a package of their own. See [Your licence and edition](licence.md) and [the
editions](../editions.md#the-editions).

### Where do I report a bug?

Open an issue on the project's GitHub repository with the bug report form. The form requests the version (from About), the platform, what occurred, the result that you must have, the steps that cause the problem, and logs. A report must have the log text and the dialog. The smallest load or header file that shows the problem helps most.

One person does all the work on the project, so there is no guaranteed response time. Feature requests have a form of their own. For more than a small change, open an issue before you open a pull request. See [Troubleshooting](troubleshooting.md), the [bug report form](../../.github/ISSUE_TEMPLATE/bug_report.yml) and [CONTRIBUTING.md](../../CONTRIBUTING.md).

### Where do I report a security problem?

Report it privately. Do not report it as a public issue. Open the repository's Security tab and select "Report a vulnerability". If you have no GitHub account, open an issue that says only that there is a security matter, with no details. The maintainer will give you a private channel. Do not attach a load, media set or capture taken from a real aircraft or a customer's equipment.

The policy counts these as security problems:

- Crashes and memory faults from crafted data.
- Crashes and memory faults from a message that someone sends to the loader's control port.
- A file name or path that causes the loader to read or write in a folder other than its own.
- Faults in the build and release files.

The programs do not authenticate a target or encrypt data, because ARINC 615A over TFTP does not have these functions. If that is the cause of a problem, the problem is a limit of the protocol. See [SECURITY.md](../../SECURITY.md).
