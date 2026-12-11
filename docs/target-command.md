# The command adl_target

`adl_target` is an ARINC 615A target with no window. It is [the target engine](arinc615a-target.md) with an example equipment whose flash is a folder.

Use it to try a data loader, and as the starting point for a target of your own. It is not in the release packages. Build it from the source on the `develop` branch. To try a data loader against faults on purpose, use [the mock target](mock-target.md).

## Build

```sh
cmake --preset linux-debug
cmake --build --preset linux-debug --target adl_target adl_load adl_write_payloads
```

## Use

```text
adl_target --directory <folder> [options]
```

| Option | Meaning | Default |
| --- | --- | --- |
| `--directory <folder>` | Where the target keeps its files. The folder above it must exist | Required |
| `--thw <id>` | The `THW_ID_POS` the target answers to | `HNPFMS_L` |
| `--hardware-id <text>` | FIND: target hardware identifier | `HNPFMS` |
| `--type-name <text>` | FIND: type name | `FMS` |
| `--position <text>` | FIND: position | `L` |
| `--literal-name <text>` | FIND and Information: literal name | `FMS LEFT` |
| `--manufacturer <code>` | FIND: manufacturer code | `HNP` |
| `--serial <text>` | Information: serial number | `SN-0001` |
| `--bind <address>` | The address to listen on | `0.0.0.0` |
| `--port <port>` | The TFTP control port | 59 |
| `--find-port <port>` | The FIND port. 0 means that FIND gets no answer | 1001 |
| `--operations <n>` | Stop after this many operations | Never |
| `--seconds <n>` | Stop after this many seconds | Never |
| `--help`, `--version` | Print and stop | |

The program writes one line for each thing that happens.

| Exit code | Meaning |
| --- | --- |
| 0 | It served, and stopped when it was told to |
| 2 | The command line was wrong |
| 6 | The folder or a port could not be used |

Ports 59 and 1001 are below 1024. Linux and macOS give them only to a program that has the privilege.

## What it keeps

| Folder | What is in it |
| --- | --- |
| `<folder>/installed/<part number>/` | Each load that arrived whole and passed the checks |
| `<folder>/files/` | What a data loader can download. The target puts `TARGET.LOG` there if the folder is empty |
| `<folder>/incoming/` | The load that is arriving |

An Information operation lists the folders of `installed/` as the installed parts.

## Try it on one computer

This uses high ports, so it needs no privilege.

```sh
adl_write_payloads sets
adl_target --directory flash --bind 127.0.0.1 --port 30959 --find-port 0
```

In a second terminal:

```sh
adl_load upload --target 127.0.0.1 --target-port 30959 --control-port 30960 --position HNPFMS_L --media-set sets/arinc615 --all-loads
adl_load information --target 127.0.0.1 --target-port 30959 --control-port 30960 --position HNPFMS_L
```
