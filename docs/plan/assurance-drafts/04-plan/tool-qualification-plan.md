# Tool qualification plan

Status: DRAFT. Drafted on 2026-12-17, from the repository at commit b79a57f. No person has reviewed it. It is not evidence until people have read, corrected and signed it.

| Field | Entry |
| --- | --- |
| Written by | |
| Reviewed by | |
| Date written | |
| Date reviewed | |
| Version of the tool this is for | |
| Commit this is for | |

Item 4 of the qualification kit. The plan for the kit is `docs/plan/assurance-data-pack.md` (sections 2, 3, 4 and 8).

Note to the writer. The project that uses the tool, and not the maker of the tool, proposes the qualification to its authority. The level depends on the criterion that applies and on the software level of what the tool is used on. The project decides both. This draft therefore holds what the maker can say about the tool and what the maker's evidence is. The parts that only the project can fill in are blank and marked `Project:`. They are not open questions of the maker.

## 1. Purpose and scope

This plan says how the evidence about ARINC Data Loader is made, kept and given to a project, and what the project adds. It does not say that the tool is qualified. It does not say that the tool meets any standard. The repository shows neither (`docs/assurance.md`).

Who writes the plan. The maker writes this plan as the evidence of the maker. The project writes its own plan, which proposes the qualification to its authority, and cites this one. The plan for the kit says that the project proposes the qualification and that the maker may supply evidence (`docs/plan/assurance-data-pack.md`, section 2). The project may adopt this plan as its own if its authority accepts that.

What the plan covers. It covers the programs and functions listed in item 1 (`docs/plan/assurance-drafts/01-intended-use/intended-use.md`), and the Pro and Enterprise tools listed in the addendum of the private repository. The project may narrow the list in its own plan.

## 2. The tool

| Item | Entry |
| --- | --- |
| Name | ARINC Data Loader (ADL) |
| Programs in scope | See item 1, section 3 |
| Version | The latest 1.0.x release, as one tag for each pack (`docs/plan/assurance-data-pack.md`, section 7). `SECURITY.md` says that only the latest release receives fixes. The tag is written in the pack when it is made |
| Baseline | The commit, the tag, the hash of each file, the compiler and tool versions and the bill of materials. The generator `adl_qualkit` writes them (item folders `00-baseline` and `06-configuration-management`). This draft has none. |
| Editions | Community (free), Pro, Enterprise. The kit is part of Enterprise (`docs/qualification-kit.md`) |
| Maker | Iain Chesworth Labs, the name that `SECURITY.md` gives for the signing key. The legal name of the maker is entered in the pack when it is issued, as is the contact. The channel that exists today is GitHub issues (`docs/support.md`); no support address is set up |

## 3. The tool's place in the project

This section is for the project to complete. The maker does not know where the project uses the tool.

| Question | Answer |
| --- | --- |
| Which project and which software or data does the tool touch? | Project: |
| What is the software level of that software or data? | Project: |
| What does the project use the tool for? (write a load, check a load, move a load, test a target) | Project: |
| Does the project check the output of the tool by another route? | Project: |
| Does the project rely on the tool to find an error, or to leave a load unchanged? | Project: The repository tells every user not to, unless the user's programme has assessed the tool for it (`docs/user-guide/safety-of-use.md`) |

## 4. The criterion, the level and the claim

The plan for the kit gives the two questions that decide the need and the level (`docs/plan/assurance-data-pack.md`, section 3): could the tool insert an error, and could it fail to detect one. The analysis of how each function could do these is item 2 (`docs/plan/assurance-drafts/02-failure-analysis/failure-analysis.md`).

| Decision | Entry |
| --- | --- |
| The criterion that applies to each function | Project: |
| The tool qualification level for each function | Project: the project decides. The maker offers no level, and the repository names none |
| Whether qualification is needed at all | Project: |
| What this plan claims | It claims that the evidence listed in section 6 exists and says where it is. It claims nothing more |

Check of the standards. The statements of the plan for the kit about the standards (its sections 2 and 3) are not checked against the standards. The standards are not in the repository. Nothing in this plan may rest on those statements until a person who holds the standards has checked them. The owner proposes that the owner or the independent reviewer (section 5) does this before the plan is signed, and the check is recorded in item 5 (`07-quality-assurance/qa-record.md`, section 4).

## 5. Roles

