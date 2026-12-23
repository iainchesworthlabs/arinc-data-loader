# ARINC 615A codec

The codec half of `adl::arinc615a` (`libs/arinc615a`) turns the packets and files of
ARINC 615A-3 into bytes and back. These are the TFTP packets with their options, the FIND packets, and the
12 protocol files of section 6.4. The codec does not send, receive or keep time.

The protocol engine uses the codec. The engine (the operations, the state machines, the time-outs) is in the
same library, under other headers. [The next page](arinc615a-engine.md#shape) describes the engine. [The target
library](arinc615a-target.md) uses the same codec. This page says what the codec does, where the standard is
unclear and what the project selected. It also says what the tests check and what they do not check.

Section numbers are the section numbers of 615A-3. The standard is not in the repository
([docs/specs](specs/README.md)).

[The coverage page](arinc615a-coverage.md) maps the full standard onto the codec and the engine. It has the
same form as [the 665 coverage page](arinc665-coverage.md).

## Shape

| Header | What it holds |
| --- | --- |
| `tftp.hpp` | TFTP packets (RRQ, WRQ, DATA, ACK, ERROR, OACK), block numbers, the options and a builder for them, the WAIT and ABORT messages |
| `find.hpp` | The FIND request and answer |
| `protocol_files.hpp` | `.LCI .LUI .LND .LNO`, `.LCL`, `.LCS`, `.LUR`, `.LUS`, `.LNR`, `.LNS`, `.LNL`, `.LNA`, their names and the Protocol Version |
| `status_code.hpp` | The status codes of Table 6.4.10-1 and which field can hold which code |
| `limits.hpp` | The ports, block sizes, text limits and other figures that the codecs check against |
| `list.hpp` | `List<T>`, the type that holds the entries of a file (below) |
| `error.hpp` | `Error` and `Result<T>` (`std::expected<T, Error>`) |

