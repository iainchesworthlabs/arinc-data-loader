# Architecture

## The shape

```text
            +--------------------------------------+
            |  application (Qt 6.12, apps/app)     |
            +------------------+-------------------+
                               |
                    +----------v-----------+
                    | adl::arinc615a_runner|  drives the engines over the platform
                    +-----+-----------+----+
                          |           |
          +---------------v--+   +----v-----------------+
          | adl::arinc615a   |   |  adl::platform       |
          | codec and engine |   |  libs/platform       |
          | (sans-I/O)       |   |                      |
          +--------+---------+   |  files, memory,      |
                   |             |  threads, clock,     |
          +--------v---------+   |  UDP, queues         |
          | adl::arinc665    |   +----------------------+
          | libs/arinc665    |
          +------------------+

   adl::arinc615a_target (libs/arinc615a_target): the target's side of 615A, sans-I/O, over adl::arinc615a and
   adl::arinc665; the runner drives it too
   adl::target_reference (libs/target_reference): an example equipment for the target; adl_target (apps/target)
   and the Zephyr and FreeRTOS examples (examples/) are built on it
   adl::slot_target (libs/slot_target): a target with one image in one flash slot; the ESP-IDF component
   (esp-idf/adl) is built on it
   adl::media_tree (libs/media_tree): members <-> a directory tree, over adl::arinc665
   adl::loader_core (libs/loader_core): what the loader does without a window and without Qt (the media
   set on disk and its check, the folder a download is written into, the target's address, one operation
   made and run against a target, the record of an operation and the file it is written as), over the libraries above; the application calls it
   adl::set_maker (libs/set_maker): the media set generator without a window and without Qt (a plan, the
   making of a set, the reading of one into facts), over adl::loader_core; the generator's window and the
   command adl_make_set build on it
   adl::loader_scenario (libs/loader_scenario): faults on purpose in the loader's engine, from a scenario file
   (the scenario, its reader and the player of the engine's FaultHook); not installed
   adl::samples (libs/samples): the sample sets; adl_write_payloads writes them out
   adl_load (apps/load): one operation on one target, or several at once with `serve`, with no window and no Qt,
   over adl::loader_core and the runner (and adl::loader_scenario, for `--scenario`); a library of its own
   (adl_load_cli) is the program, under a short main
   adl::arinc615a_mini (libs/arinc615a_mini): a second TFTP over the codec, for the tests' simulated
   target and the mock target's engine (libs/mock_target_core)
```

- **`libs/arinc665`** is the ARINC 665 library: loads, batches and media sets
  (written, read and verified), media labels, part numbers, CRCs and check values.
  It is GUI-free and platform-free. It includes no operating
  system header and nothing from Qt.
- **`libs/media_tree`** puts a media set on a disk. It writes the members of a set to a directory tree, with one
  directory for each member, and reads them back. It maps the backslash pathnames of the standard to native paths.
  It uses `std::filesystem`, which is the same on each platform, so it holds no platform code. So `adl::arinc665`
  stays free of file I/O.

  `adl::media_tree` refuses names that cannot be files on each platform. Because of this, a different system can
  read a tree that one system writes. It does not overwrite anything and does not follow a link.
