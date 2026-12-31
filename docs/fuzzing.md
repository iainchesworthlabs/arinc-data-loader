# Fuzzing

*For developers. [CI](ci.md) tells you what CI runs. [Testing](testing.md) describes the tests that a person writes by hand for the decoders.*

Everything that reads bytes from external sources has a
[libFuzzer](https://llvm.org/docs/LibFuzzer.html) harness. The harnesses cover these inputs:

- the files of an ARINC 665 media set
- the packets and protocol files of ARINC 615A
- everything that arrives at [a target](arinc615a-target.md)
- a licence file, the manifest of a companion with its signature, the `--json` output of a companion, and the input of the two licence tools (`adl_licence` and the tool of the owner)
- a scenario file
- the text of a target's address
- the description file of `adl_make_set`, and the members of a media set that `adl_make_set` inspects
- command lines: the platform layer's split and text conversions, the options of `adl_load`, `adl_make_set` and `adl_mock`, and the requests of `adl_load serve`

There are 33 harnesses.

A decoder returns an error for a bad input and does not crash. The purpose of the fuzzers is to find the input
for which this is not true.

| Directory | Targets (`adl_fuzz_<name>`) |
| --- | --- |
| `libs/arinc665/fuzz` | `header_file` (a load's `.LUH`), `batch_file` (`.LUB`), `loads_list` (`LOADS.LUM`), `files_list` (`FILES.LUM`), `batches_list` (`BATCHES.LUM`). The harness also checks a decoded file against the standard and writes it back. |
| `libs/loader_core/fuzz` | `ipv4_address` (the text of a target's address, as an operator types it). The harness writes out a text that parses and parses it again. The result must be the same four numbers. |
| `libs/loader_scenario/fuzz` | `loader_scenario`: a scenario file ([the loader's faults on purpose](file-reference.md#loader-scenario-file)), read with the strict JSON reader and the reader's own checks. The harness writes out a file that it reads and reads it again. The result must be the same scenario. `tools/fuzz/make_seeds.py` writes the seeds: the guide's example, one step for each action, and files that the reader refuses. |
| `apps/load/fuzz` | `load_options` (the arguments of an `adl_load` command line, cut from the bytes at each NUL). The harness writes out a command line that the reader accepts and reads it again. The options must be the same. A test with the ordinary compilers also reads the seeds (`tests/load/options_seeds_test.cpp`). `serve_request` (the standard input of `adl_load serve`). The harness cuts the bytes into lines as the program cuts them, and skips a line that is longer than a short limit. It reads each other line as a request. The request must have the id that its line names. A `run` must give the same options when the harness writes it out and reads it again. The reader must say why when it refuses a line. `tests/load/request_test.cpp` reads the seeds. |
| `libs/set_maker/fuzz` | `description` (the bytes of a description file for `adl_make_set`). A text that is refused says why in a sentence. A text that is accepted is in each limit of format 1 and passes the generator's rules. The harness writes it out as a canonical description that reads back as the same description. `inspect_set` (the files of a media set, as a list of files in a small container that `libs/set_maker/fuzz/checks.hpp` describes). What does not read as a media set is refused with a reason. What does read as a media set is inspected, and the harness writes the document of `adl_make_set inspect --json`. The strict JSON reader must read that document. A third target, `options`, is the command line of `adl_make_set` (one argument to a line). What cannot be used is refused with a sentence. What can be used is a command with its subject and only the options that belong to it. The build makes the harnesses from `apps/make_set`, where the reader is. Their checks are functions of `checks.hpp`. The test `make_set.fuzz` also runs these functions on each seed and each prefix of a seed. It also runs them on the disk path of `inspect` (each set seed is written out as a tree and read back). Because of this, a build with no Clang knows that the seeds are good. `tools/fuzz/make_seeds.py` writes the seeds. They are the guide's example description and a refusal of each type. They also include the golden media set of `tests/golden/make_golden.py`, in its correct form and in four incorrect forms. The last seeds are command lines that are correct and incorrect. |
| `libs/platform/fuzz` | `command_line` (the split of a Windows command line and the conversions between UTF-8 and UTF-16 in `libs/platform/detail/command_line.hpp`). The harness checks that the output is UTF-8, which converts to UTF-16 and back unchanged. The harness also cuts the bytes at each 0x1F into the arguments of a program. It uses the arguments that are UTF-8 without a NUL. From them it makes the command line for `CreateProcess` (`emit_command_line`, for `Processes::start` on Windows). It splits that line as the C run-time does, and checks that the arguments are the same. The seeds are command lines, as UTF-16 with the low byte first, and lists of arguments. |
| `libs/arinc615a/fuzz` | `tftp_packet` is the datagrams of the TFTP dialogue, with the transfer options of a request or an option acknowledgement. `find` is a FIND packet. There is one target for each protocol file: `initialization_file`, `configuration_list`, `configuration_status`, `upload_request`, `upload_status`, `download_request`, `download_status`, `download_list`, `download_answer`. |
| `libs/arinc615a_target/fuzz` | `target_datagrams` is everything that arrives at [a target](arinc615a-target.md): all datagrams, in all orders, on all of its sockets, with all times between them. |
| `libs/slot_target/fuzz` | `esp_image` is the start of an ESP-IDF image that [an ESP32 target](esp32.md) reads before it erases its flash. The harness makes rules from what it reads. An image must pass its own rules, and an image that cannot be read must be refused. |
| `tools/licence/fuzz` | `owner` covers what the owner's tool reads that is not a licence file ([the tool](licence-owner-tool.md)). The inputs are a public key file, the words of a command line, a UTF-16 command line, a licence number and a key id. The harness accepts a public key file when it is what the writer writes. That file reads back as the same key. `tools/fuzz/make_seeds.py` writes the seeds, because they have no golden data. |
| `libs/mock_target_core/fuzz` | `parse_options` is the command line of `adl_mock`. It is not bytes, but it comes from external sources all the same. The input is the arguments with a line feed after each one, so its seeds are text. The harness checks what the reader accepts against the limits that the usage text states. It writes an address that it reads back as it was. The harness is here because the workflows look in `libs/*/fuzz`. The program that it fuzzes is `apps/mock`. |
| `libs/mock_scenario/fuzz` | `scenario`: the input is the mock target's scenario file. A file that is refused says why in one line. The harness checks a file that it reads against the limits that the file states. An action goes with its trigger. A step that draws has a seed. Each number is in its range. `on` and `count` go only with an action on datagrams. The harness also writes the file and reads it again as the same scenario, and plays it for some moments. `tools/fuzz/make_seeds.py` writes the seeds, and the `mock.scenario` test replays them with the ordinary compilers too. |
| `libs/licence/fuzz` | `licence` reads one input as all of these. They are the signed envelope, the strict JSON reader, the licence payload, a revocation list, the clock file the store keeps and the dates. The harness writes what a reader accepts and reads it again. The result must be the same. The seeds are licence files and payloads signed with the published test key, and two clock files. |
| `libs/scenario_base/fuzz` | `envelope`: the input is a scenario file. The harness reads it as the mock target's file and as the loader's file. A file that is refused must say why in one line. A file that is read must keep each number in its limit. It must have the steps numbered from 1 and a seed for each step that draws. It has only the keys that the type names. `tools/fuzz/make_seeds.py` writes the seeds, because they have no golden data. The `scenario.base` test replays them with the ordinary compilers too. |
| `libs/licence/fuzz` (second target) | `companion` reads one input as the manifest of a companion (`companion.json`), as the file that signs it (`companion.sig`) and as the payload of that file (`docs/plan/companion-seam.md`, section 10). The signature keeps a fuzzer away from the manifest reader. For this reason, the harness also signs the bytes with the test key `test-companion` and checks the result as a window does. The paths in a manifest that the reader accepts must obey the rules for paths. No path is in the manifest two times, or two times with a difference of case only. Each program has a file, and each hash has the correct form. The manifest must pass the check for its own system and fail for a different system. A release must refuse it, because a key that the release does not know signed it. A manifest that is refused must give one of two reasons, which is the same one when it is signed. The harness also gives the bytes as a signature file with a correct manifest. It writes each payload that it can read, reads it again, and checks that the payload is the same. A payload made to name that manifest must pass. The seeds are the two golden companions (`tests/golden/golden_companion.hpp`: manifest, envelope and payload), a manifest for a newer window and a refused one for each reason, and some paths. `tools/fuzz/make_seeds.py` writes them. |
| `libs/licence/fuzz` (third target) | `companion_keys` reads one input as four things ([the plan](plan/companion-seam.md), section 5.6). They are the list of the keys that sign companions (`companion-keys.json`) and the file that signs it (`companion-keys.sig`). They are also the payload of that file, and the file of the highest serial. The signature keeps a fuzzer away from the list reader. For this reason, the harness also signs the bytes with the test root `test-companion-root` and checks the result as a window does. A list that the reader accepts must have a serial in range and 16 keys at most. The ids are lower-case and different from each other. The dates are in order, and the note is not too long. The harness writes the list and reads it again as the same list. The list must pass the check with its signature. It must fail the check for a release, which holds no test root. If its root does not have a test id, the program refuses it only when it names a test key. A list that is refused must give one of two reasons, which is the same one when it is signed. The harness also gives the bytes as a signature file against a list that is right, and as the payload behind a signature that holds. The seeds are the three golden lists (`tests/golden/golden_companion_keys.hpp`: list, envelope and payload). They also include a list for a newer window, a list that the reader refuses for each reason, and two files of the serial. `tools/fuzz/make_seeds.py` writes them. |
| `libs/companion/fuzz` | `events` reads what a companion writes with `--json` ([the plan](plan/companion-seam.md), section 6). The first byte of the input says how the remaining bytes are given to the line reader (pieces of 1 to 17 bytes, or all of them together) and how the program ended. The harness cuts the bytes into lines with a limit of 512 bytes (the window's is 1 MiB). It reads each line as an event, and holds the events to the contract: `started` first with a number of events the window knows, `finished` last. The lines must be the same for each division of the bytes into pieces. No line is longer than the limit. An event that the harness reads must have `event` first and a word for its name. A program that the system ended is not judged. The seeds are the lines of a full run of each role (keep, audit, run a plan), and one input for each procedure by which a program does not obey its contract. `tools/fuzz/make_seeds.py` writes them, and `tests/companion/fuzz_seeds_test.cpp` replays them with the ordinary compilers too. |
| `libs/licence_cli/fuzz` | `licence_cli` covers the commands of `adl_licence` ([the command](user-guide/command-line.md#adl_licence)). The input is a command line, with one word to a tab, and the bytes of a file. The harness puts the bytes where each command can read them. These places are the file that the line names, a licence file and a list of withdrawn licences in each folder, and the clock file. The harness also signs the bytes with the test key, as a licence and as a list. Each run must end with the exit code 0, 1 or 2. `show` and `verify` must write nothing. Nothing that a command prints can hold a control character. `tools/fuzz/make_seeds.py` writes the seeds, one for each command, from the golden licence files. |

A harness for a library is in `libs/<lib>/fuzz`. A harness for a tool of the repository is in `tools/<tool>/fuzz`. A
harness for a command is in `apps/<app>/fuzz`.

Each target has a directory of **seed inputs** (`corpus/<name>/`). The script
`python3 tools/fuzz/make_seeds.py` writes most of them. It gets them from the golden data of the tests
(`tests/golden`) and, for text inputs, from lists in the script. The script does not write the seeds of two targets:

- `parse_options`: the seeds are command lines that a person writes by hand. The `mock.cli` test also replays them
  with the ordinary compilers.
- `target_datagrams`: the repository holds one seed each for FIND, Information, Upload, Download and an operator's
  abort.

Each target also has a directory of **regressions** (`regressions/<name>/`). The
regressions are inputs that crashed the target before.

## Running them

The `linux-fuzz` preset builds the harnesses with Clang, libFuzzer, AddressSanitizer and UBSan. It builds the
libraries and the harnesses only, without Qt or the tests:

```sh
CC=clang CXX=clang++ cmake --preset linux-fuzz
cmake --build --preset linux-fuzz
ctest --preset linux-fuzz        # replays the seeds and the regressions once: seconds
```

To fuzz one target, give libFuzzer a directory for the inputs that it finds and the committed directories to
start from:

```sh
mkdir -p /tmp/work
build/linux-fuzz/bin/adl_fuzz_tftp_packet -max_total_time=300 /tmp/work \
    libs/arinc615a/fuzz/corpus/tftp_packet libs/arinc615a/fuzz/regressions/tftp_packet
```

A crash puts the input in a file with the name `crash-<hash>`. Run the target on that file alone to see
the report again. The sanitizers abort on the first undefined behaviour (`-fno-sanitize-recover=all`).

## When a fuzzer finds something

Fix the decoder. Add the input that crashed it to `regressions/<name>/` adjacent to its harness (`libs/<lib>/fuzz`,
`tools/<tool>/fuzz` or `apps/<app>/fuzz`) in the same pull request. After that, the pull request gate replays the input.
Give the file a name that says what it was (`truncated-option.bin`). Do not add the files that libFuzzer found if they
did not crash. The purpose is to keep the seed corpus small and readable.

## In CI

- `Fuzz regression (Linux, Clang)` in `ci.yml` builds the `linux-fuzz` preset and runs the replay on
  each ready pull request and each queue entry. It is part of `CI Status`.
- `fuzz.yml` fuzzes each target for 60 seconds on each push to `develop` and for ten minutes each night. One run is
  active at a time, and at most one run waits.

  The workflow keeps the inputs that it finds in the Actions cache between runs. They are not committed.

  The nightly run has three **shards**. Each shard is a job of its own. It builds the harnesses and fuzzes
  each third of them in name order, ten minutes each. Thus the run time is about two hours, not five.

  There are 33 targets, 11 to a shard. That is at most 110 minutes of fuzzing, and the build. The limit of a
  shard is 150 minutes, which holds 11 targets. To add a shard, add one number to the list `strategy.matrix.shard` of
  `fuzz.yml`. A hosted job can run for 360 minutes at most.

  A push to `develop` and a manual run use one shard. A manual run can request three. A shard keeps the inputs of its
  own targets in the Actions cache with a key of its own. A crash fails its shard and uploads the input as the
  `fuzz-crashes-shard-<n>` artifact.

  The last job of the workflow is `Fuzz (Linux, Clang)`, the name that the one job had before. It ends with the result
  of all the shards. On the nightly run, it opens or updates one `nightly-analysis` issue, one time and not for each
  shard. GitHub cancels a shard that gets to its limit, and that counts as a failure there.

- `clusterfuzzlite.yml` runs [ClusterFuzzLite](https://google.github.io/clusterfuzzlite/) on a ready pull
  request that changes `libs/`, `tools/licence/`, `cmake/`, the top-level `CMakeLists.txt`, the files in
  `.clusterfuzzlite/` or the workflow. It builds the harnesses
  with AddressSanitizer and fuzzes them for ten minutes in total. It is not a required check.

  The build is `.clusterfuzzlite/build.sh` in the image of `.clusterfuzzlite/Dockerfile`. The image is the OSS-Fuzz base
  builder. The project pins it by digest, and Dependabot updates it. Its Clang is older than the Clang that the
  `linux-fuzz` preset uses.

  The script zips the seeds and regressions of each harness from `libs/*/fuzz`, `tools/*/fuzz` and `apps/*/fuzz`.
  `fuzz.yml` starts from the same directories. Because of this, the workflows build, seed and fuzz a harness in each of
  these places. ClusterFuzzLite selects the sanitizer and passes it in `CFLAGS`, so the build sets
  `ADL_FUZZING_SANITIZERS` to an empty value.

  To try it before a push, build the image from a clean copy of
  the files in git. If you do not use a clean copy, Docker also receives `build/`. Then run `compile` in the
  image:

  ```sh
  docker build -t adl-cflite -f .clusterfuzzlite/Dockerfile .
  docker run --rm -e SANITIZER=address -e FUZZING_ENGINE=libfuzzer -e ARCHITECTURE=x86_64 \
      -e FUZZING_LANGUAGE=c++ -v "$PWD/out:/out" -v "$PWD/work:/work" adl-cflite compile
  ```

Fuzzing is separate from the sanitizer and Tracy builds. Because libFuzzer has its own AddressSanitizer
runtime, you cannot combine `ADL_ENABLE_FUZZING` with `ICL_SANITIZERS`, Tracy or coverage.