| Role | What it does | Who |
| --- | --- | --- |
| Author of the tool | Writes and changes the code and the pages | The owner, with automated contributors that work under `AGENTS.md`. The repository shows one maintainer (`docs/plan/assurance-data-pack.md`, section 4, row "Quality assurance") |
| Author of the kit items | Writes items 1 to 4 and 6 | The owner. The drafts of items 1 to 6 were first written by an automated contributor and are for the owner to read, correct and sign |
| Reviewer | Reads and corrects each item that people write | A person other than the writer, named when the pack is made (see below) |
| Quality assurance | Checks that the process was followed. Not the person who did the work | A person other than the one who did the work, named when the pack is made. One maintainer cannot give it alone |
| Owner | Decides the open points of this kit | The owner of the repository. `AGENTS.md` says that secrets, tags, releases and repository settings are the owner's, and `tools/docs/claims_exceptions.json` says that the owner approves each claims exception |
| Project's tool qualification lead | Proposes the qualification to the authority, with this evidence | The project |
| Project's certification liaison | Deals with the authority | The project |

Independent review. The owner decided on 2026-12-17 (decision 9 of `docs/plan/editions.md`): the maker offers independent review as a paid extra of the Enterprise edition. No reviewer is named, no price is set, and nobody has done such a review. A pack states the reviewer by name. Without that name the pack states that no review in it is independent. The project may supply its own independent reviewer instead.

## 6. The evidence, and where each item comes from

The items are those of the plan (`docs/plan/assurance-data-pack.md`, sections 4, 6 and 7) and of the kit page (`docs/qualification-kit.md`).

| Item | Origin | Folder of the pack | Status of this draft |
| --- | --- | --- | --- |
| Baseline index, SBOM | Generated | `00-baseline` | Not made. The generator runs on a tag |
| Intended use | People | `01-intended-use` | Draft: `01-intended-use/intended-use.md` |
| Analysis of how the tool could insert or miss an error | People | `02-failure-analysis` | Draft: `02-failure-analysis/failure-analysis.md` |
| Tool operational requirements | People | `03-requirements` | Draft: `03-requirements/tool-operational-requirements.md` |
| This plan | People | `04-plan` | This draft |
| Verification cases, linked to requirements | Generated | `05-verification` | Not made. The generator uses the section numbers of the coverage pages as identifiers until the requirements have their own |
| Verification results | Generated, from the results that the person gives it | `05-verification/results` | Not made. A pack needs the results of a build of the pack's commit |
| Configuration index, change history, problem reports | Generated | `06-configuration-management` | Not made. The class of each problem is for people |
| Quality assurance record | People | `07-quality-assurance` | Draft: `07-quality-assurance/qa-record.md` |
| Accomplishment summary and sign-off | People, with generated facts | `08-accomplishment-summary` | Draft: `08-accomplishment-summary/accomplishment-summary.md` and `sign-off.md` |

The generator, `adl_qualkit`, is in a private repository. It was run once on the public `develop` branch at an earlier time. No assessor has seen the output (`docs/status.md`, "The paid tools"). This draft did not run it.

## 7. The process that makes the evidence

### Development

- Work is on branches named `feature/`, `bugfix/`, `docs/`, `chore/` or `agent/` and goes into `develop` by pull request, through a merge queue, by squash merge (`CONTRIBUTING.md`; `docs/repository-settings.md`).
- The rulesets require the checks `CI Status` and `Scan dependency diff`. They require no approving review. The project has one maintainer (`CONTRIBUTING.md`, "Opening a pull request").
- A change to behaviour comes with a test, and a bug fix with the test that failed before it (`CONTRIBUTING.md`, "Tests are not optional").
- Commits carry a sign-off (the Developer Certificate of Origin), and no attribution of tools (`CONTRIBUTING.md`).
- A warning is an error. Every first-party target builds with warnings as errors (`CONTRIBUTING.md`).
- No preprocessor conditionals or definitions are allowed in the code. A check holds the count at zero (`AGENTS.md`; `docs/platform-isolation.md`).

### Verification

- Tests in three tiers (unit, integration, system), with a label each (`docs/testing.md`).
- Golden files from a second implementation, a run against another implementation, fuzzing, and breaking the code on purpose (`docs/testing.md`; `docs/fuzzing.md`; `docs/status.md`).
- Coverage gated at 90 percent of lines and 80 percent of branches of the portable code (`docs/testing.md`, "Coverage").
- Static analysis every night: clang-tidy, MSVC Code Analysis, CodeQL (`docs/static-analysis.md`).
- Traceability from each section of the two standards to code and tests, in the coverage pages. `tools/ci/check_traceability.py` checks that each named test exists (`docs/arinc665-coverage.md`; `docs/arinc615a-coverage.md`).

### Configuration management

