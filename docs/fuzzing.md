# Fuzzing

*For developers. [CI](ci.md) describes what CI runs. [Testing](testing.md) describes the tests that a person writes by hand for the decoders.*

Everything that reads bytes from outside has a [libFuzzer](https://llvm.org/docs/LibFuzzer.html)
harness. The harnesses cover these inputs:

- the files of an ARINC 665 media set
- the packets and protocol files of ARINC 615A
- a licence file
- a scenario file
- the text of a target's address
- the description file of `adl_make_set`, and the members of a media set that `adl_make_set` inspects
- the command line of a program: the platform layer's split of it, its text conversions, and the options of `adl_load`

A decoder returns an error for a bad input and never crashes. The purpose of the fuzzers is to find the input for
which this is not true.

| Directory | Targets (`adl_fuzz_<name>`) |
| --- | --- |
| `libs/arinc665/fuzz` | `header_file` (a load's `.LUH`), `batch_file` (`.LUB`), `loads_list` (`LOADS.LUM`), `files_list` (`FILES.LUM`), `batches_list` (`BATCHES.LUM`). The harness also checks a decoded file against the standard and writes it back. |
| `libs/loader_core/fuzz` | `ipv4_address` (the text of a target's address, as an operator types it). The harness writes out a text that parses and parses it again. The result must be the same four numbers. |
| `libs/loader_scenario/fuzz` | `loader_scenario`: a scenario file ([the loader's faults on purpose](file-reference.md#loader-scenario-file)), read with the strict JSON reader and the reader's own checks. The harness writes out a file that it reads and reads it again. The result must be the same scenario. `tools/fuzz/make_seeds.py` writes the seeds: the guide's example, one step for each action, and files that the reader refuses. |
| `apps/load/fuzz` | `load_options` (the arguments of an `adl_load` command line, cut from the bytes at each NUL). The harness writes out a command line that the reader accepts and reads it again. The options must be the same. A test under the ordinary compilers also reads the seeds (`tests/load/options_seeds_test.cpp`). `serve_request` (the standard input of `adl_load serve`). The harness cuts the bytes into lines as the program cuts them, and skips a line that is longer than a short limit. It reads each other line as a request. The request must have the id that its line names. A `run` must give the same options when the harness writes it out and reads it again. The reader must say why when it refuses a line. `tests/load/request_test.cpp` reads the seeds. |
| `libs/set_maker/fuzz` | `description` (the bytes of a description file for `adl_make_set`). A text that is refused says why in a sentence. A text that is accepted is inside every limit of format 1 and passes the generator's rules. The harness writes it out as a canonical description that reads back as the same description. `inspect_set` (the files of a media set, as a list of files in a small container that `libs/set_maker/fuzz/checks.hpp` describes). What does not read as a media set is refused with a reason. What does read as a media set is inspected, and the harness writes the document of `adl_make_set inspect --json`. The strict JSON reader must read that document. A third target, `options`, is the command line of `adl_make_set` (one argument to a line). What cannot be used is refused with a sentence. What can be used is a command with its subject and only the options that belong to it. The build makes the harnesses from `apps/make_set`, where the reader is. Their checks are functions of `checks.hpp`. The test `make_set.fuzz` also runs these functions on every seed and every prefix of a seed. It also runs them on the disk path of `inspect` (each set seed is written out as a tree and read back). Because of this, a build with no Clang knows that the seeds are good. `tools/fuzz/make_seeds.py` writes the seeds: the guide's example description, a refusal of each kind, the golden media set of `tests/golden/make_golden.py` whole and in four wrong forms, and command lines that are right and wrong. |
| `libs/platform/fuzz` | `command_line` (the split of a Windows command line and the conversions between UTF-8 and UTF-16 in `libs/platform/detail/command_line.hpp`). The harness checks that the output is UTF-8, which converts to UTF-16 and back unchanged. The seeds are command lines, as UTF-16 with the low byte first. |
| `libs/arinc615a/fuzz` | `tftp_packet` (the datagrams of the TFTP dialogue, with the transfer options of a request or an option acknowledgement), `find` (a FIND packet), and one for each protocol file: `initialization_file`, `configuration_list`, `configuration_status`, `upload_request`, `upload_status`, `download_request`, `download_status`, `download_list`, `download_answer`. |
| `tools/licence/fuzz` | `owner`: what the owner's tool reads that is not a licence file ([the tool](licence-owner-tool.md)): a public key file (what is accepted is what the writer writes, and reads back as the same key), the words of a command line, a UTF-16 command line, a licence number and a key id. The seeds are written by `tools/fuzz/make_seeds.py`, as they have no golden data. |
| `libs/mock_target_core/fuzz` | `parse_options` (the command line of `adl_mock`, which is not bytes but comes from outside all the same: the input is the arguments with a line feed after each one, so its seeds are text; what is accepted is checked against the limits the usage text states, and an address that is read is written back as it was). The harness is kept here because the workflows look in `libs/*/fuzz`; the program it fuzzes is `apps/mock`. |
| `libs/mock_scenario/fuzz` | `scenario`: the input is the mock target's scenario file. A file that is refused says why in one line; one that is read is checked against the limits it states (an action goes with its trigger, a step that draws has a seed, every number in its range, `on` and `count` only with an action on datagrams), written and read again as the same scenario, and played for a few moments. The seeds are written by `tools/fuzz/make_seeds.py`, and the `mock.scenario` test replays them under the ordinary compilers too. |
| `libs/licence/fuzz` | `licence`: the signed envelope, the strict JSON reader, the licence payload, a revocation list, the clock file the store keeps and the dates, all from one input. What a reader accepts is written back and read again, and has to come out the same. The seeds are licence files and payloads signed with the published test key, and two clock files. |
| `libs/scenario_base/fuzz` | `envelope`: the input is a scenario file, read as the mock target's and as the loader's. It checks that a file that is refused says why in one line, and that one that is read keeps every number inside its limit, the steps numbered from 1, a seed for every step that draws, and nothing but the keys the kind named. The seeds are written by `tools/fuzz/make_seeds.py`, as they have no golden data, and the `scenario.base` test replays them under the ordinary compilers too. |
| `libs/licence_cli/fuzz` | `licence_cli`: the commands of `adl_licence` ([the command](user-guide/command-line.md#adl_licence)): a command line, one word to a tab, and the bytes of a file, which are put where each command can meet them (the file the line names, a licence file and a list of withdrawn licences in each folder, the clock file, and signed with the test key as a licence and as a list). Every run must end with the exit code 0, 1 or 2; `show` and `verify` must write nothing; nothing printed may hold a control character. The seeds are written by `tools/fuzz/make_seeds.py`: one for each command, from the golden licence files. |

A harness for a library is in `libs/<lib>/fuzz`. A harness for a tool of the repository is in `tools/<tool>/fuzz`. A
harness for a command is in `apps/<app>/fuzz`.

Each target has a directory of **seed inputs** (`corpus/<name>/`). The script
`python3 tools/fuzz/make_seeds.py` writes them from the golden data of the tests (`tests/golden`). There are two
exceptions. The seeds of `parse_options` are command lines, and they are written by hand. The `mock.cli` test also
replays them under the ordinary compilers. For the text of an address and for the command line of `adl_load`, the seeds
come from the lists in the script. Each target also has a directory of **regressions** (`regressions/<name>/`). The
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

A crash leaves the input in a file named `crash-<hash>`. Run the target on that file alone to see
the report again. The sanitizers abort on the first undefined behaviour (`-fno-sanitize-recover=all`).

## When a fuzzer finds something

Fix the decoder. Add the input that crashed it to `regressions/<name>/` beside its harness (`libs/<lib>/fuzz`,
`tools/<tool>/fuzz` or `apps/<app>/fuzz`) in the same pull request. After that, the pull request gate replays the
input. Give the file a name that says what it was (`truncated-option.bin`). Do not add the files that libFuzzer found if
they did not crash. The aim is to keep the seed corpus small and readable.

## In CI

- `Fuzz regression (Linux, Clang)` in `ci.yml` builds the `linux-fuzz` preset and runs the replay on
  every ready pull request and every queue entry. It is part of `CI Status`.
- `fuzz.yml` fuzzes each target for 60 seconds on every push to `develop` and for ten minutes each night. One run is
  active at a time, and at most one run waits.

  The workflow keeps the inputs that it finds in the Actions cache between runs. They are not committed.

  The nightly run is split into three **shards**. Each shard is a job of its own. It builds the harnesses and fuzzes
  every third of them in name order, ten minutes each. This way the run takes about two hours and a half, not five (27
  targets: nine to a shard, 90 minutes of fuzzing, and the build). The limit of a shard is 150 minutes, which holds 11
  targets. To add a shard, add one number to the list `strategy.matrix.shard` of `fuzz.yml`. A hosted job can run for 360
  minutes at most.

  A push to `develop` and a manual run use one shard. A manual run can ask for three. A shard keeps the inputs of its own
  targets in the Actions cache under a key of its own. A crash fails its shard and uploads the input as the
  `fuzz-crashes-shard-<n>` artifact.

  The last job of the workflow is named `Fuzz (Linux, Clang)`, as the one job was before. It ends with the result of all
  the shards. On the nightly run, it opens or updates one `nightly-analysis` issue, once and not for each shard. A shard
  that reaches its limit is cancelled, and that counts as a failure there.

- `clusterfuzzlite.yml` runs [ClusterFuzzLite](https://google.github.io/clusterfuzzlite/) on a ready pull
  request that changes `libs/`, `tools/licence/`, `cmake/` or the files in `.clusterfuzzlite/`. It builds the harnesses
  with AddressSanitizer and fuzzes them for ten minutes in total. It is not a required check.

  The build is
  `.clusterfuzzlite/build.sh` in the image of `.clusterfuzzlite/Dockerfile`. The image is the OSS-Fuzz base
  builder. The project pins it by digest, and Dependabot updates it. Its Clang is older than the Clang that the
  `linux-fuzz` preset uses. The script zips the seeds and regressions of each harness from `libs/*/fuzz` and
  `tools/*/fuzz`. `fuzz.yml` starts from the same directories. Because of this, the workflows build, seed and fuzz a
  harness in either place. ClusterFuzzLite chooses the sanitizer and passes it in `CFLAGS`, so the build sets
  `ADL_FUZZING_SANITIZERS` to an empty value.

  To try it before a push, build the image from a clean copy of
  the tracked files. If you do not use a clean copy, Docker also receives `build/`. Then run `compile` in the
  image:

  ```sh
  docker build -t adl-cflite -f .clusterfuzzlite/Dockerfile .
  docker run --rm -e SANITIZER=address -e FUZZING_ENGINE=libfuzzer -e ARCHITECTURE=x86_64 \
      -e FUZZING_LANGUAGE=c++ -v "$PWD/out:/out" -v "$PWD/work:/work" adl-cflite compile
  ```

Fuzzing is separate from the sanitizer and Tracy builds. Because libFuzzer has its own AddressSanitizer
runtime, you cannot combine `ADL_ENABLE_FUZZING` with `ICL_SANITIZERS`, Tracy or coverage.
