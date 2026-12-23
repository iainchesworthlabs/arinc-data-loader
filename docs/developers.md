# For programmers

This section is for persons who build the software or use its libraries in a program of their own. It is also for persons who want to know how the project checks it. The pages for persons who only run the programs are in [the user's guide](user-guide/index.md).

## On this site

| Page | What it is |
| --- | --- |
| [How to use the libraries](libraries.md) | The development package, the `adl` CMake package and its targets |
| [The command adl_load](load-command.md) | For scripts and other programs. It runs one operation on one target with no window, or some at the same time (`serve`). The page lists the options, the events, the exit codes and the record |
| [The ARINC 615A target](arinc615a-target.md) | The library for the equipment that is loaded, and how to put it in your equipment |
| [The command adl_target](target-command.md) | An example target as a program, which you build from source |
| [Architecture](architecture.md) | The libraries, the programs and the dependencies between them |
| [Platform abstraction](platform-abstraction.md) | The interfaces to files, sockets, threads, memory and time, and what each platform has verified |
| [Platform isolation](platform-isolation.md) | How CMake, not the source, selects the platform, and how the project enforces this |
| [ARINC 665-3 coverage](arinc665-coverage.md) | The media set standard, section by section, with the tests and the unclear places |
| [ARINC 615A codec](arinc615a-codec.md) | The packet and file layouts |
| [ARINC 615A engine](arinc615a-engine.md) | The protocol state machines and the runner |
| [ARINC 615A-3 coverage](arinc615a-coverage.md) | The loading protocol standard, section by section |
| [Where the standards go](specs/README.md) | The two standards are not in the repository |
| [Building](building.md) | Requirements, presets and options |
| [Testing](testing.md) | The test tiers, coverage and what each test checks |
| [Fuzzing](fuzzing.md) | The libFuzzer harnesses of the decoders |
| [Security and threat model](security.md) | The untrusted data that the programs read, and what the code does about it |
| [Licensing](licensing.md) | The GNU General Public License, the third-party components and their notices |
| [The owner's licence tool](licence-owner-tool.md) | The tool that makes licence files. It is not in the packages |
| [Roadmap](roadmap.md) | What is built and what is planned |

## In the repository only

These pages are for the persons who work on the project. They are on GitHub, adjacent to the code that they describe.

| Page | What it is |
| --- | --- |
| [The application](app.md), [the media set generator](media-gen.md), [the mock target](mock-target.md) | Each program, for developers |
| [Green Hills INTEGRITY](platform-ghs.md) | The review of the two INTEGRITY ports |
| [CI](ci.md), [Static analysis](static-analysis.md), [Performance](performance.md), [Profiling](profiling.md) | What runs on each change and each night |
| [Releasing](releasing.md), [Repository settings](repository-settings.md) | How the project makes a release and how it sets up the repository |
| [Design system](design-system.md), [Design overhaul](design-overhaul.md) | The look of the three windows and the analysis that led to it |
| [Translations](translations.md), [Translation glossaries](translation-glossaries.md) | The eight languages and how to add a language |
| [Screenshots](screenshots.md) | How the project makes the pictures in the guide |
