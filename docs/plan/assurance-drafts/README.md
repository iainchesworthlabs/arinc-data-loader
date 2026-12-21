# Drafts of the seven items of the qualification kit that people write

Status: DRAFT. Drafted on 2026-12-17, from the repository at commit b79a57f. No person has reviewed it. It is not evidence until people have read, corrected and signed it.

This folder is not published on the site (`docs/plan/` is excluded in `mkdocs.yml`). It holds drafts of the seven items that the plan calls "written by people" (`docs/plan/assurance-data-pack.md`, sections 4, 6 and 7, and `docs/qualification-kit.md`). Nobody had written them. The owner asked for drafts, to read and correct later.

## What is here

The folder and file names are those of the kit, so that a finished item can be taken into a pack without a rename.

| Item | File | What it is |
| --- | --- | --- |
| 1 | `01-intended-use/intended-use.md` | What each program and library is for, where it runs, what it takes in and gives out, and what is out of scope |
| 2 | `02-failure-analysis/failure-analysis.md` | Function by function: how each could insert or miss an error, what detects it, the evidence, and where the evidence is thin |
| 3 | `03-requirements/tool-operational-requirements.md` | Proposed requirements `ADL-TOR-nnn`, each with the tests that check it |
| 4 | `04-plan/tool-qualification-plan.md` | A plan with the parts that the maker can fill in, and the blanks for the project |
| 5 | `07-quality-assurance/qa-record.md` | What the repository shows about the process and review, and the blanks for a quality assurance record |
| 6 | `08-accomplishment-summary/accomplishment-summary.md` | What was done, what was found and what is open, from what the repository already says |
| 7 | `08-accomplishment-summary/sign-off.md` | A form for signatures. Nobody has signed |

The items that the generator makes (baseline, verification cases and results, configuration index, problem reports) are not here. The generator `adl_qualkit` is in the private repository and was not run.

## How they were made

- The drafter read the plan, the kit page, the assurance and status pages, the testing page, the two coverage pages, the architecture page, the pages of each program, the user's guide pages on limits and safety, the README, and the test names. It read the code of only some functions: `libs/arinc665/src/load.cpp`, the headers of `libs/arinc665`, `libs/set_maker/src/make.cpp`, `libs/loader_core/src/media_set_check.cpp` and `libs/loader_core/src/media_source.cpp`, and parts of the loader's engine files. For the other functions the drafts rest on the pages and the test names. It also read the design page of the private repository for the names of the items and folders. No text was copied from the private repository.
- Every statement is meant to be one that the repository shows, with the file or page named beside it. Where the repository does not answer, the draft has a line that starts with `Open:`. That line is a question for the owner.
- Every test name in the drafts is the name of a Catch2 test case, a QtTest function or a CTest test that exists in the source. A script checked this. The script also checked that every repository path in a code span exists.
- The drafter ran no test, build or program. It read code and pages and searched them. The drafts say what the code and the tests are, and not what they did on any run.
- The drafts do not say that the tool is certified, qualified, compliant or approved, and do not say that it meets any standard. They name no tool qualification level and no software level. They leave the independence that the maker offers as an open point.

## What is honest about the state of the tool

The drafts say, with sources, that:

- nothing ran against real equipment or on a board;
- the Pro and Enterprise tools are in a private repository, and the public tests do not run them;
- FreeRTOS and Zephyr are experimental and ran on simulators only;
- the QNX example ran in a virtual machine, the VxWorks example builds and has never run, and the INTEGRITY ports have never been compiled;
- macOS has been tried by CI only;
- the tests were written from the same reading of the standards as the code, and one other implementation was tried once;
- no person independent of the author reviewed the programs.

## What to read first

Items 2 and 3 hold findings that the drafter made from reading the code. They are for a person to confirm or reject:

- `libs/set_maker/src/make.cpp`: the check that stops a bad set from being put in place compares names and counts with the plan. I found no test that makes the read-back fail (`failure-analysis.md`, F-08, and `tool-operational-requirements.md`, section 12).
- A download whose check value does not match is kept and reported as a notice. `adl_load` ends with exit code 0 and the reason `completed` (read from the code; no test shows it through `adl_load`) (F-16, F-20).
- A check value of an unknown type is not checked (F-02, F-11, F-22).
- A file that changes after the target has opened it is not compared again (F-13).
- The mock target stores a file that fails its check value, as `docs/mock-target.md` says. Tests exist for it (F-23).

## What happened to the 81 `Open:` lines

The first version of these drafts held 81 lines that started with `Open:`. On 2026-12-17 each was dealt with, and none is left as a question:

- **Answered by the owner** (independence offered as a paid extra of Enterprise; the Pro and Enterprise tools are covered, in an addendum in the private repository; the requirement numbers stay `ADL-TOR-nnn` and the tests get tags; the rule for `Open:` lines at sign-off, and who signs).
- **Answered from the code and the pages** (test counts, ARINC 615A Supplements 2 and 4, the exit code for a bad check value, unknown check value types, the limits, untrusted input, the systems and compilers of CI, the supported versions, the missing tests, how the owner-only rule is checked). The failure analysis was also read again against the code, and 18 of its 23 entries were corrected.
- **Turned into a field of the project** (`Project:`): the blanks about the project's software, level, criterion and use. They are not questions for the maker.
- **Turned into a field of the pack** (`Pack:`): the version, the tag, the dates, the generated facts, the problem reports and the deviations, which exist only when a pack is made.
- **Proposed by this draft, for the owner to confirm at signing:** the three classes of problem (item 4, section 7); that the statements about the standards are checked by the owner or the independent reviewer before the plan is signed; that the intended use of Enterprise is the same as `docs/user-guide/safety-of-use.md`; that the code is not changed for the points of item 2 that the drafts record as known limits.

Still not decided (the sign-off page lists them at signing): how long evidence is kept (decision 8 of `docs/plan/editions.md`); the form of the delivery (a document set, a repository or a service); the legal name and contact of the maker; and whether to change the code for the known gaps below.

Known gaps that the code reading found. They are carried to the accomplishment summary, section 3:

- no test makes the read-back of the generator fail (F-08);
- `adl_load` ends with exit code 0 for a download whose check value does not match (F-16);
- a check value of an unknown type is skipped and the operator is told nothing (F-02, F-11, F-22);
- a file that changes after the target opened it is not compared again (F-13).

## Things to be careful about

- The generator takes a file as written when the file no longer holds the template sentence (`docs/plan/assurance-data-pack.md`, section 7). These drafts do not hold that sentence. Do not name this folder in the `written` list of an inputs file until people have read, corrected and signed the items.
- The drafts hold blanks for who wrote, who reviewed, when, the version and the commit. They are blank on purpose.
- A draft is dated 2026-12-17 and is for commit b79a57f. The repository moves. Each draft needs to be read again against the commit that a pack is for.

## Not done

- No requirement was agreed. A requirement is a proposal until the owner signs item 3.
- The statements about the standards in the plan (its sections 2 and 3) were not checked against the standards. The standards are not in the repository.
- No page of the site was changed. `docs/qualification-kit.md` still says in a comment that the independence that the maker offers is not decided. It is changed when the offer is published.
- The checks of 2026-12-17 were readings of the code and counts with `grep`. Nothing was built or run for the drafts.
- The Pro addendum is in the private repository, and the test tags are in their own pull request on this branch.