- **`libs/loader_core`** is what the loader does that is not showing a window. It has no Qt. It has these parts:

  - a media set on disk, read and checked into a report (`check_media_set`)
  - the index of its files and the `FileSource` that an upload reads them through
  - the `DNLD_DATA_<THW_ID_POS>_<number>` folder where a download writes its files
  - the target's address
  - one operation: an `OperationPlan` of what the operator selected, and `run_operation`. It runs through the host's sockets with the operator's `OperationGate`. It returns a result and a reason

  `run_operation` holds the loader's control port for the one operation. So two of them cannot share port 59 on one
  address. The `OperationPool` (`operation_pool.hpp`) holds the port one time and runs one operation for each
  target at the same time. Each operation has its own engine object and transfer sockets. The pool gives each
  datagram on the control port to the operation of the target that sent it.

  One address has one operation at a time. The pool drops a datagram from an address that has none, and it counts the
  datagram. The pool runs on the thread that calls its `step()`. It builds its results with the same `make_result` as
  `run_operation`.

  `libs/loader_core` also has the record of an operation (`OperationRecord`). It has the recorder that fills the record
  from what the engine reports (`OperationRecorder`, an `OperationListener` that logs in English, in the window's
  sentences). It also has the writer of the file that keeps the record ([the operation
  record](file-reference.md#the-operation-record)).

  The loader's application (`apps/app/core`) calls the first part. It puts what the part returns in the operator's
  words and in Qt's types. So a program with no window can do the same by the same rules. The window does not use the
  recorder. `libs/loader_core` is in the [development package](libraries.md).
- **`libs/set_maker`** is the media set generator without a window and without Qt. It is not in the development
  package.

  A `SetPlan` is what a person decides about a media set. It holds the files, the part numbers, the members and the
  check value types. It can also hold a batch and more than one load. `validate` holds a plan to the rules of the generator's window.

  `make_set` reads the files, builds the loads and the set, and writes the members to a folder adjacent to the set's
  place. Then it reads that folder back with `adl::loader_core::check_media_set` (the loader's own check). Only then
  does it move the folder into place. If a step fails, it removes what it wrote. Its failures are values. The window
  turns them into its words in 8 languages, and the command turns them into English.

  `inspect_set` reads a media set into the facts that a manifest or a comparison uses. The generator's window
  (`apps/media_gen/core`) and the command `adl_make_set` (`apps/make_set`) call `libs/set_maker`. So they
  cannot be different.
- **`libs/samples`** holds the sample loads and media sets as data. These are the golden scenario of
  `tests/golden/make_golden.py` and the ARINC 615 and Boeing 777 layouts of Appendix F. The tests build from it.

  **`apps/write_payloads`** also builds from it. This is the `adl_write_payloads` program. It writes the samples to a
  directory. You can then try other loaders on them.
- **`apps/mock`** is `adl_mock`, the mock target as a command. It has no window and no Qt. It is a function
  (`adl::mock::cli::run_command`) on `libs/mock_target_core`, with a command line, one line or one JSON object for
  each event, and exit codes. `main()` only calls the function. So the tests run it in a thread and put the loader's
  real engine against it.
- **`apps/load`** is the `adl_load` program. It does one ARINC 615A operation on one target, or FIND, with no window
  and no Qt, for scripts and other programs ([the command](load-command.md)).

  It is a static library of its own, `adl_load_cli`, and a `main` that makes the real host. The library has the
  options, the events as JSON lines or plain lines, and the run function. The run function accepts a platform host
  and the streams that it writes to. The library is not exported and not installed, so that a test can run a full
  command on the fake platform. `adl::loader_core` does the work of an operation.

  `adl_load serve` is the one command that runs some operations at the same time. Its loop (`serve.cpp`) gets
  request lines from a `LineSource`. A `LineSource` is the program's standard input, read on a thread of its own
  (`stream_source.cpp`), or a test's script. The loop runs the requests on the `OperationPool` of the loader core. So
  one process holds the loader's control port for all of them.

  A `Preparer` (`preparer.cpp`) does what an upload reads before it can start, its media set. It runs on a thread of
  its own, so that a large set does not hold up the other operations.

  With `--scenario`, `adl_load` reads the file first, through the platform's file system. It gives the engine the
  player of `adl::loader_scenario` as its fault hook. The player writes each fault that it does as a `scenario_step`
  event. Without the option, the engine has no hook.

  As with the licence, `adl_load_cli` knows only a `ScenarioSource` (`scenario.hpp`), a function from the host and the
  file's name to the faults of one operation. The `main` of the program gives it the source of this system
  (`adl_load_scenario`, on a desktop, which has the scenario libraries). A platform that has none gets a source
  that refuses the option with a sentence.

  The record of an operation includes the licence that the program had at that time. `adl_load_cli` knows only a `LicenceSource`
  (`licence.hpp`), a function from the host to the edition, the state and the number. So it and its tests build on
  each platform. The `main` of the program gives it the source that reads this computer's licence files
  (`adl_load_licence`, on a desktop, on `adl::licence_platform::stamp_of`). A platform with no licence files gets a
  source that reads none.
- **`libs/platform`** is the only place that knows which operating system this is. The program must have these things
  from the system: files, memory, threads and priorities, a clock, UDP sockets and message queues. The window runs the
  Pro tools as programs. Thus it must also have the means to start a different program and to tell it to stop. Each
  thing is a header in `libs/platform/interfaces/adl/platform/`, with one implementation for each platform adjacent to
  it. A `Host` collects the things, and the runner receives the `Host` (a real one from `make_host()`, or the fake in
  `tests/fake`).

  [Platform isolation](platform-isolation.md) has the rules. [Platform abstraction](platform-abstraction.md) has the
  design. It also says how each of 7 operating systems and 2 INTEGRITY ports gives each service. The INTEGRITY ports
  have [a page of their own](platform-ghs.md). Platform abstraction also says what the project verified and what it
  did not verify.
- **`libs/arinc615a`** is the ARINC 615A library, the data loader's side of the protocol. Its codec has the TFTP packets
  with their options (and the WAIT and ABORT messages). It also has the FIND packets and the 12 protocol files of
  section 6.4. The codec writes each of them into a buffer that the caller supplies. It reads each back as views over
  the bytes, and it checks each length.

  Its engine is **sans-I/O**. It is a set of state machines. The time and the bytes that arrive drive them. They
  return the bytes to send and the next time at which you must call them. The engine has no thread, socket,
  clock or file system in it.

  - `TftpTransfer` is one file transfer (client or server, sending or receiving).
  - `DataLoader` runs an Information, Upload or Download operation with some transfers at the same time. It has the
    time-outs and retries of Attachment 4 and the abort paths.
  - `FindClient` is FIND.

  The engine gets access to the files of an upload and a download through two small interfaces, `FileSource` and
  `FileSink`.

  The library is platform-free and allocates nothing of its own. The one exception is the value of a checksum, which
  `adl::arinc665` returns in a `std::vector`. The library has no `std::string` or `std::vector`, no exceptions and no
  `iostream`. It does not build an `adl::arinc665` model. It uses only the check value numbers and the checksums of
  that library.

  [ARINC 615A codec](arinc615a-codec.md) has the layouts. [ARINC 615A engine](arinc615a-engine.md) has the design and
  the decisions that the project made where the standard is unclear. [ARINC 615A coverage](arinc615a-coverage.md)
  goes through the standard section by section.
- **`libs/arinc615a_target`** is the target's side of the protocol, the equipment that is loaded
  ([the ARINC 615A target](arinc615a-target.md)). It answers FIND and does the Information, Upload and Download
  operations. It is sans-I/O, like the loader's engine. It checks each load against its header file and its Load CRC
  as the bytes arrive. Your equipment is a class that derives from `TargetApplication`.
- **`libs/target_reference`** is an example of that class. Its flash is a folder. It is not installed.
- **`libs/slot_target`** is a target with one program image in one flash slot, for a microcontroller. The board's rules
  and its flash are two interfaces. `esp-idf/adl` is the ESP-IDF component that uses it ([an ESP32 board as a
  target](esp32.md)). It is not installed.
- **`apps/target`** is `adl_target`, the example as a command ([the command](target-command.md)). It is not in the
  release packages.
- **`libs/arinc615a_mini`** is a second, independent TFTP implementation. It has lock-step blocks, the time-out and
  retry, the options that the loader uses, and WAIT and ABORT. It is plain on purpose. It builds on the codec. So
  the tests check the engine against a different reading of the standard and not against the engine itself.

  It uses the codec and the figures in `limits.hpp` (the time-outs, the retry count and the default block size). So
  the tests do not check those figures independently. It is the TFTP of the simulated target of `tests/engine` and of
  the mock target application.
- **`libs/mock_target_core`** is the logic of the mock target without a window and without Qt. It has the engine that
  behaves as an ARINC 615A target (`MockEngine`, event-driven and single-threaded, speaking through the `TargetLink`
  seam). It also has the link that runs the engine through the platform's UDP sockets.

  The library is not installed and not in the `adl` package. The mock target application runs it on a worker thread.
  The tests run it against the loader's engine on the fake platform and through loopback sockets.
- **`libs/loader_scenario`** makes the loader misbehave on purpose, repeatably, so that a supplier can see how a target
  reacts. A scenario is an ordered list of steps. Each step says when it is in effect, which of the loader's datagrams it changes, and what it does to them.

  A step can drop a datagram. It can send a datagram two times or late. It can change a byte, a check value or
  the length. It can answer with an ERROR, WAIT or ABORT. It can abort at a selected moment. It can go silent.

  The `Player` runs a scenario through the `FaultHook` of the engine
  (`libs/arinc615a/include/adl/arinc615a/fault_hook.hpp`). The hook is the only place where the engine knows of
  faults. The top level of the file, the reading of `when` and the random numbers come from `libs/scenario_base`. The
  scenario file of the mock target shares them. The `on`, `count` and `do` of a step, and the player, are the loader's
  own.

  The library has no Qt and no platform code. It is on a desktop only (the reader uses the strict JSON reader of the
  licence library). It is not part of the installed `adl` package.
- **`libs/mock_scenario`** is the scenario of the mock target. It is a file that says which fault occurs when. The
  time is the nth request, the nth status file, or a time since the operation started. The fault can be each fault that
  the mock target has. It can also be a delay. It can also be a fault on a datagram that the target sends (lost,
  repeated, late or reordered).

  The library reads the file on the shared reader of `libs/scenario_base` and writes it back in one form. It also has
  a `ScenarioPlayer`, which is the `FaultPlan` that the engine asks.

  The engine knows nothing of files or seeds. `adl/mock/fault_plan.hpp`, in `libs/mock_target_core`, is the interface.
  It uses the engine's own terms: wait, refuse, drop a status file, abort, go silent, corrupt, incorrect check value.
  For each datagram that the engine is about to send, the terms are send, drop, repeat, delay or hold.

  The library is a desktop library, like the licence library that it reads JSON with. It is not installed. `adl_mock`
  and the window of the mock target accept a scenario through it.
- **`libs/arinc615a_runner`** is the thin layer that is the only 615A code that calls the platform. It opens the
  sockets that the engine requests. It waits on all of them from one thread with `Network::wait_readable`. It reads
  the platform's monotonic clock. It runs what the engine answers. Its `serve()` does the same for a target. It
  also has a `FileSource` and a `FileSink` on a directory of the platform's files.

  This makes the engine portable to an RTOS: a port replaces the runner. It also makes the engine testable without a
  network. The tests replace the platform with the fake, and they replace the target with a simulated one.
- **`libs/licence`** reads and judges a licence file. It handles these things:

  - the signed envelope (Ed25519, by Monocypher in `third_party/monocypher`)
  - the payload
  - the state that a licence is in (none, valid, expiring, grace, expired, not yet valid, clock suspect or invalid)
  - what the licence grants
  - the clock check
  - the revocation list

  The library is GUI-free and platform-free. It reads no clock and does not ask the computer's name, so the caller
  passes them in. It gets access to files only through a small interface of its own (`Files`, in `store.hpp`) that the caller
  fills in. So the tests check each state, a full disk included.

  On top of that interface is the store. The store has these parts:

  - the licence files of a user's folder and of a folder that an administrator keeps. There are a maximum of 64 of
    each, in name order. The best one wins
  - importing a file (never replacing one)
  - removing one from the user's folder
  - the signed revocation lists found adjacent to the licences
  - the clock file

  The library is on a desktop only. It is not part of the installed `adl` package. The 3 Qt applications link it,
  through the licence model of `libs/ui`. `adl::ui::LicenceModel` words the licence for the windows and keeps the
  Licence dialog, the notice, the edition chip and the Support dialog current. `adl_write_payloads` does not link the
  library. Nothing a program does depends on a licence: the windows show what it says and switch nothing off.

  Signing is a separate target (`adl_licence_sign`) for the owner's tool and the tests. The published test key is also
  a separate target (`adl_licence_test_keys`). No program links the two. The library uses no product name but not in
  `product.hpp`, `trusted_keys.cpp` and `revocations_release.cpp`. Because of this, it can move into a repository that
  more than one product shares.

  Its strict JSON reader (no repeated key, no comment, no trailing comma, UTF-8 only, 8 levels deep) is also public as
  `adl/licence/json.hpp` (`adl::licence::json`). It is for the other files of this repository that must mean one thing
  to each reader, such as a scenario file.

  The library also holds the manifest of a companion (`adl/licence/companion.hpp`, namespace
  `adl::licence::companion`). A companion is the folder of Pro programs that a window can start. `companion.json`
  lists each file with its size and SHA-512. `companion.sig` signs that list with the purpose `companion`. The library
  reads the manifest and the payload of the signature, and calculates the SHA-512 with Monocypher. It checks the two
  files in the order of section 5.3 of the plan, steps 1 to 5. The plan is `docs/plan/companion-seam.md`, which is not
  published. It does this on bytes. The answer is a reason (`Reason`: `signature_missing`, `needs_newer_window`,
  `signature_invalid`, `key_withdrawn`, `manifest_invalid`, `wrong_system`, `files_differ`, and two more), with what
  was compared. `builtin_keys()` holds no key of the purpose `companion`, and it will not hold one. The keys that sign
  companions are in a signed list (`adl/licence/companion_keys.hpp`, namespace `adl::licence::companion_keys`). The
  list is two files, `companion-keys.json` and `companion-keys.sig`, with the purpose `companion-keys`. A key of the
  purpose `companion-root` signs the list, and `builtin_root_keys()` holds those keys (`root-a` and `root-b`). The
  library reads and writes the list, its payload and the file of the highest serial seen, and checks the two files
  on bytes (`check_key_list`). A new list adds, replaces or withdraws a key, with no new release. Only a change of a
  root key must have a release. The answer of the check is a reason (`list_missing`, `signature_missing`,
  `unreadable`, `needs_newer_window`, `signature_invalid`, `root_key_withdrawn`, `list_invalid`, `rolled_back`). The
  test keys `test-companion` and `test-companion-root` are in `adl_licence_test_keys`.
- **`libs/companion`** is the remaining part of the companion seam that uses files and programs, with no Qt. It is
  under the GPL alone, because it uses `adl::platform`, on a desktop only, and it is not part of the installed `adl`
  package. Its parts:
  - `folder.hpp`, step 6 of the check. `adl::companion::check_folder` reads `companion.json` and `companion.sig`
    through `adl::platform::FileSystem` and gives the bytes to the library above. Then it compares each listed file
    with its size and SHA-512. It also looks for a file that the list does not hold. `check_file` is the same for one
    file, for the program that is about to start.
  - `search.hpp`, where a window looks (`roots_for`, `search`, `offer_for`). The two roots are `companions` adjacent
    to the window's program and `companions` in the user's data folder. If `ADL_SETTINGS_DIR` is set, the only root is
    `companions` in that folder. At most 16 folders are looked at, entries that start with a dot are skipped, and the
    same `id` in a second root is `shadowed`. If the trust list has no key of the purpose `companion`, the library
    searches nothing. For a window that has a root key and no valid list, `search_without_keys` lists each companion
    folder as `keys_unavailable`.
  - `keylist.hpp`, where a window finds the list of signing keys and which list it uses (`key_list_places_for`,
    `choose_key_list`, `remember_key_list`). The two places are a companion's folder and the user's data folder (the
    settings folder with `ADL_SETTINGS_DIR`). The library uses the valid list with the highest serial. It ignores a
    list with a lower serial than the highest that it knows (`companion-keys-seen.json`, which only a window writes).
    Each list that it does not use has its reason.
  - `runner.hpp`, one call of a role (`Runner::run`) on the thread that calls it. It repeats steps 1 to 6 and asks
    `<tool> --version` one time for each tool. It calculates the hash of the program again immediately before each
    start. It starts the program through `adl::platform::Processes`, with a fixed list of arguments (`commands.hpp`),
    in a working folder for that call. It reads the two streams with `lines.hpp`, where a line is 1 MiB at most. It
    holds the output to the contract of `events.hpp`. The first event is `started`, with an `events` number that the
    window knows. The last event is `finished`, and its `exit_code` is that of the program. A report keeps the last
    2,000 events and the first 64 KiB of standard error. `Runner::stop` asks the program to stop, and a second call
    ends it. One call runs at a time. `summary.hpp` reads the keys that a window shows from the events of
    `adl_records keep` and `audit`, and `adl_rig run`. `roles.hpp` has the roles, the exit codes of the Pro tools and
    the `reason` words that a window has sentences for.
  - `system.hpp`, made by CMake from the platform and the processor: which `system` a manifest must name to be for
    this build.

  The loader's window links the library (`CompanionModel`, `apps/app/core`, [the application](app.md#the-pro-tools-and-the-record-of-an-operation)). The media set generator and the mock target do not.
- **`libs/licence_platform`** is the part of the licence work that is this product's. It has the `Files` interface of
  the store, filled in with `adl::platform::FileSystem`. It also has the folders where ARINC Data Loader keeps its
  licences and its clock file. They are below the platform's user and machine folders, or below `ADL_SETTINGS_DIR`. A
  program passes `ADL_SETTINGS_DIR` in, so that a test does not read a real licence.

  It also reads that variable for the programs without Qt (`environment_variable`, which `adl_licence` and `adl_load`
  use). This is the one part that is different between systems, so CMake compiles `os/<platform>/environment.cpp`,
  selected by the name of the platform. It is here and not in `adl::platform`. A platform function must have an
  implementation on each platform, the real-time ones included. Only a program with a file system reads a licence.

  The library is under the GPL alone, because it uses `adl::platform`. `libs/licence` is also offered under the BSD
  2-Clause licence ([licensing](licensing.md)). `libs/licence_platform` is on a desktop only, and it is not part of the
  installed `adl` package. The 3 Qt applications link it (through the licence model of `libs/ui`).
- **`libs/licence_cli`** holds the commands of `adl_licence`: `show`, `import`, `remove` and `verify`, on the store
  and `libs/licence_platform`. `adl::licence_cli::run` accepts the command line and an `Environment` (the files, the
  folders, the time, the computer's name and the keys). It writes to two streams. So a test gives it files in memory, a
  clock of its own and the published test key. `SystemEnvironment` fills in the `Environment` from this computer.

  The library links `adl::licence` and no signing code, so no program that ships holds a key or the test key. It is
  under the GPL alone and on a desktop only. It is not part of the installed `adl` package.
- **`apps/licence`** is the `adl_licence` program around those commands. It gets its arguments through
  `adl::platform::arguments`. It reads one environment variable, `ADL_SETTINGS_DIR`, through
  `adl::licence_platform::environment_variable`. The target is `adl_licence_program`, because `adl_licence` is the
  library of the licence. The file is `adl_licence`.

  A program of the tests, `adl_licence_test_program`, runs the same commands with the test key and a clock that the
  test sets. The build does not install it.
- **`tools/licence`** is the owner's licence tool (`adl_licence_owner`). It makes a signing key, issues a licence
  file, checks a file and writes a revocation list. It signs the manifest of a companion. It also writes, checks and
  signs the list of the keys that sign companions. It builds on `adl::licence`, `adl::licence_sign`, the test key and
  the standard library, and on nothing else of this repository.

  The build makes it with the other tools and does not install it. A package check fails a release that holds it.
  Its entry point is the one part that is different between systems. CMake picks the entry point by the name of the
  platform ([the tool](licence-owner-tool.md)).
- **`libs/scenario_base`** has the parts that are the same in the scenario files of the mock target and of the loader. It has
  these parts:

  - the random numbers. They use SplitMix64, with integer arithmetic only. So a seed gives the same numbers on each
    system, and a run with faults repeats
  - the reading of the top level of a file and of the shape of its steps. It uses the strict JSON reader of the
    licence library (`adl/licence/json.hpp`)

  It is a desktop library, like the licence library that it reads with, and it is not installed. The 2 types of
  scenario build on it and add their own actions.
- **`apps/app`**, **`apps/media_gen`** and **`apps/mock_target`** are the Qt 6.12 applications. They are thin layers
  on the libraries:

  - a window to select a media set, run FIND, pick a target and run the Information, Upload and Download operations
  - a generator for the media set that those operations load
  - a mock target through real sockets

  The engine runs on a thread of its own (the runner blocks). It reports to the window through queued signals. An
  atomic flag that the runner polls aborts the engine. The `core/` of each application is its logic without a window.
  The tests run it headless. Each `qml/` is its view.

  **`libs/ui`** is the shared design system and window chrome for all three. The build compiles the same QML source
  into the module of each application. Only these directories use Qt. The applications build when `ADL_BUILD_APP` is
  on. The default is on for a desktop where CMake finds Qt 6.12.

  [The application](app.md) has the threading, what it shows and what it does not do at this
  time. [The design overhaul](design-overhaul.md) has the human-factors analysis behind the 3
  windows.

A library does not depend on one above it. `adl::arinc665` does not link
`adl::platform`. Only a library that uses the system links it.

## The embedded direction

The roadmap includes a build of the loader library for VxWorks 178C. The design of the platform layer includes this
build:

- a platform is a directory and a branch in the selector
- the interfaces are sufficiently small for an RTOS with a flash file system or with none
- memory comes from buffers that the caller supplies, an arena and a block pool
- priorities are abstract
- time and bytes drive the engine, not threads
- nothing throws

The statement "no allocation after start-up" continues to be not true, because the ARINC 665 model types hold
`std::string` and `std::vector`. [Platform abstraction](platform-abstraction.md#area-2-memory-memoryhpp) says where
the allocation is and what the route is to remove it.

## Targets and names

| Directory | Target | Alias | Namespace | Headers |
| --- | --- | --- | --- | --- |
| `libs/arinc665` | `adl_arinc665` | `adl::arinc665` | `adl::arinc665` | `adl/arinc665/*.hpp` |
| `libs/media_tree` | `adl_media_tree` | `adl::media_tree` | `adl::media_tree` | `adl/media_tree/*.hpp` |
| `libs/loader_core` | `adl_loader_core` | `adl::loader_core` | `adl::loader_core` | `adl/loader_core/*.hpp` |
| `libs/samples` | `adl_samples` | `adl::samples` | `adl::samples` | `adl/samples/*.hpp` |
| `libs/arinc615a` | `adl_arinc615a` | `adl::arinc615a` | `adl::arinc615a` | `adl/arinc615a/*.hpp` |
| `libs/arinc615a_target` | `adl_arinc615a_target` | `adl::arinc615a_target` | `adl::arinc615a` | `adl/arinc615a/target.hpp` |
| `libs/arinc615a_runner` | `adl_arinc615a_runner` | `adl::arinc615a_runner` | `adl::arinc615a` | `adl/arinc615a/runner.hpp`, `target_runner.hpp`, `directory_files.hpp` |
| `libs/target_reference` | `adl_target_reference` | `adl::target_reference` | `adl::target_reference` | `adl/target_reference/*.hpp` |
| `libs/slot_target` | `adl_slot_target` | `adl::slot_target` | `adl::slot_target` | `adl/slot_target/*.hpp` |
| `libs/set_maker` | `adl_set_maker` | `adl::set_maker` | `adl::set_maker` | `adl/set_maker/*.hpp` |
| `libs/loader_scenario` | `adl_loader_scenario` | `adl::loader_scenario` | `adl::loader_scenario` | `adl/loader_scenario/*.hpp` |
| `libs/arinc615a_mini` | `adl_arinc615a_mini` | `adl::arinc615a_mini` | `adl::arinc615a_mini` | `adl/arinc615a_mini/*.hpp` |
| `libs/licence_platform` | `adl_licence_platform` | `adl::licence_platform` | `adl::licence_platform` | `adl/licence_platform/*.hpp` |
| `libs/licence_cli` | `adl_licence_cli` | `adl::licence_cli` | `adl::licence_cli` | `adl/licence_cli/*.hpp` |
| `libs/companion` | `adl_companion` | `adl::companion` | `adl::companion` | `adl/companion/*.hpp` |
| `libs/licence` | `adl_licence` (with `adl_licence_sign` and `adl_licence_test_keys`) | `adl::licence` (and `adl::licence_sign`, `adl::licence_test_keys`) | `adl::licence` | `adl/licence/*.hpp` |
| `libs/scenario_base` | `adl_scenario_base` | `adl::scenario_base` | `adl::scenario` | `adl/scenario/*.hpp` |
| `apps/app/core` | `adl_app_core` | `adl::app_core` | `adl::app` | `adl/app/*.hpp` |
| `apps/media_gen/core` | `adl_gen_core` | `adl::gen_core` | `adl::gen` | `adl/gen/*.hpp` |
| `libs/mock_target_core` | `adl_mock_target_core` | `adl::mock_target_core` | `adl::mock` | `adl/mock/*.hpp` |
| `libs/mock_scenario` | `adl_mock_scenario` | `adl::mock_scenario` | `adl::mock` | `adl/mock/scenario*.hpp` |
| `apps/mock` | `adl_mock_cli` | `adl::mock_cli` | `adl::mock::cli` | `adl/mock/cli/*.hpp` |
| `apps/load` | `adl_load_cli` | none | `adl::load` | `adl/load/*.hpp` |
| `apps/make_set` | `adl_make_set_cli` | `adl::make_set_cli` | `adl::make_set` | `adl/make_set/*.hpp` |
| `apps/target` | `adl_target_cli` | `adl::target_cli` | `adl::target_cli` | `adl/target_cli/*.hpp` |
| `apps/mock_target/core` | `adl_mock_core` | `adl::mock_core` | `adl::mock` | `adl/mock/model.hpp` |
| `libs/platform` | `adl_platform` | `adl::platform` | `adl::platform` | `adl/platform/*.hpp` |
| `libs/ui` | `adl_ui_message` | `adl::ui_message` | `adl::ui` | `adl/ui/message.hpp` |

The programs in the release packages are `adl_app`, `adl_media_gen`, `adl_mock_target`, `adl_mock`,
`adl_write_payloads`, `adl_make_set`, `adl_load` and `adl_licence`. The build also makes `adl_target` and the owner's
tool `adl_licence_owner`, which are not in the packages. The remaining part of `libs/ui` is not a library.
`cmake/AdlUi.cmake` adds its sources and QML to each of the 3 Qt applications.

Code includes a public header as `"adl/<library>/<name>.hpp"`. The include directory of a library is its `include/`
(or, for the platform, `interfaces/`). The build links the `adl::warnings`, `adl::sanitizers`, `adl::coverage` and
`adl::tracy` targets into each first-party target. The users of the libraries do not link them.

## Names in the code

The repository keeps the names that it has, and `.clang-tidy` states them (`readability-identifier-naming`, which the
nightly clang-tidy run checks). They are not the names of the organisation template. Where the two are different, the
convention of this repository applies to its code.

| Type | Case | Example |
| --- | --- | --- |
| Namespaces, functions, methods, variables, parameters | `snake_case` | `adl::arinc665::decode_header_file` |
| Classes, structs, enums, template parameters, type aliases | `PascalCase` | `MediaSetIndex`. A standard-library alias keeps its name (`value_type`) |
| Enumerators | `snake_case` | `CheckValueType::md5` |
| Constants, `constexpr` variables | `snake_case` | `sample_load_part_number` |
| Private and protected data members | `snake_case` with a trailing underscore | `current_language_` |

The classes that QML reads (`apps/*/core` and `libs/ui`) name their properties, signals, slots and invokable
functions in `camelCase`, which is the convention of QML. The roles of a list model use the `PascalCase` of Qt
(`SourcePathRole`). The `.clang-tidy` file in each of those directories lets a method use the two cases. A new
class has the same case as the classes around it.

## Command-line programs

A program that runs from a command line and opens no window follows these rules. Examples are `adl_write_payloads`,
`adl_mock`, `adl_make_set` and `adl_licence`. The rules are:

- **Its `main` gets its arguments from `adl::platform::arguments` and does not read `argv` itself.**
  `adl/platform/arguments.hpp` has it:
  `const std::vector<std::string> arguments = adl::platform::arguments(argc, argv);` is the first line. On Windows,
  `argv` is the command line narrowed to the system's code page. In that code page, the system has lost a folder or file
  named with a character not in the page (Japanese on a Western system). Nothing tells the program. `arguments` reads
  the command line of the process. It returns each argument as UTF-8, on each system, with the program name first, as
  `argv` has it.
- **A path comes from an argument with `adl::platform::path_from_utf8`**, not from `std::filesystem::path{argument}`.
  On Windows, that reads the bytes in the code page. It makes a different name without an error.
- **Text for the person comes from a path with `to_utf8(path.u8string())`** (`paths.hpp`), not `path.string()` or
  `path.generic_string()`. On Windows, those give the code page again. They throw for a character that is not in it.
- **`apps/make_set`** is `adl_make_set`. The program is `run_command` in a library of its own (`adl_make_set_cli`,
  not installed), so that the tests run it on temporary folders. `main.cpp` is only the call. It has no Qt. It is a
  desktop program, because it reads the description file with the strict JSON reader of the licence library
  (`adl/licence/json.hpp`). Only a desktop build has that reader. It writes JSON by hand
  (`json.hpp`): events, one line each, and the inspection document, one line.
- The three Qt programs get their arguments through Qt, which reads the command line itself, so this does not
  apply to them.

[Platform abstraction](platform-abstraction.md#the-programs-arguments-argumentshpp) has how each platform does it.

## Choices the libraries make

- **C++23, extensions off.** The build compiles each first-party target with warnings as
  errors (`cmake/CompilerWarnings.cmake`). Debug builds run with AddressSanitizer (and
  UBSan where the compiler has it).
- **Failures are values.** An operation that can fail returns
  `std::expected<T, adl::arinc665::Error>`. The platform layer returns `adl::platform::Result<T>`, and its interface
  is `noexcept` throughout. The 615A library uses `adl::arinc615a::Error`, and the tree writer uses
  `adl::media_tree::TreeError`.

  Nothing in the library throws for an expected failure. Running out of memory is not an expected failure. The model
  types hold `std::string` and `std::vector`, so the library continues to use the heap.
- **Nothing occurs before `main`.** The compiler calculates the CRC tables (`constexpr`). A call to
  `IntegrityChecker::make` selects a checker. The earlier design registered checkers in a factory from static
  initialisers. This depends on the order of initialisation of the translation units.
- **Closed sets are variants.** A `std::variant` holds the 5 check-value algorithms (3 CRCs, MD5 and SHA-1). So a
  selection at run time allocates no memory.
- **Values, not hierarchies.** The load model is plain types with defaulted
  comparison. There is no virtual `OutputStream`. Writing a file is a function
  that returns bytes. It is not a stream operator on a base class.
- **No `iostream` in `adl::arinc665`.** It accepts and returns spans of bytes. Files
  and sockets belong to the layers above: sockets through `adl::platform` and files
  through `adl::media_tree`. The library reads a media set from `MediaMember`s, and each member holds its files in
  memory. `adl::media_tree` gets them from a directory.
- **Three layers in the library.** The bottom layer is bytes: `WordWriter` and `WordReader` (private,
  `libs/arinc665/src/wire.hpp`), the CRCs, MD5 and SHA-1. In the layer above, each file format is a plain model type.
  Each type has an `encode_*` function and a `decode_*` function. The types are `HeaderFile`, `BatchFile`, `LoadsList`,
  `FilesList` and `BatchesList`. The top layer has the operations on more than one file: `build_load`/`verify_load` and
  `build_media_set`/`read_media_set`.
- **A decoder reads by pointer and checks what it reads.** A decoder checks lengths, pointers and
  CRCs before it believes a field. A damaged file is an `Error`, not undefined behaviour.
  `tests/unit/robustness_test.cpp` runs each decoder on each truncation and bit change of a
  good file.
- **"Must" is an error, "should" is a finding.** If the standard makes
  something necessary (a data file, a correct CRC), the operation fails. If the standard
  recommends something (a part number format, a file name), the work continues and a
  `Finding` names the section. A loader must read loads that are not
  perfect.

## From the earlier project

| Earlier | Now |
| --- | --- |
| `ARINC 665` static library (`ARINC_665::*`) | `adl::arinc665` |
| `ARINC 615A` static library (empty) | `adl::arinc615a` (the codec and the sans-I/O engine) and `adl::arinc615a_runner` |
| `IIntegrityChecker`, `IntegrityChecker_CRC<>`, `IntegrityCheckerFactory`, `Singleton` | `Crc<>`, `Md5`, `Sha1` and `IntegrityChecker::make`. The singleton no longer is there |
| `LoadCheck` | `CheckValueType` (the type) and `IntegrityChecker` (the calculation) |
| `GenericFile`, `UserSuppliedFile`, `DataFile`, `SupportFile` | `UserSuppliedFile`, `DataFile`, `SupportFile`, `ConfigLdrFile` and `ExcConfigLdrFile`, plain structs in `files.hpp`. `GenericFile` has no counterpart |
| `HeaderFile` | `HeaderFile` (the fields of the header file) with `encode_header_file` and `decode_header_file` |
| `Load` | `LoadSpec` (what a person decides), `Load` (the header, its bytes and the files), `build_load`, `verify_load` |
| `MediaSet`, `MediaSetMember` | `MediaSetSpec`, `MediaMember`, `MediaSet`, `build_media_set`, `read_media_set`, `LoadsList`, `FilesList` and `BatchesList` |
| C++/CLI MSTest project | Catch2, in `tests/unit` |

The earlier code is not in this repository. It did not do most of this. Its header file `OutputStream` did not
compile, and its pointers were placeholders. Writing a load to a directory returned `false`. The code declared MD5 and SHA-1
and did not write them. `adl::media_tree` writes a media set to a directory and reads one from it.

## The standards

Section numbers in comments
and tests refer to ARINC 665-3 and ARINC 615A-3. These standards are not in the repository
([docs/specs](specs/README.md)). [ARINC 665 coverage](arinc665-coverage.md) maps
the standard onto the code.
