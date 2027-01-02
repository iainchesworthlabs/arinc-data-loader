# ARINC 615A target on an ESP32

An ESP32 board that receives its firmware from a data loader. *Experimental: this example ran in an
emulator, and on no board.*

- `loader` is the program that receives a load. It is [the ESP-IDF component](../../docs/esp32.md) with an example board
  and a fixed IPv4 address.
- `application` is an application to load. It says that it runs.

## Try it in the emulator

You must have Linux, CMake, Ninja, a C++23 compiler and approximately 6 GB of disk. ESP-IDF and the emulator are
installed in a folder of their own.

```sh
tools/ci/install_esp_idf.sh ~/adl-esp-idf
cmake -S . -B build/loader -G Ninja -DCMAKE_BUILD_TYPE=Release -DADL_BUILD_TESTS=OFF -DADL_BUILD_APP=OFF
cmake --build build/loader --target adl_load adl_make_set
. ~/adl-esp-idf/export-adl.sh
ADL_TOOLS_DIR=build/loader/bin tools/ci/esp32_target.sh
```

The script builds the two programs. It loads the application into an emulated ESP32-S3, with wrong images and a power cut
too. The console of the board is in `build/esp32/run/console.log`. CI runs the same script.

## Put it on an ESP32-P4 board

The example has the pins of the ESP32-P4-Function-EV-Board. No person has tried it. Connect the board with a cable for
the first time:

```sh
cd examples/esp-idf/loader
idf.py set-target esp32p4
idf.py menuconfig                 # "ADL loader example": the address, the names, the PHY
idf.py build loader-flash monitor
```

Do not use `idf.py flash`: it is for one program, and the example stops it. The loader now waits at its address. Make a
media set with the image of your application as its one data file, and load it with `adl_load upload`.

## Make it your loader

1. In `main.cpp`, put the outputs of the board in their safe state first.
2. In `example_board.cpp`, write your rules. `refusal()` is for an arm switch or a battery that is low.
   `refuse_image()` is for the project's name, version and description.
3. For different pins or a different network, change `ethernet_esp32p4.cpp`, or write `start_network()` and
   `stop_network()`.
4. For a network that you do not control, turn on [signed images](../../docs/esp32.md#signed-images).
5. In `partitions.csv`, set the sizes for your flash. Offsets of application partitions are multiples of 0x10000.

[The page about ESP32 boards](../../docs/esp32.md) says what the loader checks and in what order.
