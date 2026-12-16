# Tool accomplishment summary

Status: DRAFT. Drafted on 2026-12-17, from the repository at commit b79a57f. No person has reviewed it. It is not evidence until people have read, corrected and signed it.

| Field | Entry |
| --- | --- |
| Written by | |
| Reviewed by | |
| Date written | |
| Date reviewed | |
| Version of the tool this is for | |
| Commit this is for | |

Item 6 of the qualification kit. The plan is `docs/plan/assurance-data-pack.md` (section 4, row "A tool accomplishment summary"): what was done, what was found, and what remains open, at the version of the pack.

This summary does not say that the tool has been through any certification, qualification or approval. It does not say that the tool meets any standard. The repository shows none of these. A summary can only be written when a pack exists for a version. This draft is written from the repository at one commit, with no pack. It shows the shape of the summary, and it holds what the repository already says.

## 1. The version and the pack

| Fact | Entry |
| --- | --- |
| Version | Open: the version of the pack. This draft was written at commit b79a57f, one commit after the tag `v1.0.0-alpha.2` |
| Tag and commit | Open: to be filled from the baseline of the pack (`00-baseline`) |
| Editions covered | Open: which editions |
| Programs and libraries covered | Open: which ones. Item 1 lists the candidates (`docs/plan/assurance-drafts/01-intended-use/intended-use.md`) |
| Platforms covered | Open: which ones. Item 1 lists what CI runs |
| Date and place of the build that made the results | Open: from `05-verification/results` |
| Generated facts | Open: `generated-facts.txt` of the pack goes here. The generator `adl_qualkit` makes it. This draft has none |

## 2. What was done

All lines in this section come from the repository. A person must check each against the pack.

### Items of the pack

| Item | State in this draft |
| --- | --- |
| 1 Intended use | A draft exists |
| 2 Analysis of how the tool could insert or miss an error | A draft exists. 23 functions are covered |
| 3 Tool operational requirements | A draft exists. It proposes requirements `ADL-TOR-001` to `ADL-TOR-131` that name tests that exist. No person agreed them |
| 4 Tool qualification plan | A draft exists. Most of the decisions are open |
| 5 Quality assurance record | A draft exists. No quality assurance check has been done |
| 6 This summary | A draft |
| 7 Sign-off | A draft. Nobody has signed |
| Generated items (baseline, verification cases and results, configuration index, problem reports) | Not made for this commit |

### Verification of the tool

These records exist in the repository (`docs/status.md`; `docs/testing.md`; `docs/fuzzing.md`).

- Tests in three tiers (unit, integration, system), run by CI on Windows (MSVC), Linux (GCC and Clang) and macOS (AppleClang), with warnings as errors. On Windows and Linux the tests also run under AddressSanitizer, and on Linux under UndefinedBehaviorSanitizer and ThreadSanitizer.
- Golden files written by independent Python scripts for the ARINC 665 header file, batch file and list files of one scenario, and for the ARINC 615A packets and protocol files. The tests compare them byte for byte.
- Three media sets that another tool wrote, read by the tests in every CI build. A by-hand run in both directions with another implementation of the two standards, on 2026-12-10.
- 31 libFuzzer harnesses on the functions that read data from outside. CI replays the seeds on each ready pull request and fuzzes each harness on each push to `develop` and each night.
- Coverage gated at 90 percent of lines and 80 percent of branches of the portable code.
- 69 breaks put in on purpose, one at a time: 6 in the ARINC 665 library, 25 in the 615A codec and 38 in the engine. The tests caught each break that changes behaviour. At the first run they missed 1 break in the codec and 6 in the engine, and the project added a test for each. One engine break is equivalent to the code as written.
- Static analysis every night: clang-tidy, MSVC Code Analysis, CodeQL.
- Releases that are signed, with checksums, build attestations and a bill of materials in SPDX and CycloneDX (`docs/assurance.md`).

The test counts on the pages differ. The plan says "about 556" (at 0.1.1, measured 19 November 2026). The kit page says that the trial pack took the results of 551 tests of the command-line build on Windows at `v0.1.2`, and all 551 passed. The assurance page says "1,300+". Open: Which count is true for the version of the pack? The pack's results give it. No count should be copied into the summary from a page.

### What ran on which system

From `docs/status.md`:

| System | What ran |
| --- | --- |
| Windows | CI builds and tests. The project used the programs by hand |
| Linux | CI builds and tests, with the sanitizers. Nobody drove the windows by hand |
| macOS | CI builds and tests. Nobody ran it on a Mac by hand |
| FreeRTOS, Zephyr | Experimental. The platform tests and the 615A engine tests ran on simulators. No board ran them |
| QNX | The Enterprise target example ran in an x86-64 virtual machine. Nothing ran on a board |
| VxWorks | The Enterprise target example builds. It has never run |
| INTEGRITY 5.0.8, INTEGRITY-178B | The code has never been compiled |

