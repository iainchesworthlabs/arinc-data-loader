# Glossary

This page is for engineers and technicians who prepare and load software, and for programmers who evaluate the code. It lists the terms that the documents use. It says what each term means here and links to the page that tells you about it in full.

The documents use the terms of the standards in the sense of two reports. One report is ARINC Report 665-3 (*Loadable Software Standards*, published 12 August 2005). The other is ARINC Report 615A-3 (*Software Data Loader Using Ethernet Interface*, published 30 June 2007). A term that is the project's own, such as *finding* or *receipt*, says so. The project makes no claim about other editions of the two standards.

- **Abort.** The operator's request to stop an operation. The loader tells the target. The operation ends when the target confirms, or after 13 seconds of silence from the target. See [Upload](user-guide/upload.md#while-it-runs).

- **Activity log.** The loader's list of what the target said and what the loader noticed, with the time on each line. The loader keeps it in memory only. See [The log, the receipt and failures](user-guide/log-and-receipt.md#the-activity-log). (This project's own term, not the standard's.)

- **AFDX.** A network that has no broadcast. FIND cannot find a target on it. The operator types the address and `THW_ID_POS` by hand. See [Find a target](user-guide/find-a-target.md#find-a-target-find).

- **ARINC 615A.** The standard for the conversation between a data loader and a target through a network. The two exchange small files by TFTP over UDP. The code follows ARINC Report 615A-3. See [What ARINC 615A and 665 are](user-guide/concepts.md#arinc-615a-how-a-load-gets-into-the-equipment) and [ARINC 615A-3 coverage](arinc615a-coverage.md).

- **ARINC 665.** The standard for the packaging of loadable software. It covers the header, data and support files of a load, their check values, and the media set that contains them. The code follows ARINC Report 665-3. See [What ARINC 615A and 665 are](user-guide/concepts.md#arinc-665-how-a-load-is-packaged) and [ARINC 665-3 coverage](arinc665-coverage.md).

- **Batch file (`.LUB`).** A file that names loads for some targets, for one operation that loads more than one piece of equipment. If the operator asks, the generator writes one. It names the file from the first three characters of its part number and `.LUB`. The loader shows how many batch files a set has. It does not use them to run an operation. See [Make a media set](user-guide/make-a-media-set.md#03-batch).

- **`BATCHES.LUM`.** The list file of the batch files of a media set. For each batch file it has the part number, file name and member. A member has one only when the set has a batch. See [The list files](file-reference.md#the-list-files).

- **Check value.** A number calculated from the contents of a file. It shows that the file arrived unchanged. ARINC 665 has 5 types, numbered 1 to 5: 8-bit CRC, 16-bit CRC, 32-bit CRC, MD5 and SHA-1. The log and the TFTP option call it a checksum. See [Check values and CRCs](file-reference.md#check-values-and-crcs).

- **Config file (`CONFIG.LDR`, `EXCONFIG.LDR`).** Two support files that ARINC 615 adds to a load. The standard's Appendix F lists them for loads that ARINC 615 and Boeing 777 loaders can load too. The generator accepts the `.LDR` extension for a support file. See [File names](user-guide/make-a-media-set.md#file-names).

- **Conformance suite.** The tests that run the same checks on the fake platform and on the real host of each platform. They show that the two behave alike. See [Testing](testing.md#the-fake-and-the-conformance-suite). (This project's own term, not the standard's.)

- **Control port.** UDP port 59 in the standard. The target receives the loader's requests on it. The loader also has a control port of its own. You set it in Preferences, and it is 59 unless you change it. The target contacts the loader on that port. A loader and a target on one computer must have different numbers. See [What ARINC 615A and 665 are](user-guide/concepts.md#words-this-guide-uses) and [Preferences](user-guide/preferences.md).

- **CRC.** A check value of 8, 16 or 32 bits. ARINC 665 fixes the calculation. Each file listed in `FILES.LUM` has a 16-bit CRC, also if the operator selects a different check value. See [Check values and CRCs](file-reference.md#check-values-and-crcs).

- **Data file.** A file of the load's payload, the software itself. A load must have a minimum of one, and `.LUP` is the recommended extension. See [Make a media set](user-guide/make-a-media-set.md#the-files).

- **Data loader.** The party that loads a target, in ARINC 615A. In these documents it is the program that the operator uses (`adl_app`, called the loader) and the library code behind it. See [What ARINC 615A and 665 are](user-guide/concepts.md#arinc-615a-how-a-load-gets-into-the-equipment).

- **DLA, DLP.** Two layers of the standard that the coverage pages use. DLP is the data load protocol (the user's guide writes "data load protocol time-out"). DLA is the application above DLP. In the code, `DataLoader` is the DLP layer. The DLA is its listener (`OperationListener`) and the caller. See [ARINC 615A-3 coverage](arinc615a-coverage.md#section-by-section).

- **`DNLD_DATA_<THW_ID_POS>_<number>`.** The folder that a download writes into. The loader makes it in the download folder. `<number>` is the lowest free number from 1. See [The loader's download folder](file-reference.md#the-loaders-download-folder). (This project's own term, not the standard's.)

- **Download.** The operation that fetches files from a target. In the media defined mode, the operator names the files. In the operator defined mode, the target lists what it can give and the operator picks. See [Download](user-guide/download.md).

- **Fake platform.** An in-memory stand-in for `adl::platform`. It has a clock that moves only when the test tells it, a network and files. Because of it, the tests use no socket and no real time. See [Platform abstraction](platform-abstraction.md#the-fake-platform). (This project's own term, not the standard's.)

- **`FILES.LUM`.** The list file of each file on the media set, but not for itself. For each file it has the name, folder, member and 16-bit CRC. It also has a check value, if the operator selected one. `FILES.LUM` has a check value of its own. See [The list files](file-reference.md#the-list-files).

- **FIND.** The request that the loader broadcasts on the local network to ask which targets are there. Each target that hears it answers with its identity. It uses UDP port 1001 (the FIND port). The loader listens for 3 seconds. See [Find a target](user-guide/find-a-target.md#find-a-target-find).

- **Finding.** The library's word for something in a media set that is different from what the standard recommends ("should"). It does not stop the loader from reading the set. The loader shows findings as warnings. A broken "must" is an error. See [ARINC 665-3 coverage](arinc665-coverage.md) and [Select and check a media set](user-guide/choose-a-media-set.md#a-set-that-passes). (This project's own term, not the standard's.) See [Findings of the media set check](user-guide/findings.md).

- **Golden payloads.** Files that Python scripts in `tests/golden` write from the standard's tables. The scripts share no code with the library. The tests compare the output of the library with the files, byte for byte. This finds a mistake in the C++ but not a misreading that the two share. See [Testing](testing.md#golden-payloads). (This project's own term, not the standard's.)

- **Header file (`.LUH`).** The file that describes a load. It has the part number of the load and the equipment that the load is for. It also has each other file of the load, with a check value. Its name starts with a manufacturer's code and ends in `.LUH`. See [What ARINC 615A and 665 are](user-guide/concepts.md#arinc-665-how-a-load-is-packaged).

- **Host.** In `adl::platform`, one object (`Host`) that gives a program the services of the platform: clock, memory, files, threads, network and message queues. `make_host()` returns the real host. The fake platform is the other host. See [Platform abstraction](platform-abstraction.md#the-shape).

- **Information.** The operation in which the loader asks the target what it is and what it holds, that is, its hardware and its installed software parts. It changes nothing on the target. See [Find a target](user-guide/find-a-target.md#read-information).

- **Load.** One loadable thing: a header file with its data files and its support files. See [What ARINC 615A and 665 are](user-guide/concepts.md#words-this-guide-uses).

- **Load check value.** The check value that the header file records for the full load. The generator offers these selections: none, the three CRCs, MD5 and SHA-1. See [Make a media set](user-guide/make-a-media-set.md#02-load).

- **`LOADS.LUM`.** The list file of the loads of a media set. For each load it has the part number, header file name, member and target hardware IDs. Each member has one. See [The list files](file-reference.md#the-list-files).

- **Loopback.** The address 127.0.0.1. Network traffic to this address stays on one computer. The demonstration and the `loopback.integration` test run the loader and the mock target on it. See [Installing](user-guide/installing.md#the-demonstration-needs-no-prompt).

- **Media set.** The folder tree that holds one or more loads. It has one folder for each member. Each folder has its list files. See [The media set on disk](file-reference.md#the-media-set-on-disk).

- **Media set member (`member_001`, ...).** One disk of a media set. On disk it is a folder called `member_` and three digits, `member_001` to `member_255`. See [The media set on disk](file-reference.md#the-media-set-on-disk). (This project's own term, not the standard's.)

- **Mock target.** `adl_mock_target`, a program that uses real sockets and behaves as this project reads ARINC 615A. It is for practice, demonstrations and testing. It is not a real target. The command `adl_mock` is the same target with no window. See [Run the mock target](user-guide/mock-target.md). (This project's own term, not the standard's.)

- **Part number.** The identity of a load, a batch or a media set. The part number of a load or batch has the form `MMMCC-SSSS-SSSS`, for example `ACM47-1234-5678`. It has a manufacturer's code, 2 check characters and a product identifier. The part number of a media set has at most 15 characters. See [Make a media set](user-guide/make-a-media-set.md#the-rules-the-generator-enforces).

- **Part root directory.** The folder of a load on a member. Its name is the part number of the load without the hyphens, for example `ACM4712345678`. See [The media set on disk](file-reference.md#the-media-set-on-disk).

- **Protocol files.** The 12 files that the loader and the target exchange in an ARINC 615A operation. The initialization files are `.LCI`, `.LUI`, `.LND` and `.LNO`. The other files are `.LCL`, `.LCS`, `.LUR`, `.LUS`, `.LNR`, `.LNS`, `.LNL` and `.LNA`. Each name is `<THW_ID_POS>` followed by the extension. See [The twelve ARINC 615A protocol files](file-reference.md#the-twelve-arinc-615a-protocol-files) and [ARINC 615A codec](arinc615a-codec.md#the-protocol-files-section-64).

- **Receipt.** The summary that the loader shows after a transfer. It has the outcome, the detail, and the target, media set and loads involved. See [The log, the receipt and failures](user-guide/log-and-receipt.md#the-receipt). (This project's own term, not the standard's.)

- **Runner.** `adl::arinc615a_runner`, the thin code that drives the engine through the platform's sockets and clock. One thread runs it. See [ARINC 615A engine](arinc615a-engine.md#the-runner). (This project's own term, not the standard's.)

- **Sans-I/O.** Code that holds no thread, socket, clock or file system. The caller tells it the time and the bytes that arrived. It answers with the bytes to send and the time of the next necessary call. The project wrote the 615A codec, the loader's engine and the target's engine this way. See [ARINC 615A engine](arinc615a-engine.md#sans-io).

- **Simulated target.** In the tests, a 615A target that runs in memory on the fake platform (`tests/engine/sim_target.cpp`). It is not the mock target. See [Testing](testing.md#the-simulated-target). (This project's own term, not the standard's.)

- **Status file.** A file that the target writes (`.LCS`, `.LUS` or `.LNS`) to report the progress of an operation. The loader uses it as the target's heartbeat. The loader ends the operation if no status file arrives for 13 seconds. The time is longer if the target announced that it will be silent. See [ARINC 615A engine](arinc615a-engine.md#status-files-5451-64).

- **Support file.** An optional file that goes with a load, such as a configuration file. The header file lists it. See [Make a media set](user-guide/make-a-media-set.md#the-files).

- **Target.** The equipment that the loader loads, or the mock target that replaces it. The source code also has a library for the equipment side and an example target, `adl_target`. See [What ARINC 615A and 665 are](user-guide/concepts.md#words-this-guide-uses) and [The ARINC 615A target](arinc615a-target.md).

- **TFTP.** A simple file-transfer protocol, here over UDP (RFC 1350, with the options of RFCs 2347 to 2349). Each ARINC 615A exchange, but not FIND, is a TFTP file transfer. See [ARINC 615A codec](arinc615a-codec.md#tftp-section-532).

- **`THW_ID_POS`.** The name that a target has in file names: the hardware ID, an underscore and the position, for example `HNPFMS_L`. A target with no position has the hardware ID alone. The names of the protocol files and of the download folder use it. The project did not confirm with a real target how the loader forms it from a FIND answer. See [What ARINC 615A and 665 are](user-guide/concepts.md#words-this-guide-uses) and [Find a target](user-guide/find-a-target.md#find-a-target-find).

- **Upload.** The operation that sends one or more loads from the loader to the target. The standard calls this loading. The target reads the necessary files from the loader and reports its progress in status files. See [Upload](user-guide/upload.md).

- **WAIT.** A target's answer to a request. The answer means "not yet, ask again in so many seconds". It is a TFTP error packet with text that starts with `WAIT:`. See [ARINC 615A codec](arinc615a-codec.md#tftp-section-532).
