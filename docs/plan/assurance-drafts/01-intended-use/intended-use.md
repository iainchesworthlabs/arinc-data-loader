# Intended use and operational environment

Status: DRAFT. Drafted on 2026-12-17, from the repository at commit b79a57f. No person has reviewed it. It is not evidence until people have read, corrected and signed it.

| Field | Entry |
| --- | --- |
| Written by | |
| Reviewed by | |
| Date written | |
| Date reviewed | |
| Version of the tool this is for | |
| Commit this is for | |

Item 1 of the qualification kit. The plan for the kit is `docs/plan/assurance-data-pack.md`. This draft is for the owner to read and correct.

## 1. What this document is

This document says what each program and library of ARINC Data Loader is for, where it runs, what it takes in, what it gives out, and what is out of scope. A project that uses the tool can adopt this statement or narrow it. A project decides for itself whether the tool needs qualification and to what level. This document does not decide that ([plan](../../assurance-data-pack.md), sections 3 and 8).

How to read it:

- Statements marked IU-nn say what the tool is for. Each one names the page or file in the repository that supports it.
- A line that starts with `Open:` is a question for the owner. The repository does not answer it.
- The text says only what the repository shows. It does not say that the tool is certified, qualified, compliant or approved. It is none of these as far as the repository shows.

## 2. What the repository says today

The repository already has a statement of use. It is the page `docs/user-guide/safety-of-use.md`. It says the programs are for four things:

- to learn how an ARINC 615A loader and a target exchange messages, and what the layout of an ARINC 665 media set is;
- to make and check media sets on a bench, and to try them on the mock target;
- to try other loaders and tools on the sample media sets;
- to build your own tools on the libraries.

The same page tells the user not to rely on the programs for five things, unless the user's own programme has assessed them for that use:

- to find an error in software or data that will be loaded into equipment in service;
- to show that a load or a media set is correct;
- to make sure that software or data does not change between the file chosen and the file that the target receives;
- to load equipment in service;
- to show that a target behaves as ARINC 615A specifies.

The statements in section 4 are written to fit this page. They do not widen it.

Open: Is the intended use of the Enterprise edition the same as this page, or wider? A project that uses the tool in certification work will want a use that is wider than "on a bench". The owner has to decide how wide, and `docs/user-guide/safety-of-use.md` has to be changed with it. This draft does not make that choice.

## 3. Programs and libraries

The table lists what the free (Community) edition holds. The sources are `README.md`, `docs/architecture.md` and `docs/libraries.md`.

| Name | What it is | Source in the repository |
| --- | --- | --- |
| `adl_app` | The data loader, with a window (Qt) | `apps/app`, described in `docs/app.md` |
| `adl_load` | The data loader as a command with no window. It runs one operation on one target, or looks for targets. `adl_load serve` runs operations on several targets from one loader port | `apps/load`, `docs/load-command.md` |
| `adl_media_gen` | The media set generator, with a window (Qt) | `apps/media_gen`, `docs/media-gen.md` |
| `adl_make_set` | The generator as a command. It has three commands: `make`, `verify` and `inspect` | `apps/make_set`, `docs/user-guide/command-line.md` |
| `adl_write_payloads` | Writes the sample media sets of the libraries to a folder, and reads each back | `apps/write_payloads`, `docs/user-guide/command-line.md` |
| `adl_mock_target` | A mock ARINC 615A target, with a window (Qt) | `apps/mock_target`, `docs/mock-target.md` |
| `adl_mock` | The mock target as a command with no window | `apps/mock`, `docs/mock-target.md` |
| `adl_target` | An example target whose flash is a folder. It is not in the release packages | `apps/target`, `docs/target-command.md` |
| `adl_licence` | Shows the licence on a computer, imports or removes a licence file, and checks one | `apps/licence`, `docs/user-guide/command-line.md` |
| `adl::arinc665` | Library: loads, batch files, media sets, labels, part numbers, CRCs and check values (CRC-8, CRC-16, CRC-32, MD5, SHA-1). It writes, reads and checks them | `libs/arinc665`, `docs/arinc665-coverage.md` |
| `adl::arinc615a` | Library: the codec (TFTP packets, FIND packets, twelve protocol files) and the engine (state machines of the data loader). It holds no socket, thread, clock or file system | `libs/arinc615a`, `docs/arinc615a-codec.md`, `docs/arinc615a-engine.md` |
| `adl::arinc615a_runner` | Library: drives the engine over `adl::platform`, and has a file source and a file sink for a folder | `libs/arinc615a_runner`, `docs/arinc615a-engine.md` |
| `adl::arinc615a_target` | Library: the target's side of ARINC 615A. It answers FIND, serves the three operations and checks each load as it arrives | `libs/arinc615a_target`, `docs/arinc615a-target.md` |
| `adl::media_tree` | Library: writes the members of a media set to a folder tree (one folder per member) and reads one back | `libs/media_tree`, `docs/architecture.md` |
| `adl::loader_core` | Library: what the loader does without a window. It reads a media set from disk and checks it into a report. It makes and runs one operation. It writes the operation record | `libs/loader_core`, `docs/architecture.md` |
| `adl::platform` | Library: the interfaces for files, memory, threads, a clock, UDP sockets and message queues, and the implementation for each operating system | `libs/platform`, `docs/platform-abstraction.md` |

