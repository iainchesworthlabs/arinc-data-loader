# Changelog

*For people following what has shipped. The project overview is the
[README](README.md).*

All notable changes to this project are documented in this file, in the
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) format. This project
adheres to [Semantic Versioning](https://semver.org/).

## [Unreleased]

Changes that are waiting for the next release are kept as small files in
[`changelog.d`](changelog.d/README.md), one per change, and are assembled into this file
when a release is cut ([docs/releasing.md](docs/releasing.md)).

## [1.0.0] - 2027-01-02

This release adds installers for Windows and Linux, and four command-line programs: `adl_load`, `adl_mock`,
`adl_make_set` and `adl_licence`. They do from a script, a test rig or a CI job what the programs with windows do by
hand. It also adds a target side of ARINC 615A for your equipment, a way to make the loader and the mock target do
something wrong on purpose, the record of an operation, the licence and edition, and the Pro tools in the loader's
window. The development package gains the libraries `adl::arinc615a_target` and `adl::loader_core`.

The pre-releases are `v1.0.0-alpha.1`, `v1.0.0-alpha.2`, `v1.0.0-rc.1`, `v1.0.0-rc.2`, `v1.0.0-rc.3` and `v1.0.0-rc.4`. They do not mean that the programs were checked against real equipment. See *Known limitations*. The target library, the example targets and the fixes under *Fixed* are in alpha.2 and not in alpha.1. The loader's window for the Pro tools, and what it needs to check them, are in rc.1 and not in alpha.2. The installers, and the new failures and findings for a check value and for a changed file, are in rc.2 and not in rc.1. In rc.3, the window finds the Pro tools that a `.deb` or an `.rpm` installed, its Pro tools list is not cut off by the scroll bar, and the programs and the Windows installer have their icons. The ESP32 target, the reason of a target that did not store a file and the FreeRTOS port without a file system are in rc.4 and not in rc.3. The names of the release files, the details of the Windows setup program and Tracy 0.15.1 are in 1.0.0 and not in rc.4.

### Known limitations

- **Nothing has been checked against real equipment.** The protocol and the file formats are tested against simulated
  targets, the mock target and one independent open-source implementation of the two standards. See [What has been
  checked](docs/status.md).
- **The interfaces of the development package are not yet declared stable.** The version file of the package accepts the same
  minor version only: `find_package(adl 1.0)` finds 1.0.x and not 1.1. See [Using the libraries](docs/libraries.md).
- **The Windows packages are signed with the organisation's test certificate** (`-testsigned`), which Windows trusts
  only on a computer that has installed the test authority. There is no signature that Windows or macOS trusts. See
  [Verifying a release](docs/verifying-releases.md).
- **The Pro and Enterprise tools are not part of this release.** The pages about them say what is built and what was run.
  See [What has been checked](docs/status.md#the-paid-tools).

### Added

#### Installers

- **There are installers for Windows and Linux.** The Windows installer puts the programs in Program Files with Start
  menu entries, installs the Microsoft C++ runtime that they use, can add the command-line programs to the PATH, and
  upgrades and removes itself cleanly. It does not close a program that runs, so an upgrade cannot cut off a load.
  Linux has a `.deb` for Debian and Ubuntu and an `.rpm` for Fedora and Red Hat. The portable packages stay.
  [Installing](docs/user-guide/installing.md#installers).

#### Pro tools in the loader

- **Pro tools in the loader.** When the Pro tools are installed on the computer (in a `companions` folder beside the
  program or in your data folder) and their signature and files check out, the loader offers three things: keep the
  record of an operation in an archive, compare it with a baseline, and run a load plan. The loader makes the same
  operation record that `adl_load --record` writes, when an Information, Upload or Download operation ends. A new
  **Pro tools** list is reached from the Licence window; it names what was found and says why a Pro package that
  failed a check is not used. A button for a Pro tool is never switched off by a licence: a tool with no licence says
  so in its own words, and the loader offers the Licence window. Keeping the record of every operation is a setting
  that is off until you turn it on. A plan holds the loader's port while it runs, so the loader starts no operation
  then. Stop asks a tool to stop, and a second press ends it; closing the window while a tool runs asks first. Nothing
  is downloaded or sent, and a window with no Pro tools and no paid licence shows nothing new. The keys that sign Pro
  packages come from a signed list. [Pro tools](docs/user-guide/pro-tools.md).

- **The keys that sign Pro tools are in a list that can change.** The loader has two built-in keys, `root-a` and
  `root-b` (in reserve), that sign a list of signing keys. It finds the list in the Pro package or in your data folder
  (`companion-keys.json` and `companion-keys.sig`). A new signing key, or a key that is no longer to be trusted, is a
  new list, and the loader needs no new release for it. Only the withdrawal of a built-in key needs one. The loader
  uses the valid list with the highest number and ignores a list that is damaged, has no signature or is older than
  one it used before. The Pro tools list says which list is in use and why another was not used. The owner's tool
  `adl_licence_owner` writes, checks and signs a list, and signs a manifest. [Pro
  tools](docs/user-guide/pro-tools.md#the-keys-that-sign-pro-tools).

#### Command-line programs

- **`adl_load` runs one operation on one target with no window.** `adl_load find`, `information`, `upload` and `download`
  do what the loader's window does for one target. An upload reads and checks the media set first, and refuses one that
  cannot be read. A download writes the files into a folder of its own, and it can take all the files the target lists or
  the ones you name. Each step is written to standard output as a JSON line (`--json`) or as a plain line. `--record` writes
  the operation record as a file. The exit code says how the program ended (0 completed, 1 failed, 2 wrong usage, 3 the
  media set could not be read or changed, 4 the target did not answer, 5 a local error). `--target-port` reaches a
  simulated target that is not on port 59. The program is in the packages beside the other programs. Its text is English
  only. See [the command adl_load](docs/load-command.md).

- **`adl_load serve` runs operations on several targets from one loader port.** Every `adl_load` listens on port 59, so two
  of them on one computer cannot both have it. `adl_load serve` is one process that holds the port once. It reads
  requests on standard input, one line each, with the fields separated by a tab (`run`, `cancel` and `stop`). It starts each
  `run` as an `information`, `upload` or `download` operation, and writes the events of each operation as JSON lines that carry
  its `id`. One address has one operation at a time. Up to 64 operations run at once (`--max-operations`, 8 by default).
  A request that cannot be started gets a `request_refused` event. It has no plan, retries, schedule or report: the
  program that drives it keeps those. See [the command adl_load](docs/load-command.md#serve-one-loader-several-targets).

- **`adl_load --scenario` makes the loader do something wrong on purpose.** A scenario file is a list of steps. Each step has
  a moment (the nth request of the target, the nth status file it writes, or a time since the operation began), the
  datagrams of the loader it applies to, and an action. An action can drop a datagram, send it several times, delay it,
  hold it back until after the next one, change one byte or the check value, make it longer or shorter, replace it with
  an ERROR, a WAIT or an ABORT, go silent for a while, or abort. A seed fixes every chance, so the same file gives the
  same faults at the same moments. The program writes a `scenario_step` event for each step that acts. A file that cannot
  be read ends the program with exit code 5 and one sentence that names the step. The commands say what the loader did and
  how the operation ended. They never say that a target is right or wrong. See
  [The loader's scenario file](docs/file-reference.md#loader-scenario-file) and
  [the command adl_load](docs/load-command.md#--scenario-faults-on-purpose).

- **`adl_mock` runs the mock target with no window.** It is for test rigs and CI jobs. The target's identity, folders, ports
  and faults are options. It writes one line for each event (it started, an operation began, an upload arrived, an
  operation ended, it stopped), or one JSON object with `--json`. It can stop after a number of operations or seconds.
  It has two faults that the window has no control for: a refusal with status 0x1002, and an initialization file of
  invalid structure. It is a mock, not a real target. See
  [Command line and exit codes](docs/user-guide/command-line.md#adl_mock) and [the mock target](docs/mock-target.md#the-command).

- **`adl_mock --scenario` makes the mock target misbehave from a file.** A step has a trigger (the nth request, the nth
  status file, or a time since the operation began) and an action (WAIT, a refusal with 0x1000 or 0x1002, an invalid
  initialization file, a lost status file, an abort, silence, a corrupted file, a wrong check value option, or a delay).
  A seed fixes every chance, so a run with faults can be repeated. The program writes a `scenario_step` event for each step
  that fires, and `stopped` lists the steps that never did. A file that cannot be used ends the program with exit code 5.
  The mock target's window takes the same file with a new **Scenario file...** button. See
  [Scenarios for the mock target](docs/user-guide/mock-scenarios.md).

- **A scenario for the mock target can lose, repeat, delay or reorder the datagrams it sends.** Four actions act on single
  datagrams: `delay` (which now holds back the datagrams that a step names, not only the next one), `drop_datagram`,
  `duplicate_datagram` and `reorder_datagram`. A step can say which datagrams it is for (`on`: the kind, the file, the
  block) and how many (`count`). A chance (`per_mille`) is drawn for each datagram from the seed. `adl_mock` writes a
  `scenario_datagram` event for each datagram that a step met. `started` lists the actions this version knows
  (`scenario_features`), and `adl_mock --scenario-actions` prints them.

- **`adl_make_set` makes a media set from a description file.** `adl_make_set make` reads a JSON file that names the files,
  the part numbers, the number of members, the check value types, a batch and one or more loads. It makes the media set by
  the same rules as the generator's window, reads it back, checks it with the loader's own check, and only then puts it in
  place. The same description and files give the same bytes on every run. `adl_make_set verify` checks a media set
  folder. `adl_make_set inspect --json` writes what a media set holds as one JSON document. The generator's window and the
  command use the same code. See [Command line and exit codes](docs/user-guide/command-line.md#adl_make_set) and
  [the description file](docs/file-reference.md#the-media-set-description).

- **`adl_licence` shows and manages the licence on a computer.** `adl_licence show` prints the edition, the licence in force
  and every licence file the programs find. `adl_licence import <file>` copies a licence file, or a signed list of
  withdrawn licences, into your licence folder. `adl_licence remove <name>` takes one out. `adl_licence verify <file>` says
  what a program would make of a file and keeps nothing. It reads and writes the same files in the same folders as the
  programs with windows (`ADL_SETTINGS_DIR` moves them). It uses no network. It is in the packages beside
  `adl_write_payloads`. See [the command line](docs/user-guide/command-line.md#adl_licence).

#### Licences and editions

- **The programs show which edition they are, and read a licence file.** An edition chip in the status bar of the loader,
  the generator and the mock target says Community, Pro or Enterprise. It opens a Licence window. The window shows whose
  licence it is, for how long, what it includes and why a line is not available. You can import or remove a licence file
  (`.adllic`) there. A notice under the header says when a licence ends soon, is in its grace period or has ended. About has
  an Edition line. A Support window copies the licence number, the address of the project's issue list and the details of
  the copy to the clipboard. A licence switches nothing off in a program and nothing is sent anywhere. With no licence the
  programs are the Community edition. See [Your licence and edition](docs/user-guide/licence.md).

- **The programs accept licences made for ARINC Data Loader.** Each program carries four public keys of ARINC Data Loader:
  two that sign licences and two that sign lists of withdrawn licences. The Licence window and `adl_licence` take a file
  made with one of them. A file made with any other key is refused as made for a newer version. See
  [Your licence and edition](docs/user-guide/licence.md#a-licence-the-program-cannot-check).

- **The loader's log and receipt, and the records of `adl_load`, say which edition the program ran as.** The loader writes
  one line at the start of each transfer, `Edition: Community` or `Edition: Pro, licence ADL-2026-000123`, and repeats it
  under the last line of its receipt. `adl_load` writes the edition, the state of the licence and the licence number in
  the `licence` key of its operation record. The `format` of the record stays 1, and the events of `adl_load` do not change.
  The licence is read when the operation starts, and nothing is written back. A licence that cannot be read is the
  Community edition. See [The licence in a record](docs/file-reference.md#the-licence-in-a-record).

- **The programs accept licences that the ARINC Data Loader shop signs.** Each program now carries two more public
  keys, `adl-shop-2026-a` and its standby `adl-shop-2026-b`. They sign licences only, and not lists of withdrawn
  licences. The shop is not open yet. [Your licence and
  edition](docs/user-guide/licence.md#a-licence-the-program-cannot-check).

#### The target side

- **An ARINC 615A target.** A new library, `adl::arinc615a_target`, is the equipment's side of ARINC 615A: it answers
  FIND, serves the Information, Upload and Download operations, and checks each load against its header file and Load
  CRC as it arrives. The command `adl_target`, built from source, is a target whose flash is a folder, and
  `examples/zephyr` is the same target on Zephyr. See [the ARINC 615A target](docs/arinc615a-target.md).

- **An example ARINC 615A target for FreeRTOS** (`examples/freertos`), with lwIP and littlefs. It runs on the kernel's
  POSIX simulator, where a data loader can find it, load it and download from it across a virtual network interface.

- **An ESP32 board as a target (experimental).** A new ESP-IDF component, `esp-idf/adl`, lets an ESP32-S3
  or ESP32-P4 board receive its firmware from a data loader. It checks the hardware ID, the chip and the
  project of an image before it erases the installed one, and a power cut in a load leaves the loader in
  charge. `examples/esp-idf` is an example that CI loads in Espressif's emulator. A
  project that uses the component has loaded one ESP32-S3 board, through a USB network.
  See [an ESP32 board as a target](docs/esp32.md).

#### Libraries and building

- **The development package has a new library, `adl::loader_core`.** It holds what the loader does besides showing a window,
  with no Qt: reading and checking a media set on disk, the index that an upload reads its files through, the folder a
  download is written into, a target's address, and running one operation against a target. The loader's window uses
  it, and nothing in the window changes. See [Using the libraries](docs/libraries.md).

- **`adl::loader_core` can record an operation and write the record as a file.** The record holds the target, the
  times, how the operation ended, the loads, the configuration that an Information operation read, the files that a
  download received and the log. A recorder fills it from what the engine reports. A writer turns it into one JSON
  file with a fixed layout. `adl_load --record` uses it. The loader's window uses it when it gives a record to the Pro
  tools. See [the operation record](docs/file-reference.md#the-operation-record).

- **A platform can be built from a directory outside the repository.** Configure with
  `-DADL_TARGET_PLATFORM=<name> -DADL_PLATFORM_DIR=<directory>`. The build takes the platform's `platform.cmake` and its
  sources from that directory. A port to another operating system can then be kept in a repository of its own, and be
  tried without a fork. Without `ADL_PLATFORM_DIR` nothing is different. See
  [Building](docs/building.md#a-platform-from-another-directory) and
  [Platform abstraction](docs/platform-abstraction.md#a-platform-kept-outside-the-repository).

- **A new interface in `adl::platform` starts a program and asks it to stop.** This adds public headers
  (`adl/platform/process.hpp` and `adl/platform/unsupported_processes.hpp`), and `Host` gains a `processes()`, so a
  program that builds its own `Host` or its own platform must add it (an `UnsupportedProcesses` will do on a system
  that has no programs to start). `Processes::start` runs a program from an absolute path, with its arguments passed
  whole as UTF-8, the caller's own environment, no input and its two output streams on pipes that are read with a
  time-out. The program is in a process group of its own, so that `request_stop()` (SIGTERM, or Ctrl-Break on Windows)
  and `kill()` reach it and what it started. Destroying the `Process` ends a program that still runs. Windows, Linux
  and macOS have it, and QNX has it unbuilt. INTEGRITY, FreeRTOS and Zephyr say `unsupported`. The tests are part of
  what a port has to pass, and a port with no programs to start need not run them. See [platform
  abstraction](docs/platform-abstraction.md#area-5-processes-processhpp).

- **A library inside the loader, `adl::companion`, finds, checks and starts the Pro tools.** It is in the source and
  not in the development package. A companion is a folder of the Pro programs with a manifest, `companion.json`, that
  lists every file with its size and SHA-512, and `companion.sig`, which signs the manifest. The library looks in a
  `companions` folder beside the program and in the user's data folder. It checks the folder against the manifest at
  every start, and says in one word why a companion is refused: `signature_missing`, `signature_invalid`,
  `key_withdrawn`, `needs_newer_window`, `manifest_invalid`, `wrong_system` or `files_differ`. It starts a tool with a
  fixed list of arguments in a working folder of its own, reads its `--json` lines and its exit code, and asks it to
  stop when told to. The loader's window uses it. The design is in `docs/plan/companion-seam.md`.

- **The FreeRTOS port builds without a file system.** `ADL_FREERTOS_FILES=none` leaves littlefs out for a
  product that keeps no files. See [building](docs/building.md#freertos).

### Changed

- **The pages for Pro and Enterprise say what is built.** The Pro tools, the conformance kit, the qualification kit
  generator and the platform pack are built and tested in CI on Windows and Linux. They were run against the free
  `adl_load` and `adl_mock` only, not against real equipment. None is delivered yet. The new
  [conformance kit](docs/conformance-kit.md) page says what that kit does. The [pricing](docs/pricing.md),
  [licensing](docs/editions.md), [qualification kit](docs/qualification-kit.md), [downloads](docs/downloads.md) and
  [support](docs/support.md) pages say what each includes, how a licence is given and how a package is checked.
  [What has been checked](docs/status.md#the-paid-tools) says what was run.

- **The README in each package names the edition.** It says that the package is the Community edition, with the same
  name as the windows and `adl_licence` use ([Your licence and edition](docs/user-guide/licence.md)).

- **A target can say why it did not store a file.** `IoFailure` has a new `reason`, and the data loader's
  operator sees it in place of "could not store a file of the load". A store that gives no reason works as
  before. See [the ARINC 615A target](docs/arinc615a-target.md).

- **The name of each file of a release says what it is.** The Windows installer has `-setup` in its name. The lists of what
  Qt contains start with `arinc-data-loader` and the version. See [Installing](docs/user-guide/installing.md).

### Fixed

- **A download whose files fail their check value no longer ends as a success.** When every file of a download arrives
  and the check value of at least one does not match the one the target sent, `adl_load download` now ends with the
  reason `checksum_mismatch` and exit code 1 (it ended with `completed` and 0), and names the files in the `detail` of
  the `finished` event. The window shows the download as failed, with "completed, 1 file with a wrong checksum", and
  names the files. The loader still keeps the files and does not fail the transfer, as the standard has it. See [the
  reasons and exit codes](docs/load-command.md#reasons-and-exit-codes) and [Download](docs/user-guide/download.md).

- **An upload now fails when a file of the media set changes while the target reads it.** The loader compared each
  file with the check when the target opened it, and not again. It now compares the file once more when the transfer
  of that file ends. If the file differs, the upload ends with the reason `media_set_changed` and exit code 3 (it
  ended with `completed` and 0), and names the file. The loader cannot take back the bytes that it already sent. See
  [the reasons and exit codes](docs/load-command.md#reasons-and-exit-codes) and [Upload](docs/user-guide/upload.md).

- **A check value that the loader cannot calculate is now reported.** Before, a check value of a type that the loader
  does not know was skipped without a word, so a set or a download could look checked when part of it was not. The
  media set check now gives a finding for such a check value in a header file or in FILES.LUM, with the type's number.
  A download in which the target names an algorithm that the loader does not know now has the log line "checksum
  algorithm not supported", with the algorithm's number. Neither stops the upload or the download. See [Findings of
  the media set check](docs/user-guide/findings.md) and [The log, the receipt and
  failures](docs/user-guide/log-and-receipt.md).

- **A download of more than a few files could end with files missing.** Each file that had arrived kept one of the
  data loader's six transfers busy for two seconds, so a target that sends small files one after another was refused.
  A finished transfer now gives way to the next file.

- **A media defined download of more than one file did not work with other equipment.** The list of files the loader
  sends (`.LNR`) had its user defined data after every file name instead of once after the last, so a target that
  follows ARINC 615A-3 Table 6.4.6-1 refused it. In the library, `user_defined_data` moves from `FileRequest` to
  `DownloadRequest`.

- **A download could finish without a file.** When a file from the target reached the loader before the target's
  acknowledgement of the loader's file list, the loader refused the file, and if the acknowledgement was lost the
  download ended without it. The loader now takes the file.

- **One lost acknowledgement could end an operation.** After receiving a file, the loader stayed exactly as long as
  the target waits before sending the last block again, so the repeat could arrive just after it had gone. It now
  stays half a second longer.

- **A media set of two or more members from another tool could be refused.** Some tools write a `FILES.LUM` on each
  member that lists only that member's own `LOADS.LUM` and `BATCHES.LUM`. Such a set is now read and checked, with a
  finding under clause 3.2.3.2.

- **The mock target read only the first load of an upload of two or more.** It then reported the whole upload
  complete. It now reads every load in the list.

- **The mock target asked for a file with the wrong check value.** In the `checksum` option of an upload it sent the
  check value of the load header's entry, which can be of any type, in place of the 16-bit CRC. Another loader could
  refuse the request.

- **The `two-member` sample media set had a batch that named a load the set does not have.** Another tool could refuse
  the set. The batch now names only loads that are on it.

- **The QNX platform layer defines `_QNX_SOURCE`.** The build asks for standard C++ without extensions, and the POSIX
  declarations that the layer needs are an extension ([docs/building.md](docs/building.md)).

- **A media set folder with a file named outside the Windows code page is refused, not a crash.** On Windows, a file or
  folder inside a member folder could have a character that the system's code page has no letter for (Japanese on a Western
  system, for one). The code that reads a media set folder then threw an error that nothing caught, and the program ended.
  The folder is now refused, as it is for any other name that a media set cannot hold (a colon, a trailing dot), and the
  message names the file. See [Files the programs read and write](docs/file-reference.md).

- **The programs have their icons.** On Windows and macOS each program, its window, its shortcut and the Windows
  installer now show the icon of ARINC Data Loader, and not the default one of the system. On Windows the properties
  of each program also give its description and its version. Every page of the installer shows the icon and the name of
  ARINC Data Loader, where some had the picture and the name of NSIS. [Installing](docs/user-guide/installing.md).

- **`adl_write_payloads` writes into a folder with any characters in its name on Windows.** A name with a character outside
  the system's code page reached the program with question marks in it, so the program failed or wrote into a folder with
  another name. It now reads its arguments as Unicode and prints the folder it wrote to as UTF-8. Linux and macOS were
  not affected. See [the rule for command-line programs](docs/architecture.md#command-line-programs).

- **The mock target no longer crashes when a port that one of its transfers needs is in use.** It writes some of its
  datagrams from ports of its own. When one of them could not be opened (another program had it, or a second mock target
  on the same address), the program crashed the next time it waited for the network, and the window disappeared. The datagram
  is now lost, as UDP allows, and the mock target goes on. The loader's operation may then time out. See
  [the mock target](docs/mock-target.md).

- **The mock target's answer to FIND holds its own copy of the identity.** The answer was built from text that the window had
  already let go of (the hardware ID, type, position, name and manufacturer code). The answer could carry the wrong text.
  See [the mock target](docs/mock-target.md).

- **The mock target ends an operation whose loader has gone away, and one that the loader aborted with a code of its own.**
  Before, `adl_mock` and the mock target's window wrote status files for ever to a loader that had closed or stopped
  answering. After an ABORT with a code that is none of the three codes of the standard, they answered nothing, and
  served no later request until the program was started again. Now a status file that cannot be delivered (after the two
  seconds and the retry of the standard, eight seconds in all) ends the operation with status 0x1003 (aborted by the
  target) in `operation_ended`. An ABORT with another code is answered with 0x1004 and ends the operation. The page also says
  what the target does when the acknowledgement of the last block of an initialization file is lost: it sends the block
  again after two seconds. See [the mock target](docs/mock-target.md).

- **The Windows setup program and its uninstaller say what they are.** Their details in Windows now have the product, the
  version and the company. An antivirus program can take a program without these details for a harmful one.

## [0.1.2] - 2026-11-19

A maintenance release. The programs and the libraries are unchanged, and so is how they load and read data. The
documentation moves to the company site. CI gained fuzzing of pull requests and more CodeQL and Scorecard runs, and
its tools were updated; none of that changes what is in a package.

### Changed

- **The documentation is at <https://iainchesworthlabs.com/adl/>.** It is published from the main branch with each release, as part of the company site, with the user's guide and the pages for programmers each in a section of their own. The addresses of the first site, on GitHub Pages, forward to the new ones. See [docs/ci.md](docs/ci.md#documentation-site).

- **The guide's entry points are rewritten,** with new reference pages: every message and exit code the programs have ([Messages and errors](docs/user-guide/messages.md)), the findings of the media set check ([Findings](docs/user-guide/findings.md)) and the files the programs read and write. A check in CI holds the messages page to the code.

- **The site describes the product:** the library and the three tools, the platforms they run on, how they are verified, and the editions. Its Support page has a form that sends a question to the maintainer privately; nothing typed into it is published.

## [0.1.1] - 2026-10-24

A maintenance release. How the programs load and read data is unchanged. The Simplified Chinese
translation is now named `zh_CN`, and the release files are signed and summed differently (see below).
The source tree moved to `libs/` and `apps/`, CI and the repository settings follow the organisation's
standard, and the parsers are fuzzed and benchmarked; none of that changes what is in a package.

### Changed

- **Simplified Chinese is now `zh_CN`.** It is the name of its catalogue and of the choice kept in the settings, and the language box calls it 简体中文. A choice of Chinese saved by release 0.1.0 (`zh`) still selects it. A computer set to Traditional Chinese now starts the programs in English, as it does for any language without a catalogue, and no longer in Simplified Chinese. See [Translations](docs/translations.md).

- **Releases are signed with the organisation's release key and list SHA-512 sums.** From 0.1.1 a release carries `SHA512SUMS` in place of `SHA256SUMS`, and every file is signed with the key whose fingerprint is `FD13 CB8C AC83 1664 8CD9  74D0 8149 254C 4189 4DBE` (release 0.1.0 used another key). The Windows package is named `-unsigned` or `-testsigned` for how its programs are signed. See [Verifying a release](docs/verifying-releases.md).

## [0.1.0] - 2026-10-22

The first preliminary release. It rebuilds an earlier Visual Studio project (a Win32 static library
for ARINC 665, an empty one for ARINC 615A, and a C++/CLI unit test project) as a C++23 CMake
project: an ARINC 665 library, an ARINC 615A library, a Qt 6.12 data loader, a media set generator
and a mock target, for Windows, Linux and macOS. It has not been run against a real target. The earlier project's files are not in this repository. The
packages are not signed with a certificate that Windows or macOS trusts (the macOS apps carry an ad hoc
signature, which Apple silicon needs to run them), so expect a SmartScreen or Gatekeeper warning the
first time; see [Verifying a release](docs/verifying-releases.md) for the checks that are available.

### Known limitations

- **Nothing has been checked against a real target, a real loader or another tool's media
  sets.** The protocol and the file formats are tested against simulated targets, the mock target, and scripts
  the project wrote separately from the same reading of the standard (they cannot show a misreading
  that both share). See [What has been checked](docs/status.md) and
  [the user's guide](docs/user-guide/files-and-limits.md#what-has-not-been-checked).
- The programs have been run by hand on Windows only (one machine, driven by a script through the
  demonstration). Linux and macOS are built and tested in CI, the Linux tests were also run in a
  container, and the packages are started without a display by the release workflow. Nobody has driven
  the windows on Linux or macOS.
- The three programs are available in eight languages (English, French, Spanish, German, Yiddish,
  Hebrew, Simplified Chinese and Japanese). The seven translations are machine-drafted first
  versions that no speaker has read. The ARINC 665 findings, platform error codes, what a target itself sends and the mock target's
  protocol log lines stay in English. Chinese and Japanese use the system's fonts, so a system without
  a font for them shows empty boxes. To report wording that is wrong, open an issue or a pull request
  on the language's `.ts` file ([Translations](docs/translations.md)).
- The Zephyr and FreeRTOS ports are experimental. The platform and engine tests pass on simulators
  and under QEMU, nothing has run on a board, and neither is in any package
  ([what was and was not verified](docs/platform-abstraction.md#the-freertos-and-zephyr-ports)).
- On Windows the Debug presets run under AddressSanitizer, which stops the system file dialogs
  ("Choose...") from working. Use a Release build, or the package, to use the programs.
- FIND does not find the mock target from the loader on the same machine (the demonstration types the
  address), and FIND on a real network, with several network adapters or across routers has not been
  tried. On Linux, ports 59 and 1001 are below 1024: the mock target, and the loader with its default
  control port, need `setcap` or a changed `net.ipv4.ip_unprivileged_port_start`
  ([Installing](docs/user-guide/installing.md#linux)). The Windows firewall script has been run; the
  AppArmor profiles were never enforced on a system with AppArmor, and the macOS helper was never tried
  on a Mac.
- The packages are for Windows x86-64, Linux x86-64 (built and tested on Ubuntu 26.04) and macOS on
  Apple silicon (macOS 14.4 or later). There is no installer.
- The media set folder layout (`member_001`, ...) is this project's own and no other tool has read it.
  The loader reads and counts batch files but does not use them, the generator makes one load per media
  set, and choosing a media set reads all of it into memory.

### Added

**The programs** ([user's guide](docs/user-guide/index.md))

- **The data loader, `adl_app`** ([docs/app.md](docs/app.md)): a Qt 6.12 (Qt Quick) window. It reads and
  checks a media set folder (its part number, its loads, and any departure from the standard), finds
  targets with FIND or takes an address you type, and runs Information, Upload and Download. In an
  Upload you tick the loads to send and see a progress bar and the percentage and status of each
  load. Download works in both modes and writes into a new `DNLD_DATA_<THW_ID_POS>_<number>` folder.
  Each operation can be aborted and has an activity log and a receipt. If a media set is changed
  after it was checked, the loader refuses to upload it. Preferences are saved, and a first-run
  screen sets the defaults. Not run against a real target.
- **The media set generator, `adl_media_gen`** ([docs/media-gen.md](docs/media-gen.md)): makes an
  ARINC 665 media set from files, as the folder tree the loader opens, and reads it back to check it.
  It writes next to the final folder and renames it into place only after the read-back, so a full disk or a cancel leaves nothing half-written (if the temporary folder cannot be removed, the
  banner says where it is).
- **The mock target, `adl_mock_target`** ([docs/mock-target.md](docs/mock-target.md)): an ARINC 615A
  target that runs over UDP sockets (FIND, Information, Upload, both Downloads, and failures you can
  switch on), for trying the loader. The setting **This computer only (127.0.0.1)** keeps it on the loopback interface; on Windows this raised no firewall prompt (not checked on Linux or
  macOS).
- **`adl_write_payloads`**: writes sample media sets (the golden scenario and the ARINC 615 and
  Boeing 777 layouts of Appendix F) to a folder and checks them after writing, so other loaders can be
  tried on them.
- **A shared look and feel** ([docs/design-system.md](docs/design-system.md)): the three programs use
  the same controls, words and layout, in a light and a dark scheme. Status is shown by a symbol as well
  as by colour. The loader's window can be made small enough for a 1366 by 768 display at 125% scaling; the generator and
  the mock target cannot be made smaller than 1120 by 760. The loader has had a keyboard pass with automated
  tests; the other two use the same controls but have not had that pass. Nothing has been tried with a
  screen reader.
- **Eight languages** ([docs/translations.md](docs/translations.md)): chosen in Preferences (the
  loader) or in the header (the other two), applied to the open window at once and saved. Counts use
  each language's plural forms. Hebrew and Yiddish mirror the whole window and use the bundled Noto
  Sans Hebrew typeface. The seven translations are machine-drafted and unreviewed; please report
  wording that is wrong.
- **Settings in another place**: set `ADL_SETTINGS_DIR` to a folder and the programs read and write an
  ini file there instead of the registry, the property list or the configuration file of their
  platform. `--smoke-test` draws a window once and exits with code 0.
- **Licences**: the project is GPL-3.0-or-later. About > Licences in each program, and `NOTICES.txt` and
  `LICENSE.txt` in every package, cover what comes from others: Qt (LGPL, with the offer of its source), the Archivo and Noto Sans Hebrew
  typefaces, and the runtime files Qt's deployment tool adds ([docs/licensing.md](docs/licensing.md)).
- **Firewall helpers** in `tools/network-access/`: a Windows Firewall rule script (UDP only, Private profile, local subnet, per program path), an AppArmor
  profile and installer for Linux (never run on a system with AppArmor enforcing), and a macOS application
  firewall helper (not tried on a Mac). They are in the source tree, not in the packages
  ([Installing](docs/user-guide/installing.md#what-the-firewall-asks)).

**The libraries**

- **`adl::arinc665`** ([docs/arinc665-coverage.md](docs/arinc665-coverage.md)): the file formats of
  ARINC 665-3. Loads (header, data and support files), batch files, and media sets with `LOADS.LUM`,
  `FILES.LUM` and `BATCHES.LUM`, written and read with their lengths, pointers and CRCs checked; media
  labels; part numbers and their check characters; and the five check values (CRC-8, CRC-16 and
  CRC-32 as compile-time tables, MD5 and SHA-1). Departures from the standard's recommendations are
  reported as findings and are not refused.
- **`adl::media_tree`**: writes a media set to a folder tree (`member_001`, ...) and reads one back,
  mapping the standard's backslash pathnames to native paths. It refuses names that cannot be files on
  every platform, writes nothing if anything is invalid, does not write into a member folder that already has files in it, and refuses a link inside the tree.
- **`adl::arinc615a`, the codec** ([docs/arinc615a-codec.md](docs/arinc615a-codec.md)): the TFTP
  packets with the options of RFCs 2347 to 2349 and 615A's `checksum_<n>` and `port`, block numbers
  that wrap from 65535 to 1, WAIT and ABORT, FIND, and the twelve protocol files of section 6.4. It does
  not allocate memory, throw exceptions or use RTTI. The places where the standard is unclear, and what
  was chosen, are listed in the page.
- **`adl::arinc615a`, the engine, and `adl::arinc615a_runner`**
  ([docs/arinc615a-engine.md](docs/arinc615a-engine.md),
  [docs/arinc615a-coverage.md](docs/arinc615a-coverage.md)): the data loader's side of ARINC 615A-3 as
  state machines that are given the time and the bytes that arrived and return the bytes to send. They
  contain no socket, thread, clock or file system. A TFTP transfer in both roles and both directions;
  the Information, Upload (short and full load) and Download (media defined and operator defined)
  operations with their status counters and time-outs; and FIND. The runner opens the sockets and
  drives the engine through `adl::platform`. Not checked against another implementation.
- **`adl::platform`** ([docs/platform-abstraction.md](docs/platform-abstraction.md)): interfaces for
  files, memory, threads with an abstract priority scheme, mutexes and semaphores, a monotonic clock,
  IPv4 UDP sockets that wait on several at once, and bounded message queues. The platform is chosen in
  CMake, not in the source ([docs/platform-isolation.md](docs/platform-isolation.md)). Windows, Linux
  and macOS implement the interfaces. Failure is returned as `std::expected`; nothing throws.
- **Other platforms**: Zephyr and FreeRTOS (experimental, see the limitations), QNX (code that has
  never been compiled), the Green Hills INTEGRITY platforms `ghs508` and `ghs178b` (not built,
  [docs/platform-ghs.md](docs/platform-ghs.md)), and VxWorks (a design only). `ADL_TARGET_PLATFORM`
  names the platform of a cross build. The top-level project refuses an unbuilt platform unless
  `ADL_ACCEPT_UNBUILT_PLATFORM` is set, and refuses Zephyr and FreeRTOS, whose images are built by
  projects of their own, and says where.
- **Tracy 0.15.1 profiling** ([docs/profiling.md](docs/profiling.md)), as an opt-in build
  (`-DADL_ENABLE_TRACY=ON`). It is not in any release.

**Packages and releases** ([docs/releasing.md](docs/releasing.md))

- **One package per desktop**: a zip for Windows (x86-64), a tar.gz for Linux (x86-64, with desktop
  entries and icons) and a disk image for macOS 14.4 or later (Apple silicon, signed ad hoc). Each holds
  the four programs and the Qt files they need to start on a machine without Qt. A **development
  package** holds the libraries above, their headers and a CMake package (`find_package(adl)`); before
  1.0 its interfaces are not stable ([Using the libraries](docs/libraries.md)).
- **Checksums, signatures, attestations and a bill of materials**: every file except `SHA256SUMS` and the
  signatures is listed in `SHA256SUMS`; every file, `SHA256SUMS` included, has a detached PGP signature made
  with the release key; and every listed file has a GitHub build-provenance attestation. The software
  bill of materials is in SPDX 2.3 and CycloneDX 1.6, with the Qt kit's own SPDX documents. To check a
  download, see [Verifying a release](docs/verifying-releases.md). The public key is
  `docs/release-signing-key.asc` (also attached to the release); its fingerprint is in `SECURITY.md`,
  and you compare it before trusting the key.

**Build and tests** ([docs/building.md](docs/building.md), [docs/testing.md](docs/testing.md))

- **A CMake build** for Windows, macOS and Linux, with presets for MSVC, GCC and AppleClang, warnings
  as errors, AddressSanitizer in Debug, an optional coverage build, and vcpkg as a submodule. The
  applications are built by default on the desktops when the Qt kit is found. Several clones and
  worktrees can share one vcpkg checkout by setting `ICL_VCPKG_STORE`.
- **Tests in three labelled tiers** (`unit`, `integration`, `system`); a Qt Quick Test suite that
  drives the window; and a coverage requirement of 90% of lines and 80% of branches of the portable
  code. The tests compare the libraries' output with independent writers of the same formats
  (`tests/golden`), run against a fake platform that can lose, duplicate, corrupt and reorder
  datagrams from a seed, and run the same conformance checks against each real platform. A loopback
  test runs the loader's runner against the mock target over 127.0.0.1.
- **Checks on every change**: formatting, platform isolation, commit and pull request text, and
  dependency review. **Nightly**: clang-tidy, MSVC Code Analysis, a Clang ASan/UBSan run and CodeQL
  ([docs/static-analysis.md](docs/static-analysis.md), [docs/ci.md](docs/ci.md)).

**Documentation**

- **A user's guide** ([docs/user-guide](docs/user-guide/index.md)) with pictures of the real windows (the
  scripts that take them are in `tools/docs`). It covers what ARINC 615A and 665 are, installing and
  starting the programs, a ten-minute demonstration with the three programs on one machine, and a page
  for each task. A link checker fails the build on a broken link or a missing picture.
- **The documentation as a website** (<https://iainchesworthlabs.github.io/arinc-data-loader/>,
  [docs/ci.md](docs/ci.md#documentation-site)): the pages in `docs/` are built with MkDocs and published to
  GitHub Pages when `main` changes. The build is strict: a link to a page or heading that is not there, or a
  page missing from the navigation, fails the `Docs build (strict)` check on every pull request and fails a
  release before it is built. New pages: [What has been checked](docs/status.md),
  [Files the programs read and write](docs/file-reference.md), [Using the libraries](docs/libraries.md), a
  [glossary](docs/glossary.md) and [questions and answers](docs/faq.md). `cmake --build <dir> --target docs`
  builds the site locally.

### Changed

These differ from the earlier Visual Studio project, whose code is not in this repository.

- The CRC-32 is not reflected and starts and ends with 0xFFFFFFFF, as the standard describes it. Its value
  for the standard's 256-byte test file (00 to FF) is `0xB6B5EE95`. The earlier code declared it reflected,
  with the check value `0xCBF43926` (the zlib CRC-32 of the text 123456789, a different CRC), though its
  table and update loop already worked most-significant bit first.
- The part flags follow the standard: the least significant bit is set for a *download* part. The
  earlier code named it as an upload bit.
- `CONFIG.LDR` and `EXCONFIG.LDR` are support files, as ARINC 665-3 section 2.2.3.3 and Appendix F have them, not data files.
- Failures are returned (`std::expected`) and not thrown. The singleton and the factory that registered
  itself during static initialisation are gone.

### Security

- File names that a target chooses in a download, and that a media set or the mock target would store,
  are checked by one shared rule: printable ASCII only; none of `/ \ : * ? " < > |`; not `.` or `..`; no
  trailing dot or space; no device name (`CON`, `NUL`, `COM1` and so on, with or without an extension). A
  download also refuses names that end in `.part` and names over 254 characters, and the mock target keeps
  only letters, digits and `. _ -` ([the loader](docs/app.md)).
- The CI builds do not rely on Qt's download server for the integrity of the Qt kit. Every archive is
  checked against a SHA-256 pinned in the repository before it is unpacked, and the Python package that
  unpacks it is installed from a hash-locked requirements file.

[Unreleased]: https://github.com/iainchesworthlabs/arinc-data-loader/compare/v1.0.0...develop
[1.0.0]: https://github.com/iainchesworthlabs/arinc-data-loader/compare/v0.1.2...v1.0.0
[0.1.2]: https://github.com/iainchesworthlabs/arinc-data-loader/compare/v0.1.1...v0.1.2
[0.1.1]: https://github.com/iainchesworthlabs/arinc-data-loader/compare/v0.1.0...v0.1.1
[0.1.0]: https://github.com/iainchesworthlabs/arinc-data-loader/releases/tag/v0.1.0
