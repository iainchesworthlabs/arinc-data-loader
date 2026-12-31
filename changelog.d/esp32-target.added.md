**An ESP32 board as a target (experimental).** A new ESP-IDF component, `esp-idf/adl`, lets an ESP32-S3
or ESP32-P4 board receive its firmware from a data loader. It checks the hardware ID, the chip and the
project of an image before it erases the installed one, and a power cut in a load leaves the loader in
charge. `examples/esp-idf` is an example that CI loads in Espressif's emulator. A
project that uses the component has loaded one ESP32-S3 board, through a USB network.
See [an ESP32 board as a target](docs/esp32.md).
