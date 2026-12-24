# Green Hills INTEGRITY platforms

Two platforms for Green Hills Software's INTEGRITY RTOS: `ghs508` for the
commercial INTEGRITY 5.0.8 and `ghs178b` for INTEGRITY-178B. This page is the
review that decided their shape. It covers what the two source trees give, and
what the platform interfaces must have. It also covers how the CMake side finds
a distribution, and what is not known at this time.

Green Hills is the vendor, INTEGRITY the operating system, MULTI (with `ccppc`,
`cxppc`, `gbuild`) the toolchain. VxWorks is Wind River's product and its
`libs/platform/vxworks/` design fragment is untouched by this work.

## Status

| Platform | Status | What that means |
| --- | --- | --- |
| `ghs508` (INTEGRITY 5.0.8) | **unbuilt** | The port is written on the shared `posix/` sources plus a small INTEGRITY delta. No GHS toolchain or INTEGRITY 5.0.8 headers were available when it was written, so nobody compiled it |
| `ghs178b` (INTEGRITY-178B) | **unbuilt** | A native port written against the supplied tree's application API, with the timing pattern of the vendor's own ARINC 615A module. Three interfaces say `unsupported` on purpose: `Threading::spawn`, the full `FileSystem` and `Processes::start` (see below). Not compiled |

The two are not desktops: no Qt, no installers, and the tests are not built for them
(`ADL_BUILD_TESTS=OFF`). The selector refuses the two until
`-DADL_ACCEPT_UNBUILT_PLATFORM=ON`.

## The two source trees

