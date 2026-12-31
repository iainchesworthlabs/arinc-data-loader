# An ESP32 board as a target

*Experimental.* An ESP32 board can receive its firmware from a data loader, as an ARINC 615A target. The board has two
programs in flash: a small loader, and your application. The loader receives a load with one data file, which is the
image of the application. It checks the image, writes it to flash and restarts into it.

The project built this for the ESP32-S3 and the ESP32-P4 with ESP-IDF v6.1. Its CI loads an ESP32-S3 in Espressif's
emulator. A different project used the component in its own loader and loaded one ESP32-S3 board, one time (2026-12-31,
[below](#a-network-on-usb)). This project has no board of its own in its tests. The interfaces on this page can change.

| Part | Where | What it does |
| --- | --- | --- |
| `Board`, `LoaderBoard` | `libs/slot_target`, `adl/slot_target/board.hpp` and `loader_program.hpp` | You write this class. It has the rules of your board |
| `ImageSlot` | `adl/slot_target/image_slot.hpp` | The place in flash for one image |
| `run_loader_program()` | `adl/slot_target/loader_program.hpp` | The loader, from its start to the restart of the board |
| `refuse_esp_image()` | `adl/slot_target/esp_image.hpp` | Reads the start of an ESP-IDF image and tells why it is not for this board |
| `OtaSlot` | `esp-idf/adl`, `adl/esp_idf/ota_slot.hpp` | The `ImageSlot` for a partition of ESP-IDF |
| The example | [`examples/esp-idf`](https://github.com/iainchesworthlabs/arinc-data-loader/tree/develop/examples/esp-idf) | A loader and an application for the emulated ESP32-S3, and the loader for the ESP32-P4 with Ethernet |

`libs/slot_target` has no ESP-IDF code. It is tested on a computer, and it can be used on other microcontrollers with
an `ImageSlot` for their flash.

## Add the component to a project

`esp-idf/adl` is an ESP-IDF component. Name its folder before the project includes `project.cmake`:

```cmake
list(APPEND EXTRA_COMPONENT_DIRS "<this repository>/esp-idf/adl")
set(COMPONENTS main)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
```

Then your `main` component has `REQUIRES adl`. The component builds the libraries from this repository with the compiler
and flags of ESP-IDF. It uses lwIP and FreeRTOS from ESP-IDF, and no file system. These options are necessary:

| Option | Value | Why |
| --- | --- | --- |
| `CONFIG_LWIP_MAX_SOCKETS` | 16 | Each transfer has a socket. The control port and FIND have one each |
| `CONFIG_LWIP_SO_RCVBUF` | on | The platform layer sets the size of the receive buffer |
| `CONFIG_ESP_MAIN_TASK_STACK_SIZE` | 16384 | If the loader runs in the main task |

The loader is about this:

```cpp
class MyBoard final : public adl::slot_target::LoaderBoard { /* the rules of the board */ };

extern "C" void app_main()
{
    // Put the outputs in their safe state first.
    const auto host = adl::esp_idf::make_host();
    static adl::esp_idf::OtaSlot slot(*application_partition);
    static MyBoard board;
    adl::slot_target::LoaderProgramConfig config; // names, position, time limit
    adl::slot_target::run_loader_program(*host, board, slot, config);
    esp_restart();
}
```

`start_network()` must return true only when the network can receive. The driver of a network starts before its link is
up, and a data loader sends its FIND request only one time.

## Flash layout

The example uses this layout. The two programs can also change places: `OtaSlot` accepts the two arrangements.

| Partition | Type | Offset | Size |
| --- | --- | --- | --- |
| Application | `factory` | 0x10000 | 0x200000 |
| Boot data | `otadata` | 0x214000 | 0x2000 |
| Loader | `ota_0` | 0x220000 | 0x1E0000 |

With this layout, ESP-IDF's bootloader starts the application when the boot data is blank or damaged. It starts the
loader in two conditions: the boot data selects the loader, or the application cannot start. To load the board again,
write boot data that selects `ota_0` (`examples/esp-idf/loader/select_loader.py` makes it), or let the application call
`esp_ota_set_boot_partition()`.

`idf.py flash` writes the image of a project to the `factory` partition. In the loader's project, that would replace the
application. Thus the example stops that command and has `idf.py loader-flash`.

Keep the bootloader's check of the image on (`CONFIG_BOOTLOADER_SKIP_VALIDATE_*` off). The change to the loader when the
application is not complete depends on it. The anti-rollback of ESP-IDF does not operate with a `factory` partition.

## What the loader does

`run_loader_program()` does these steps:

1. It reads `Board::refusal()`. A refusal, for example from an arm switch, counts immediately. It ends when the board gave
   none for one second.
2. If the board refuses, the network stays off. If the application is good, the board restarts into it. If not, the
   loader shows a fault and looks again each second.
3. If the board does not refuse and the boot data selected the loader, it starts the network and waits for a load. If no
   load starts in the time limit and the application is good, the board restarts into the application.
4. If nothing selected the loader, it runs because the application could not start. It looks again, and restarts if the
   application is good. If not, it waits for a load with no time limit.
5. If the board refuses during a load, the loader stops the load and writes no more of the image. The boot data continues
   to select the loader. The network stays on for a maximum of `refusal_linger` (2 seconds) to tell the data loader why.
   If no load is in progress, the network stops immediately.

Set `refusal_linger` to zero on Wi-Fi if the radio must be off when the board is armed. The data loader then gets no
reason, and it stops after its time-outs.

An erase of 64 KB or the check of a complete image cannot be interrupted. If the board refuses during one of these, the
loader sees it when that step ends. If a radio must go off sooner, turn it off from your own task or interrupt.

A board with no arm switch returns no reason from `refusal()`. Set `refusal_clear_time` to zero to remove the wait of one
second.

After an operation fails, the loader waits for the next one.

## The checks of a load

The checks come in this order. The operator of the data loader sees the reason for a refusal.

| When | Check | The old image after a refusal |
| --- | --- | --- |
| Request | The board does not refuse. There is one load | In place |
| Header file | The target hardware ID and the position. One data file and no support file. `Board::refuse_load()` | In place |
| Start of the image | The size. `Board::refuse_image()` with the first 1024 bytes: chip, chip revision, project name, version and your own description | In place |
| All of the image | The CRC and check values of the header file, and ESP-IDF's own check of the image, with its signature if you turned it on | Erased. The loader stays selected |

Nothing is erased before the third check passes. After that:

- The boot data selects the loader before the erase.
- The first 4 KB of the image are written last. If the power stops in a load, the application cannot start and the
  loader starts.
- If the image does not pass the last check, its first 4 KB are erased.

An ESP-IDF project can put a description of its own immediately after the standard one, in the section
`.rodata_custom_desc`. `EspImageStart::custom` gives its bytes to `Board::refuse_image()`.

## Signed images

ARINC 615A has no authentication: any data loader on the network can send a load. Use signed images on each network that
you do not control fully. Build the loader with these options, and sign the application with the key of the loader:

- `CONFIG_SECURE_SIGNED_APPS_NO_SECURE_BOOT`
- `CONFIG_SECURE_SIGNED_ON_UPDATE_NO_SECURE_BOOT`
- `CONFIG_SECURE_SIGNED_APPS_RSA_SCHEME`

The signature is in the last check. So a data loader with no key can erase the application, but it cannot install its own.
Without secure boot, the bootloader does not check the signature. A person with access to the flash can write any image.

The loader does not refuse an older image unless you tell it to. Compare the version, or the secure version, in
`Board::refuse_image()`.

## A network on USB

An ESP32-S3 can be a USB network adapter (CDC-NCM) of the computer that runs the data loader. The example does not have
this. The project that loaded a board did it with its own `start_network()`, on Windows 11 with `adl_load` 1.0.0-rc.2. It
reported these results:

- `find` and `upload` were successful on the first try. The load was 221,808 bytes and took 4.6 seconds. Then the board
  restarted by itself.
- Windows 11 needed no driver.
- Windows Defender Firewall needed an inbound rule for `adl_load.exe`: UDP, each local port, from the address of the
  board. The ports of a transfer change, thus a rule for port 59 is not sufficient.
  `tools/network-access/windows/adl_firewall.ps1` makes such a rule. Use `-RemoteAddress` for the board's address. Use
  `-Profile Private,Public` if Windows calls the network "Public".

If the board gives the computer its address with ESP-IDF's DHCP server, the server also offers the board as the gateway
and as the DNS server. The computer can then send its other traffic and its name requests to the board. Remove the two:

- **Gateway.** Set the gateway of the board's interface to 0.0.0.0. The server then offers none.
- **DNS server.** ESP-IDF v6.1 has no setting for this: with no DNS server set, it offers its own address. Remove option 6
  from the answer before your USB driver sends it.

If the computer has more than one network adapter, give `adl_load` the computer's address on the USB network with
`--local-address`.

## Not done, and not known

- These have not been done on a board: a load of an ESP32-P4, a load through Ethernet or Wi-Fi, a cable that is pulled in
  a load, a power cut in a load, and a board that refuses in a load.
- The erase time of the flash and the time for the check of an image were not measured on a board.
- The project has no loader for a network on USB or on Wi-Fi. `LoaderBoard::start_network()` is yours. If you distribute
  firmware that has Espressif's Wi-Fi libraries, look at their licence with the GPL first. They have no source code.
- Blocks are 1468 bytes at most, because lwIP in ESP-IDF does not join IP fragments by default.
- One load has one image. The loader cannot replace itself or the bootloader. Use a cable for that.
