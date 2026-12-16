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
- A download whose check value does not match is kept and reported as a notice. The exit code of `adl_load` for it is not shown by a test I found (F-16).
- A check value of an unknown type is not checked (F-02, F-11, F-22).
- A file that changes after the target has opened it is not compared again (F-13).
- The mock target stores a file that fails its check value (F-23).

## Open lines, by file

These counts are the number of lines with `Open:` in each draft at the time of writing.

| File | `Open:` lines |
| --- | --- |
| `01-intended-use/intended-use.md` | 9 |
| `02-failure-analysis/failure-analysis.md` | 9 |
| `03-requirements/tool-operational-requirements.md` | 8 |
| `04-plan/tool-qualification-plan.md` | 25 |
| `07-quality-assurance/qa-record.md` | 7 |
| `08-accomplishment-summary/accomplishment-summary.md` | 14 |
| `08-accomplishment-summary/sign-off.md` | 9 |

## Things to be careful about

- The generator takes a file as written when the file no longer holds the template sentence (`docs/plan/assurance-data-pack.md`, section 7). These drafts do not hold that sentence. Do not name this folder in the `written` list of an inputs file until people have read, corrected and signed the items.
- The drafts hold blanks for who wrote, who reviewed, when, the version and the commit. They are blank on purpose.
- A draft is dated 2026-12-17 and is for commit b79a57f. The repository moves. Each draft needs to be read again against the commit that a pack is for.

## Not done

- No requirement was agreed. No `Open:` line was answered.
- The statements about the standards in the plan (its sections 2 and 3) were not checked against the standards. The standards are not in the repository.
- No change was made to code, tests, pages or tools.
