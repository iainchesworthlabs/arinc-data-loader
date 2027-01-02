# ARINC Data Loader

ARINC Data Loader implements two standards for software in aircraft equipment. ARINC 665 tells you how to package loadable software into
a *media set*. ARINC 615A tells you how a data loader moves a load to and from a target through an Ethernet network. The project has programs
for Windows, Linux and macOS, and the libraries that they use:

| | What it is |
| --- | --- |
| **ARINC Data Loader** (`adl_app`) | Finds a target on the network and reads its information. It sends a load to the target (*upload*) and gets files from it (*download*) |
| **ARINC Media Set Generator** (`adl_media_gen`) | Makes a media set from files on your disk, in the folder layout that the loader reads. It then checks the result |
| **ARINC Mock Target** (`adl_mock_target`) | Simulates a piece of equipment, so that you can practise and test without hardware |
| **The command-line programs** | `adl_load`, `adl_mock`, `adl_make_set`, `adl_licence` and `adl_write_payloads` do the same work without a window ([The command-line programs](user-guide/command-line.md)) |
| **The libraries** | ARINC 665 media sets, the ARINC 615A codec and state machines, the target's side and the platform layer, for programs of your own ([How to use the libraries](libraries.md)) |

## Status

Version 1.0.0 is the latest release. It is preliminary. The libraries and the programs operate together on one computer. They also operate with one other
implementation of the two standards. **The project did not check anything against real equipment.** [Status](status.md) tells you what the
project checked and what it did not.

## Get it

