# Platform abstraction

This page tells you what the loader must have from the system it runs on. These requirements are interfaces in
`libs/platform/interfaces/adl/platform/`, with one implementation for each operating system adjacent to them. This page
is the design. It covers the five areas (files, memory, threads and time, networking and message passing, and
processes). It says why each area has its shape and how each of the operating systems gives it. It also says what the
project knows to work and what it does not know to work.

The two Green Hills INTEGRITY ports have their own review: [the GHS review](platform-ghs.md). They have one because
the project wrote them against the vendor's source trees and not against its documentation. The code was not
compiled.

[Platform isolation](platform-isolation.md) gives the rule that keeps the operating
system out of the remaining part of the source. It also says how to add a platform. This
page says what a platform must give after you add it.

## What is verified, and what is a design

Make sure you understand this before you read more.

| Platform | Status | What that means |
| --- | --- | --- |
| Windows | **supported** | CI builds and tests it with MSVC: a Release build, and a build with AddressSanitizer. The release workflow builds and tests the Release preset. The maintainer also builds and tests it |
| Linux | **supported** | CI builds and tests it with GCC (Debug and Release). It also tests Clang builds with AddressSanitizer and UBSan, and with ThreadSanitizer. The maintainer also builds and tests it in a container (GCC 15, Debug with AddressSanitizer and UBSan, and Release) |
| macOS | **supported, not tried by hand** | The project wrote it to the same pattern as Linux. CI has a leg that builds and tests it (AppleClang, Release). It is not run on a Mac by hand. [Risks](#gaps-and-risks) lists the places where a correction will most possibly be necessary |
| QNX Neutrino | **port written** | The code is there (`libs/platform/qnx`, on top of the shared `posix/` sources). The selector refuses it unless you request it (`-DADL_ACCEPT_UNBUILT_PLATFORM=ON`). The Enterprise target example for QNX builds with QNX SDP 8.0. In a virtual machine, a data loader found that target, read its configuration, uploaded a load and downloaded a file. Nothing ran on a board |
| INTEGRITY 5.0.8 (GHS) | **unbuilt** | The code is there (`libs/platform/ghs508`, on top of `posix/`). It was not compiled against the INTEGRITY headers and not run. No GHS toolchain is there on this project's machines. [The GHS review](platform-ghs.md) lists the places where INTEGRITY's POSIX can be different |
| INTEGRITY-178B (GHS) | **unbuilt** | The code is there (`libs/platform/ghs178b`, a native port with semaphores, the virtual-clock time-out pattern and ipflite). It was not compiled. `Threading::spawn`, the `FileSystem` and `Processes::start` are `unsupported` on purpose. [The GHS review](platform-ghs.md) says why |
| VxWorks | **port written** | No code is there in this repository. The fragment is there to make the name known and to make the selector refuse a build with an explanation. The Enterprise target example for VxWorks has a port of its own. It builds with the VxWorks SDK for the Raspberry Pi 4. It did not run |
| FreeRTOS | **experimental** | CI builds it and runs the conformance suite and the 615A engine tests on the kernel's POSIX simulator port. The kernel is the real one, in a Linux process. It has lwIP's UDP sockets through its loopback interface and littlefs on a RAM block device (`libs/platform/freertos`, `tests/platform/freertos`). [What was and was not verified](#the-freertos-and-zephyr-ports) |
| Zephyr | **experimental** | CI builds it and runs the conformance suite and the 615A engine tests on Zephyr's `native_sim` board. That is Zephyr's own kernel, its IPv4/UDP stack (through its loopback interface) and littlefs on simulated flash, as a host process (`libs/platform/zephyr`, `tests/platform/zephyr`). [What was and was not verified](#the-freertos-and-zephyr-ports) |

*Experimental* is a status of its own. It is more than unbuilt code, because the code compiles and a test suite
passes on it in CI. It is less than the desktops' supported status, because what ran is a simulator. A simulator has no
priorities against real interrupts, no real link and no real flash.

The fragment says `experimental`. The selector
builds nothing for it from the top-level project. A project of its own builds the image of an RTOS
([Selecting a platform](#selecting-a-platform)).

The project builds and tests only the three desktops on their own hardware. FreeRTOS and Zephyr run on
simulators. For QNX, VxWorks and the INTEGRITY ports, this page says what the operating system offers. The page gives
this as the project understands it from the documentation.
[The GHS review](platform-ghs.md) reviews the two INTEGRITY ports against the supplied source trees.

Each such statement is a claim. Check each claim against the vendor's headers when you compile a port. The tables mark
where the page is unsure. The FreeRTOS and Zephyr columns below were claims before the project wrote those ports. [The
section on them](#the-freertos-and-zephyr-ports) says where the code is different from what the tables proposed.

At first, the project shipped QNX as unbuilt code and the other three as designs. QNX is POSIX, so a port is some
hundred lines on top of what the desktops share. A port for VxWorks, FreeRTOS or Zephyr must have a special
configuration. The configuration is VxWorks 178C's permitted API subset, FreeRTOS's selection of network stack and
file system, or Zephyr's Kconfig. The project did not have that configuration.

The Green Hills INTEGRITY ports (5.0.8 on the POSIX sources, 178B native) followed when their source trees became
available. [The GHS review](platform-ghs.md) describes them. Then the project wrote FreeRTOS and Zephyr against the
one configuration that a simulator gives for each. The two are experimental. The VxWorks port is in the Enterprise
target example. It builds, and it did not run.

## What 615A asks of a platform

The project read this list from `docs/specs/615A-3.pdf`. The section numbers are the numbers of that document. This
section quotes nothing.

- **UDP over IPv4 and nothing else** (5.3.1). TFTP (RFC 1350) runs on UDP. All
  TFTP uses **port 59** (5.3.2.3.2). FIND uses **port 1001**. FIND sends a broadcast
  request and receives unicast answers (5.3.3, Attachment 3).
- A "port" option can move
  the *loader's* control port to 49152 or above for one operation (5.3.2.3.8.6).
  The target's control port stays 59.
- An AFDX network has no broadcast (Appendix E). On such a network, FIND
  is a series of unicast sends.
- **The loader is a TFTP client and also a TFTP server** (5.4, 6.3). It reads the
  target's `.LCI`, `.LUI` or `.LND` file as a client. Then it *serves* the target's
  reads of header and data files. It also receives the target's *writes* of status
  files (`.LCS`, `.LUS`, `.LNS`) and of downloaded data. All of this uses the loader's own control
  port.
- As a result, one process listens on a port and runs some transfers at the same time. Section 6.3.2 permits a copy of
  the upload thread for a parallel load. The loader binds a socket to a selected port. Each transfer gets a socket of
  its own on an ephemeral port. One thread must wait on all of them.
- **Time-outs are the protocol's reliability** (Attachment 4). The protocol uses these time-outs:
    - a TFTP time-out of 2 s with one retry
    - a data-load protocol time-out of 13 s between the end of a transfer and the start of the next transfer
    - a WAIT of a maximum of 65535 s (5.3.2.3.4)
    - a target "exception timer" of a maximum of 65535 s of silence (6.4.3)

    The platform must give a monotonic clock that does not step. It must also give a procedure to sleep.

- **Blocks of a maximum of 65464 bytes** (RFC 2348, which 5.3.2.3.8.1 uses). So a datagram can have a maximum of 65468
  bytes. The system handles IP fragmentation.
- **The loader reads files at the offsets TFTP requests and writes them as blocks arrive.**
  A download makes a directory `DNLD_DATA_<THW_ID_POS>_<n>`. A download can also write a
  `DNLD_INFO_...` file (5.4.4.3). So the platform must make directories and refuse to
  overwrite.
- **The standard says nothing about threads, memory or priorities.** This project makes those
  decisions. The targets that the project wants to support are the reason for them.

## The shape

```text
  application / runner              engine (sans-I/O core)            platform
  ────────────────────              ──────────────────────            ────────
  owns a Host&               ──►   protocol state machines:
  waits on sockets, a timer         (now, bytes received) in,
  and a queue                       (bytes to send, events, the next
                                     time it wants to be woken) out
        │                                    ▲
        │ clock, sockets, files              │ no thread, no socket,
        ▼                                    │ no clock inside
   adl::platform::Host ───────────────────────┘
   clock · memory · files · threads · network · ipc · processes
```

- **A sans-I/O core.** The 615A and TFTP state machines (`TftpTransfer`, `DataLoader` and
  `FindClient` in `adl::arinc615a`, given in [the engine page](arinc615a-engine.md)) get the
  time and the bytes that arrived. They return the bytes to send, the events for the application
  and the time of the next wake-up that they want. They own no thread, socket or clock. This
  gives three benefits:
    - They are portable, because the core compiles anywhere.
    - They are testable, because you can give them a script of packets and times, with no network
      and no waiting.
    - They are easier to analyse, because they have no hidden concurrency.
- **A thin runner** (`adl::arinc615a_runner`) is the only code that calls the platform. The runner waits on the sockets
  until the core's next deadline. It gives the core what arrived and sends what the core returned. It reads and writes
  the file blocks that the core requested. One thread runs the runner.
- **A `Host`** (`host.hpp`) collects the seven services behind one reference. So the runner receives one `Host`, and
  a test gives the runner a different one. Each platform defines `make_host()` one time. It returns the real one. The
  fake (`tests/fake`) is the other.

### Why abstract classes, not link-time functions

`paths.hpp` and `arguments.hpp` ([below](#the-programs-arguments-argumentshpp)) are sets of free functions with one
definition for each platform. `paths.hpp` gives the executable's path, the computer's name, and the folders for a
user's data and for an administrator's files. The build selects the definition at link time. That is right for
something that nothing replaces.

The services here are different, because a test replaces them. The fake must stand in for the real services in the
same program. So the services are abstract classes. `make_host()` is the one function that the build selects at link
time.

The cost is a virtual call for each operation and a heap object for each handle.
This cost is small adjacent to a system call and a network round trip.

Templates on the platform prevent the two costs. They also put all the engine's code in headers, and the
build compiles that code one time for each platform and each test. That cost is not worth it.

### Failure is a value; nothing throws

Each operation returns `Result<T>` (`std::expected<T, adl::platform::Error>`). Each service interface function is
`noexcept`. The free functions of `paths.hpp` and `arguments.hpp` are not `noexcept`. An `Error` holds a code from a
small fixed set (for example `timeout`, `not_found`, `no_space` and `address_in_use`) and the system's own number.
The code uses the number for the log only and does not branch on it. Each platform maps errno, `GetLastError`,
`WSAGetLastError` or its RTOS's status onto the codes (`posix/posix_common.cpp`, `windows/windows_common.cpp`).

The implementations allocate with `new (std::nothrow)`, and a failure is
`resource_exhausted`. A plain `new` can call `std::terminate` from in a
`noexcept` function.

There is no RTTI. In one place, an implementation must have the concrete type of an
interface pointer (`wait_readable` accepts sockets). That place uses `static_cast`. For
this reason the sockets must be sockets that this `Network` opened. There is no
iostream.

### Handles: `Owned<T>`

A service returns a socket, an open file, a thread, a lock or a queue as an `Owned<T>` (`owned.hpp`). An `Owned<T>` is
a `std::unique_ptr` with a deleter that can give the object back to the service that made it. On a desktop the deleter is
empty and the handle deletes the object. A platform with no heap can implement `Recycler<T>` on fixed slots and
return handles that point at it (no port does this at this time). So the interface does not force a heap on the
platforms that cannot have one. The project decided this with the interfaces, because a subsequent change to this one
selection changes each signature.

## Area 1: files and storage (`files.hpp`)

**Interface.** `FileSystem` opens a `ReadFile` (size, `read_at(offset, buffer)`),
makes a `WriteFile` (append, size, sync, close), and does `stat`, makes a
directory, removes, renames and lists. The listing function accepts a function pointer and a
context, with a template wrapper. This means that listing allocates nothing.

**Rationale.**

- The interface covers the loader's use and no more. A TFTP server reads a block at the offset
  that the request names, and a client appends blocks as they arrive. There is no
  seek function, no read-write handle, no memory mapping.
- `read_at` returns a short count only at the end of the file. So a caller fills
  a block with one call. `write` writes all of its data or fails. So a caller
  does not resume an incomplete write. Agree with what RTOS file systems can do and
  what is necessary for a TFTP block.
- `create` is `exclusive` or `replace`. Exclusive is the default for downloads, because the
  loader does not overwrite. Section 5.4.4.3 numbers each download directory. The tree
  writer in `adl::media_tree` is as careful.
- `rename` with replacement makes a download atomic. The loader writes to a temporary name and
  renames the file when the file is complete (`DirectoryFileSink` writes `.part` and renames).
- **Paths** are UTF-8 and `/` separated. A path is not empty and does not contain NUL or a
  backslash. Each platform refuses such a path with `invalid_argument`
  (`detail/path_rules.hpp`). A backslash is a separator on Windows and a letter on Linux.
  File names come to the loader from a target on the network. So the interface makes a name
  mean one thing everywhere.
- The 615A runner's `DirectoryFileSource` and `DirectoryFileSink` go more. They treat a name that a target
  sends as a name and nothing more. `is_safe_file_name` accepts no separator, no `..`, no control character
  and 254 characters at most. The engine accepts a write only for a file that the operation requested. So no
  path that a target selects gets to the file system.
- The `FileSystem` interface does **not** use `std::filesystem`. It has no path objects, iterators, error codes or
  allocation, and nothing that is not in the library of an RTOS. `adl::media_tree` writes a media set to a directory, and the
  helpers in `paths.hpp` do use `std::filesystem`. They are not part of the code for embedded targets. The platform
  layer is the part that must be portable to embedded targets.
- A target with **no file system** holds its loads differently, for example as flash
  blobs in a table. The target serves the engine through a small adapter that implements
  `FileSystem` on that table. `tests/fake/fake_storage.hpp` (an in-memory file
  system) is a model for such an adapter.

| | Windows | Linux, macOS | QNX | VxWorks | FreeRTOS | Zephyr |
| --- | --- | --- | --- | --- | --- | --- |
| Open, read | `CreateFileW`, `ReadFile` with an `OVERLAPPED` offset | `open`, `pread` | as POSIX | `open`, `lseek` + `read` (`pread` is not necessary) | FreeRTOS+FAT `ff_fopen`/`ff_fseek`/`ff_fread`, or FatFs `f_open`/`f_lseek`/`f_read`, or littlefs `lfs_file_*` | `fs_open`, `fs_seek`, `fs_read` |
| Write | `WriteFile` | `write` loop | as POSIX | `write` | `ff_fwrite` / `f_write` / `lfs_file_write` | `fs_write` |
| Durable | `FlushFileBuffers` | `fsync` (macOS: `F_FULLFSYNC`, then `fsync`) | `fsync` | `ioctl(FIOSYNC)` or `fsync` on dosFs/HRFS | `ff_fflush`/`f_sync`/`lfs_file_sync` | `fs_sync` |
| Directories | `CreateDirectoryW`, `FindFirstFileExW`, `RemoveDirectoryW` | `mkdir`, `opendir`/`readdir`, `rmdir` | as POSIX | `mkdir`, `opendir`/`readdir` | `ff_mkdir`, `ff_findfirst`. `f_mkdir`, `f_readdir`. `lfs_mkdir`, `lfs_dir_read` | `fs_mkdir`, `fs_opendir`/`fs_readdir` |
| Rename with replace | `MoveFileExW(MOVEFILE_REPLACE_EXISTING)` | `rename` | `rename` | `rename` | `ff_rename`. FatFs `f_rename` **fails if the target is there** (remove the target first. This is not atomic). littlefs rename replaces | `fs_rename` (if the target is there, each file system can do a different thing) |
| Mount points | drive letters, UNC | one tree | one tree | device names | volume prefixes | each path starts at a mount point (`/NAND:/...`) |

**Gaps and risks.**

- Windows: the implementation refuses a path longer than about 1000 UTF-16 units with
  `name_too_long`. It does not use the `\\?\` prefix. If a file is open when you remove it, its name
  stays occupied until the last handle closes. The conformance test
  checks that the reader keeps working. It does not check that the name is free.
- FAT cannot replace atomically. A power loss in the middle of a download causes an incomplete
  file. `DirectoryFileSink` writes to a temporary name and renames, and the
  engine reports a file as received only after the rename.
- Case and Unicode: the interface gives no rule for two names that are different only in case. The file systems
  of macOS and Windows are usually case-insensitive, and the file system of Linux is not. ARINC 665 file names are
  case-sensitive in a load (2.2.2). A media set that holds two names that are different only in case does not
  survive a write to a case-insensitive disk. `adl::media_tree` refuses such a write.
- RTOS file systems are different in what `rename` does. They are also different in what directory iteration does while
  the directory changes. A port finds the differences when it runs the conformance suite.

## Area 2: memory (`memory.hpp`)

**Goal.** The engine and codec work from caller-supplied or bounded buffers. They allocate nothing after the program
starts. The platform layer offers:

- `StaticStorage<N>`: `N` bytes in the object. The memory can be in `.bss`.
- `Arena`: sequential allocation in a block, with marks and `reset`. Use it for the state of one
  operation or the scratch of one packet. It reports exhaustion as null and not by
  throwing. `high_water()` says how much memory a run used. So you can give a program
  that quantity of memory.
- `BlockPool`: equal blocks that the pool gives and gets back in all orders. Use it for the packet
  buffers of the transfers in progress.
- `MemoryProvider` (the one part that is different for each platform): the source of the blocks at start-up. It
  offers `general` memory or `resident` memory (not paged out).

### Decision: an arena and a pool, not `std::pmr`

`std::pmr` is the standard answer, and the project examined it first. The project does not use it, for these
reasons:

1. **It reports exhaustion by throwing.** `polymorphic_allocator::allocate` calls
   `memory_resource::allocate`, and a resource that is full throws `bad_alloc`
   (`null_memory_resource` is there for that). This project returns errors as
   values and the embedded target probably builds without exceptions.
2. **It must have a hosted standard library.** Not each embedded toolchain's library has `<memory_resource>` with its
   `unsynchronized_pool_resource` and `monotonic_buffer_resource`. Some libraries do not have it when they have the language level
   that the remaining part of the code uses.
3. **It gives no benefit where the allocation actually is.** The ARINC 665 model types
   hold `std::string` and `std::vector`. These use `std::allocator` and not a
   polymorphic allocator. To make them allocator-aware is a rewrite of the library. The advantage is only on the platforms
   that must have it.
4. **The engine must have less.** It must have fixed-size packet buffers (a pool)
   and per-operation state that the code releases all at the same time (an arena). The two
   are fifty lines. The two have no virtual calls. The two have tests.

You can give an arena or pool to a `pmr` container through a thin adapter, if a
port wants one. Nothing here stops this.

**Where allocation continues to occur.** "No allocation after start-up" is a design goal, and is not true at this time. So this list
says plainly where allocation continues to occur:

- **`adl::arinc665` allocates.** `PartNumber`, `LoadSpec`, `HeaderFile`,
  `BatchFile`, `LoadsList`, `FilesList`, `BatchesList`, `MediaLabel`, the file lists
  and the check values hold `std::string` and `std::vector`. The `encode_*`
  functions return a `std::vector<std::byte>`. Reading a media set into memory
  allocates a vector for each file. The decoder accepts a `std::span` of the bytes. The
  *input* side makes no copy, but the decoder builds the decoded model on the
  heap.
- **The platform layer allocates a handle for each object**: a socket, an open file, a thread, a lock or a
  queue. A desktop uses `new (std::nothrow)` for the handle, without throwing. The data path allocates nothing,
  because a read, a write, a send, a receive and a queue operation touch only the caller's buffers. An RTOS port
  can prevent the handle allocation in two ways. One way is the recycler of `Owned<T>` (above), which the two
  ports do not use at this time. The other way is to make what it can at start-up.
- **The fake allocates freely**: it is for tests.

The route to no allocation, for the embedded target, is the route of the 615A engine. The engine works only on the
protocol-file formats of 615A and on the *bytes* of the load's files. The protocol-file formats are small and fixed in
structure. The engine reads a block at a time through a `FileSource`. It builds no `adl::arinc665` model on the device
([the engine page](arinc615a-engine.md#memory-buffers-and-lifetimes)).

The loader serves a header file as bytes. It is not necessary to decode the file for this. The engine's one
allocation is the value of a checksum, which `adl::arinc665::IntegrityChecker`
returns in a `std::vector`.

The [target](arinc615a-target.md#memory) is different, because it checks each load. It reads the load's header file
into the `adl::arinc665` model, and that allocates.

| | Windows | Linux, macOS | QNX | VxWorks | FreeRTOS | Zephyr |
| --- | --- | --- | --- | --- | --- | --- |
| `general` | `VirtualAlloc` (zeroed pages) | `posix_memalign` + `memset` | as POSIX | `memPartAlloc` from a partition that the program makes at start-up on a static array. In an ARINC 653 partition, the partition's memory | `pvPortMalloc` (heap_4/5) or a static array | `k_heap_aligned_alloc` on a `K_HEAP_DEFINE` heap, or a static array |
| `resident` | `VirtualLock` (must have working-set quota) | `mlock` (the limit is `RLIMIT_MEMLOCK`) | `mlock` | no paging in kernel mode, so the same as `general`. An RTP can be different, so check | no paging: same as `general` | no paging: same as `general` |
| Fixed blocks | `BlockPool` on the above | same | same | same, or `memPartLib`/`msgQ` | same, or `heap` for each block size | `k_mem_slab` (native fixed-block allocator) |

**Gaps and risks.**

- No test runs the desktop providers with the
  sanitizers on a request that is too large. The sanitizer's allocator aborts the process and does not return
  null, as intended. The mapping to `resource_exhausted` is by inspection on the desktops. A test covers it on the
  fake.
- VxWorks 178C and ARINC 653 partitions forbid dynamic allocation after
  initialisation. The data path allocates nothing. But the *handle* allocation above
  means that a 178C port must have the recycler-backed handles from the start.
- `resident` on a desktop can fail because of a quota, and this includes small sizes
  (Windows' default minimum working set is about 200 KB). So callers must continue if it
  fails. The interface says this.

## Area 3: threads, priority and time

(`threads.hpp`, `time.hpp`)

**Interface.** `Threading` spawns a `Thread` (entry function pointer and a `void*`, a
name, an abstract `Priority`, an optional stack size or caller-supplied stack
storage). It also makes a `Mutex` and a counting `Semaphore` (with a ceiling). A
ceiling of 1 is an event. `Clock` gives a monotonic `Instant`, sleeps, and optionally
reports wall time. `Duration` is `std::chrono::nanoseconds`, `forever` is
`Duration::max()`, and each blocking call accepts a `Duration`.

**Rationale.**

- **The core owns no thread**, so the platform's threading is small. It has a runner
  thread, an application thread and the locks between them. A thread spec is C-style
  (function pointer and `void*`) because `std::function` allocates and `std::thread`
  is not on each target.
- **Time-outs are the protocol, so each wait has a deadline.** `Semaphore::wait`,
  `MessageQueue::send`/`receive` and `UdpSocket::receive_from` all accept a `Duration`. None of them can
  wait forever by accident. After a wait returns, each desktop implementation checks the platform's
  monotonic clock again. The reason is that the OS's wait can end a short time before that by that clock (the
  conformance suite found this on Windows). A protocol time-out must have "at least the time asked".
- **A monotonic clock, 64-bit nanoseconds.** The code does not use the wall clock for
  an interval. The range is 292 years, so the protocol code has no wraparound
  handling. An RTOS's 32-bit tick counter wraps in 49.7 days at 1 kHz, and the port
  widens it.
- **Mutexes are not recursive, and semaphores have ceilings.** A semaphore returns `resource_exhausted` when a post
  goes past its ceiling. So a lost signal is a fault that you can see.
- **Destroying a running `Thread` waits for it.** An RTOS cannot stop a task from
  external sources, so the interface does not claim that it can.

### The priority scheme

There are five ordered levels: `lowest`, `low`, `normal`, `high` and `highest`. Each platform
maps them onto its own range, in the direction that the range runs. No native number
goes out of `libs/platform`. A runner wants `high`, because it must answer a TFTP packet in
2 seconds, also while the application is busy. Everything else is `normal`. A log
writer is `low`.

`Thread::priority_outcome()` says what occurred. The value is `applied`, `not_permitted` or `unsupported`.
`not_permitted` means that the platform has priorities and refused them to this process. If the platform refuses, a
desktop continues at the default priority. The loader is correct in the two cases, because its guarantees come from
time-outs and not from scheduling.

| Level | Windows | Linux | macOS | QNX | VxWorks (proposal) | FreeRTOS (experimental) | Zephyr (experimental) |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Direction of the native scale | higher = more urgent | higher = more urgent (real-time classes) | higher = more urgent | higher = more urgent, 1 to 255 | **lower = more urgent**, 0 to 255 | higher = more urgent, 0 (idle) to `configMAX_PRIORITIES - 1` | **lower = more urgent**, and negative = cooperative |
| `lowest` | `THREAD_PRIORITY_LOWEST` | `SCHED_IDLE` | `SCHED_OTHER` at the range's minimum | 5 | 200 | 1 | the lowest application priority (`K_LOWEST_APPLICATION_THREAD_PRIO`) |
| `low` | `BELOW_NORMAL` | `SCHED_BATCH` | a quarter up the range | 8 | 150 | a quarter of the way below the network task | three quarters of the way down |
| `normal` | `NORMAL` | `SCHED_OTHER` | the middle of the range | 10 (QNX's default) | 100 (the usual application default) | half of the way below the network task | half way down the pre-emptible range |
| `high` | `ABOVE_NORMAL` | `SCHED_FIFO`, a quarter of the way up the FIFO range | three quarters up the range | 30 | 60 (numerically above tNet0's 50: less urgent than the stack's task) | three quarters of the way below the network task (lwIP's `tcpip_thread`, FreeRTOS+TCP's `ipconfigIP_TASK_PRIORITY`: usually `configMAX_PRIORITIES - 2`) | a quarter of the way down |
| `highest` | `HIGHEST` | `SCHED_FIFO`, half way | the top of the range | 50 (an unprivileged process can be held to 63) | 55 | one below the network task, not the stack's priority | 1 (the system keeps 0) |
| Refused when | not refused (in the usual class) | `SCHED_FIFO` must have `CAP_SYS_NICE` or `RLIMIT_RTPRIO`: `not_permitted` | not refused | above the process's permitted maximum | n/a | n/a | n/a |

The VxWorks column is a proposal, and the product's priority plan must confirm it. It is not code. The
FreeRTOS and Zephyr columns are what the code does. The numbers are in [the section on those
ports](#the-freertos-and-zephyr-ports). A product must do a check of these columns with its own plan.

The rule that makes the levels safe does not change. It has three parts:

- **Do not make a cooperative Zephyr priority.** A different thread does not preempt a cooperative thread. So a
  runner that maps to a cooperative priority keeps everything below it from running. The map stays in the preemptible
  range.
- **Stay below the network stack's task.** FreeRTOS+TCP's IP task, VxWorks's
  `tNet0` and lwIP's `tcpip_thread` must run before the runner that handles their
  packets. If they do not run first, a packet waits for the thread that waits for it.
- **Do not map to the idle priority.** Keep the very top for the system.

### The clock

| | Windows | Linux, macOS, QNX | VxWorks | FreeRTOS | Zephyr |
| --- | --- | --- | --- | --- | --- |
| Monotonic | `QueryPerformanceCounter` | `clock_gettime(CLOCK_MONOTONIC)` | `clock_gettime(CLOCK_MONOTONIC)` (POSIX clocks), or the tick counter `tickGet()` at `sysClkRateGet()` | `xTaskGetTickCount()`, widened to 64 bits (tick rate `configTICK_RATE_HZ`) | `k_uptime_get()` (64-bit ms) or `k_cycle_get_64()` |
| Sleep | `Sleep`, looped on the clock | `nanosleep`, looped on EINTR | `nanosleep` or `taskDelay` (ticks) | `vTaskDelay` (ticks) | `k_sleep(K_NSEC/K_MSEC)` |
| Resolution | 0.5 to 16 ms for each wait (system timer tick). The clock itself is finer | ns | the system clock rate (frequently 1 ms, 16.7 ms at the 60 Hz default) | one tick | a tick (`CONFIG_SYS_CLOCK_TICKS_PER_SEC`) |
| Wall time | `GetSystemTimePreciseAsFileTime` | `CLOCK_REALTIME` | `CLOCK_REALTIME` if set | none unless the product has an RTC: `unsupported` | `CLOCK_REALTIME` with the POSIX clock option and an RTC. If not, `unsupported` |

### Locks, semaphores and threads

| | Windows | Linux, macOS | QNX | VxWorks | FreeRTOS | Zephyr |
| --- | --- | --- | --- | --- | --- | --- |
| Thread | `_beginthreadex` (suspended, so the implementation sets priority and name first) | `pthread_create`. The thread sets its own priority before the entry function runs | as POSIX | `taskSpawn` / `taskCreate` or `pthread_create` | `xTaskCreate`, or **`xTaskCreateStatic`** with the spec's `stack_storage` and a static TCB | `k_thread_create` on a `K_THREAD_STACK_DEFINE` stack (`stack_storage`). It is never dynamic in a certified build |
| Join | `WaitForSingleObject` | `pthread_join` | as POSIX | `pthread_join` if pthreads are used. A native task has no join, so the last thing that it does is to signal a semaphore | no `join`. The last things that a task does are to signal and to delete itself | `k_thread_join` |
| Mutex | SRW lock | `pthread_mutex_t` | `pthread_mutex_t` (priority inheritance available) | `semMCreate(SEM_INVERSION_SAFE)` | `xSemaphoreCreateMutex` (priority inheritance) | `k_mutex` (priority inheritance) |
| Semaphore | `CreateSemaphoreW` | mutex + condition variable (macOS has no `sem_init`) | `sem_init`/`sem_timedwait` or as POSIX | `semCCreate`, `semTake(ticks)` | `xSemaphoreCreateCounting` | `k_sem` |
| Timed wait | `WaitForSingleObject(ms)` | `pthread_cond_timedwait` on a monotonic clock (Linux: `pthread_condattr_setclock`. macOS: `pthread_cond_timedwait_relative_np`) | as Linux | ticks | ticks | `k_timeout_t` |

**Gaps and risks.**

- Thread priority on a desktop is advisory. Linux real-time classes must have privilege. A CI
  runner does not get the privilege. The tests check that each level starts a thread and that
  `normal` is always `applied`.
- The `Thread` entry function must not exit with an exception. It is `noexcept`,
  and a throw stops the program.
- The interface has no thread cancellation, no thread-local storage and no thread-safety annotations.
- Stack size: `stack_bytes` is a request. A platform increases it to its minimum.
  With AddressSanitizer a thread uses more stack than without AddressSanitizer. The tests use the
  default.

## Area 4: networking and message passing

(`network.hpp`, `ipc.hpp`)

**Interface.**
`Network::open_udp({local endpoint, allow_broadcast, reuse_address, receive_buffer_bytes})`
returns a `UdpSocket` with `send_to`, `receive_from(buffer, timeout)` and
`local_endpoint()`. `Network::wait_readable(sockets, timeout, ready)` waits on a maximum
of 64 sockets at the same time. `Ipc::create_queue` makes a bounded `MessageQueue` of
full messages, with timed `send` and `receive`.

**Rationale.**

- **UDP datagrams, IPv4, and nothing more** (the list above). The interface has no TCP, IPv6,
  multicast membership, interface enumeration or name resolution. Nothing in 615A uses them.
  The first four are where RTOS stacks are different most.
- **A socket is bound when you make it.** There is no unbound, half-open state that you can get
  incorrect. Port 0 requests a free port, and `local_endpoint()` reports the port.
- **A time-out is a result, not an exception.** `receive_from` returns `timeout`. The datagram can have all
  sizes until a maximum of 65507 bytes. `receive_from` also says if the datagram was cut (`truncated`).
- **`wait_readable` is how one thread serves the control port and each transfer.** It is
  a wrapper around `poll`, `WSAPoll`, `zsock_poll`, `FreeRTOS_select` and `select`. It
  returns the count of ready sockets. A count of 0 is a time-out.
- **ICMP "port unreachable" does not go to the caller.** A send to a port that nobody listens on
  must not make a subsequent receive on that socket fail. Windows does that (`WSAECONNRESET`)
  unless you tell it not to (`SIO_UDP_CONNRESET`). So the Windows implementation tells it not
  to, and the conformance suite checks this on each platform.
- **Binding is exclusive by default** (`SO_EXCLUSIVEADDRUSE` on Windows, the default
  elsewhere): a second socket on the same endpoint fails with `address_in_use`. No other
  process can get the port from the loader. `reuse_address` lets two sockets share an
  endpoint. FIND must have this when a loader and a target run on one machine in a test.
- **A message has a size limit.** A queue holds `capacity` messages of at most `message_bytes`.
  The messages are not cut and are in order. The queue allocates the storage one time at creation, or
  the caller supplies it (`QueueSpec::storage`).
- **A queue uses the platform's own mutex and semaphores** on each platform that does not have a better one
  (`RingIpc`, portable code in `ring_ipc.hpp`). An RTOS port replaces it with the system's queue. You can use the
  system's queue from an interrupt, and it inherits priority. The system's queue is one of these: a FreeRTOS
  `QueueHandle_t`, a VxWorks `MSG_Q_ID`, a Zephyr `k_msgq`, a QNX channel or a POSIX message queue. The caller
  supplies the buffer of a Zephyr `k_msgq`, which agrees with `QueueSpec::storage`.

| | Windows | Linux, macOS | QNX | VxWorks | FreeRTOS | Zephyr |
| --- | --- | --- | --- | --- | --- | --- |
| Stack | Winsock 2 (`WSAStartup` in `make_host`) | BSD sockets | BSD sockets (`io-sock`, or older `io-pkt`), `-lsocket` | IPNET stack, BSD sockets | **FreeRTOS+TCP** (`FreeRTOS_socket`, its own API) **or lwIP** (BSD API or `netconn`) | native stack, BSD sockets (`zsock_*`, or POSIX names with `CONFIG_POSIX_API`) |
| Receive with time-out | `WSAPoll` + `recvfrom` | `poll` + `recvmsg` (non-blocking socket) | as POSIX | `select` (confirm `poll`) | `FREERTOS_SO_RCVTIMEO` on FreeRTOS+TCP. `SO_RCVTIMEO` or `select` on lwIP | `zsock_poll` + `zsock_recvfrom` |
| Wait on many | `WSAPoll` | `poll` | `poll` | `select` | `FreeRTOS_select` with a socket set (must have `ipconfigSUPPORT_SELECT_FUNCTION`). lwIP `select`/`poll` | `zsock_poll` (bounded by `CONFIG_NET_SOCKETS_POLL_MAX`) |
| Broadcast send | `SO_BROADCAST` | `SO_BROADCAST` | `SO_BROADCAST` | `SO_BROADCAST` | FreeRTOS+TCP: send to the broadcast address (its configuration decides if it receives a broadcast: **check**). lwIP: `SO_BROADCAST` | `SO_BROADCAST` support is related to the Zephyr version and its IPv4 options: **check** |
| Port reuse | `SO_REUSEADDR` | `SO_REUSEADDR` + `SO_REUSEPORT` | `SO_REUSEPORT` is possibly not there: **check** | **check** | not supported by FreeRTOS+TCP: a second bind of a bound port fails | `SO_REUSEADDR` (and `SO_REUSEPORT` from some version): **check** |
| 65 KB datagram | yes | Linux: yes. **macOS limits a datagram to its send buffer, 9216 bytes, unless you increase it** (done: `SO_SNDBUF`) | yes | related to the buffer pool | **no** unless the buffers are sized for it (`ipconfigNETWORK_MTU`, buffer count). A port sizes the block that it negotiates (RFC 2348) to what the stack can send | the limit is the net buffer pool |
| Queue | `RingIpc` | `RingIpc` | `RingIpc`, or POSIX `mq_*` / a channel | `msgQCreate`/`msgQSend`/`msgQReceive` | `xQueueCreate`/`xQueueSend`/`xQueueReceive` (items are fixed size: length-prefix as `RingIpc` does) | `k_msgq` (fixed size, length-prefixed likewise) |

**Gaps and risks.**

- **Linux treats port 59 as privileged** (below `net.ipv4.ip_unprivileged_port_start`, 1024 by default). A process
  that is not root and does not have `CAP_NET_BIND_SERVICE` cannot bind it. On recent releases, macOS lets a non-root
  process bind a privileged port on the wildcard address. The project did not check this. Windows has no such rule,
  but its firewall asks.
- The standard's own answer to the privileged port is the "port" option (5.3.2.3.8.6). It moves the loader's
  control port to 49152 or above for an operation. The loader offers it
  (`LoaderConfig::control_port`). The conformance tests bind high ports only.
- **FIND on a host with more than one interface**: a limited broadcast (255.255.255.255) goes out through the one interface
  that the system selects. If you bind the socket to an interface's address, you select that interface. The platform
  layer does not have directed broadcast addresses or interface enumeration. `Runner::find` binds FIND's socket
  to the wildcard address and has no setting for an interface. `FindConfig::destinations` lists the addresses to
  send to and not the broadcast.
- **A loader and a target on one machine** can share FIND's port 1001 only with
  `reuse_address` on the two. The system then decides which socket gets a given
  datagram.
- **The 2 second TFTP time-out on a loaded Windows machine**: waits are in full milliseconds.
  The timer ticks at intervals of 1 to 16 ms. So a wait can be late by a tick. It does not end too early, because
  the loop checks the clock again. A time-out of 2 seconds does not change. The platform layer
  does not offer an accuracy finer than 10 ms.
- IPv4 only. 615A says IP version 4 (5.3.1). So this limit is the standard's and not a
  limit of this design. But AFDX gateways and aircraft networks can use
  addresses that are not IPv4 addresses.
- One thread at a time uses a socket. It is fine to call `wait_readable` on one thread and `send_to` on a
  different socket. The interface does not specify what occurs when two threads use one socket.
- The message queue is not safe to use from an interrupt handler. An RTOS port
  that uses this gives the native queue.

## Area 5: processes (`process.hpp`)

(`process.hpp`, `unsupported_processes.hpp`)

**Interface.** `Host::processes()` is a `Processes`. `Processes::start(ProcessSpec)` starts a program and returns an
`Owned<Process>`. The spec is the absolute path of the program, a list of arguments and a working directory. A
`Process` has these functions:

| Function | What it does |
| --- | --- |
| `read(buffer, timeout)` | Waits for the program to write, for a maximum of `timeout`. It copies what is there, from one of the two streams, into the buffer and says which stream. The size of the buffer is the limit of one call. `timeout` if nothing came. `closed` when the two streams have ended and everything was read |
| `request_stop()` | Asks the program to stop, as a person does at a terminal: SIGTERM to its group, or Ctrl-Break to its group |
| `kill()` | Immediately ends the program, and what it started that continues to be in its group |
| `wait(timeout)` | Waits for the program to end, for a maximum of `timeout`, and says how: `ProcessExit{signalled, code}`. `timeout` if it continues to run |
| `id()` | The system's number of the program, for a log line |

A window must have this to run the Pro tools, which are programs of their own. A Stop button asks the tool to stop,
and a second press ends it.

**Rationale.**

- **A group of its own.** A group can be sent a request, or ended, as one, and the caller is not in it. So a request to
  stop goes to the tool and the programs that the tool started, and does not go to the window. On POSIX the program
  calls `setpgid(0, 0)`. On Windows the program is made with `CREATE_NEW_PROCESS_GROUP` and put in a job object.
- **A request and a kill are two functions.** A request can be handled: the program writes its summary and ends. A kill
  cannot be handled. A program that does not handle the request is ended by it all the same, and `ProcessExit::signalled`
  says so. A caller that wants a second press to end the program calls `kill()`.
- **One call reads the two streams.** The caller reads standard output and standard error as they come, on one thread.
  With one call for each stream, a caller must select one stream to wait on. Then the program can stop on the other
  stream while the caller waits. The two pipes are read by the same call, in turn, and the call says which one it
  read.
- **Each wait has a time-out.** `read` and `wait` accept a `Duration`, and `Duration::zero()` polls. The fake runs the time
  on its own clock, so a test of a time-out is immediate.
- **The program is a path and the arguments are text.** The path is absolute, and the program is not looked for on the
  search path. Each argument is passed in full as UTF-8 text. No shell reads it, so no character is used as a quote, a space or a wildcard. Windows accepts one command line and the C run-time splits it, so the platform quotes each argument
  by the rule that the split cancels (`emit_command_line` in `detail/command_line.hpp`, tested by splitting what it
  made, on each host). This is not important for the caller.
- **The environment is the caller's own.** Nothing is added or removed. A tool that reads `ADL_SETTINGS_DIR` or a
  licence file path then finds what it finds at a command line.
- **Standard input is at its end.** The program gets the null device (`/dev/null`, `NUL`), and a read from it returns
  no bytes. A program that waits for input does not wait for ever.
- **A program that cannot be started is an error of `start`.** On POSIX, the child reports a failed `exec` through a
  pipe that closes when the `exec` succeeds. Thus the reason (`not_found`, `permission_denied`) comes back. The caller
  does not see the exit code 127 of the failed child.
- **Destroying the object ends the program.** `~Process` does what `kill()` does, to the program and what is left of its
  group, and waits for it. So no program is left running that nobody holds, no zombie stays and no handle leaks. A
  caller that wants a program to go on cannot have it. This is on purpose: the window asks before it closes if to stop a
  tool that runs, and then the tool ends with it.
- **Threads.** One thread at a time calls `read`, and one at a time calls `wait`. `request_stop` and `kill` can be
  called from a different thread while those wait, which is how a Stop button works. The tests do this on the real
  host.
- **A platform that has no programs says so.** An RTOS image has no program to start, and INTEGRITY-178B fixes its
  image when it is built. The platform's `Host` holds an `UnsupportedProcesses` and `start` returns `unsupported`, as
  `Threading::spawn` does on INTEGRITY-178B. You cannot use other parts of the interface without a `Process`.

| | Windows | Linux, macOS | QNX | INTEGRITY 5.0.8, INTEGRITY-178B, FreeRTOS, Zephyr, VxWorks |
| --- | --- | --- | --- | --- |
| Start | `CreateProcessW` suspended, `CREATE_NEW_PROCESS_GROUP`, put in a job (`JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE`), then resumed. Only the three handles of the program are inherited (`PROC_THREAD_ATTRIBUTE_HANDLE_LIST`) | `fork`. In the child, with nothing but system calls: `setpgid(0, 0)`, the signals given back, `dup2` onto 0, 1 and 2, `chdir`, `execv`. A mutex keeps a different thread's start from giving the child these pipes | As POSIX. Written, not compiled | `unsupported` |
| Pipes | Named pipes, one for each stream, with overlapped reads, so that one wait covers the two. An anonymous pipe cannot be waited on | `pipe2(O_CLOEXEC)` on Linux. `pipe` and `fcntl` on macOS and QNX. `poll` for the wait | As macOS | |
| Standard input | `NUL` | `/dev/null` | As POSIX | |
| Request to stop | Ctrl-Break to the group, with `GenerateConsoleCtrlEvent`. [How](#how-ctrl-break-reaches-a-program-from-a-caller-that-has-no-console) | `kill(-pgid, SIGTERM)` | As POSIX | |
| Kill | `TerminateJobObject`. The status of the program is then reported as `signalled` with `process_kill_signal` (9) | `kill(-pgid, SIGKILL)` | As POSIX | |
| Wait | `WaitForSingleObject` on the process | `waitid(WEXITED \| WNOHANG \| WNOWAIT)`, polled, with steps from 1 ms to 10 ms (there is no timed `waitpid`) | As POSIX | |
| How it ended | `GetExitCodeProcess`. A status with its two top bits set (an NTSTATUS, such as 0xC000013A for a Ctrl-Break that the program did not handle) is `signalled`, and the status is the code | `si_code` of `waitid`: exited, or killed by the signal `si_status` | As POSIX | |
| Destroy | `TerminateJobObject`, and a wait of 10 s at most for the program. Then the port cancels the open reads and closes the handles | `kill(-pgid, SIGKILL)`, then `waitpid`. The system continues to hold the program's group number, so no other program can have it | As POSIX | |

**Why the POSIX side does not reap immediately.** `wait` looks at the program with `waitid` and `WNOWAIT`, and the zombie
stays until the `Process` is destroyed. The number of the group is the program's own. The system does not give a
number to a different program while a zombie holds it. So a `kill(-pgid, ...)` from a different thread cannot go to a
group that was made subsequently with the same number. The price is that an ended program stays in the process table
until its `Process` goes. The window destroys the object when the tool's call is done.

**What a program is given on each system.** The first argument is the path as given to `start`, with the backslash on
Windows. The environment is the caller's. The working directory is the one requested, or the caller's own if none was
requested. A program that starts programs of its own puts them in its group, and they get the request too.

### How Ctrl-Break reaches a program from a caller that has no console

The companion plan said that a window has no console. It also said that nobody tried how a window sends Ctrl-C or
Ctrl-Break to a child in a group of its own. The project then tried it on Windows 11 (build 26200) with a test program
that handles Ctrl-Break. It started the program with `CREATE_NEW_PROCESS_GROUP`, from a caller with a console and from
a caller with none. A window of the product has no console (`DETACHED_PROCESS`). The results:

| The caller | What it did | What occurred |
| --- | --- | --- |
| Has a console, and the program shares it | `GenerateConsoleCtrlEvent(CTRL_BREAK_EVENT, pid)` | Sent. The program handled it (with `SetConsoleCtrlHandler`, and with `signal(SIGBREAK)` of the C run-time) and ended with 0. There was no effect on the caller |
| Has none | `GenerateConsoleCtrlEvent(CTRL_BREAK_EVENT, pid)` | **Fails**, `ERROR_INVALID_HANDLE` (6). The call must have a console |
| Has none | `AttachConsole(pid)`, `GenerateConsoleCtrlEvent(CTRL_BREAK_EVENT, pid)`, `FreeConsole()`. The program was made with `CREATE_NO_WINDOW`, so it has a console that has no window | **Works.** The program handled the event and ended with 0. A program that did not handle it ended with the status 0xC000013A (`STATUS_CONTROL_C_EXIT`). There was no effect on the caller: Ctrl-Break goes to the program's group only, and the caller is not in it |
| One or the other | `GenerateConsoleCtrlEvent(CTRL_C_EVENT, pid)` to the group | The call succeeds and **nothing occurs**. A group that was made with `CREATE_NEW_PROCESS_GROUP` has Ctrl-C switched off. So Ctrl-Break is the request on Windows, and a tool must handle it (`SIGBREAK`, or `SetConsoleCtrlHandler`) |

What the platform does follows from this:

- A caller that has a console starts the program without `CREATE_NO_WINDOW`, so the program shares the console, and a
  request is one call.
- A caller that has none starts the program with `CREATE_NO_WINDOW`. The program has a console of its own that no one
  sees. A request attaches the caller to that console, sends the event, and detaches. Attaching is a state of the full
  process, so these requests are one at a time, behind a lock of the platform.
- The test `platform.process.no_console` (`tests/process_child/test_no_console.py`) starts `adl_process_child` as a
  caller in three conditions. The conditions are the console of the test, no console, and a console with no window. The caller
  starts one more copy of itself through `Processes`, asks it to stop, and says how it ended. It does this for a program that
  handles the request and for one that does not. The conformance tests cover the same thing when the test program has a
  console.
- A program that is not a console program (a program of the GUI subsystem) has no console to attach to. `request_stop`
  then returns `invalid_argument` with the system's error 6 as `native`, and the caller uses `kill()`.

## The program's arguments (`arguments.hpp`)

A command-line program gets its arguments as UTF-8 on each system. A folder or a file with all types of characters in its
name works as an argument on Windows as it does on Linux and macOS. There are two functions, with one definition for
each platform like those of `paths.hpp`:

- `std::vector<std::string> arguments(int argc, const char* const* argv)`: the program's arguments, the program
  name first. A `main` gets them in one line (`adl::platform::arguments(argc, argv)`), and
  [the rule for command-line programs](architecture.md#command-line-programs) is that it reads nothing from
  `argv` itself.
- `std::filesystem::path path_from_utf8(std::string_view)`: the path an argument names. `to_utf8` and
  `to_platform_path` in `paths.hpp` are the other direction. There was no function that made a path from UTF-8
  text before this one.

**Why Windows is different.** A program with a plain `int main(int argc, char** argv)` gets `argv` in the system's
code page. The system replaces a character that the page has no letter for before the program starts. Japanese in
a Western system arrives as question marks, but an accented letter survives. So the program cannot get the name
back, and it does not find the file that it named or, worse, it finds a different file.

The same code page decides what a `std::filesystem::path` made from a `std::string` means. It also decides what
`path::string()` gives back, which throws for a character not in the page. So the program requests the wide command
line of the process, splits it, and converts it to UTF-8. It makes the path from UTF-8 text and turns the path back
with `to_utf8(path.u8string())`.

| | Windows | Linux, macOS, QNX, FreeRTOS, Zephyr, INTEGRITY 5.0.8 and 178B |
| --- | --- | --- |
| `arguments` | `GetCommandLineW`, split as the C run-time splits it (the program name, then backslashes before a quote, `""` in quotes), each argument converted from UTF-16. Half of a surrogate pair becomes U+FFFD, and nothing throws | `argv` as it is: the system passes the bytes the user typed, with no check that they are UTF-8 |
| `path_from_utf8` | UTF-8 to UTF-16, and the `std::wstring` is the path. A byte that is not UTF-8 becomes U+FFFD | The bytes are the path (`std::filesystem::path` of the `std::string`). On INTEGRITY the standard library can have only the empty `path` of [the GHS review](platform-ghs.md), which is then what is returned |
| Code | `windows/arguments_windows.cpp` | `detail/arguments_passthrough.cpp`, named in each of those platforms' `platform.cmake` |

Windows and the other platforms share `detail/command_line.hpp`. It has the split of a command line.
`arguments_from_command_line` does the split, with a wide command line in and UTF-8 arguments out. The file also has
`utf16_to_utf8`, `utf8_to_utf16` and the copy of `argv`. It reads no system state and throws for no text.

So `tests/unit/arguments_test.cpp` runs each case on each host, and also the ones that occur only on Windows. The split
follows the C run-time that fills `argv`, not `CommandLineToArgvW`. The two are different for a program name with
something after its closing quote. The arguments of `main` agree with what `argv` gives a program.

What has run. On Windows, the unit tests ran. So did `tools.write_payloads.unicode_folder`. It starts
`adl_write_payloads` as a process with an output folder. The folder name has an accented letter, Japanese and a
character not in the Basic Multilingual Plane. The test fails when the program reads `argv`.

On Linux, the same tests ran, on the passthrough.

The other platforms compile the same passthrough file. CI also runs these tests on macOS. CI builds the file for
FreeRTOS and Zephyr, but their test programs do not include these tests. The two INTEGRITY platforms are unbuilt, so
nothing has compiled it for them.

## The fake platform

`tests/fake` implements each interface in memory. It uses no socket, no file and no real time.

- **`FakeWorld`** is the clock and an event queue. Time moves only when a call tells it to
  (`sleep_for`, a wait with a time-out, `advance_by`). Events that are due in the time that passes
  run in time order on the calling thread. A test of a 13 second time-out is completed in microseconds and
  has the same result each time.
- **`FakeNetwork`** supplies datagrams after a latency. It can lose, duplicate, corrupt (flip one bit) or reorder
  them (jitter). It does this by a profile that works from a seed, or by a filter that the test writes ("drop the
  third DATA packet"). The same seed gives the same history on each compiler, because the generator is SplitMix64.
  `FakeNetwork` captures each datagram that a host sends, for assertions.
- An `Agent` at an address stands in for a target. It receives each datagram that a host sends to it and replies through
  the network. Hosts at different addresses share a network. A broadcast goes to the other hosts and not the
  sender.
- **`MemoryFileSystem`** is a complete file system in RAM, with a capacity (a full
  disk gives `no_space`) and a one-shot write failure.
- **`FakeThreading`** does not run a thread when the code spawns it. It runs the thread when the code joins it,
  destroys it or calls `run_pending()`. This is deterministic, so it cannot
  show two threads racing. If a thread waits on an empty semaphore, the world
  runs until the time-out. So a simulated target can operate while a loader waits.
- **`FakeMemory`** has a budget.
- **`FakeProcesses`** starts the programs that a test has added. A program is a function from its arguments to a
  script. The script says what the program writes and when, and how it ends. It also says what the program does when a
  caller asks it to stop. The program ends immediately, or handles the request and writes a line, or ignores the
  request. The script runs on the fake clock, so the work of a child for ten seconds is immediate. The fake counts the
  programs that it started and the ones that are there. It also counts the ones that it ended because their `Process`
  was destroyed while they ran.

### Conformance

`tests/conformance` runs the same checks against two hosts: the real host that this build selected, and the fake. If a
check passes on the fake and fails on the real host, the fake is incorrect. If a check fails on the fake and passes on the real
host, the fake is too strict. Each CI leg runs the suite on its own platform. Today, "every real platform
implementation" means Windows, Linux and macOS. The first job of a new port is to run the suite.

The checks that use real concurrency run on the real host only. These are: threads that use the same lock, a queue
between threads, an echo server over real UDP, and one thread that serves some sockets. The last one is a request to
stop that comes from a different thread while one thread reads a program's output.

The process checks (`tests/conformance/process_test.cpp`, tag `[process]`) run a real program on the real host: the
test child `adl_process_child` (`tests/process_child`), which does what its arguments say
(`tests/support/child_script.hpp`). The same script runs on the fake's scripted program. **A platform with no
processes passes them without running them.** Each test tagged `[process]` starts with a probe (a start of a program
that is not there), and when `Processes::start` says `unsupported` the test gives a warning and returns. It does not
use `SKIP`, because this also ends the fake half. The fake half of each continues to run. This is how the FreeRTOS and
Zephyr programs, and a port to a system with no processes, pass the suite. A port that has processes passes them all.
They include the checks of the time-outs, of the kill, of the environment and of a program that is not there. They
also include a request to stop that the program handles, ignores or does not handle. Some test programs cannot start a
program or ask the host's file system. In these, `tests/platform/rtos_support/process_child.hpp` replaces
`tests/support/process_child.hpp`, as `temp_dir.hpp` does for the temporary directory.

## The FreeRTOS and Zephyr ports

The project wrote each port against the one configuration that a simulator gives. The tables above say
what the operating systems offer. This section says what the code does, what ran and what did not run.

| | FreeRTOS | Zephyr |
| --- | --- | --- |
| Operating system | FreeRTOS-Kernel V11.2.0 | Zephyr 4.4.2 |
| Network stack | lwIP 2.2.1, its sockets API (`lwip_socket`, `lwip_poll`, ...), IPv4 and UDP | Zephyr's own stack, `zsock_*`, IPv4 and UDP |
| Files | littlefs 2.11.3 (`lfs_*`) on a mounted `lfs_t` that the product supplies (`freertos/environment.hpp`) | Zephyr's `fs_*` API on whatever the product mounts. The tests run on littlefs on flash |
| How it is built | A CMake project on a host. It builds the kernel, lwIP and littlefs and links the platform layer to them (`tests/platform/freertos`). A product does the same with its own kernel port and configuration | A Zephyr module (`zephyr/module.yml`, `libs/platform/zephyr/Kconfig`) that an application turns on with `CONFIG_ADL_PLATFORM=y` |
| Where it ran | The kernel's POSIX simulator port on Linux (GCC 15) | `native_sim/native/64` on Linux (GCC 15, the host's libstdc++), and `qemu_cortex_a9` in QEMU (the SDK's GCC 14.3, picolibc, libstdc++) |
| Network in the run | lwIP's loopback interface: 127.0.0.1 | Zephyr's loopback interface: 127.0.0.1 |
| Storage in the run | littlefs on a RAM block device (`ADL_FREERTOS_FILES=none` leaves the file system out) | littlefs on the simulated flash |
| CI job | `FreeRTOS (POSIX simulator)` | `Zephyr (native_sim)`, and `Zephyr (QEMU, SDK toolchain)` for the Cortex-M3 and Cortex-A9 runs below |

**What the project verified.** The two test programs build with the project's warning set
(`-Wall -Wextra -Wpedantic -Werror` and the others, on the platform layer's own sources). They run the full platform
layer suite and the 615A engine tests. These are the same Catch2 sources that the desktops run (`tests/conformance`,
the fake and the engine tests, given in [testing](testing.md)). They also run a test of a thread on a stack that the
caller made. There were 231 test cases and about 36 400 assertions when the ports were written, and all passed. The
process tests were added subsequently. Their fake half runs on the two ports. Their real-host half gives a warning and
returns, because `Processes::start` says `unsupported` there.

The conformance cases run against the real host of the port and against the fake. So the project held the fake and the
port to each other, as on the desktops. Each program ran ten times in a row without a failure. CMake 4.2 and 4.4 the
two built each program.

**A real toolchain and C library.** `native_sim` and the POSIX port compile with the host's GCC 15 and run on
the host's C library. The project also built the Zephyr port with the toolchain of Zephyr SDK 1.0.1 (GCC 14.3 with
picolibc and the SDK's libstdc++). The project ran it in QEMU, in two programs:

- A smoke program (`tests/platform/zephyr_smoke`, `tools/ci/zephyr_qemu_smoke.sh`) runs on a Cortex-M3 (`mps2/an385`).
  It builds without exceptions or RTTI, with the project's warning set as errors on the platform layer and the
  libraries. It exercises the clock, memory, a mutex, a semaphore and a queue. It also exercises a thread at each
  priority (all `applied`) and a 1400 byte datagram through Zephyr's stack through its loopback interface.
- The full test program (`tests/platform/zephyr`, `tools/ci/zephyr_qemu_suite.sh`) runs on a Cortex-A9
  (`qemu_cortex_a9`, the SDK's `qemu-system-xilinx-aarch64`). It contains Catch2, the conformance suite and the 615A
  engine tests. It runs **231 test cases and 36 355 assertions. All pass, and the counts are the same as on native_sim**
  (before the process tests were added). Ten runs of one build in a row ran without a failure, and each run took about
  five seconds of QEMU. CI job `Zephyr (QEMU, SDK toolchain)` runs the two programs.

The run of the suite on that toolchain found a 32-bit bug in the fake (`tests/fake/fake_storage.cpp` shifted a
`size_t` by 40). It also found two things that only a board shows. The two are settings of the test program.

The board's MMU must have a kernel address space that holds the image (`CONFIG_KERNEL_VM_SIZE`). With the
default 8 MB, the image panics before the console starts, and QEMU prints nothing. The malloc arena of picolibc
must have a size for the tests. The TFTP block-number wrap tests keep about 131 000 packet records. The records
overran 8 MB with `std::bad_alloc`. native_sim has the host's heap.

No change to the platform layer was necessary. GCC 14.3 at `-O2` gives a warning (`-Wnull-dereference`, on an inlined `std::vector`
allocation) in `load.cpp` and `runner.cpp`. So the build of that program uses `CONFIG_ADL_WARNINGS_AS_ERRORS=n`. The
smoke program builds the platform layer and the libraries with `-Werror` on the Cortex-M3. The C++ features that the
suite uses (exceptions, RTTI, `<expected>`, `<span>`) work on the SDK's libstdc++ and picolibc. Zephyr's POSIX layer
(`CONFIG_POSIX_API`) answers the `open`, `read` and `fstat` calls that Catch2's streams make to the C library.

The run does not show the behaviour of real hardware. It is a Cortex-A9 on QEMU's TCG. So the timing, cache and
interrupt behaviour are those of an emulator. The network is Zephyr's loopback, as on native_sim.

`qemu_cortex_a53` (AArch64) does not link Catch2. The SDK's aarch64 libstdc++ does not have
`basic_streambuf<char>::seekoff(long long, ...)` in the form that Catch2 requests. That is a problem of the SDK and
not of this project. Only the smoke program runs with exceptions off, because Catch2 must have exceptions.

**A target on each port.** `examples/zephyr` and `examples/freertos` are each an [ARINC 615A
target](arinc615a-target.md). CI starts each one on its simulator, with a virtual Ethernet interface (TAP) and the
stack of the port. Then `adl_load` on the Linux host does FIND, three uploads, Information and the two types of
download.

**Where the code is different from the proposals in the tables above.** Each of these differences is something
that the first run of the suite, or a reading of the headers, found:

- **Files.** littlefs gives a file handle the file as it was when the program opened the handle. It holds what a writer
  wrote in the writer's cache until a sync. The interface promises that a reader sees what a writer wrote by the time
  `write` returned. So work was necessary on the two ports to do this.

    The ports sync a new or emptied file when they make it, and they sync each write. A reader looks at the file's
    size before each read and reopens the file when the file has grown. If someone removes the file of a reader, the reader keeps its
    handle. On Zephyr this is `CONFIG_ADL_FS_COHERENT_HANDLES` (on by default). With the option off, a
    different handle sees data after `sync()` or `close()`, at the file system's speed.

    `rename` replaces atomically on littlefs. If a Zephyr file system's rename does not replace (FAT), the port
    removes the destination first. This is not atomic. Exclusive creation is `LFS_O_EXCL` on FreeRTOS. On Zephyr, the
    port looks first, because `fs_open` has no such flag.

- **Mutex.** A Zephyr `k_mutex` is recursive and the interface's mutex is not. So the port refuses `try_lock` by the
  holder (the lock count says that the caller is the holder). A FreeRTOS mutex is not recursive and refuses it by
  itself.
- **Semaphore.** FreeRTOS: a counting semaphore. A give at the ceiling fails, and the failure is
  `resource_exhausted`. Zephyr: a `k_sem` stops at its limit without an error. So the semaphore is a count
  with a `k_mutex` with a `k_condvar`, as in the POSIX port.
- **Queue.** A kernel queue copies items of a fixed size, but a message here can have all lengths until `message_bytes`.
  The two ports keep the messages in slots. They contain the slot numbers on two native queues (`k_msgq`,
  `xQueueCreate`): one queue of free slots and one queue of full slots. So the kernel does the blocking, the ordering
  and the time-outs. The two queues of numbers are the one allocation that a queue makes and that a caller's `storage`
  does not cover.
- **Threads.** Zephyr: a `k_thread` on a stack from `k_thread_stack_alloc` (`CONFIG_DYNAMIC_THREAD`) or on the
  caller's own storage. The port joins it with `k_thread_join`. FreeRTOS: `xTaskCreate`, or `xTaskCreateStatic` on the
  caller's storage.

    You cannot join a FreeRTOS task. So the task signals a semaphore at its end and waits for
    the joiner to delete it. After this, the kernel has nothing left of the task. A task that deletes itself
    does not give this until the idle task runs.

    The task function must not be `noexcept`. On the POSIX simulator port, deleting a task cancels its thread. That
    unwinds the stack with an exception, and a `noexcept` frame turns the exception into `std::terminate`. A real port
    does not unwind, and a `noexcept` function causes no problem there.

- **Memory.** Zephyr: a `k_heap` on an array in `.bss` of `CONFIG_ADL_HEAP_BYTES`. FreeRTOS:
  `pvPortMalloc` with an alignment header (the heap hands out `portBYTE_ALIGNMENT`, and a caller can request
  4096).
- **Clock.** Zephyr: `k_uptime_ticks`, 64 bits. FreeRTOS: `xTaskGetTickCount`, which the port widens to 64 bits by
  counting wraps. The code must read it a minimum of one time in half a wrap, and the runner reads it each time that it
  wakes. The two ports do not wait longer than a day (Zephyr) or an hour (FreeRTOS) in one kernel call.

    Wall time: FreeRTOS has none (`unsupported`). Zephyr reports wall time only after something sets the real-time
    clock.

- **Network.** `receive_from` reads without blocking and waits with `poll`, as on POSIX. If a datagram did not fit,
  Zephyr tells this with `ZSOCK_MSG_TRUNC`. lwIP tells this with `MSG_TRUNC` of `recvmsg`. In this case `recvmsg`
  returns the datagram's length, so the port keeps the smaller value.

    Zephyr answers a bind to an address that no interface has with `ENOENT`. If all of `CONFIG_NET_MAX_CONN` is in use, the answer is
    the same. This is worth knowing when the error comes into view. The port maps `ENOENT` to
    `address_unavailable`. lwIP binds all addresses, so the port looks the address up in the interfaces. The port, and
    not the stack, enforces if a socket can send a broadcast.

**Priorities, as built.** On FreeRTOS, `N` is the priority of the network stack's task
(`Environment::network_task_priority`, default `configMAX_PRIORITIES - 2`). On Zephyr, `L =
K_LOWEST_APPLICATION_THREAD_PRIO` (`CONFIG_NUM_PREEMPT_PRIORITIES - 1`).

| Level | FreeRTOS (higher is more urgent) | Zephyr (lower is more urgent) |
| --- | --- | --- |
| `highest` | `N - 1` | 1 |
| `high` | three quarters of `N - 1` | `1 + (L - 1) / 4` |
| `normal` | half of `N - 1` | `1 + (L - 1) / 2` |
| `low` | a quarter of `N - 1` | `1 + 3 (L - 1) / 4` |
| `lowest` | 1 | `L` |

Each level is a minimum of 1 on FreeRTOS (0 is the idle task's) and is not negative on Zephyr (a cooperative
thread is not pre-empted). With the simulator's configuration (`configMAX_PRIORITIES` 8, `N` 6), the levels are
5, 3, 2, 1 and 1. With `native_sim`'s 15 pre-emptible priorities, the levels are 1, 4, 7, 10 and 14. The outcome
is always `applied`.

**A product must do a check of the plan with its own threads.** On Zephyr, the stack's receive and transmit
threads have priorities of their own (`CONFIG_NET_RX_THREAD_PRIORITY` and the traffic classes). The project did
not use them to select a level here.

**What the simulators cannot show, and nobody checked.**

- All boards: interrupt latency, the MPU or userspace, the cooperative or tickless configurations and SMP. The port uses
  `stack_storage` as the caller made it, and the caller must align it for the architecture.
- A real link. The test programs use the loopback interface only, and the example targets use a virtual Ethernet
  interface. No run sent a 65 KB datagram in fragments on a wire.

    The loopback has a 65535 byte MTU (Zephyr). On the two ports, the pools of the stack hold two times the memory
    for one such datagram in flight. A product's `blksize` must be a size that its stack can send (RFC
    2348). No test exercised reassembly (`IP_REASSEMBLY`, `CONFIG_NET_IPV4_FRAGMENT`).

- Real flash: littlefs on a NOR device with its wear and its power losses. Also the cost of a sync for each
  write, which is the reason `CONFIG_ADL_FS_COHERENT_HANDLES` is there.
- Real hardware, and a 64-bit or exceptions-free build of the suite. The suite ran on the Zephyr SDK's
  GCC, picolibc and libstdc++ on an emulated Cortex-A9. The Cortex-M3 ran only the smoke test (Catch2
  must have exceptions). AArch64 does not link Catch2 (above). FreeRTOS was not built with an embedded
  toolchain at all (no `arm-none-eabi` kernel port, no cross build of lwIP and littlefs here). A target
  must have a C++23 standard library with `<expected>` and `<span>`. The SDK's GCC 14 has them.
- No allocation after start-up. The platform layer allocates a handle for each object, as on the desktops
  ([Area 2](#area-2-memory-memoryhpp)). At this time, the two ports do not get the handles from fixed slots.
- The data loader on the two ports. In the example runs, the loader is on the Linux host and the port is the target.
- The other network stacks and file systems of the design (FreeRTOS+TCP, FAT and FatFs). A port to
  one of them is a new `network_` or `files_` source and not a change to the others.

## Selecting a platform

No setting is necessary for a desktop build. A cross build names its target:

```sh
cmake -DADL_TARGET_PLATFORM=freertos --toolchain <toolchain file> ...
```

`ADL_TARGET_PLATFORM` is a cache variable. One file reads it: `cmake/Platform.cmake`. That file is exempt from the rule
against testing the operating system. All other files read what the platform's fragment declared.
`ADL_TARGET_PLATFORM` accepts `windows`, `linux`, `macos`, `qnx`, `ghs508`, `ghs178b`, `vxworks`, `freertos` and
`zephyr`.

The selector also recognises QNX from `CMAKE_SYSTEM_NAME`, because QNX is the one RTOS that CMake names.
`ADL_TARGET_PLATFORM` names the two INTEGRITY targets. Their toolchain files and presets set it. The toolchain files
give `CMAKE_SYSTEM_NAME` as `Generic`.

A platform's fragment declares `ADL_PLATFORM_STATUS` (`supported`, `experimental`, `unbuilt` or `design-only`). The
selector refuses a design-only platform outright. It refuses an unbuilt platform unless you set
`-DADL_ACCEPT_UNBUILT_PLATFORM=ON`.

A project of its own builds the image of some platforms (FreeRTOS and Zephyr). A project builds an RTOS image around
the product's kernel configuration, port and `main`. For Zephyr, the project builds the image around
`find_package(Zephyr)`. The fragment of such a platform declares where that project is, in `ADL_PLATFORM_PROJECT`. This
project refuses the platform with that pointer. [building](building.md) says how to build each.

Two tests check this. `platform.fragments` checks that each fragment obeys the contract. `platform.selector` checks
that the selector understands an explicit target and that the refusals say why.

You select a platform with a directory that is not in this repository with `ADL_PLATFORM_DIR` also. Then the selector
accepts all names ([a platform kept outside the repository](#a-platform-kept-outside-the-repository)).

## Adding a port

1. Read the platform's section above. Check each claim against its headers.
2. Implement each header in `interfaces/adl/platform/` in `libs/platform/<name>/`. If the system is POSIX, reuse
   `posix/`. QNX does this. It adds some functions, which `posix/posix_os.hpp` declares (`make_pipe`, for the process
   code, is one of them). `process.hpp` is the newest header. A `Host` has a `processes()`, so a port that does not
   implement it does not compile. A system that has no programs to start (an RTOS image, INTEGRITY) returns an
   `UnsupportedProcesses` from it. A POSIX system with no `fork` names `posix/process_unsupported.cpp` in its
   fragment, not `posix/process_posix.cpp`.
3. Fill in the fragment. Set its status to `unbuilt`. List the files.
4. Build the port. Run the conformance suite on the target. A system that cannot start a program returns `unsupported`
   from `Processes::start` and holds an `UnsupportedProcesses` (`unsupported_processes.hpp`). Then the tests with the
   tag `[process]` warn and return. A system that can start one implements `Processes` and passes them. The suite
   uses only the interfaces. It also must have a Catch2 that runs on the target, or a small harness that calls the
   same functions. `tests/platform/rtos_support/test_sources.cmake` lists the sources that the two RTOS programs run.
   `tests/platform/rtos_support/temp_dir.hpp` replaces the scratch directory on the host file system that the desktop
   tests use.
5. Change the status to `experimental` when CI builds the port and runs the suite on a simulator. Change the status to
   `supported` only when the port runs on the target.

## A platform kept outside the repository

A port can be out of the directories of this repository. You can build a port for a private system, or one that
you only try, from a directory of its own. A fork is not necessary, and you add nothing in `libs/platform/`:

```sh
cmake -DADL_TARGET_PLATFORM=myos -DADL_PLATFORM_DIR=/path/to/myos-port ...
```

`ADL_TARGET_PLATFORM` names the platform. The name has lower-case letters, digits and underscores, and starts with a
letter. It can be a name that the selector does not know. `ADL_PLATFORM_DIR` is the directory that holds its
`platform.cmake` and its sources. The selector includes `<directory>/platform.cmake` and not
`libs/platform/<name>/platform.cmake`. It does the other checks as it does for each platform ([how CMake
selects](platform-isolation.md#how-cmake-selects)).

If the name is one that the selector knows, the selector continues to read the directory that you give. It does
not read the repository's directory of that name. Without `ADL_PLATFORM_DIR` the selection is what it always was.

A configure stops and says which fault it found in these cases. You set `ADL_PLATFORM_DIR` without a name. Or the
directory is not there, or it has no `platform.cmake`. [Building](building.md#a-platform-from-another-directory)
has an example that you can run.

### Writing the fragment

The fragment fills in the same contract as an in-tree one (the header comment of `cmake/Platform.cmake`). The build
checks it against the contract in the same way. The selector sets three variables before it includes the fragment:

| Variable | Is |
| --- | --- |
| `ADL_PLATFORM_ROOT` | The directory `libs/platform` of this repository: the shared sources (`posix/`, `detail/`) and the interface headers (`interfaces/`) |
| `ADL_PLATFORM_DIR` | The directory of the platform being built: the one the option gave, and `libs/platform/<name>` when it was not given |
| `ADL_PLATFORM_EXTERNAL` | `ON` when the option was given. If not, `OFF` |

A relative path in `ADL_PLATFORM_SOURCES` starts at `ADL_PLATFORM_ROOT`, as it does in the
fragments of the repository. The build uses an absolute path as it is. So the fragment names the shared sources as
the in-tree fragments name them. The build compiles them from the repository and does not copy them. The
fragment names a port's own files from the directory that the option gave:

```cmake
set(ADL_PLATFORM_SOURCES
    ${ADL_PLATFORM_DIR}/paths_myos.cpp
    ${ADL_PLATFORM_DIR}/os_myos.cpp
    detail/arguments_passthrough.cpp
    posix/posix_common.cpp
    posix/clock_posix.cpp
    posix/memory_posix.cpp
    posix/files_posix.cpp
    posix/threads_posix.cpp
    posix/network_posix.cpp
    posix/process_posix.cpp
    posix/host_posix.cpp
    detail/ring_queue.cpp)
```

The fragments of the repository do not change for this, because one form of a path is correct for the two.
`detail/arguments_passthrough.cpp` is the implementation of `arguments.hpp` for a system that gives `main`
the arguments as bytes. Each system but Windows is such a system. If a system gives the arguments in
a different form, its port supplies its own.

The port's sources can include the interfaces (`<adl/platform/files.hpp>` and the others). They can also include the
private headers that the repository's own platforms include (`"posix/posix_os.hpp"`, `"detail/path_rules.hpp"`),
written as they are there. The port's own directory is on the include path after those. So the build finds a header
of the port as `"name.hpp"` or `"subdirectory/name.hpp"`. A header of the same name in the port does not hide one of
the repository's.

### What is checked, and what is not

The rules of [CONTRIBUTING.md](../CONTRIBUTING.md#platform-code) are rules for the files of this repository. They
accept no preprocessor conditional or `#define`. They accept an operating system header only in `libs/platform/` and
`tests/platform/`. In CMake files, they accept a test of the operating system only in the selector and the
fragments. **They do not apply to a port that is not in the repository.** It is its owner's code, and the owner can
use a conditional, a definition or a system header wherever the system must have one.

The rules protect the shared code, and a port cannot change that. It supplies what `adl_platform` supplies, behind
the same interfaces. The checks continue to apply the rules to the shared code for all builds. When a port
comes into the repository, it becomes `libs/platform/<name>/`, with a branch in the selector, and the rules apply to
it from then on. The conditionals come out of the source and into its fragment.

| | For a platform not in the repository |
| --- | --- |
| The contract (`cmake/PlatformContract.cmake`): each variable and hook defined, each file that the fragment lists is there | **Checked**, when CMake configures |
| `ADL_PLATFORM_STATUS`: the selector refuses a design-only platform. It refuses an unbuilt one unless `ADL_ACCEPT_UNBUILT_PLATFORM` is on. It refuses one with an `ADL_PLATFORM_PROJECT` and points to the project | **Applied**, as for each platform. The status is the port's owner's statement. Nothing here has built or run the port, and the table at the top of this page does not list it |
| The compiler's warnings as errors, the sanitizers and the hardening options | **Applied**: the port is compiled as part of `adl_platform`, with what the other platforms get |
| The platform layer's tests (`adl_platform_tests`): the conformance suite against the port's real host | **Run** if the port is built with tests on, which is how a port is tried (the example in [Building](building.md#a-platform-from-another-directory)) |
| `platform.isolation` (`tools/checks/check_platform_isolation.ps1`): conditionals, defines, system headers, operating system tests | **Not checked**: it scans the files that git has in this repository |
| The count of preprocessor conditionals and definitions, held at zero by `tools/preprocessor-baseline.json` | **Not checked**: the same files |
| `platform.fragments` (each fragment holds to the contract on each host) and `platform.selector` | **Not checked**: they read `libs/platform/*/platform.cmake` |
| The CI workflows | **Not run**: none of them builds a directory it does not have |

`platform.external` (`tests/platform/check_external.cmake`) tests the option itself. It copies the fragment and
the sources of the platform that the build targets to a directory not in the source tree. It configures and
builds the project from the copy with a different name. It checks from the compile commands that the build
compiled each file of the copy from the copy. It also checks that the selector refuses each of the mistakes
above by name.

## Gaps and risks

These gaps and risks matter most. They are in the order in which they are likely to cause a problem:

1. **macOS is not run by hand.** CI runs it. It shares the POSIX sources with Linux. It is different in
   `macos/os_macos.cpp`: the condition-variable wait, `F_FULLFSYNC`, the priority range and thread naming. The code
   works around the UDP datagram limit (9216 bytes by default) with `SO_SNDBUF`. The conformance suite sends a
   datagram of 65468 bytes through loopback on the macOS leg of CI. The process code (`posix/process_posix.cpp`) was
   written to compile there and to run there. It uses `fork`, `waitid` with `WNOWAIT`, `F_DUPFD_CLOEXEC` and `pipe`
   with `fcntl`, which macOS has. Nobody ran it on a Mac, and CI is the first run.
2. **The embedded targets are unproven.** FreeRTOS and Zephyr ran on simulators and on nothing
   else ([what that does not show](#the-freertos-and-zephyr-ports)). VxWorks 178C is a
   certifiable profile. Its available API subset (sockets? a file system?
   `pthread`?) is the first thing to find. Only the
   standard VxWorks APIs named above are used here. The project did not do a check of it against the
   178C profile.
3. **`adl::arinc665` allocates**, so "no allocation after start-up" is not true of
   a program that decodes a header file. The route is in Area 2.
4. **Priorities on a desktop are advisory**, and a runner can be late.
5. **Linux treats port 59 as privileged.**
6. **No wall clock on most RTOS targets.** `DNLD_INFO` dates and log timestamps
   must have a source from the product.
7. **The standard is silent on threads, memory and priorities.** So this project
   selected the full threading model here, and a different one may be wanted for a certified target.
