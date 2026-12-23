# User's guide

This guide is for the person who prepares loads and puts them into equipment. That person is an engineer or a technician at a bench, not a programmer. The guide tells you about 3 programs and the command-line tools. The 3 programs come with ARINC Data Loader and work together.

| Program | What it is for | Guide |
| --- | --- | --- |
| **ARINC Media Set Generator** (`adl_media_gen`) | Makes a *media set* from files on your disk. A media set is the folder layout that the loader reads. The generator checks what it wrote. | [Make a media set](make-a-media-set.md) |
| **ARINC Mock Target** (`adl_mock_target`) | Replaces a piece of equipment. You can practise, demonstrate and test without hardware. You can make it behave incorrectly. | [Run the mock target](mock-target.md) |
| **ARINC Data Loader** (`adl_app`) | Finds a target on the network and reads what the target holds. Sends a load to the target (*upload*) and fetches files from the target (*download*). | [The loader, screen by screen](loader.md) |
| `adl_write_payloads` | Writes sample media sets to a folder. You run it from a command line. | [Command line and exit codes](command-line.md) |
| `adl_mock` | A mock target with no window, for test rigs and CI jobs. You run it from a command line. | [Command line and exit codes](command-line.md#adl_mock) |
| `adl_make_set` | Makes a media set from a description file. Checks a media set and says what it holds. You run it from a command line. | [Command line and exit codes](command-line.md#adl_make_set) |
| `adl_load` | Runs one operation on one target with no window. With `serve`, it runs some operations on some targets at the same time. Scripts and other programs use it. It writes what occurs as lines of JSON. | [Command line and exit codes](command-line.md#adl_load) |
| `adl_licence` | Shows the licence on this computer. Imports and removes a licence file. You run it from a command line. | [Command line and exit codes](command-line.md#adl_licence) |

![The data loader after an upload to the mock target](../images/app-upload-complete.png)

!!! warning
    This is a preliminary release. The project did not check the programs against real equipment. Read [Safety of use](safety-of-use.md) and [Limits and known issues](limits.md) before you rely on the programs for important work.

## Start here

1. [Getting started](getting-started.md) gives the necessary items, and tells you how to get, check and start the
   programs.
2. [What ARINC 615A and ARINC 665 are](concepts.md) tells you about each standard, the data model and the words in this guide.
3. [The demonstration](demonstration.md) shows the full job on one computer in about ten minutes. It has a picture of each screen. If you read only one page, read this page.

## By task

| I want to... | Read |
| --- | --- |
| Install, check a download and start | [Installing and starting the programs](installing.md), [Verifying a release](../verifying-releases.md) |
| Make a media set from my own files. Know what the standard requires for its names | [Make a media set](make-a-media-set.md) |
| Practise, or show someone, without a real target. Make a target behave incorrectly on purpose | [Run the mock target](mock-target.md) |
| Open a media set and check it | [Select and check a media set](choose-a-media-set.md) |
| Find a target, or name a target by hand. Read what the target holds | [Find a target and read its information](find-a-target.md) |
| Send a load to a target | [Upload](upload.md) |
| Fetch files from a target, by name or from the target's list | [Download](download.md) |
| Understand a line in the activity log, the receipt or a failure message | [The log, the receipt and failures](log-and-receipt.md), [Messages and errors](messages.md), [Findings of the media set check](findings.md) |
| Change a setting, or see what a setting does | [Preferences and the other dialogs](preferences.md), [Configuration reference](configuration.md) |
| Use a different language, or the dark colours | [Languages and colour](languages-and-colour.md) |
| Work without the mouse | [Keyboard](keyboard.md) |
| See which edition I have, import a licence file, or find what the licence includes | [Your licence and edition](licence.md) |
| Keep the record of an operation in an archive, compare it with a baseline, or run a load plan, with the Pro tools | [Pro tools](pro-tools.md) |
| Run the command-line program, or look up an exit code | [Command line and exit codes](command-line.md) |
| Fix something that does not work | [Troubleshooting](troubleshooting.md) |
| Look up a number, a port, a file name | [Quick reference](quick-reference.md) |
| See the layout of each file the programs read and write | [Files the programs read and write](../file-reference.md) |
| Know what the programs cannot do and what the project did not check | [Limits and known issues](limits.md), [What has been checked](../status.md), [Safety of use](safety-of-use.md) |
| Know where files go | [Where files go](files-and-limits.md) |
| Look up a word | [Glossary](../glossary.md) |
| Find a short answer | [Questions and answers](faq.md) |

## About the standards and the pictures

The standards are not part of this software (see [the specs page](../specs/README.md)). In this guide, "the standard" means ARINC Report 665-3 for media sets and ARINC Report 615A-3 for the loading protocol. The code is based on these editions.

The pictures in this guide show real windows of the programs. A script makes the pictures again ([how](../screenshots.md)). The pictures show the light colours unless a caption says dark. The project used the programs by hand on Windows only.

Each release has a package for each system: a zip file for Windows, a tar.gz file for Linux and a disk image for macOS. [Getting started](getting-started.md) says how to get and start the programs. If you build or change the software, read [the pages for programmers](../developers.md).