The development package holds `adl::arinc665`, `adl::arinc615a`, `adl::arinc615a_runner`, `adl::media_tree`, `adl::loader_core`, `adl::platform` and, from release 1.0.0-alpha.2, `adl::arinc615a_target` (`docs/libraries.md`). `adl::set_maker` (the generator without a window) is not in the package (`docs/architecture.md`).

Not covered by this draft:

- The Pro and Enterprise tools (`adl_rig`, `adl_records`, `adl_lab`, `adl_media`, `adl_conformance`, `adl_qualkit`, `adl_platform`). They are built in a private repository (`docs/status.md`, section "The paid tools"). This draft does not describe them.
- The example targets for Zephyr and FreeRTOS (`examples/zephyr`, `examples/freertos`) are mentioned only as users of `adl::arinc615a_target`.
- Open: Which of the paid tools belong in the intended use of the kit? The repository does not say, and the private repository was not used for this draft.

## 4. Intended use, by program and function

### The generator side (what writes a load)

- **IU-01.** `adl_media_gen` and `adl_make_set make` turn files that a person chooses into an ARINC 665 load and media set. The load has a header file, data files and support files. The set can have a batch file and more than one member. They write the set as a folder tree, one folder per member, which the loader opens. Then they read the set back and check it with the loader's own check before they report it done. Source: `docs/media-gen.md`; `docs/user-guide/command-line.md` (section `adl_make_set`).
- **IU-02.** `adl_make_set verify` checks a media set folder with the loader's check. `adl_make_set inspect` says what a media set holds. Neither writes anything. Source: `docs/user-guide/command-line.md`.
- **IU-03.** `adl::arinc665` builds a load (`build_load`) and a media set (`build_media_set`) from a description, and checks them (`verify_load`, `read_media_set`). A program that uses the library calls these functions itself. Source: `docs/libraries.md`; `libs/arinc665/include/adl/arinc665/load.hpp`; `libs/arinc665/include/adl/arinc665/media_set.hpp`.
- **IU-04.** `adl_write_payloads` writes sample media sets, including the ARINC 615 and Boeing 777 layouts of ARINC 665-3 Appendix F, so that a person can try other loaders on them. Source: `docs/user-guide/command-line.md`; `docs/user-guide/safety-of-use.md`.

### The loader side (what moves and checks a load)

