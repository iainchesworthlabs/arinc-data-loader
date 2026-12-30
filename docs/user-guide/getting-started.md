# Getting started

With this page, you do a first load on one computer, with no hardware. Each step links to the page that has the detail. The guide estimates that the demonstration at the end continues for about 10 minutes.

## What you need

- A computer that runs Windows (x86-64), Linux (x86-64) or macOS 14.4 or newer (Apple silicon).
- Some files to load. You can use all types of file, because the programs do not
  look in the files.
- Nothing else. The packages contain the Qt files that the programs use.

!!! note
    This is a preliminary release. The project did not check the programs against real equipment. Read [Safety of use](safety-of-use.md) before you rely on the programs for important work.

## Steps

1. **Get a package.** Download the package for your system from the [releases page on GitHub](https://github.com/iainchesworthlabs/arinc-data-loader/releases). [Installing and starting](installing.md#getting-the-programs) lists the package names.
2. **Check it** (optional). Do this if your system tells you about the file. [Verifying a release](../verifying-releases.md) says how to check the checksum, the signature and the build attestation. If a check fails, do not run the file.
3. **Install or unpack it, and start a program.**
   - On Windows, run the installer. Then open **ARINC Data Loader** from the Start menu. Or unpack the zip and double-click `adl_app.exe`.
   - On Linux, install the `.deb` or the `.rpm`. Then run `adl_app`. Or unpack the archive and run `bin/adl_app`.
   - On a Mac, open the disk image. Then drag the applications to `Applications`.

   The system can warn you the first time, because the packages are not signed for the store of an operating system.
4. **Let the firewall ask, or prevent the question.** The programs communicate over UDP. To stop the firewall from asking, tick **This computer only (127.0.0.1)** in the mock target. Do this while you try the programs on one computer. See [What the firewall asks](installing.md#what-the-firewall-asks).
5. **Follow the demonstration.** Do [the demonstration](demonstration.md). You make a media set, start the mock target, run an upload and run the two types of download. It also shows how to cause a failure. It has a picture of each screen.

## Where to go next

| I want to | Read |
| --- | --- |
| Know what the words mean | [What ARINC 615A and 665 are](concepts.md) and the [Glossary](../glossary.md) |
| Make a media set from my own files | [Make a media set](make-a-media-set.md) |
| Load a target on a network | [The loader, screen by screen](loader.md), then [Find a target](find-a-target.md) and [Upload](upload.md) |
| Look something up | [Quick reference](quick-reference.md) |
| Fix something | [Troubleshooting](troubleshooting.md) |
