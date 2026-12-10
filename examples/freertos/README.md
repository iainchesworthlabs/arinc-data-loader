# An ARINC 615A target on FreeRTOS

This program is an ARINC 615A target. It answers FIND and serves the Information, Upload and Download operations. A load that arrives whole and passes the checks is kept in the file system, in `/adl/installed/<part number>`.

It is [the target engine](../../docs/arinc615a-target.md) with the reference equipment of `libs/target_reference`, on FreeRTOS-Kernel with lwIP for the network and littlefs for the files. To make it your equipment, replace the reference equipment in `src/main.cpp` with a `TargetApplication` of your own.

## What has run

It runs on the kernel's POSIX simulator port, where FreeRTOS is a Linux process and its Ethernet is a TAP interface. The flash is in RAM, so what is installed is gone when the program ends. `adl_load` on the same computer found it, uploaded the sample media sets to it and downloaded from it, over that interface, on ports 59 and 1001. CI repeats this (`tools/ci/freertos_target.sh`).

It has not run on a board.

## Build and run in the simulator

You need Linux (or WSL), CMake 3.28 or later, Ninja and a C++23 compiler. CMake fetches FreeRTOS-Kernel, lwIP and littlefs.

```sh
cmake -S examples/freertos -B build/freertos-target -G Ninja
cmake --build build/freertos-target
```

Make the TAP interface the program connects to, once:

```sh
sudo ip tuntap add dev zeth mode tap user "$USER"
sudo ip addr add 192.0.2.2/24 broadcast 192.0.2.255 dev zeth
sudo ip link set zeth up
```

Start the target:

```sh
build/freertos-target/bin/adl_freertos_target zeth
```

In a second terminal, use the data loader. It listens on port 59, so on Linux it needs the privilege to bind it:

```sh
adl_write_payloads sets
sudo adl_load find
sudo adl_load upload --target 192.0.2.1 --position HNPFMS_L --media-set sets/arinc615 --all-loads
sudo adl_load information --target 192.0.2.1 --position HNPFMS_L
```

## On a board

A FreeRTOS image is built around your kernel configuration, your port and your `main`. Take these from this example and bring the rest of your own:

| This example has | Your product has |
| --- | --- |
| The POSIX simulator port | The port for your processor |
| `src/tap_interface.cpp` | The lwIP interface of your Ethernet driver |
| littlefs on an array in RAM | littlefs on your flash, with a lock and unlock in its configuration |
| `tests/platform/freertos/sim/sys_arch_freertos.cpp` | lwIP's `sys_arch` for your port |
| The configuration in `tests/platform/freertos/config.cmake` | Your `FreeRTOSConfig.h` and `lwipopts.h`. [Building](../../docs/building.md#freertos) says what the platform layer needs from them |

You need a toolchain with a C++23 standard library. The program also needs a heap, for the platform layer and for reading a load's header file, and the target's workspace of about 80 KB.

## What to change for real equipment

| Do this | Where |
| --- | --- |
| Say who the target is | The constants at the top of `src/main.cpp` |
| Refuse a load that is not for your hardware | `on_load_header`: check `header.target_hardware_ids` |
| Report what is really installed | `configuration` |
| Write the load to where it runs from | `install`. If it takes more than a few seconds, return `InstallResult::pending` and call `Target::complete_install` when done |
| Take operations only when it is safe | `on_operation_request`: deny or ask the loader to wait |

ARINC 615A has no way to say who sent a load. Add that check, or keep the network closed.