- Git history, signed releases, hash-locked tool requirements, a bill of materials in SPDX and CycloneDX, build attestations, and a changelog assembled from fragments (`docs/plan/assurance-data-pack.md`, section 4; `docs/releasing.md`; `docs/verifying-releases.md`).
- The project pins its CI actions to full commit hashes (`AGENTS.md`).

### Problem reporting

- GitHub issues, a bug report form and a security policy (`SECURITY.md`; `docs/support.md`). Nothing classifies a problem by its effect (`docs/plan/assurance-data-pack.md`, section 4).

Classes of problem. The maker proposes three classes, and the owner confirms them when the plan is signed and assigns one to each problem when a pack is made: **A**, a problem that can make the tool insert an error in a load or miss an error (the two things item 2 analyses); **B**, a problem that makes the tool stop, refuse or report wrongly while the output stays right; **C**, any other problem (a page, a message, a window). The generator leaves the class for people (`docs/qualification-kit.md`, row "Problem reports"). The owner may change these classes by changing this section.

### Quality assurance

- See item 7 (`docs/plan/assurance-drafts/07-quality-assurance/qa-record.md`).

## 8. What is verified, and what is not

The verification of the tool is the tests and records of section 7. The repository states what has not been done (`docs/status.md`, "What is not done"). In short:

- Nothing ran against real equipment.
- Nothing ran on a board. FreeRTOS and Zephyr ran on simulators only, and they are experimental. The QNX example ran in a virtual machine. The VxWorks example builds and has never run. The two INTEGRITY ports have never been compiled.
- macOS has been tried by CI only. Nobody ran the windows on Linux or macOS by hand.
- The Pro and Enterprise tools are in a private repository. The public tests do not run them.
- The tests were written from the same reading of the standards as the code. One other implementation of the two standards was tried in December 2026. Its run did not include WAIT, abort, refusal, lost datagrams or time-outs.
- Where the standards are unclear, the choices are the project's. The first to confirm against a real device are listed in `docs/status.md`.
- No person independent of the author reviewed the programs (`docs/user-guide/safety-of-use.md`).
- The statements about the standards in the plan for the kit have not been checked against the standards.

## 9. Problems found and deviations

The repository keeps no list of deviations from the process of section 7. The merge queue and the required checks stop a change that fails a check, but no check shows whether a change that alters behaviour came with a test; `CONTRIBUTING.md` asks for it. A pack lists the deviations that the owner knows of at that time, in item 6, section 5, and says "none known" only if the owner has looked.

## 10. Schedule

There is no schedule in the repository. The dates of the plan, of the review and of the sign-off are the dates written on the first page of this item and on the sign-off page, when a pack is made.

## 11. Independence

Nothing in the repository today is independent of its author. The repository shows one maintainer, no required approving review, and no independent review. The maker's paid independent review (section 5) is the way to get one. The project judges independence for itself, from the names in the sign-off page and the column "Independent of the writer?".

## 12. What the project adds

The plan for the kit lists what a pack never replaces (`docs/plan/assurance-data-pack.md`, section 8):

- the tool's place in the project's plan;
- the software level of what the tool is used on;
- the criterion that applies, and so the level;
- the decision whether to qualify at all;
- the liaison with the authority;
- the project's own verification that does not rely on the tool;
- the acceptance of the pack as evidence.

## 13. Decisions that this plan waits for

From `docs/plan/assurance-data-pack.md` (section 9), with the answer as far as the repository gives it:

| Decision | Answer in the repository |
| --- | --- |
| 1. Whether to build the generator | Built on 2026-12-05 |
| 2. Who writes and who reviews the items, and whether independence is offered | Decided 2026-12-17: the owner writes and signs; independent review is a paid extra of Enterprise; the project may bring its own reviewer (section 5, and `sign-off.md`) |
| 3. The first requirements: which topics | Item 3 is a proposal. The owner decided on 2026-12-17 to keep its numbering, `ADL-TOR-nnn` |
| 4. Whether to tag tests with requirement identifiers | Decided 2026-12-17: yes. The tags are made in a separate change to the test code |
| 5. How long evidence is kept | Not decided (decision 8 of `docs/plan/editions.md`). A pack states the retention that applies when it is made |
| 6. Who checks the statements about the standards, and when | Proposed in section 4 of this plan: the owner or the independent reviewer, before the plan is signed. The owner confirms it when signing |
| 7. Whether a pack is a document set, a repository or a service | Not decided. The trial pack was a folder of files and a signature (`docs/qualification-kit.md`) |

Decisions 5 and 7 are not decided. They are carried to the accomplishment summary (section 4) if they are still not decided when a pack is signed.
