---
template: marketing.html
title: Release notes
title_tag: "Release notes: ARINC Data Loader"
description: What changed in each release of ARINC Data Loader, from the changelog.
layout: prose
---
# Release notes

This page lists what changed in each release, in short. The dates are the dates in the [changelog](../CHANGELOG.md). The changelog has the full list. The [releases page on GitHub](https://github.com/iainchesworthlabs/arinc-data-loader/releases) has the packages, their checksums and their signatures. [Downloads](downloads.md) says which package to choose.

## 1.0.0-rc.1 (17 December 2026)

This is a preliminary release. The changelog lists it as 1.0.0.

- **The Pro tools in the loader.** When the Pro tools are installed on the computer and their signature and files check out, the loader can keep the record of an operation in an archive, compare it with a baseline, and run a load plan. They are reached from the Licence window, in a new **Pro tools** list. Nothing about the loader changes when the Pro tools are not there.
- **Keys for the Pro tools that can be changed.** The loader checks the Pro tools against a list of keys that is itself signed. A key can be added, replaced or withdrawn by publishing a new list, with no new release of the loader. The list is in the `adl_licence_owner` tool's pages.
- **A way for the loader to start a program.** `adl::platform` has a new interface that starts a program and asks it to stop. Windows, Linux and macOS have it.

## 1.0.0-alpha.2 (16 December 2026)

This is a preliminary release. The changelog lists it as 1.0.0.

- **A target for your equipment.** The new library `adl::arinc615a_target` is the target side of ARINC 615A. The new command `adl_target` is an example target. The source also has example targets for Zephyr and FreeRTOS. [The ARINC 615A target](arinc615a-target.md) says how to use them.
- We ran the programs against an independent open-source implementation of the 2 standards, and fixed what we found ([What has been checked](status.md#checked-against-another-implementation)).
- A media defined download of 2 or more files now works with other equipment. In the library, `user_defined_data` moves from `FileRequest` to `DownloadRequest`.
- A download of many files no longer ends with files missing. A download also takes a file that arrives before the target acknowledges the file list.
- One lost acknowledgement no longer ends an operation.
- The mock target now reads each load of an upload, and it asks for each file with the correct check value.
- The library now reads a media set of 2 or more members in which each member lists only its own list files. It reports a finding.
- The `two-member` sample media set no longer has a batch that names a load that the set does not have.

## 1.0.0-alpha.1 (7 December 2026)

This is a preliminary release. The changelog lists it as 1.0.0.

- 4 new command-line programs. `adl_load` runs an operation on a target. `adl_mock` is the mock target with no window. `adl_make_set` makes a media set from a description file. `adl_licence` shows and manages the licence on a computer.
- A scenario file makes the loader or the mock target do something wrong on purpose, in the same way each time.
- `adl_load` can write the record of an operation to a file.
- The programs show their edition and read a licence file. A licence switches nothing off.
- The development package has a new library, `adl::loader_core`.
- Fixes for 2 crashes: one in the mock target when a port was in use, and one for some file names on Windows.

The changelog also lists the known limitations of this release.

## 0.1.2 (19 November 2026)

A maintenance release. The programs and the libraries do not change. They load and read data in the same way.

- The documentation is now part of the company site, at {{ site_url }}. The addresses of the first site forward to the new ones.
- We rewrote the first pages of the guide. There are new reference pages for every message that the programs show and for the findings of the media set check. There is also a new reference page for the files that the programs read and write.
- The site describes the library, the tools, the platforms they run on and the editions. Its Support page has a form that sends a question to the maintainer privately.

## 0.1.1 (24 October 2026)

This is a maintenance release. The programs load and read data in the same way as before.

- Simplified Chinese is now `zh_CN`. This is the name of its catalogue and of the choice that the settings keep. A choice of Chinese that 0.1.0 saved still selects it. If a computer uses Traditional Chinese, the programs now start in English. They do the same for any language without a catalogue.
- A release has `SHA512SUMS` in place of `SHA256SUMS`. The organisation signs every file with its release key. This key is different from the key of 0.1.0. [Verifying a release](verifying-releases.md) has the fingerprint and the checks.
- The source tree moved to `libs/` and `apps/`. The project fuzzes and benchmarks the parsers. None of that changes what is in a package.

## 0.1.0 (22 October 2026)

This is the first release. It rebuilds an earlier Visual Studio project as a C++23 CMake project.

- The data loader, the media set generator and the mock target, for Windows, Linux and macOS, in 8 languages.
- The libraries for ARINC 665-3 media sets and the ARINC 615A-3 protocol, and the platform layer under them.
- A portable package for each system, with checksums, signatures, build attestations and a bill of materials.
- A user's guide, with a 10-minute demonstration on one computer.

The 0.1.0 entry in the changelog lists the known limitations. [What has been checked](status.md) says what the project tested each part against.

## What comes next

[The roadmap](roadmap.md) says what the project plans to do. It does not promise dates.