- **IU-05.** Before an upload, `adl_app` and `adl_load` read the media set from disk and check it: the lengths, the CRCs and the check values. A set that does not read is refused with the reason. Where the set departs from what the standard recommends, the loader shows a finding as a warning and does not stop. Source: `docs/app.md` (the row "Check a media set"); `docs/load-command.md` (section "Reasons and exit codes").
- **IU-06.** Upload: the loader sends the loads that the operator chose to a target over ARINC 615A. The target reads the files from the media set on disk. The loader refuses a set whose files are no longer what it checked. Source: `docs/app.md`; `docs/load-command.md`.
- **IU-07.** Download, in both modes (media defined and operator defined): the loader fetches files from a target into a new folder `DNLD_DATA_<THW_ID_POS>_<number>`. It never overwrites a file. Source: `docs/app.md`; `docs/user-guide/files-and-limits.md`.
- **IU-08.** Information: the loader reads a target's status and its list of hardware and parts. FIND: the loader looks for targets on the network. Source: `docs/app.md`; `docs/arinc615a-coverage.md`.
- **IU-09.** Abort: the operator can stop an operation, and the loader reports whether the target confirmed that it stopped. Source: `docs/app.md`; `docs/arinc615a-coverage.md` (section 5.4.5.2).
- **IU-10.** Record: `adl_load` writes events as JSON lines and an operation record in a file, and ends with an exit code that says how the operation ended. Source: `docs/load-command.md`; `docs/file-reference.md`.

### The target side

- **IU-11.** `adl::arinc615a_target` is for a person who builds equipment that can be loaded. It checks each load against its header file and Load CRC as the bytes arrive. The equipment decides whether to install the load. The library does not check who sent a load. Source: `docs/arinc615a-target.md`.
- **IU-12.** `adl_mock_target` and `adl_mock` are mock targets for demonstrations and tests. They are not real targets. They can be made to misbehave on purpose, to see how the loader copes. Source: `docs/mock-target.md`.

### The platform layer

- **IU-13.** `adl::platform` is the only code that knows which operating system it runs on. The libraries and the programs use it for files, memory, threads, time and UDP. A fake implementation lets the engine run without a network. Source: `docs/platform-abstraction.md`; `docs/platform-isolation.md`.

### The licence command

- **IU-14.** `adl_licence` shows and manages the licence file on a computer. `docs/user-guide/command-line.md` says that no program needs a licence file to work. This command does not take part in the writing or loading of a load. Its function is out of the scope of tool use for loads.

Open: Should the kit's intended use be stated for each function in the same table (as above) or for each use case of a project? The plan asks for "a statement written as an intended use, per program and per function" (`docs/plan/assurance-data-pack.md`, section 4). This draft uses the first form.

## 5. Operational environment

### Operating systems and tools on which the code runs

The sources are `docs/status.md` (section "Operating systems and RTOS ports"), `docs/platforms.md`, `docs/building.md` and `docs/ci.md`.

| System | Status in the repository | What has run |
| --- | --- | --- |
| Windows x86-64 | Supported | CI builds and tests with MSVC (Release, and a build with AddressSanitizer). The project used the programs by hand on Windows |
| Linux x86-64 | Supported | CI builds and tests with GCC and Clang, including sanitizers. Nobody drove the windows by hand |
| macOS, Apple silicon, macOS 14.4 or later | Supported, not tried by hand | CI builds and tests with AppleClang (Release). Nobody ran it on a Mac by hand |
| FreeRTOS | Experimental | The platform tests and the 615A engine tests run on the kernel's POSIX simulator port. Nobody built it with an embedded toolchain. No board ran it |
| Zephyr | Experimental | The same tests run on `native_sim` and on QEMU (Cortex-A9). A smoke program runs on a Cortex-M3. No board ran it |
| QNX Neutrino | Port written | The Enterprise target example for QNX ran in an x86-64 virtual machine. Nothing ran on a board |
| VxWorks | Port written | The Enterprise target example builds. It has never run. This repository has no VxWorks code |
| INTEGRITY 5.0.8 and INTEGRITY-178B | Port written, unbuilt | Code exists. Nobody compiled it |

Build requirements (`docs/building.md`): CMake 4.0 or newer, a C++23 compiler (MSVC from Visual Studio 2022 17.x or Visual Studio 2026, GCC 14 or newer, or AppleClang 16 or newer), and Qt 6.12 for the windowed applications only.

Network (`docs/user-guide/limits.md`): IPv4 and UDP only. The programs do not authenticate a target and do not encrypt anything. FIND does not reach a target on the same computer, does not cross routers, and cannot work on a network with no broadcast such as AFDX.

Versions: the repository is at commit b79a57f, which is one commit after the tag `v1.0.0-alpha.2`. `README.md` calls the release a preliminary release. The CMake project version is 1.0.0 (`CMakeLists.txt`).

