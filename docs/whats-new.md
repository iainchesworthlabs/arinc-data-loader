---
template: marketing.html
title: Release notes
title_tag: "Release notes: ARINC Data Loader"
description: What changed in each release of ARINC Data Loader, from the changelog.
layout: prose
---
# Release notes

This page lists what changed in each release, in short. The dates are the dates in the [changelog](../CHANGELOG.md). The changelog has the full list. The [releases page on GitHub](https://github.com/iainchesworthlabs/arinc-data-loader/releases) has the packages, their checksums and their signatures. [Downloads](downloads.md) says which package to select.

## 1.0.0 (2 January 2027)

This is the final 1.0.0. It has all that the preliminary releases below added, and these changes after 1.0.0-rc.4:

- **The name of each release file says what it is.** The Windows installer has `-setup` in its name.
- **The Windows setup program and its uninstaller say what they are.** Windows shows their product, version and company.

The project did not check the programs against real equipment. [What has been checked](status.md) says what it did check.

## 1.0.0-rc.4 (31 December 2026)

This is a preliminary release. The changelog lists it as 1.0.0.

- **An ESP32 board as a target (experimental).** An ESP32-S3 or ESP32-P4 board can receive its firmware from a data loader. This is a new component for ESP-IDF, in the source. See [An ESP32 board as a target](esp32.md).
- **A target can give the reason why it did not store a file.** The operator of the loader sees that reason.
- **The FreeRTOS port can be built without a file system.** This is for a product that keeps no files.
- **All pages of the Windows setup program have our icon and name.** Some pages had the default picture and name of the installer tool.

## 1.0.0-rc.3 (31 December 2026)

This is a preliminary release. The changelog lists it as 1.0.0.

- **The loader finds the Pro tools that a Linux package installed.** In 1.0.0-rc.2 it did not find them when you started it from the menu or by its name.
- **The programs have their icons.** On Windows and macOS, the programs, their windows and shortcuts and the Windows installer had the default icon of the system.
- **The Pro tools list is not cut off.** The scroll bar was on top of the right edge of the text.
- **The release notes are complete.** They now have the installers, the target library, the Pro tools in the loader and the corrections that were in the pre-releases.

## 1.0.0-rc.2 (31 December 2026)

This is a preliminary release. The changelog lists it as 1.0.0.

- **Installers for Windows and Linux.** Windows has a setup program. Debian and Ubuntu have a `.deb`, and Fedora has an `.rpm`. The zip and `.tar.gz` packages stay. See [Installing the programs](user-guide/installing.md).
- **Failures that the loader did not report before.** A download in which no file has the correct check value now fails. An upload now fails if a file of the media set changes while the target reads it. The media set check now has a finding for a check value of a type that the loader does not know.
- **The windows and the packages name the edition.** This is the Community edition.
- **The keys of the shop.** The programs accept a licence that the ARINC Data Loader shop signs. The shop is not open yet.

## 1.0.0-rc.1 (17 December 2026)

This is a preliminary release. The changelog lists it as 1.0.0.

- **The Pro tools in the loader.** The loader finds the Pro tools on the computer and checks their signature and files. Then it can keep the record of an operation in an archive, compare it with a baseline and run a load plan. The Licence window has a new **Pro tools** list. If the Pro tools are not there, the loader does not change. See [Pro tools](user-guide/pro-tools.md).
- **Keys for the Pro tools that can be changed.** The loader checks the Pro tools against a signed list of keys. A new list can add, replace or withdraw a key. A new release of the loader is not necessary for this.
- **A function of the loader that starts a program.** `adl::platform` has a new interface that starts a program and asks it to stop. Windows, Linux and macOS have it.

## 1.0.0-alpha.2 (16 December 2026)

This is a preliminary release. The changelog lists it as 1.0.0.

- **A target for your equipment.** The new library `adl::arinc615a_target` is the target side of ARINC 615A. The new command `adl_target` is an example target. The source also has example targets for Zephyr and FreeRTOS. [The ARINC 615A target](arinc615a-target.md) says how to use them.
- We ran the programs against an independent open-source implementation of the 2 standards, and fixed what we found ([What has been checked](status.md#checked-against-another-implementation)).
- A media defined download of 2 or more files works with other equipment. In the library, `user_defined_data` moves from `FileRequest` to `DownloadRequest`.
- A download of many files no longer ends with files missing. A download also accepts a file that arrives before the target acknowledges the file list.
- One lost acknowledgement no longer ends an operation.
- The mock target reads each load of an upload, and it requests each file with the correct check value.
- The library reads a media set of 2 or more members in which each member lists only its own list files. It reports a finding.
- The `two-member` sample media set no longer has a batch that names a load that the set does not have.

## 1.0.0-alpha.1 (7 December 2026)

This is a preliminary release. The changelog lists it as 1.0.0.

- 4 new command-line programs. `adl_load` runs an operation on a target. `adl_mock` is the mock target with no window. `adl_make_set` makes a media set from a description file. `adl_licence` shows and manages the licence on a computer.
- A scenario file causes the loader or the mock target to do the same incorrect thing on purpose each time.
- `adl_load` can write the record of an operation to a file.
- The programs show their edition and read a licence file. A licence switches nothing off.
- The development package has a new library, `adl::loader_core`.
- Fixes for 2 crashes: one in the mock target when a port was in use, and one for some file names on Windows.

The changelog also lists the known limits of this release.

## 0.1.2 (19 November 2026)

A maintenance release. The programs and the libraries do not change. There is no change to how they load and read data.

- The documentation is part of the company site, at {{ site_url }}. The addresses of the first site forward to the new ones.
- We rewrote the first pages of the guide. There are new reference pages for each message that the programs show and for the findings of the media set check. There is also a new reference page for the files that the programs read and write.
- The site describes the library, the tools, the platforms they run on and the editions. Its Support page has a form that sends a question to the maintainer privately.

## 0.1.1 (24 October 2026)

This is a maintenance release. The programs load and read data as before.

- Simplified Chinese is `zh_CN`. This is the name of its catalogue and of the selection that the settings keep. A selection of Chinese that 0.1.0 saved continues to select it. If a computer uses Traditional Chinese, the programs start in English. They do the same for all languages without a catalogue.
- A release has `SHA512SUMS` in place of `SHA256SUMS`. The organisation signs each file with its release key. This key is different from the key of 0.1.0. [Verifying a release](verifying-releases.md) has the fingerprint and the checks.
- The source tree moved to `libs/` and `apps/`. The project fuzzes and benchmarks the parsers. None of that changes what is in a package.

## 0.1.0 (22 October 2026)

This is the first release. It makes an earlier Visual Studio project into a C++23 CMake project.

- The data loader, the media set generator and the mock target, for Windows, Linux and macOS, in 8 languages.
- The libraries for ARINC 665-3 media sets and the ARINC 615A-3 protocol, and the platform layer below them.
- A portable package for each system, with checksums, signatures, build attestations and a bill of materials.
- A user's guide, with a 10-minute demonstration on one computer.

The 0.1.0 entry in the changelog lists the known limits. [What has been checked](status.md) says what the project tested each part against.

## What comes next

[The roadmap](roadmap.md) says what the project plans to do. It does not promise dates.
