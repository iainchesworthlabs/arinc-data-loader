# An ARINC 615A target on Zephyr

This application is an ARINC 615A target. It answers FIND and serves the Information, Upload and Download operations. A load that arrives whole and passes the checks is kept on the board's flash, in `/lfs/adl/installed/<part number>`.

It is [the target engine](../../docs/arinc615a-target.md) with the reference equipment of `libs/target_reference`. To make it your equipment, replace the reference equipment in `src/main.cpp` with a `TargetApplication` of your own.

## What has run

It runs in Zephyr 4.4.2's `native_sim`, where Zephyr is a Linux process with its own network stack on a TAP interface. `adl_load` on the same computer found it, uploaded the sample media sets to it and downloaded from it, over that interface, on ports 59 and 1001. CI repeats this (`tools/ci/zephyr_target.sh`).

It has not run on a board.

## Build and run in the simulator

You need a Zephyr 4.4 workspace ([Building](../../docs/building.md) says how this repository sets one up).

```sh
west build -b native_sim/native/64 examples/zephyr
```

Make the TAP interface the program connects to, once:

```sh
sudo ip tuntap add dev zeth mode tap user "$USER"
sudo ip addr add 192.0.2.2/24 broadcast 192.0.2.255 dev zeth
sudo ip link set zeth up
```

Start the target:

```sh
build/zephyr/zephyr.exe
```

In a second terminal, use the data loader. It listens on port 59, so on Linux it needs the privilege to bind it:

```sh
adl_write_payloads sets
sudo adl_load find
sudo adl_load upload --target 192.0.2.1 --position HNPFMS_L --media-set sets/arinc615 --all-loads
sudo adl_load information --target 192.0.2.1 --position HNPFMS_L
```

## On a board

The application needs:

- Ethernet that Zephyr supports.
- A flash partition with the devicetree label `storage_partition`, for the loads.
- Enough RAM for the network buffers, the 256 KB heap of `CONFIG_ADL_HEAP_BYTES` and the target's workspace of about 80 KB. Reduce these in `prj.conf` for a smaller board.
- A toolchain with a C++23 standard library. The Zephyr SDK's has one.

Set the board's address in `prj.conf` (`CONFIG_NET_CONFIG_MY_IPV4_ADDR`), and who the target says it is in the `ADL_TARGET_` options of `Kconfig`. Then build for your board and flash it:

```sh
west build -b <your board> examples/zephyr
west flash
```

## What to change for real equipment

| Do this | Where |
| --- | --- |
| Refuse a load that is not for your hardware | `on_load_header`: check `header.target_hardware_ids` |
| Report what is really installed | `configuration` |
| Write the load to where it runs from | `install`. If it takes more than a few seconds, return `InstallResult::pending` and call `Target::complete_install` when done |
| Take operations only when it is safe | `on_operation_request`: deny or ask the loader to wait |

ARINC 615A has no way to say who sent a load. Add that check, or keep the network closed.