The two are not in the repository. They are in the licensed installations of the vendor's products, and CMake finds them at configure
time (see [Finding the distributions](#finding-the-distributions)). Nothing from them is vendored into the repository.

### `int508` — INTEGRITY 5.0.8, commercial

What the folder is: a **board support package and prebuilt runtime** for a
PowerPC target, not a complete SDK.

| What | Where | Notes |
| --- | --- | --- |
| BSP sources | `bsp/` (131 files) | `mv64x6x` timers/enet/DMA/I2C, `ppc5554`, `rsimp2a`, `riu5554`, serial, flash, PCI, RTC. Kernel-side code |
| Target build files | `target/rsimp2a.bld`, `target/riu5554.bld` | `:ppc_cputype=ppc7455`, `:defines=__rsimp2a__`, `target_os=INTEGRITY`, includes `intppc.bld` |
| Prebuilt runtime | `rsimp2a/` | `libINTEGRITY.so`, `libc.so`, `libposix.a`, `libsocket.a`, `libnet.a`, `libtcpip.a`, `libip4.a`, `libbsp.a`, `libivfs.a`, FFS/MSDOS/NFS, TFTP client/server, `libecxx*.so`, `libscxx*.so` |
| Linker scripts | `rsimp2a/default.ld`, `default_256MBFlash.ld` | GHS linker syntax (`CONSTANTS`/`SECTIONS`) |
| Build driver | `rsimp2a/system_libs.gpj` | `-bsp rsimp2a`, `-os_dir c:/ghs/int508` |
| OS headers | **not here** | They come from the MULTI/INTEGRITY installation the `.gpj` names (`C:/ghs/int508`) |

So the folder gives the board layer and the libraries. The headers (and the
compiler) are the installation. `FindIntegrity` thus must have the two
`INTEGRITY_ROOT` (the installation) and `INTEGRITY_BSP_ROOT` (this folder), and
says which one is missing.

### `int178B` — INTEGRITY-178B

What the folder is: a **kernel/BSP source distribution with an incomplete
application include set** (`rtos-i40-178B-bae-04252008`), plus prebuilt
libraries for two boards.

| What | Where | Notes |
| --- | --- | --- |
| Application headers | `INTEGRITY-include/` | `INTEGRITY.h`, `fcntl.h`, `sys/time.h`, `sys/types.h`, `ipflite/`, `arinc615a/`, `auditlog.h`, `boottable.h` |
| C library subset | `ansi/` | ctype, errno, float, limits, math, stdbool, stddef, stdint, stdlib, string. **No `stdio.h`, no `unistd.h`, no `sys/stat.h`** |
| C++ headers | `eecxx/` | Green Hills *Embedded* C++ (`new`, `cstddef`, ..., `yvals.h`) |
| BSP and kernel | `bsp/`, `kernel/`, `asp/`, `intlib/`, `shared/` | Sources and kernel-side headers (`kernel/task.h`, `kernel/clock.h`, `kernel/semaphore.h` are kernel internals) |
| IP stack | `tcpip/ipflite/`, `INTEGRITY-include/ipflite/` | BSD-style socket calls on `ipflite` |
| Prebuilt libraries | `rsimp2a-bae/`, `sim800/`, `ippc*/` | `libINTEGRITY.a`, `libkernel.a`, `libbsp.a`, `libipflite.a`, `libipfliteclient.a`, `libansi_178b.a`, per-CPU `ippc` archives |
| Linker | `INTEGRITY.ld` | GHS `-sec` map with `.picbase`, `.textchecksum`, `.datachecksum` |
| Build file | `target/rsimp2a-bae.bld` | `:toolchain=ghs`, `:processor=ppc`, `:ppc_cputype=ppc7400`, `:defines=INT_178B CLIBS_178B NO_TRACEPOINTS`, `:nostdinc=true`, `:staticlink=true`, `-Xnosmallprologue` |

The **application-facing** API in `INTEGRITY.h` is the set marked `/*c*/`:
`CreateSemaphore`, `CreateHighestLockerSemaphore`, `WaitForSemaphore`,
`ReleaseSemaphore`, `SynchronousSend`/`SynchronousReceive`, the `CreateConnection`
family, `GetTimeOfCurrentPartitionWindow`, `CurrentTask`, `Yield`, `Exit`, and the
`Time` arithmetic helpers. Tasks, clocks and memory regions are made by the kernel
image's configuration (`kernel/global_table.c`, the `.gpj`/`.bld` files), not by
the application.

`ipflite` gives `socket`, `bind`, `connect`, `sendto`, `recvfrom`, `select`,
`setsockopt` and `socket_close` (the close is not `close`). It has no `poll`.
The header defines only `SO_SNDBUF`, `SO_RCVBUF`, `SO_SNDLOWAT`, `SO_RCVLOWAT`,
`SO_ERROR` and `IP_TTL`. `SO_BROADCAST` and `SO_REUSEADDR` are not there.

### What the 178B tree does not provide

As a list of *headers*, the tree declares none of the following for an
application. As used in the vendor's own ARINC 615A module (application code for
this OS, in `modules/ghs/arinc615a/`), most of them are there, in a
form that is not POSIX. That module is the evidence the port builds on:

- **No sleep**, but `SetClockAlarm` on a virtual clock and `WaitForActivity`
  together are the sleep and the time-out of the module, and of the port.
- **No timed wait.** `WaitForSemaphore` has no time-out. The module registers
  the semaphore and the clock as activities and uses the id that
  `WaitForActivity` returns. This is the timed wait of the module and of the
  port.
- **No readable monotonic clock.** `GetTimeOfCurrentPartitionWindow` returns the
  start and the end of the *window*, not the current instant. The module's
  clocks come from the primary clock (`FindClock` lives in a kernel-internal
  header) and `CreateVirtualClock`, and the port reads the primary with
  `GetClockTime`.
- **No application task creation.** There is no `TaskCreate`/`TaskSpawn`. Tasks
  are configured into the kernel image, so `Threading::spawn` returns
  `unsupported`.
- **No file-system headers.** `fcntl.h` declares `open`, `creat` and `fcntl`.
  The tree does not declare `read`, `write`, `lseek`, `close`, `mkdir`,
  `opendir`/`readdir`, `stat`, `rename` or `unlink`. Thus the port's
  `FileSystem` returns `unsupported` until the product names its storage.

The two deliberate `unsupported`s (the start of a thread, and files) are the parts that a product must supply. The
tree declares no API for them.

`Processes::start` (starting a different program, `process.hpp`) is `unsupported` on the two ports also. The 178B
image is fixed when it is built, and the port holds an `UnsupportedProcesses` (`unsupported_processes.hpp`). INTEGRITY
5.0.8 is POSIX, but for this project it has no `fork` (its programs are part of the image). The assumption was not
checked against the headers. The fragment of `ghs508` names `posix/process_unsupported.cpp` in place of
`posix/process_posix.cpp`. The tests of processes warn and return on the two.

## The shape

```text
libs/platform/
  ghs/            the INTEGRITY-178B native helpers (error mapping, Time
                  conversion, priority map); not a platform, listed like posix/
                  and exempt from the fragment rule
  ghs/std/        the C++20/23 standard-header shims a GHS toolchain can be
                  short of (either INTEGRITY toolchain can use them), one directory per header so that a toolchain which
                  lacks ONE header sees ONE shim (expected/, span/, bit/,
                  compare/, filesystem/)
  ghs508/         INTEGRITY 5.0.8: platform.cmake, os_ghs508.cpp,
                  paths_ghs508.cpp, and the shared posix/ sources
  ghs178b/        INTEGRITY-178B: platform.cmake and a native port
                  (memory, clock, threads, files, network, paths, host)
cmake/
  FindIntegrity.cmake        the 5.x installation, BSP package and GHS toolchain
  FindIntegrity178.cmake     the 178B kernel/BSP tree
  GhsStdShims.cmake          detects which standard headers the toolchain lacks
  toolchains/ghs-integrity508.cmake
  toolchains/ghs-integrity178b.cmake
```

There are two platform names, not one `ghs` with a profile. The fragments have a
different status, different sources and different libraries. The contract has one
directory for each platform, and `platform.fragments` checks each one on each host.
`ADL_TARGET_PLATFORM` is `ghs508` or `ghs178b`. CMake has no system name for the two, so
it is always named explicitly.

## The 5.0.8 port

INTEGRITY 5.0.8 is POSIX, so the port is the shared POSIX sources plus the
per-system functions `posix/posix_os.hpp` abstracts:

| Interface | Implementation |
| --- | --- |
| `FileSystem` | `posix/files_posix.cpp` (`open`, `pread`, `write`, `fstatat`, `mkdir`, `opendir`/`readdir`, `rename`, `unlink`) |
| `MemoryProvider` | `posix/memory_posix.cpp` (`posix_memalign`, `mlock`) |
| `Threading` | `posix/threads_posix.cpp` (`pthread_create`, `pthread_mutex_t`, a mutex + condition variable as the semaphore) |
| `Clock` | `posix/clock_posix.cpp` (`clock_gettime(CLOCK_MONOTONIC)`, `nanosleep`) |
| `Network` | `posix/network_posix.cpp` (`socket`, `bind`, `sendto`, `recvmsg`, `poll`, non-blocking sockets) |
| `Ipc` | `detail::RingIpc` on the threading above |
| `paths` | `ghs508/paths_ghs508.cpp`: INTEGRITY has no `/proc/self/exe`, so `executable_path` returns empty, and so do `computer_name`, `user_data_directory` and `machine_config_directory` (the interface accepts that) |
| per-system | `ghs508/os_ghs508.cpp`: `host_name`, `is_real_time`, `init_condition`, `wait_condition`, `apply_priority`, `name_current_thread`, `flush_to_storage` |

Libraries, from the BSP package: `INTEGRITY`, `posix`, `socket`, `net`, `c`.
The BSP itself (`libbsp.a`, the `bsp/` sources) belongs to the kernel image, not
to the loader task. The port links the runtime, not the BSP.

**To verify against the installed headers** (each is a place INTEGRITY's POSIX
can are different from Linux's): `pread`, `fstatat`, `dirfd`, `poll`, `mlock`,
`pthread_condattr_setclock`, `fsync`, `SO_REUSEPORT`. A missing one becomes a
function in `posix_os.hpp` with an implementation for each POSIX system, as
the condition-variable clock is. It is not an `#ifdef`.

## The 178B port

At first, this was a design only, because the client headers have no clock,
sleep or timed wait. The vendor's own ARINC 615A module gave the answer
(`modules/ghs/arinc615a/arinc615a_targethardware.c`), which is application code
for this OS. Its timing model is the one the port copies:

1. `CreateVirtualClock(PrimaryClock, CLOCK_ALARM, &clock)` makes an alarm clock
   for each task on the `PrimaryClock`. This is the extern that `INTEGRITY.h`
   declares. `FindClock` is in a kernel-internal header, so the port uses the
   same externs as the vendor's module.
2. `CreateActivity(task, prio, false, id, &activity)` and
   `AsynchronousReceive(activity, (Object)object, NULL)` register an object (a
   semaphore or a clock) as a source of activity for the task.
3. `SetClockAlarm(clock, false, NULL, &deadline)` arms a one-shot alarm at an
   *absolute* time, and `WaitForActivity(&id)` blocks until one of the registered
   sources fires. The id says which. A timed wait has these steps: register the
   semaphore and the clock, set the alarm, and wait. The id then says if the
   semaphore was posted or the time ended. You cannot read a virtual clock made
   with `CLOCK_ALARM` alone, because a read must have `CLOCK_READTIME`. Thus the
   port reads the time from the primary clock and sets alarms on the virtual
   one. The two share the same timer driver.

The port:

| Interface | Implementation |
| --- | --- |
| `MemoryProvider` | A static 512 KiB block (`.bss`), first-fit with coalescing. No OS call, nothing allocated after start-up. `resident` is the same memory: an application partition does not page |
| `Clock` | `GetClockTime` on the primary clock for `now()` (a virtual alarm clock cannot be read). `SetClockAlarm` + `WaitForActivity` for `sleep_for`. The RTC clock (the `RealTimeClock` extern) for wall time, `unsupported` when it is not there |
| `Threading` | `Mutex` from `CreateHighestLockerSemaphore`. `Semaphore` from `CreateSemaphore`/`ReleaseSemaphore` with the ceiling counted in the object, the poll from `TryToObtainSemaphore`, and the timed wait from the pattern above. `spawn` returns `unsupported`: application tasks are configured into the kernel image, and the tree has no client task-creation call |
| `FileSystem` | Each method returns `unsupported`. The tree declares no application file API (`fcntl.h` has `open`/`creat`/`fcntl` and nothing else). A product supplies the storage adapter the design doc describes for targets without one |
| `Network` | `ipflite`: non-blocking `recvfrom` + `select` for the waits, `socket_close`, `getsockname`. `wait_readable` is one `select` on the sockets. Broadcast and port reuse cannot be asked of the stack (the header declares no `SO_BROADCAST`/`SO_REUSEADDR`), which is commented at each place it matters |
| `Ipc` | `detail::RingIpc` on the native semaphores |
| `Processes` | `UnsupportedProcesses`: `start` returns `unsupported`. The image is fixed when it is built |
| `paths` | Empty, as on 5.0.8 |

The port is a working skeleton of all the parts of the interfaces, without those
two deliberate `unsupported`s. The source marks each uncertain spelling, so that
somebody verifies it against the module and the User's Guide at the first
compile. These are the meaning of a `WaitForActivity` id, if a completed
semaphore activity means that the semaphore was taken, and the
`CreateHighestLockerSemaphore` argument.

## C++ standard and shims

The decision, stated one time so it is not re-argued file by file:

- **The interfaces are C++23 and stay C++23.** Nothing in
  `libs/platform/interfaces/adl/platform/` is weakened for a toolchain, and no
  platform code is written to an older standard.
- **The GHS toolchain must support the C++23 language.** A
  MULTI from 2008 does not. The toolchain this work targets does. The standard
  *library* is where the gap can be, and that is the only gap the shims
  cover.
- **A missing standard header gets a shim on the GHS side**, not a change to an interface. The interfaces and the
  platform sources include five headers that are C++20 or newer: `<expected>`, `<span>`, `<bit>`, `<compare>` and
  `<filesystem>`. These have shims in `libs/platform/ghs/std/` (GHS's extensionless-header convention). Each shim has
  only what this code base uses. Thus a new use fails to compile against the shim, which is the purpose.
- **Selection is automatic, and for each header.** `cmake/GhsStdShims.cmake` compiles
  a probe for each header with the toolchain that it found. If the toolchain does not
  have a header, the fragment puts the directory of the shim
  (`libs/platform/ghs/std/<header>/`) first in the include path of the platform.
  Thus the shim comes before the toolchain's own headers. There is one directory
  for each shim. A toolchain without only `std::expected` sees that one shim,
  and does not shadow a header that it has. A gap with no shim is a configure
  error that names the file to add. Where there is no compiler (the
  `platform.fragments` check) nothing is probed, because a fragment declares and
  only a real build compiles.
- **Anything older than C++20 must be there** (`<string_view>`,
  `<optional>`, `<variant>`, `<chrono>`, ...): some toolchains can say that they are C++23
  but not have those. They must have a new set of shims, not a changed interface.

There are two results. `paths.hpp` returns `std::filesystem::path` and stays
as it is. A toolchain without `<filesystem>` gets the minimal shim: a `path`
that constructs from anything, compares, and is always empty. This is correct on
INTEGRITY, where `executable_path()` returns `{}`. And the platform code keeps
its C++23 spelling throughout.

The shims define names in `namespace std`. The standard calls this undefined
behaviour, but it is the accepted procedure to add one header to one toolchain.
Only GHS builds compile them.

## Finding the distributions

`cmake/FindIntegrity.cmake` and `cmake/FindIntegrity178.cmake` are module-mode
packages (`find_package(Integrity)` / `find_package(Integrity178)`). Each
accepts a root on the command line or in the environment and searches the usual
places. The two do not include vendor files.

| Input | Meaning |
| --- | --- |
| `INTEGRITY_ROOT` | The INTEGRITY 5.x installation: the directory with `include/INTEGRITY.h` and the GHS runtime libraries |
| `INTEGRITY_BSP_ROOT` | The board package (the `int508` directory of the installation): `bsp/`, `target/`, the prebuilt `rsimp2a/` |
| `INTEGRITY_BSP` | Board name, default `rsimp2a` |
| `INTEGRITY_TARGET_CPU` | Default `ppc7455` |
| `INTEGRITY_VERSION` | Default `5.0.8` (also derived from an `intNNN` root) |
| `INTEGRITY_TOOLCHAIN_ROOT` | The MULTI installation with `ccppc`/`cxppc` |
| `INTEGRITY178_ROOT` | The 178B tree (the `int178B` directory of the installation) |
| `INTEGRITY178_BSP` | Board, default `rsimp2a-bae` |
| `INTEGRITY178_TARGET_CPU` | Default `ppc7400` |

Results, for the two: `_FOUND`, `_VERSION`, `_INCLUDE_DIRS`, `_LIBRARIES`,
`_LIBRARY_DIRS`, `_LINKER_SCRIPT`, `_BSP_INCLUDE_DIRS`, `_BSP_SOURCES`,
`_COMPILE_DEFINITIONS`, `_COMPILE_OPTIONS`, `_C_COMPILER`, `_CXX_COMPILER`,
`_ASSEMBLER`, `_LINKER` and `_BUILD_TOOL`. There is also an imported
`_::Runtime` target with the include directories, definitions, options and
libraries. A platform fragment adds that one target to
`ADL_PLATFORM_LINK_LIBRARIES`. The contract does not get a new variable for each
toolchain.

The find modules fail with an explanation only when the platform is actually
being built: `platform.fragments` includes each fragment in a bare `cmake -P`
process, where a missing installation must not fail the check.

## Building

```sh
cmake --preset ghs508-ghs-debug
cmake --build --preset ghs508-ghs-debug
```

The toolchain file sets `CMAKE_SYSTEM_NAME` to `Generic`, because CMake has no
INTEGRITY platform module (it has the GHS compiler modules). It sets the
compilers to `ccppc`/`cxppc` and it sets the CPU flag. It sets
`CMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY`, because the link of a GHS
executable must have the INTEGRITY linker directives, and `gbuild` does it. The
CMake build makes the static libraries and objects. The last INTEGRITY image
is linked by the product's `.gpj`/`.bld`, as the vendor intends, and
`FindIntegrity` gives the linker script and BSP sources for it.

## Open questions

Answers to these questions are necessary before the two platforms can be compiled:

1. **The 178B file system and task table.** The port's `FileSystem` and `spawn`
   are `unsupported`, because the tree has no application file API and no client
   task-creation call. The product decides which storage adapter stands in for
   `FileSystem`, and if the loader's runner thread is a configured task.
2. **Which board.** 5.0.8 has `rsimp2a` and `riu5554`. 178B has `rsimp2a-bae`
   and `sim800`. The defaults above are the ones the build files in the trees
   name. A product can use a different one.

[C++ standard and shims](#c-standard-and-shims) answers the C++-level question
that was first in this list. The interfaces stay C++23. If a GHS standard
library does not have a header, it gets a shim.

## What is done, and what is next

Done: the two find modules, the two toolchain files, the selector branches and
the presets. It also has the `ghs508` port on the POSIX sources and the
`ghs178b` native port. The standard-header shims with their detection, and the
tests that compare them with the contract, are also there.

Next: compile `ghs508` against a real installation and correct the places where
INTEGRITY's POSIX is different. Then compile `ghs178b` and verify the
clock/activity spellings against the vendor's module. Also decide the two
questions above with the product.
