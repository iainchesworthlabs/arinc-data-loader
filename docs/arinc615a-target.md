# The ARINC 615A target

`adl::arinc615a_target` (`libs/arinc615a_target`) is the target's side of ARINC 615A-3: the equipment that is loaded. It answers FIND. It runs the Information, Upload and Download operations, with the two download modes. It serves one operation at a time, for as long as it runs.

The data loader's side is [the engine](arinc615a-engine.md). The two are built the same way.

Release 1.0.0-alpha.2 and newer have the target. Release 1.0.0-alpha.1 does not.

## What it is made of

| Part | Where | What it does |
| --- | --- | --- |
| `Target` | `adl/arinc615a/target.hpp` | The protocol. It is given the time and the datagrams that arrive. It answers with the datagrams to send. It has no socket, thread, clock or file system |
| `TargetApplication` | The same header | Your equipment. It says what it holds, accepts or refuses an operation, and installs a load |
| `serve()` | `adl/arinc615a/target_runner.hpp`, in `adl::arinc615a_runner` | Runs a `Target` through the sockets and clock of [the platform layer](platform-abstraction.md) |
| `ReferenceEquipment` | `libs/target_reference` | A `TargetApplication` that uses a folder as its flash. It is an example to start from |
| `SlotEquipment` | `libs/slot_target` | A `TargetApplication` for a microcontroller with one program image in flash ([an ESP32 board as a target](esp32.md)) |

The program [`adl_target`](target-command.md) and the examples for [Zephyr](https://github.com/iainchesworthlabs/arinc-data-loader/tree/develop/examples/zephyr) and [FreeRTOS](https://github.com/iainchesworthlabs/arinc-data-loader/tree/develop/examples/freertos) are `serve()` with `ReferenceEquipment`.

## What your equipment does

Write a class that derives from `TargetApplication`. Give the `Target` that class, a `FileSink` for the files of an upload and a `FileSource` for the files of a download.

When the `FileSink` refuses a file, its `IoFailure::reason` goes to the operator of the data loader. With no reason, the operator sees "could not store a file of the load".

| Call | When | What you return |
| --- | --- | --- |
| `on_operation_request` | A data loader asks for an operation | Accept, deny with a reason, not supported, or wait some seconds. The default is accept |
| `configuration` | An Information operation | The hardware and the parts it holds |
| `on_upload_request` | The list of loads arrives | Nothing, or a reason to refuse them |
| `on_load_header` | A load's header file arrives and is sound | Nothing, or a reason to refuse the load. Check here that the load is for your hardware |
| `install` | Each file of the load arrived and checks | Installed, failed, or pending |
| `abandon` | A load did not get that far | Nothing. Discard what you stored |
| `downloadable_files` | An operator defined download | The files you can give |
| `on_operation_end` | The operation ends | Nothing |
| `on_event` | Something occurs that you can log, for example a file arrives or a transfer fails | Nothing |

Return from each call quickly. The engine runs on one thread. Writing flash can continue for longer than the data loader waits (13 seconds). In that case, return `InstallResult::pending` from `install` and do the work somewhere else. The engine keeps sending status files. Call `Target::complete_install` when the work is done.

`Target::abort` gives up the operation that is in progress, for example when the equipment is about to lose power.

## What the engine checks

An upload is checked as it arrives, before `install` is called:

1. The header file decodes. Its length, pointers and Header File CRC are right.
2. Each file has the length, the 16-bit CRC and the check value that the header file records.
3. The Load CRC and the Load Check Value of the full load are right.

`adl::arinc665::StreamingLoadVerifier` does these checks and does not keep the files. The order of the files for the Load CRC is [a choice this project made](arinc665-coverage.md#places-the-standard-is-unclear), because the standard does not say.

The engine does not check who sent a load, and ARINC 615A has no procedure to say. Treat the network as trusted, or add that check in `on_load_header`.

## How it behaves

- While it works, it sends a status file at intervals of 3 seconds, and after each file. The first one says `accepted`.
- A second data loader that asks while an operation is in progress is told to wait 5 seconds.
- A file that fails to transfer is tried again (Attachment 4). In an upload, a second failure ends the operation. In a download, the file is reported as failed and the others are sent.
- An `ABORT` from the data loader stops the work. The target answers with a status file that contains the code.
- If the data loader stops answering the status files, the target ends the operation and waits for the next.

## Memory

All of the engine's memory is a workspace that you give it. `Target::workspace_bytes` says how large. With the default settings it is about 80 KB. The largest part is the buffer for a header file (32 KB). Make `max_header_file_bytes`, `max_protocol_file_bytes` and `max_block_size` smaller for a small system.

The one allocation is reading a load's header file, which builds the ARINC 665 model of it.

| Limit | Value |
| --- | --- |
| Loads in one upload | 16 |
| Files in one download | 64 |
| Characters in a text sent to the data loader | 254 |

## What has been run

| Where | What |
| --- | --- |
| The fake platform | The target against this project's data loader. The tests cover each operation, refusals, aborts from the two ends and a long installation. They also cover a link that loses, repeats and reorders datagrams (`tests/target`) |
| Loopback sockets | `adl_load` against `adl_target` on one computer (`tests/loopback/target_command_test.cpp`) |
| Zephyr's `native_sim` and the FreeRTOS POSIX simulator | `adl_load` against each example across a virtual Ethernet interface: FIND, three uploads, Information and the two types of download. CI runs this |
| An ESP32-S3 in Espressif's emulator | `adl_load` against [the ESP-IDF example](esp32.md): FIND, Information, uploads, wrong images and a power cut. CI runs this |
| libFuzzer | All datagrams, in all orders, on all sockets of the target (`libs/arinc615a_target/fuzz`, [Fuzzing](fuzzing.md)) |
| A different implementation, by hand | A data loader that this project did not write, against the target on Linux and on Zephyr's `native_sim` |

In the tests of this repository, this project wrote the two ends. Only the last row uses a data loader from someone else. [What has been checked](status.md#checked-against-another-implementation) says what passed and what did not run.
