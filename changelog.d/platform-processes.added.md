**A new interface in `adl::platform` starts a program and asks it to stop.** This adds public headers
(`adl/platform/process.hpp` and `adl/platform/unsupported_processes.hpp`), and `Host` gains a `processes()`, so a
program that builds its own `Host` or its own platform must add it (an `UnsupportedProcesses` will do on a system that has
no programs to start). `Processes::start` runs a program from an absolute path, with its arguments passed whole as UTF-8,
the caller's own environment, no input and its two output streams on pipes that are read with a time-out. The program is
in a process group of its own, so that `request_stop()` (SIGTERM, or Ctrl-Break on Windows) and `kill()` reach it and what
it started. Destroying the `Process` ends a program that still runs. Windows, Linux and macOS have it, and QNX has it
unbuilt. INTEGRITY, FreeRTOS and Zephyr say `unsupported`. The tests are part of what a port has to pass, and a port with
no programs to start need not run them. See [platform abstraction](docs/platform-abstraction.md#area-5-processes-processhpp).