The library is for an embedded target and for a PC (see the [embedded
direction](architecture.md#the-embedded-direction) and [platform
abstraction](platform-abstraction.md#area-2-memory-memoryhpp)). That is the reason for its shape:

- **Every encoder writes into a span the caller supplies** and returns how many bytes it
  wrote. `encoded_size()` runs the same checks and says how large the buffer must be. A caller
  can size the buffer exactly, or can pick a bound that the caller knows (`max_packet_size()`,
  `find_max_answer_size`). If a buffer is too small, the result is `Error::buffer_too_small`.
  An encoder does not write past the end of a buffer. If an encoder fails for a different
  reason, it reports that reason first.
- **Each decoder returns views over the bytes that the caller gives it.** Texts are
  `std::string_view`, data is `std::span<const std::byte>`, and the entries of a file are a
  `List<T>`. After the decoder has checked all the entries, `List<T>` reads them from the bytes
  when the code walks the list. So decoding allocates nothing, and the decoded value is valid
  only while the bytes are valid. On the way out, `List<T>` takes a `std::array` or a
  `std::vector`, so one type serves the two directions. The code can encode a decoded file
  again as it is.
- **Nothing allocates, throws or needs RTTI.** The library has no `iostream`, no `std::string`
  and no `std::vector`. Each function is `noexcept`, and failures are values. The only buffer
  is the 256 bytes of `OptionBuilder`. The one allocation in the library is in the engine, not
  in the codec: the calculation of a checksum (see [the engine
  page](arinc615a-engine.md#memory-buffers-and-lifetimes)).

  The codec builds no `adl::arinc665` model. It uses that library only for the check value
  numbers (`CheckValueType`). The engine's `checksum.hpp` also uses the `IntegrityChecker` of
  that library.

  The `Zephyr (QEMU, SDK toolchain)` job compiles this library, `adl::arinc665` and the runner
  under `-fno-exceptions -fno-rtti` with the SDK's GCC. Its smoke program runs only the platform
  layer. No job runs the 615A tests without exceptions.
- **A decoder checks lengths before it believes them.** A decoder trusts a count only as far as
  the bytes after the count allow. A file that claims 65535 entries in 10 bytes is `truncated`
  after one step. The decoder does not loop 65535 times.
  `tests/unit/arinc615a_robustness_test.cpp` runs each decoder over each truncation and bit
  change of a good file, and over random bytes. It does this under the sanitizers of the Debug
  build.

## TFTP (section 5.3.2)

The packets are the packets of RFC 1350, in octet mode only. They have the option extension of RFCs 2347,
2348 and 2349 and the two options that 615A adds.

| Opcode | Packet | Layout |
| --- | --- | --- |
| 1, 2 | RRQ, WRQ | opcode, file name, 0, `octet`, 0, then option name, 0, value, 0 for each option |
| 3 | DATA | opcode, block number, 0 to blksize bytes of data |
| 4 | ACK | opcode, block number |
| 5 | ERROR | opcode, error code, text, 0 |
| 6 | OACK | opcode, then option name, 0, value, 0 for each option accepted |

- **The mode** is always `octet` on the way out. On the way in, the codec reads the mode and
  ignores case. A different mode is `Error::unsupported_mode`.
- **Block numbers** are 16 bits. The first DATA block is 1. A WRQ (and an OACK to one) gets an
  ACK with block 0. After 65535, the next block number is 1 (5.3.2.3.9): `next_block()`. The
  codec decodes any block number, 0 included. The engine checks that the number is the expected
  one.
- **A DATA packet** holds a maximum of 65464 bytes. This is the largest block size that RFC
  2348 allows. If the codec decodes a longer packet, it returns `Error::bad_length`. If the
  codec encodes one, it returns `Error::field_too_large`.
- **Options.** `read_transfer_options()` reads the options that the library knows, from the
  options of a request or an OACK. It ignores the other options, as 5.3.2.3.8 asks.

  The known options are:

  - `blksize` (8 to 65464)
  - `tsize` (any 64-bit size, and a read request says 0)
  - `timeout` (1 to 255 seconds)
  - `port` (1 to 65535)
  - `checksum_<n>`

  The codec ignores case when it compares names. If a known option repeats, is not a plain
  decimal number, or has a value out of range, the result is `Error::bad_option`. `OptionBuilder` makes
  the options of a request and formats the numbers into a buffer of its own.
- **The checksum option** (5.3.2.3.8.5) has a name that shows the algorithm. In `checksum_<n>`, `<n>` is the number in
  Table 5.1 of ARINC 665-3 (1 = 8-bit CRC to 5 = SHA-1, `adl::arinc665::CheckValueType`). The selections below say what
  its value is. If the number is well formed but not in the table, the option is unknown, and the library ignores it. If
  `<n>` in `checksum_<n>` is not a decimal number, the result is `Error::bad_option`.

  The engine validates a file against the checksum. By 5.3.2.3.8.5, this validation must not fail the
  transfer.
- **WAIT and ABORT** (5.3.2.3.4 to 5.3.2.3.7) are error packets with error code 0. The text of
  a WAIT starts with `WAIT:` and a number of seconds (0 to 65535). The text of an ABORT starts
  with `ABORT:` and 4 hexadecimal characters, a status code of Table 6.4.10-1. `encode_wait()`
  and `encode_abort()` write the full packet. `interpret_error()` says what an ERROR packet
  is: a `WaitMessage`, an `AbortMessage`, or an ordinary `TftpError`.

  If the text starts with `WAIT:` or `ABORT:` but has no good number after it, the result is
  `Error::invalid_value` and not an ordinary error. This lets the engine tell a broken 615A
  message from a plain failure. The same texts under a different error code are ordinary
  errors. The code after `ABORT:` is any 4 hexadecimal characters, not only the 10 codes of
  Table 6.4.10-1. The codec keeps the code as it is. The engine reports a code that it does
  not know as an abort by the target.

## FIND (Attachment 3)

A request is the opcode 0x0001, one NUL and the byte 0x10. An answer is the opcode 0x0002,
5 NUL-terminated strings and 0x10. The strings have at most 15, 8, 8, 20 and 3 characters. They are the Target
Hardware Identifier, Target Type Name, Target Position, Literal Name and Manufacturer Code.

The functions are `encode_find_request()`, `encode_find_answer()` and `decode_find()`.
Because FIND has no error replies, the engine ignores a request or an answer that does
not decode. An answer does not exceed `find_max_answer_size` (62 bytes).

## The protocol files (section 6.4)

All 12 files start with the File Length (32 bits, in bytes, counting itself) and the
Protocol Version (the two ASCII bytes `A4`). All numbers are big endian.

| Extension | Section | Type | Entries | Encode, decode |
| --- | --- | --- | --- | --- |
| `.LCI .LUI .LND .LNO` | 6.4.1 | `InitializationFile` | none | `*_initialization_file` |
| `.LCL` | 6.4.2 | `ConfigurationList` | `HardwareItem`, each with its `HardwarePart`s | `*_configuration_list` |
| `.LCS` | 6.4.3 | `ConfigurationStatus` | none | `*_configuration_status` |
| `.LUR` | 6.4.4 | `UploadRequest` | `LoadReference` | `*_upload_request` |
| `.LUS` | 6.4.5 | `UploadStatus` | `LoadProgress` | `*_upload_status` |
| `.LNR` | 6.4.6 | `DownloadRequest` | `FileRequest`, then one block of user defined data | `*_download_request` |
| `.LNS` | 6.4.7 | `DownloadStatus` | `FileProgress` | `*_download_status` |
| `.LNL` | 6.4.8 | `DownloadList` | `FileListing` | `*_download_list` |
| `.LNA` | 6.4.9 | `DownloadAnswer` | file names | `*_download_answer` |

A decoder returns:

- `Error::truncated` for a file that ends early, or whose File Length is more than the number of bytes
  that the decoder receives
- `Error::bad_length` for bytes left over, or for a File Length that is less than the number of bytes
- `Error::bad_version` unless the version is `A4`
- after these three checks, the error of the first field that is incorrect

`peek_protocol_version()` reads the version field without decoding the others. A data loader
can use it to refuse a version that it does not know with an ABORT (section 6.4). `extension()`
and `kind_of_file_name()` map the 12 types to their extensions. The extensions are case
sensitive.

## Places the standard is unclear

The project made the selections below. The code holds each selection in one place, so a change is small. Each
selection is a reason to check the codec against a real target or loader. The independent writer
(`tests/golden/make_golden_615a.py`) shares the selections.

1. **What a text field's length counts.** The tables give an 8-bit length before each text.
   They say that the text is "zero terminated". The commentary of section 6.4 says that the length is the
   size of the field. The text does not need to fill the field. The commentary also says that
   an implementer can set the length to the text plus its terminator. An implementer can also set it to zero for
   no text.

   This library writes the length as the number of characters plus the NUL (so `Busy` is
   `05 42 75 73 79 00`). It writes an empty optional text as a lone `00`. It reads a field of
   that many bytes. It takes the text up to the first NUL, or the full field if there is no
   NUL. It ignores any padding after the NUL.

   The consequence is that a text has at most **254** characters. The tables say 255, but 255 characters and the
   NUL make the length 256. If a target counts the characters only,
   with the NUL after them, the codec misreads the text. Then File Length does not agree, and
   the decoder refuses the file. It does not misinterpret the file. A field of 255 bytes with
   no NUL decodes as 255 characters, and the codec cannot write it back.
2. **Which texts can be empty.** The names, part numbers, serial numbers and designations are
   "1 to 255 characters". The codec refuses an empty one (`Error::invalid_value`). Status
   descriptions, amendments, file descriptions and user data can be empty.
3. **Control characters.** The standard recommends that texts are printable and have no control
   characters. The codec refuses control characters (`Error::malformed_text`) in the two
   directions. The reason is that a target's text goes to an operator's screen. The project does
   not want a terminal escape in the text to get there. The codec accepts bytes above 0x7F,
   because the standard says only "8-bit ASCII".
4. **The tables as printed.** The text of the PDF mixes up the field sizes of Tables 6.4.1-1 and
   6.4.6-1. The project uses an 8-bit Status Description Length in
   6.4.1. In 6.4.6 it uses an 8-bit name length and an 8-bit user data length.

   The sizes come from the cells of the table itself and from the field descriptions under the
   table. In Table 6.4.6-1, only the two fields of a file name have the mark "repeated for
   each file". Thus the user defined data comes one time, after the last name. It is a maximum
   of 255 bytes, not text. Before the check against a different implementation, the project
   repeated the user data after each name. With one file, the two layouts are the same bytes.
5. **The status codes.** Table 6.4.10-1 lists 10 codes: 0x0001 to 0x0004, 0x1000, 0x1002 to
   0x1005 and 0x1007. The codes 0x1001 and 0x1006 are not defined. The code 0x1007 has two texts.
   In a `.LUS` entry it is "load of a header file failed". In a `.LNS` entry it is "download of a file failed". It
   is one code in two rows.

   In each field, the decoders accept only the codes that section 6.4.x lists for that field.
   An acceptance answer is 0x0001, 0x1000 or 0x1002. The status of a full operation is 0x0001
   to 0x0004 or 0x1003 to 0x1005. The status of one load or file can also be 0x1007. The
   decoder returns `Error::invalid_value` for anything else.

   The display texts of the table belong to the application. The codec does not contain them.
6. **Fields the standard says must be 0.** The exception timer and the estimated time
   must be 0 when the status is neither 2 nor 4. The standard says that the estimated time
   is 0xFFFF when the target cannot say.

   Decoders return what the file holds. The standard's wording is about what a target sends.
   It is not a reason to refuse the status file of a target.

   The text of 6.4.3 gives the estimated time as "-1 to 2^15-1" and then 0xFFFF. The
   codec carries it as a 16-bit figure, with `estimated_time_unknown` for 0xFFFF.
7. **The ratios** (Load List Ratio, Load Ratio, Download List Ratio) have 24 bits. The standard calls them "three
   characters, right adjusted with leading blanks". The codec holds each ratio as a `std::uint8_t` of 0 to 100.
   It writes a ratio as, for example, `"  7"`, `" 45"` or `"100"`. It reads blanks followed by digits (leading
   zeros too). It refuses a value that is more than 100, all blank, or in a different form.
8. **At least one load.** The codec refuses a `.LUR` with no loads, in the two directions.
   Section 6.4.4 recommends a minimum of one load in the file. Every other list can be empty.
9. **The checksum option's value.** Section 5.3.2.3.8.5 says "a string representation
   depending on the selected checksum algorithm" and says no more. The value is the check value
   as ARINC 665 stores it, written as hexadecimal characters. A 16-bit CRC has 2 bytes. A CRC-8
   has 2 bytes. A CRC-32 has 4 bytes. MD5 has 16 bytes. SHA-1 has 20 bytes.

   The codec writes capitals and reads either case. If the number of characters is incorrect, or a character is
   not hexadecimal, the result is `Error::bad_option`. The codec also refuses a packet with more than one
   checksum option.
10. **The port option's range.** Section 5.3.2.3.8.6 recommends a port from 49152 up. The example of the standard in
    Appendix G requests 1615. The codec takes 1 to 65535. `first_private_port` is for the engine to use as the default.
11. **The FIND manufacturer code.** The size limits say 3 characters. The example in 3-7 prints
    `7HNP` (4 characters). The codec obeys the limit.

    A FIND packet must end with the byte 0x10, and a byte must not follow it. The data list of
    a request must be the single NUL. The codec refuses control characters in the strings, and also 0x10.
12. **WAIT and ABORT texts.** The wait time is decimal digits (a maximum of 5 digits, value a
    maximum of 65535, no sign or space). On the way out, the codec writes no leading zeros. The
    status code is 4 hexadecimal characters. On the way out, the codec writes capitals, and on
    the way in it accepts either case.
13. **An OACK with no options** is not a packet (`Error::bad_option`). The codec refuses an
    option with an empty name. The codec allows unknown options in either direction through the
    builder's `add()`.
14. **What the standard gets wrong.** Section 5.3.2.2 sends the reader to "Section 5.3.2.3.9"
    for the options. The options are in 5.3.2.3.8. The headings 5.3.2.3.8.4 (Part Number) and
    5.3.2.3.8.5 repeat the Timeout Interval paragraph. So there is no part number option, and
    the project did not implement one.

    Attachment 4 lists `.LNI` in the files that the DLP time-out applies to. There is no such
    file, and `.LND`/`.LNO` are the files that the standard means. The engine reads it in this
    way (see [the engine
    page](arinc615a-engine.md#the-data-load-protocol-time-out-attachment-4-4-41)).

    The packet examples of Appendix G are figures of the exchanges only (the sequence, the
    addresses, port 59 and the port option 1615). They contain no packet bytes. So the
    independent check below uses the layouts of RFC 1350 and RFC 2347 and the WAIT and
    FIND examples of the standard.

## What has been checked, and what has not

`tests/unit` ([testing](testing.md)) checks each layout and limit above. The tests use:

- the numbers of the standard (the WAIT example, the FIND request and answer, the 59/1001 ports, block size and
  block wrap)
- round trips
- each truncation, bit change and byte change
- random bytes
- a byte for byte comparison with an independent writer

The independent writer follows the tables. It shares no code with the library, but it shares the
selections above.

**Checked** against [one other implementation](status.md#checked-against-another-implementation). It agrees with
selections 1, 7 and 9. The run showed that the project's layout of `.LNR` was incorrect, and the project corrected it. A
test holds the codec to the bytes of a `.LNR` from that implementation (`tests/unit/protocol_files_test.cpp`).
Wireshark's ARINC 615A decoder also read the captured traffic and found no malformed packet.

**Not checked:** against a real loader or target. The first selections to confirm against a real device are 5 and 11.

**Not in the codec:**

- the checksum values themselves (`adl::arinc665` and the engine calculate and compare them)
- the shape of a `<THW_ID_POS>` (an identifier, an underscore and 0 to 8 characters)
- time-outs and retries (Attachment 4)
- the Sorcerer's Apprentice rule
- any state machine
- the language of the Display Text column of Table 6.4.10-1
