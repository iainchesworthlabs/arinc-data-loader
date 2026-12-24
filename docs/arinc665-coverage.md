# ARINC 665-3 coverage

This page reviews `docs/specs/665-3.pdf` against `adl::arinc665`. It shows what each section requests, where the library
does it, and which tests hold it down. It is also the list of places where the standard is unclear. An interoperability
test matters most in those places. The project tried the library against [one other
implementation](#checked-against-another-implementation).

Where a table says **error**, the library refuses the file. In these cases the standard says "must", or the library cannot
read the layout without the item. Where it says **finding**, the library reads and writes the file and reports the
departure in a `Finding`. In these cases the standard says "should". The section numbers are the section numbers of the 665-3
edition in `docs/specs/`.

## In short

- The library writes and reads each file format in sections 2 and 3. The formats are the header file (`.LUH`), the batch
  file (`.LUB`), and the three lists (`LOADS.LUM`, `FILES.LUM`, `BATCHES.LUM`). It also writes and reads the CRCs of
  section 4 and the five check values of section 5. It writes and reads the file organisation of the media set (3.2.4)
  and the label (3.3).
- The library can build a load from file contents (`build_load`) and a media set from loads (`build_media_set`). It can
  read back the two and verify them end to end (`verify_load`, `read_media_set`). It can also verify a load that arrives
  a block at a time, as it does at a target (`StreamingLoadVerifier`).
- The tests compare each format byte for byte with a second implementation (`tests/golden/make_golden.py`). It is a
  separate implementation, written from the standard's tables. The comparison catches a mistake in the C++. It cannot
  catch a misreading that the two share.
- The tests also read media sets that a tool of a different author wrote
  ([Checked against another implementation](#checked-against-another-implementation)).
- The library writes and reads the files of a media set in memory. Putting them on a disk is not part of this library.
  `adl::media_tree` (`libs/media_tree`) writes the members to a directory tree and reads one back. It maps the standard's
  backslash pathnames to native paths (`media_tree_test`).

## Section by section

| Section | What the standard asks | Where | Tests |
| --- | --- | --- | --- |
| 1.3.2, 3.4 | Words of 16 bits, multi-byte values most significant byte first | `wire.hpp` `WordWriter`/`WordReader` | `golden_test`, `header_file_test`, `batch_file_test`, `media_files_test` (and the other golden and layout tests) |
| 1.3.3 | Text is ASCII | strings are `std::string`, and the bytes stay as given | `header_file_test` |
| 1.4.1 | Format versions 0x8004 (load), 0x9004 (batch), 0xA004 (media) | `FileFormatVersion`. The decoders make sure of the class and a version that is these or newer | `header_file_test`, `batch_file_test`, `media_files_test` (damage) and `load_test` |
| 1.4.2 | Creators do not add fields of their own at expansion points | the encoders write none, and there is no place to add one | by construction |
| 1.4.3 | A tool reads a newer version of its class through the pointers | each decoder walks by pointer and ignores what it does not know. A decoder accepts a newer version number | `header_file_test` ("read by its pointers"), `batch_file_test`, `media_files_test` |
| 1.4.4 | Absolute pointers count words from the start, and "20" is for the Load PN. Relative pointers give the distance to the next entry, and this includes the pointer. They are 0 in the last entry | header, lists and batch encoders and decoders | `header_file_test` ("fixed layout", "pointer of a list entry"), `batch_file_test`, `media_files_test` |
| 1.5 | Target hardware IDs: four hex characters (ARINC 429), or 4 to 15 characters that start with a manufacturer's code | `check_target_hardware_id` | `naming_test` |
| 1.6 | Electronic distribution | the file formats are the same for each medium. The library does not build packaging for distribution | n/a |
| 2.1.1 | Part number `MMMCC-SSSS-SSSS`, upper-case alphanumerics, no I O Q Z in SSSS-SSSS, no blanks | `check_load_part_number`, `make_load_part_number` | `part_number_test` |
| 2.1.1 | A 615A loader does not refuse a part number for its format | `PartNumber` holds text of all types. A departure from the format is a finding | `part_number_test` |
| 2.1.2 | ARINC gives the manufacturer's codes | the library does not hold the list (Attachment 1), so it checks a code for its form only | n/a |
| 2.1.3, App. E | Check characters: exclusive-or of the characters without delimiters, two upper-case hex digits (`ACM47-1234-5678`) | `check_characters` | `part_number_test` (the standard's example) |
| 2.2.1 | A load is a header file, one or more data files and optional support files. File names are unique in a load and are case-sensitive. Header and data files are whole words | `HeaderFile`, `build_load`. Zero data files is an **error**, and the other items are findings | `header_file_test`, `load_test` |
| 2.2.2 | File names have a maximum of 255 characters, are printable, have none of `~ / : \` and are not `.` or `..`. The header file name starts with the manufacturer's code | `check_file_name`, `check_header_file_name` | `naming_test` (see [the file name list](#places-the-standard-is-unclear)) |
| 2.2.2.1-3 | Extensions: header `LUH`, data `LUP` (recommended), support any extension that is not reserved | `check_header_file_name`, `check_data_file_name`, `check_support_file_name` | `naming_test` |
| 2.2.3.1.1 | Header File Length: words, itself included | `encode_header_file`, `decode_header_file` | `header_file_test`, `golden_test` |
| 2.2.3.1.2 | Load File Format Version | as 1.4.1 | as 1.4.1 |
| 2.2.3.1.3 | Part Flags: bit 0 set means a download part. The other 15 bits are 0 | `PartFlags` | `header_file_test`, `load_test` |
| 2.2.3.1.4-.11 | The eight absolute pointers. 0x0000 where a part is not there (support files, user data, load type, positions) | `encode_header_file` writes them, and `decode_header_file` checks each against the body | `header_file_test` ("nothing optional", "outside the body") |
| 2.2.3.1.12, .15, .19, .23, .30, .43, .55, .56, .58 | Expansion points | the decoder skips them by pointer on reading | `header_file_test` |
| 2.2.3.1.13-.14 | Load PN: length, text, NUL to a full word | `WordWriter::string` | `header_file_test` ("odd-length"), `golden_test` |
| 2.2.3.1.16-.18 | Load Type Description, Load Type ID. They are not there when the pointer is 0 | `LoadType` | `header_file_test`, `limits_test` |
| 2.2.3.1.20-.22 | Target HW IDs (count, each length and text) | `HeaderFile::target_hardware_ids` | `header_file_test`, `limits_test` |
| 2.2.3.1.24-.29 | Target HW IDs with positions, each with its positions. The ID is in the list (recommended) | `TargetHardware`, `check_header_file` | `header_file_test`, `golden_test` |
| 2.2.3.1.32-.42 | Data files: relative pointer, name, PN, length in words, CRC-16, length in bytes (64 bits), check value | `DataFile` | `header_file_test` ("a data file's length is given in words and in bytes"), `load_test`, `golden_test` |
| 2.2.3.1.31 | A minimum of one data file | **error** on writing and reading | `header_file_test`, `load_test` |
| 2.2.3.1.37, .39 | A half-word at the end of a data file counts as a word. The words and the bytes must agree | `words_of`. A disagreement is an **error** on reading | `header_file_test` |
| 2.2.3.1.44-.54 | Support files: pointer, name, PN (can be empty), length in bytes (32 bits), CRC-16, check value | `SupportFile` | `header_file_test`, `load_test`, `golden_test` |
| 2.2.3.1.40-.42, .52-.54, .59-.61 | Check value: length (which counts its own two fields), type and value. When it is not used: 0x0000 and nothing more | `WordWriter::check_value`, `WordReader::check_value` | `header_file_test`, `integrity_checker_test` |
| 2.2.3.1.57 | User defined data, whole words, optional | `HeaderFile::user_defined_data` | `header_file_test`, `golden_test` |
| 2.2.3.1.61 | Load Check Value of the full load without its own fields and the two CRCs | `build_load`, `verify_load`, `StreamingLoadVerifier` | `load_test` ("a load verifies as it arrives, whatever the size of the pieces"), `golden_test`, `other_tool_test` ("another tool's set of two loads and a batch, with check values, verifies") |
| 2.2.3.1.62 | Header File CRC-16 of the header without itself and the Load CRC | `encode_header_file`, `decode_header_file` (**error** `bad_crc`) | `header_file_test`, `robustness_test` |
| 2.2.3.1.63 | Load CRC-32 of the full load without itself, calculated after the Header File CRC | `build_load`, `verify_load`, `StreamingLoadVerifier` | `load_test` ("the streaming verifier checks the Load CRC of the whole load"), `golden_test`, `other_tool_test` ("a media set another tool made is read and verifies") |
| 2.2.3.2, 2.2.3.3 | Data and support file content is the supplier's | the library holds it as opaque bytes | `load_test` |
| 2.2.4 | Compression and encryption of files. CRCs and check values are of the last form | the library does not look in a file, so its CRCs are of the bytes that the caller gives it. Compressing or encrypting is for the caller | n/a |
| 2.3.1, 2.3.1.1-.20 | Batch file: version, PN, comment, load-list blocks with a position, loads (header file name, load PN), CRC-16 | `BatchFile`, `encode_batch_file`, `decode_batch_file` | `batch_file_test`, `golden_test`, `other_tool_test` ("another tool's set of two loads and a batch, with check values, verifies", "the batches of every sample set name only loads that are on it") |
| 3.1 | Media set PN: at most 15 characters, no blanks, no hyphen at the end, no I Q Z | `check_media_set_part_number` | `part_number_test` |
| 3.2 | 1 to 255 members. X is from 1 to Y | `MediaSetIdentity`. X = 0 or X > Y is an **error** | `media_files_test`, `media_set_test` |
| 3.2.1 | LOADS.LUM, FILES.LUM and BATCHES.LUM are in the root of each member. This code writes BATCHES.LUM only when the set has a batch. It reads BATCHES.LUM as optional. FILES.LUM lists all files but itself. Files are in a maximum of four directories. A file is fully on one member | `build_media_set`, `read_media_set` | `media_set_test` |
| 3.2.2 | Reserved extensions (Table 3.2.2-1) | `is_reserved_extension`, and the file name checks | `naming_test` |
| 3.2.3.1, .1-.25 | LOADS.LUM: PN, X and Y, for each load a PN, header file name, member and target IDs, then user data and CRC-16 | `LoadsList`, `encode_loads_list`, `decode_loads_list` | `media_files_test`, `golden_test` |
| 3.2.3.2, .1-.30 | FILES.LUM: for each file a name, pathname, member, CRC-16 and check value, then user data, then its own check value and CRC-16 | `FilesList`, `encode_files_list`, `decode_files_list` | `media_files_test`, `media_set_test`, `golden_test`, `other_tool_test` ("another tool's two-member set is read, with a finding about its file lists") |
| 3.2.3.2.20 | A file's CRC in FILES.LUM is of the full file. For LOADS.LUM and BATCHES.LUM it is 0x0000 | `build_media_set` | `crc_test`, `media_files_test`, `media_set_test` |
| 3.2.3.3, .1-.22 | BATCHES.LUM: for each batch a PN, file name and member, then user data and CRC-16 | `BatchesList`, `encode_batches_list`, `decode_batches_list` | `media_files_test`, `golden_test` |
| 3.2.3 | The lists are the same on each member but for X and the CRC | `build_media_set` builds them from one description. `read_media_set` refuses members that disagree (**error** `inconsistent`) | `media_set_test` |
| 3.2.4.1.1 | A load's files are in its part root directory, named for the PN without hyphens | `PlacedLoad::part_root_directory` | `media_set_test` |
| 3.2.4.1.1-.2 | ARINC 615 and Boeing legacy parts: `diskNNN` directories in the part root | `FilePlacement::subdirectory` | `media_set_test`, `compatibility_test` |
| 3.2.4.2 | Resolving a file name: in the part root directory, then by CRC, then the first | `resolve_listed` in `media_set.cpp` | `media_set_test` (duplicate names), `compatibility_test` |
| 3.2.4.3 | Directory structure for electronic distribution | not built (see 1.6) | n/a |
| 3.3 | Label: the seven necessary items, the recommended identification, the date format | `MediaLabel`, `format_label`, `check_label` | `media_label_test` |
| 3.3.2 | Label layout, type size, colour | for whatever prints the label | n/a |
| 3.4 | Media types: FAT disks, PC Cards, ISO 9660 CDs, hard disks | the file system is not in the library | n/a |
| 4.1-4.2 | CRC definition and rules: most significant bit first, no reflection | `Crc<>`, `make_crc_table` | `crc_test` |
| 4.3 | Parameters: CRC-8 (X^8+1, init 0), CRC-16 (0x1021, init 0xFFFF), CRC-32 (0x04C11DB7, init and xor-out 0xFFFFFFFF). The check values for `00 01 ... FF` | `crc8_parameters`, `crc16_parameters`, `crc32_parameters` | `crc_test` (also as `static_assert`) |
| 4.4.1 | A CRC stored in its own domain does not include its field | each file's CRC covers all before it. The Load CRC does not include its own two words | `crc_test`, `load_test`, `robustness_test` |
| 4.4.2 | CRC-16 for small files, CRC-32 a maximum of 512 MB: split larger files | advice to the supplier. The code does not enforce it | n/a |
| 5.1 | Check values are stored big-endian in whole words. A value of odd size has a zero byte before it | `IntegrityChecker::check_value`, `crc_bytes` | `integrity_checker_test` |
| 5.2, Table 5.1 | Types 1 to 5 and their lengths: CRC-8 (2 bytes), CRC-16 (2), CRC-32 (4), MD5 (16), SHA-1 (20) | `CheckValueType`, `check_value_length`, `IntegrityChecker` | `check_value_type_test`, `integrity_checker_test` |
| 5.3.1 | MD5 as RFC 1321 | `Md5` | `digest_test` (RFC test suite, a million `a`) |
| 5.3.2 | SHA-1 | `Sha1` | `digest_test` (FIPS 180 vectors, a million `a`) |
| App. A, B | Structure of a load and of a media set | the data model | `compatibility_test` |
| App. C | Header file, LOADS.LUM and FILES.LUM layouts | as above, with the exceptions below | `golden_test` |
| App. D | Reserved | n/a | n/a |
| App. F | Loads that ARINC 615 and Boeing 777 loaders can also load. CONFIG.LDR and EXCONFIG.LDR are support files. The legacy header is a support file. DISK.DIR and NON_LOAD.CRC are in FILES.LUM only | `arinc615::ConfigLdrFile`, the file name checks, `PlacedFile` | `compatibility_test` |
| App. K, L | The CRC program and the reference files and their CRCs | `Crc<>` | `crc_test` (see [Not yet verified](#not-yet-verified)) |

## Checked against another implementation

Thomas Vogt's open-source ARINC 665 tool suite is separate work and shares no code with this project. The check has
two parts.

**CI reads media sets that the other tool wrote.** The sets are in `tests/fixtures/other_tool_sets`, made from input
that this project invented for the test. `PROVENANCE.txt` there records the version of the tool and the command.
`tests/unit/other_tool_test.cpp` checks these points:

- A set with one load reads and verifies with no finding.
- A set with two loads, a batch and check values reads and verifies.
- A set with two members reads, with a finding about its `FILES.LUM`
  ([choice 9](#places-the-standard-is-unclear)).
- Each batch of this project's sample sets names only loads that are on the set. The other tool refuses a set that
  does not.

**The project also ran the other tool by hand.** The tool read media sets that `adl_make_set` and
`adl_write_payloads` wrote. [What has been checked](status.md#checked-against-another-implementation) has the full run,
with the ARINC 615A part.

## Places the standard is unclear

These are the selections the library had to make. In these places the text, a table and a figure do not say the same
thing, or do not say sufficient. The code holds each selection in one place, so a change is small. Each selection is
worth a check against a load from a different tool.

1. **The order of the files for the Load CRC and the Load Check Value.** Sections 2.2.3.1.61 and
   2.2.3.1.63 say "the entire load". They list the data files, the support files and the header.
   They give no order. The library uses the header file first. Then it uses the data files, then
   the support files. Each group is in the order that the header lists it (`load.cpp`,
   `load_check_value`/`load_crc`). The Load CRC is for the header without its last two words, which
   are the Load CRC. The Load Check Value is for the header until its own fields. So it does not
   include the Header File CRC and the Load CRC too.

   **The maintainer confirmed this as the intended order** (header, data files, support files), and
   [another implementation](status.md#checked-against-another-implementation) uses the files in the same order.
2. **The support file entry.** Table 2.2.3-1 and the field descriptions give a
   support file a 32-bit length in bytes. They also give it a CRC-16 and a check value. Figure C-1
   shows a different entry for support files. It has a 32-bit length followed by the CRC. Then it has a *64-bit*
   length in bytes, as for data files. The library follows the table and the text
   (`header_file.cpp`, `write_support_files`).
3. **The lists in Figures C-4 and C-5.** The figures show a "Header File Pathname"
   in LOADS.LUM and no File Name in FILES.LUM. Tables 3.2.3.1 and 3.2.3.2 give
   LOADS.LUM a header file *name* and FILES.LUM a name and a pathname. The field
   descriptions (3.2.3.1.16-.17, 3.2.3.2.15-.18) say the same. The library follows
   the tables and the text.
4. **The pointer to the next load-list block in a batch file** (2.3.1.12).
   The standard says it is "the pointer to the first word in the group of data for the next block". The
   library writes it as a relative pointer, like the other list pointers. The value
   is the distance from the pointer to the next block's pointer.
5. **No check value.** Section 5.1 gives values for the length and type of a check
   value that is not there. But the copy of the standard that the project used has damaged values. Sections
   2.2.3.1.40-.42 and the equivalent sections for the other files say that the length is
   0x0000. They say that the type and the value are not there. The library does that.
6. **FILES.LUM's own check value** (3.2.3.2.27-.29). The standard says it is a check value of
   the file. It does not say what the value covers. The library uses the file until the check value
   fields, as the Load Check Value does.
7. **File names** (2.2.2). In this copy, the list of characters that are not permitted
   is `"~", "/", ":", "\", "I", "O", "Q"` and a blank. The characters I, O and Q cannot
   be meant for file names. The standard's own `CONFIG.LDR` has an I and an O. So the
   library checks only for `~ / : \`, blanks and non-printable characters.
8. **Four directory levels** (3.2.1). The library reads this as at most four directories below the
   root. If the count includes the root, the limit is three. Then sets that are in the standard
   get findings.
9. **FILES.LUM lists LOADS.LUM and BATCHES.LUM one time for each member.** This is because they are different
   from member to member. Each entry names its member. A different implementation writes a FILES.LUM on each
   member that lists only that member's own two files. The library reads such a set, checks each member's files
   against that member's entries, and reports a finding.
10. **The library writes Data File Length in Bytes** for each data file, as Figure C-1
    shows it. The notes of Table 2.2.3-1 have damaged text where they say if it is
    optional.
11. **Versions.** The decoders accept the right class at the version in 1.4.1 or
    newer. The decoders refuse a load header of version 0x8003 (`bad_version`) because
    it has no pointer to the Load Check Value. They do not guess.

## What reading is lenient about

For some things the standard says "should". It says that a loader must accept a difference from these things.
The decoders do not refuse these:

- spare Part Flags bits that are not 0
- the value of the NUL that pads an odd-length text
- a part number, file name or target hardware ID that is not in the recommended form (these are findings)
- a Load Check Value or file check value of a type that the library cannot calculate. The decoders read and keep it.
  They do not check it. The checks of the header file and of FILES.LUM report it as a finding (clause 5.1) that names
  the type. Thus you can see that the check did not cover all of the set

## Not yet verified

- **A tool that aircraft programmes use.** The library reads media sets that [another
  implementation](#checked-against-another-implementation) wrote, and that implementation reads the library's. It agrees
  on selections 1, 2, 3, 4, 5, 6, 10 and 11 of the [unclear places](#places-the-standard-is-unclear). It is one author's
  reading, not that of a known tool.
- **The random reference files of Appendix L** (T05 to T09) and the Ethernet frame (T10). The publisher posts them, and
  they are not in the standard, so no test covers their CRCs. The tests cover the CRCs of the files that the appendix
  describes fully (T01-T04, T11-T13). The tests cover each CRC width for which the appendix gives a result.
- **Manufacturer's codes.** The library checks them for form, not against Attachment 1.
- **The layout of a tree on a disk** is this project's own. It has one directory for each member, `member_001` to
  `member_255`, with the pathnames of section 3.2.3.2.18 below it. The standard describes media (3.4), not a
  directory of members. A tool that must have its media in a different form must have a copy of the members in that
  form.
- **Linux and macOS by hand.** The tests run on the two in CI ([CI](ci.md)). The project has also run the tests on Linux
  in a container ([testing](testing.md)). Nobody has tried macOS by hand ([building](building.md)).