Open: Which versions does the kit cover? The plan says "for each supported version" (`docs/qualification-kit.md`). The repository does not say which versions are supported.

Open: Which systems and compilers are in the intended use of a kit? The repository shows what CI runs. It does not say which of these the Enterprise edition offers to a project.

### Where the programs have not been run

- Nothing has run against real equipment (`docs/status.md`, "In short").
- Nothing has run on a board.
- The Pro and Enterprise tools are in a private repository. The public tests do not run them.
- macOS has been tried by CI only.
- Only one other implementation of the two standards has been tried, in December 2026. Its run did not include WAIT, abort, refusal, lost datagrams or time-outs (`docs/status.md`, "Checked against another implementation").

## 6. Inputs

| Program or library | Input | Source |
| --- | --- | --- |
| Loader (`adl_app`, `adl_load`) | A media set folder: one folder `member_NNN` for each member, with the pathnames of ARINC 665-3 section 3.2.3.2.18 below it | `docs/arinc665-coverage.md` ("Not yet verified") |
| Loader | The operator's choices: the target's address and `THW_ID_POS`, the loads to send, the files to fetch, the download folder, the control port | `docs/app.md`; `docs/load-command.md` |
| Loader | Datagrams from a target: TFTP packets, FIND answers, protocol files | `docs/security.md` ("Where untrusted data comes in") |
| Generator (`adl_media_gen`) | Files chosen from disk (each is read whole into memory), part numbers, file names, check value types, hardware IDs | `docs/media-gen.md`; `docs/user-guide/limits.md` |
| `adl_make_set make` | A description file (JSON, format 1) and the files it names | `docs/file-reference.md` (section "The media set description") |
| `adl_make_set verify`, `inspect` | A media set folder | `docs/user-guide/command-line.md` |
| `adl::arinc665` | Bytes of the files of a media set, or a description of a load or set | `docs/libraries.md` |
| `adl::arinc615a_target` | Datagrams from a data loader | `docs/arinc615a-target.md` |
| Mock target | A configuration (identity, folders, ports, faults), and a `holds` folder of files that a download can fetch | `docs/mock-target.md` |
| All | Command-line options. The three windowed programs take `--smoke-test` only | `docs/user-guide/command-line.md` |

## 7. Outputs

| Program or library | Output | Source |
| --- | --- | --- |
| Generator, `adl_make_set make` | A media set folder, written beside its place and moved into place only after the read-back check passes. It never overwrites. The window adds `_2`, `_3` to a taken name. The command refuses a taken name | `docs/media-gen.md`; `docs/user-guide/command-line.md` |
| `adl_make_set` | One line for each set, or JSON events with exit codes 0 to 5 | `docs/user-guide/command-line.md` |
| `adl_write_payloads` | Sample media sets, one folder for each scenario | `docs/user-guide/command-line.md` |
| Loader, upload | The files of the load, sent to the target, byte for byte from the media set on disk | `docs/app.md`; `docs/security.md` ("What is protected") |
| Loader, download | Files in `DNLD_DATA_<THW_ID_POS>_<number>`, written under a temporary name ending `.part` and renamed when whole | `docs/user-guide/files-and-limits.md` |
| Loader | The activity log (in memory only), the receipt, and for `adl_load` the JSON lines and the operation record file | `docs/user-guide/files-and-limits.md`; `docs/load-command.md` |
| `adl_load` | An exit code: 0 completed; 1 refused, aborted, load failed, files missing, protocol error or aborted from this side; 2 usage; 3 media set unreadable or changed; 4 no answer; 5 local error | `docs/load-command.md` |
| Mock target | Files that an upload left, in `<storage folder>/<load part number>/<file name>`. A file that does not match its check value is stored all the same, with a warning | `docs/mock-target.md` |
| `adl::arinc615a_target` | The files of a load that arrived and checked, handed to the equipment's `install` | `docs/arinc615a-target.md` |

## 8. What is out of scope

The repository says these things are not done or not covered:

