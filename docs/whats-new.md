---
template: marketing.html
title: Release notes
title_tag: "Release notes: ARINC Data Loader"
description: What changed in each release of ARINC Data Loader, from the changelog.
layout: prose
---
# Release notes

This page lists what changed in each release, in short. The dates are the dates in the [changelog](../CHANGELOG.md). The changelog has the full list. The [releases page on GitHub](https://github.com/iainchesworthlabs/arinc-data-loader/releases) has the packages, their checksums and their signatures. [Downloads](downloads.md) says which package to choose.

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
