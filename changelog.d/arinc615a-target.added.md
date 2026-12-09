**An ARINC 615A target.** A new library, `adl::arinc615a_target`, is the equipment's side of ARINC
615A: it answers FIND, serves the Information, Upload and Download operations, and checks each
load against its header file and Load CRC as it arrives. The command `adl_target`, built from
source, is a target whose flash is a folder, and `examples/zephyr` is the same target on Zephyr.
See [the ARINC 615A target](docs/arinc615a-target.md).