- Real equipment. No ARINC 615A operation ran against real equipment (`docs/status.md`, "What is not done").
- Authentication and encryption of a target or of a load. ARINC 615A over TFTP has neither. A check value in a load detects damage and does not detect tampering (`docs/security.md`, "What it does not defend against").
- IPv6. UDP over IPv4 only.
- Compression and encryption of the files of a load. The library never looks inside a file (`docs/arinc665-coverage.md`, row 2.2.4).
- The list of manufacturers' codes (ARINC 665-3 Attachment 1). The library checks a code for its form only (`docs/arinc665-coverage.md`, row 2.1.2).
- Electronic distribution of media (sections 1.6 and 3.2.4.3), and the printing of a label (3.3.2) (`docs/arinc665-coverage.md`).
- The content of the data and support files of a load. They are opaque bytes to the library (`docs/arinc665-coverage.md`, rows 2.2.3.2 and 2.2.3.3).
- A review of what a load does to the aircraft. The loader's check is what the code does, not a review of the content (`docs/user-guide/safety-of-use.md`).
- The use of a batch file by the loader. The loader reads a batch file and counts it. It does nothing more with it (`docs/user-guide/limits.md`).
- The download directory `DNLD_INFO_...` of ARINC 615A-3 5.4.4.3 (`docs/arinc615a-coverage.md`).
- Hardware sections of ARINC 615A-3 (sections 1 to 4 and Attachments 1 and 5) (`docs/arinc615a-coverage.md`).
- Media sets of many gigabytes, a very slow or lossy network, and a target busy with another loader (`docs/status.md`, "Conditions not tried").

Open: ARINC 615A Supplements 2 and 4 are named in `docs/status.md` as not exercised in the run against another implementation. Does the code implement them, or are they out of scope? The repository does not say.

## 9. What a project can adopt or narrow

This section lists the choices that a project makes. The repository has no answer to them. They are for the project that uses the tool, and for the owner when the kit is offered.

- Which of the functions IU-01 to IU-13 the project uses, and where in its process.
- Which edition, version and system the project uses. A project that narrows to one system narrows the evidence it needs.
- Whether the project relies on the loader's media set check, or on the generator's read-back, to show that a load is correct. The repository tells users not to, unless their programme has assessed the tool for it (`docs/user-guide/safety-of-use.md`).
- Whether the project relies on the loader to leave a load unchanged between the file chosen and the file that the target receives.

Open: Which of these should the kit offer as ready-made narrow statements? For example, "the generator is used only to write a load, and a second tool of the project checks it".

## 10. What has not been checked

This list comes from `docs/status.md` and `docs/user-guide/limits.md`.

- Nothing has run against real equipment or on a board.
- The tests are the project's own. The simulated target and the mock target were written from the same reading of the standards as the library. The tests show that the code does what that reading says. They cannot show that the reading is right.
- Where the standards are unclear, the choices are the project's own. The first to confirm against a real device are listed in `docs/status.md` ("Real equipment and other tools").
- No person independent of the author reviewed any part of the programs (`docs/user-guide/safety-of-use.md`).
- The windows were driven by hand on Windows only. Nobody drove them on Linux or macOS, at display scales other than 100 percent, or with screen readers beyond the controls' accessible names.
- The translations are machine drafts. No speaker read seven of the eight languages.
- The FreeRTOS and Zephyr ports are experimental. Only simulators ran them.
- The Pro and Enterprise tools are in a private repository.

Open: Does the owner want the sections of the list above that concern the windows and translations in the intended use of a kit, or are they out of scope for a project that uses only the commands?

## 11. Sources read for this draft

`README.md`; `docs/architecture.md`; `docs/libraries.md`; `docs/status.md`; `docs/testing.md`; `docs/security.md`; `docs/app.md`; `docs/media-gen.md`; `docs/mock-target.md`; `docs/load-command.md`; `docs/arinc615a-target.md`; `docs/arinc665-coverage.md`; `docs/arinc615a-coverage.md`; `docs/user-guide/limits.md`; `docs/user-guide/files-and-limits.md`; `docs/user-guide/safety-of-use.md`; `docs/user-guide/command-line.md`; `docs/plan/assurance-data-pack.md`; `docs/qualification-kit.md`; `docs/assurance.md`.