Each release has a portable package for Windows, Linux and macOS, with checksums, signatures and a bill of materials. Get it from
[the releases page](https://github.com/iainchesworthlabs/arinc-data-loader/releases). Then read
[Installing and starting the programs](user-guide/installing.md) and [Verifying a release](verifying-releases.md). To build from the source,
see [Building](building.md).

## How the pieces fit

```text
  files on disk ──► Media Set Generator ──► media set (a folder tree)
                                                     │
                                                     ▼
     Mock Target ◄── FIND / Information / Upload / Download ──► Data Loader
     (pretends to be equipment, keeps what you upload, serves files to download)
```

![The data loader after an upload to the mock target](images/app-upload-complete.png)

## Where to start

| I want to... | Read |
| --- | --- |
| Try it on one computer, with no hardware | [The demonstration](user-guide/demonstration.md) (about ten minutes) |
| Make a media set from my files | [Make a media set](user-guide/make-a-media-set.md) |
| Load or download from a target | [The loader, screen by screen](user-guide/loader.md), then [Find a target](user-guide/find-a-target.md), [Upload](user-guide/upload.md) and [Download](user-guide/download.md) |
| Know what a word means | [Glossary](glossary.md) |
| Find a quick answer | [Questions and answers](user-guide/faq.md) |
| See which files the programs read and write | [Files the programs read and write](file-reference.md) |
| Use the libraries in my own program | [How to use the libraries](libraries.md) |
| Build, test or change the software | [Building](building.md), [Testing](testing.md) and [CONTRIBUTING](../CONTRIBUTING.md) |
| Report a bug or a security problem | [The issue tracker](https://github.com/iainchesworthlabs/arinc-data-loader/issues) and [SECURITY](../SECURITY.md) |

## All the pages

These pages are in the repository, adjacent to the code that they describe. The [README](../README.md) is the overview
of the project, and the [changelog](../CHANGELOG.md) lists the changes.

The website has the user's guide and the pages for programmers ([how](ci.md#documentation-site)). The pages for the
persons who work on the project are on GitHub only. This file is the index for GitHub. The website has its own home
page.

## For people who use the programs

| Page | What it is |
| --- | --- |
| [User's guide](user-guide/index.md) | Start here. It tells you what the two standards are, how to install the programs and how to do each task. It has a ten-minute demonstration, troubleshooting and the limits of the programs |
| [Verifying a release](verifying-releases.md) | For persons who download a release: the checksums, the PGP signatures, the build attestations and the bill of materials, and how to check them |
| [Screenshots](screenshots.md) | How the pictures in [`images/`](images) are made again from the real programs |

## The product pages of the website

These pages are HTML in Markdown files. The website shows them in their last form. The [README](../README.md) has its address.

| Page | What it is |
| --- | --- |
| [Features](features.md), [How to use](how-to-use.md), [Solutions](solutions.md), [Platforms](platforms.md) | What the programs and the library do, for whom, and where they run |
| [Downloads](downloads.md), [Release notes](whats-new.md), [Resources](resources.md), [For programmers](developers.md) | The packages, the changes in each release and the entry pages of the documentation |
| [Pricing](pricing.md), [Licensing](editions.md), [Support](support.md), [FAQ](faq.md) | The editions, their licences and the help that you can get |
| [Assurance](assurance.md), [Qualification kit](qualification-kit.md), [Conformance kit](conformance-kit.md) | How the project verifies the software, and what the Enterprise kits add |
| [Security and threat model](security.md), [Privacy](privacy.md), [Accessibility](accessibility.md), [Press](press.md) | The limits of protection, the data that the programs handle, access, and the name and icon |

## For people who build, test and change the software

| Page | What it is |
| --- | --- |
| [Building](building.md) | Requirements, presets, options, the demonstration, sample payloads |
| [Testing](testing.md) | The three test tiers, the UI suite, coverage, what each test holds down |
| [CI](ci.md) | What each continuous-integration job proves, and which ones block a merge |
| [Fuzzing](fuzzing.md) | The libFuzzer harnesses of the decoders, their seeds, and what to do with a crash |
| [Performance](performance.md) | The micro-benchmarks, the budget they are held to, and how it is updated |
| [Static analysis](static-analysis.md) | The nightly analysers, how to run them, the suppression rules |
| [Profiling](profiling.md) | The opt-in Tracy build |
| [Repository settings](repository-settings.md) | The repository rules, rulesets and how they are applied |
| [Releasing](releasing.md) | For the maintainer: what a release contains, how it is cut, built, signed and published, and the one-time repository setup |
| [The owner's licence tool](licence-owner-tool.md) | For the maintainer: the program that makes keys, licence files and signed lists |
| [Licensing](licensing.md) | The GPL, the third-party notices, how to add a component |
| [Roadmap](roadmap.md) | What is built, what is planned, in order |

## The design of the software

| Page | What it is |
| --- | --- |
| [Architecture](architecture.md) | The libraries, the programs and how they depend on each other |
| [Platform abstraction](platform-abstraction.md) | The interfaces to files, sockets, threads, memory and time, and what the project verified on each platform |
| [Platform isolation](platform-isolation.md) | How CMake, not the source, selects the platform, and how that is enforced |
| [Green Hills INTEGRITY](platform-ghs.md) | The review behind the two INTEGRITY ports (unbuilt) |
| [ARINC 665 coverage](arinc665-coverage.md) | The media set standard, section by section, with the tests and the unclear places |
| [ARINC 615A codec](arinc615a-codec.md) | The packet and file layouts |
| [ARINC 615A engine](arinc615a-engine.md) | The protocol state machines and the runner |
| [ARINC 615A coverage](arinc615a-coverage.md) | The loading protocol standard, section by section |
| [The ARINC 615A target](arinc615a-target.md) | The equipment's side: the target engine, and how to put it in your equipment |
| [The command adl_target](target-command.md) | A target with no window, that uses a folder as its flash |
| [An ESP32 board as a target](esp32.md) | An ESP32 that receives its firmware from a data loader. Experimental |
| [The application](app.md) | The loader, for developers: threads, models, what it does and does not check |
| [The media set generator](media-gen.md) | The generator, for developers |
| [The mock target](mock-target.md) | The mock target, for developers |
| [Files the programs read and write](file-reference.md) | Each file, its folder and its format |
| [The command adl_load](load-command.md) | One operation on one target with no window: the options, the events, the exit codes and the record |
| [Design overhaul](design-overhaul.md) | The human-factors analysis behind the three windows, before and after |
| [Design system](design-system.md) | The shared look: tokens, components, keyboard |
| [Translations](translations.md) | The eight languages, the change of language, the mirrored window for Hebrew and Yiddish, new strings and the typefaces. [The glossaries](translation-glossaries.md) have the terms that the drafts use |
| [Specifications](specs/README.md) | Where the standards go (they are not in the repository) |

The pictures are in [`images/`](images) (the current windows) and [`design/screenshots`](design/screenshots)
(the before-and-after record of the design overhaul).
