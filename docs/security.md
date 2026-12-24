# Security and threat model

*For developers. [SECURITY.md](../SECURITY.md) tells you about how to report a problem. [Verifying a
release](verifying-releases.md) tells you about how to check a download.*

## What is protected

- The computer that the programs run on. A load, a media set or a message from a target must not cause the
  programs to read or write in directories that they did not receive. They must not make the programs run code that
  the author of the data selected.
- The equipment that runs the [target](arinc615a-target.md). A message from a data loader must not cause the example
  equipment to read or write in a folder other than its own. Your own equipment must check the names that it gets.
- The target's loads: the data that the loader sends is the file that the operator picked, unchanged.
- The release: a download is the file that the maintainer's workflow built from this repository.

## Where untrusted data comes in

| Entry | What arrives | Where it is parsed |
| --- | --- | --- |
| Media set files | ARINC 665 header, list and batch files, and the data files that they name | `libs/arinc665` |
| UDP from a target | TFTP packets and FIND replies | `libs/arinc615a` (codec), then the engine |
| Files a target sends | ARINC 615A protocol files: status, file lists, operator messages | `libs/arinc615a` (`protocol_files`) |
| UDP from a data loader, at a target | Requests, load lists, header files and the files of a load, and FIND requests | `libs/arinc615a_target`, with `libs/arinc615a` and `libs/arinc665` |
| File names | A name in a media set, a file list or a TFTP request | `adl::arinc665::is_portable_file_name` |
| Licence files | A licence and a list of withdrawn licences | `libs/licence` |
| Scenario and description files | The JSON files that `adl_load`, `adl_mock` and `adl_make_set` read | `libs/scenario_base`, `libs/loader_scenario`, `libs/mock_scenario`, `apps/make_set` |
| Command lines | The arguments of a program, and the requests of `adl_load serve` | `libs/platform`, `apps/load`, `apps/make_set`, `apps/mock` |
| The loader's own files | Preferences and saved settings that the programs write | `libs/ui` |

The sockets, and the files of a transfer, go through the platform layer (`libs/platform`,
[Platform isolation](platform-isolation.md)). `libs/media_tree` reads and writes a media set folder with the C++
standard library.

## What the code does about it

- **Decoders check before they read.** A codec returns an error for a short buffer, a length that does
  not fit and a value that is out of range. It does not throw ([Architecture](architecture.md)). The limits are
  the limits of the standards (`libs/arinc615a/include/adl/arinc615a/limits.hpp`).
- **A name is a name, not a path.** `is_portable_file_name` refuses separators, `.` and `..`, device
  names, alternate-data-stream colons and trailing dots and spaces. A name from a target cannot go out of the
  directory that the code joins it to, because of this check.
- **The project fuzzes the parsers.** There are 31 libFuzzer harnesses ([Fuzzing](fuzzing.md) lists them). The
  repository keeps the seeds and crash inputs. The harnesses cover these inputs:

    - the ARINC 665 files (5 harnesses)
    - the ARINC 615A packets and protocol files (11)
    - everything that arrives at a target (1)
    - licence files, the commands of `adl_licence` and the owner's licence tool (3)
    - scenario files (3)
    - the descriptions, media sets and command line of `adl_make_set` (3)
    - the other command lines, requests and addresses (5)

- **Sanitizers and hardening.** CI builds and tests with AddressSanitizer on Linux and Windows. On Linux it also
  uses UndefinedBehaviorSanitizer and ThreadSanitizer. The build uses the hardening
  flags of `cmake/icl/IclHardening.cmake`. On Linux these are stack protection, control-flow protection, RELRO
  and now-binding. On Windows they are `/GS /guard:cf /sdl` and the related linker flags.
- **Static analysis** runs nightly. The tools are clang-tidy, MSVC Code Analysis and CodeQL
  ([Static analysis](static-analysis.md)).
- **Supply chain.** The project pins Actions to commit SHAs. It pins the archives of the Qt kit and the Python tools
  by hash. Each release has an SBOM, signatures and build-provenance attestations. The dependency diff scan checks a
  pull request that changes a dependency ([CI](ci.md), [Releasing](releasing.md)).

## What it does not defend against

- **A hostile network.** ARINC 615A over TFTP has no authentication and no encryption. Because of this, each program that can
  send to the loader's UDP ports can say that it is a target. Anything on the path can read or change a load.
  The loader tells the operator what the target reported. It does not decide that a target is what it says it is. The target
  library does not check who sent a load ([the target](arinc615a-target.md#what-the-engine-checks)).
- **A hostile operator.** The programs run with the operator's rights and write where the operator asks.
- **The standards' own limits.** A check value in a load detects damage, not tampering.
- **Qt and the operating system.** The packages contain Qt as shared libraries. To keep them current, a new
  release is necessary each time Qt publishes a fix.

A report about one of these is a limit of the protocol or of the setting. It is not a fault in this
code ([SECURITY.md](../SECURITY.md), "What counts").
