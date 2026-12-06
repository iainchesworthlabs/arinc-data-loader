# Security and threat model

*For developers. [SECURITY.md](../SECURITY.md) explains how to report a problem. [Verifying a release](verifying-releases.md)
explains how to check a download.*

## What is protected

- The computer that the programs run on. A load, a media set or a message from a target must not make the
  programs read or write outside the directories that they receive. They must not make the programs run code that
  the author of the data chose.
- The target's loads: the data that the loader sends is the file that the operator picked, unchanged.
- The release: a download is the file that the maintainer's workflow built from this repository.

## Where untrusted data comes in

| Entry | What arrives | Where it is parsed |
| --- | --- | --- |
| Media set files | ARINC 665 header, list and batch files, and the data files that they name | `libs/arinc665` |
| UDP from a target | TFTP packets and FIND replies | `libs/arinc615a` (codec), then the engine |
| Files a target sends | ARINC 615A protocol files: status, file lists, operator messages | `libs/arinc615a` (`protocol_files`) |
| File names | A name in a media set, a file list or a TFTP request | `adl::arinc665::is_portable_file_name` |
| The loader's own files | Preferences and saved settings that the programs write | `libs/ui` |

Because the platform layer (`libs/platform`) opens the files and sockets, every read and write goes through one
place ([Platform isolation](platform-isolation.md)).

## What the code does about it

- **Decoders check before they read.** A codec returns an error for a short buffer, a length that does
  not fit and a value that is out of range. It does not throw ([Architecture](architecture.md)). The limits are
  the limits of the standards (`libs/arinc615a/include/adl/arinc615a/limits.hpp`).
- **A name is a name, not a path.** `is_portable_file_name` refuses separators, `.` and `..`, device
  names, alternate-data-stream colons and trailing dots and spaces. A name from a target cannot leave the
  directory that the code joins it to, because of this check.
- **The project fuzzes the parsers.** Sixteen libFuzzer harnesses cover the ARINC 665 files and the ARINC 615A
  packets and files. The repository keeps the seeds and crash inputs ([Fuzzing](fuzzing.md)).
- **Sanitizers and hardening.** CI builds and tests with AddressSanitizer and UndefinedBehaviorSanitizer
  on Linux and Windows. CI also builds and tests with ThreadSanitizer on Linux. Release builds use the hardening
  flags of `cmake/icl/IclHardening.cmake`. On Linux these are stack protection, control-flow protection, RELRO
  and now-binding. On Windows they are `/GS /guard:cf /sdl` and the matching linker flags.
- **Static analysis** runs nightly. The tools are clang-tidy, MSVC Code Analysis and CodeQL
  ([Static analysis](static-analysis.md)).
- **Supply chain.** The project pins Actions to commit SHAs. It pins the archives of the Qt kit and the Python tools
  by hash. Every release has an SBOM, signatures and build-provenance attestations. The dependency diff scan
  checks a pull request that changes a dependency ([CI](ci.md), [Releasing](releasing.md)).

## What it does not defend against

- **A hostile network.** Because ARINC 615A over TFTP has no authentication and no encryption, anything that can
  reach the loader's UDP ports can pose as a target. Anything on the path can read or change a load.
  The loader tells the operator what the target reported. It does not decide that a target is genuine.
- **A hostile operator.** The programs run with the operator's rights and write where the operator asks.
- **The standards' own limits.** A check value in a load detects damage, not tampering.
- **Qt and the operating system.** The packages contain Qt as shared libraries. To keep them current, a new
  release is necessary each time Qt publishes a fix.

A report that depends on one of these is a limit of the protocol or of the setting. It is not a flaw in this code
([SECURITY.md](../SECURITY.md), "What counts").