### The trial of the generator

The kit page says that one pack was built with the generator from the public tag `v0.1.2`, to see what it makes. It had 30 files. The signed list named 28. The seven items for people stayed as templates (`docs/qualification-kit.md`, "A pack, made once"). The status page says that no assessor has seen the kit (`docs/status.md`, "The paid tools").

## 3. What was found

### By the run against another implementation (2026-12-10)

The first run did not pass everything. It found these faults in the project. The repository says all of them are corrected (`docs/status.md`, "Checked against another implementation"):

- the list of a media defined download of two or more files was laid out wrongly;
- the loader refused a file that arrived before the target's acknowledgement of the loader's list;
- the mock target read only the first load of an upload of two, and said the upload was complete;
- the mock target asked for files with the header file's check value, not the 16-bit CRC;
- the library refused a two-member set in which each member lists only its own list files. It now reads the set and reports a finding;
- a sample media set had a batch that named a load the set did not have.

### By breaking the code on purpose

The breaks that the tests missed at first, and the test that was added for each, are in `docs/testing.md`, "Breaking the code on purpose". The run did not catch a bug in the runner. The sanitizer did: the first version used a socket that an earlier command of the same round had closed.

### By the reading of the code for item 2

The drafter read the code for the failure analysis and noted these points. A person must check them.

- The generator's read-back check compares names and counts with the plan, and the failure paths of that check have no test that I found (`failure-analysis.md`, F-08).
- A download whose check value does not match is kept, and is reported as a notice (F-16).
- A check value of an unknown type is not checked (F-02, F-11, F-22).
- A file that changes after the target has opened it is not compared again (F-13).
- The mock target stores a file that fails its check value (F-23).

Open: Which of these are problems of the tool, and which are the intended behaviour? Each needs a decision by the owner, and some need a change to the code. This draft makes no change.

### Known problems in the repository

From `docs/user-guide/limits.md`, "Known problems". The dates are the dates of the source.

| Problem | How to avoid it |
| --- | --- |
| If the loader and the mock target run on one computer, FIND reports "0 targets answered". The reason is not known | Type the target's address and `THW_ID_POS` |
| In a Debug build from source on Windows, the system's folder chooser does not work, because Debug builds run under AddressSanitizer | Build a Release configuration, or use a package |
| On Linux, the ports 59 and 1001 are below 1024 and the system does not give them to an ordinary program | Set the loader's control port to 5900, give the capability, or lower `net.ipv4.ip_unprivileged_port_start` |
| No speaker read 7 of the 8 translations | Use English |
| The loader reads a batch file and counts it, and does nothing more | Tick the loads to send |

Open: The problem reports of the version, with a class for each, belong here. The generator makes a snapshot of the issues (`06-configuration-management/problem-reports.*`). This draft has none.

## 4. What remains open

### What was not done

From `docs/status.md`, "What is not done":

- Nothing ran against real equipment. Nobody ran an ARINC 615A operation against real equipment, and nobody confirmed the project's choices where the standards are unclear against a real device.
- Nothing ran on a board.
- The conditions not tried: a media set of many gigabytes, a very slow or lossy network, a target busy with another loader, FIND over more than one adapter or across routers, display scales other than 100 percent, and timing on a real-time system.
- The 615A tests do not run with exceptions and RTTI switched off. The Zephyr job on QEMU compiles the libraries that way and runs a platform smoke program only.
- The Pro and Enterprise tools are in a private repository. This summary is about the public repository.
- No person independent of the author reviewed the programs.
- The statements about the standards in the plan for the kit have not been checked against the standards.

### The open points of the drafts

Each draft holds `Open:` lines for the owner. Together they are the list of open points of this kit. Open: Carry each `Open:` line that is not answered into this section at sign-off. The README of the drafts counts them (`docs/plan/assurance-drafts/README.md`).

### Decisions not made

The decisions of `docs/plan/assurance-data-pack.md`, section 9: who writes and reviews the items, and whether independence is offered; the first requirements; whether to tag the tests with requirement identifiers; how long evidence is kept; who checks the statements about the standards; the form of the delivery. The repository records none of these as decided, except that the generator was built.

## 5. Deviations

Open: Deviations from the plan of item 4, if any. This draft knows of none and cannot know.

## 6. What this summary does not say

- It does not say that the tool is fit for any use in a project. The project decides.
- It does not say what level of qualification is needed, or whether any is. The project decides.
- It does not say that the evidence is enough.
- It does not replace the project's plan, its own checks, or the acceptance by its authority.
