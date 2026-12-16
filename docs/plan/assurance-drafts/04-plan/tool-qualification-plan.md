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

Note to the writer. The project that uses the tool, and not the maker of the tool, proposes the qualification to its authority. The level depends on the criterion that applies and on the software level of what the tool is used on. The project decides both. This draft therefore holds what the maker can say about the tool and what the maker's evidence is. The parts that only the project can fill in are blank and marked `Open:`.

## 1. Purpose and scope

This plan says how the evidence about ARINC Data Loader is made, kept and given to a project, and what the project adds. It does not say that the tool is qualified. It does not say that the tool meets any standard. The repository shows neither (`docs/assurance.md`).

Open: Is this plan written by the maker for the project to adopt, or does the project write its own plan and cite this one? The plan for the kit says that the project proposes the qualification and that the maker may supply evidence (`docs/plan/assurance-data-pack.md`, section 2).

Open: Which programs and functions does this plan cover? The draft of item 1 (`docs/plan/assurance-drafts/01-intended-use/intended-use.md`) lists them. The project may narrow the list.

## 2. The tool

| Item | Entry |
| --- | --- |
| Name | ARINC Data Loader (ADL) |
| Programs in scope | See item 1, section 3 |
| Version | Open: which version or versions. The plan for the kit says a pack is for one version, as a tag (`docs/plan/assurance-data-pack.md`, section 7) |
| Baseline | The commit, the tag, the hash of each file, the compiler and tool versions and the bill of materials. The generator `adl_qualkit` writes them (item folders `00-baseline` and `06-configuration-management`). This draft has none. |
| Editions | Community (free), Pro, Enterprise. The kit is part of Enterprise (`docs/qualification-kit.md`) |
| Maker | Open: the legal name and the contact of the maker, as the project's plan should name them |

## 3. The tool's place in the project

This section is for the project to complete. The maker does not know where the project uses the tool.

| Question | Answer |
| --- | --- |
| Which project and which software or data does the tool touch? | Open: the project |
| What is the software level of that software or data? | Open: the project |
| What does the project use the tool for? (write a load, check a load, move a load, test a target) | Open: the project |
| Does the project check the output of the tool by another route? | Open: the project |
| Does the project rely on the tool to find an error, or to leave a load unchanged? | Open: the project. The repository tells every user not to, unless the user's programme has assessed the tool for it (`docs/user-guide/safety-of-use.md`) |

## 4. The criterion, the level and the claim

The plan for the kit gives the two questions that decide the need and the level (`docs/plan/assurance-data-pack.md`, section 3): could the tool insert an error, and could it fail to detect one. The analysis of how each function could do these is item 2 (`docs/plan/assurance-drafts/02-failure-analysis/failure-analysis.md`).

| Decision | Entry |
| --- | --- |
| The criterion that applies to each function | Open: the project |
| The tool qualification level for each function | Open: the project decides. The maker's offer, if any, is also open. The repository names no level |
| Whether qualification is needed at all | Open: the project |
| What this plan claims | It claims that the evidence listed in section 6 exists and says where it is. It claims nothing more |

Open: The statements of the plan for the kit about the standards (its sections 2 and 3) are not checked against the standards. The standards are not in the repository. Nothing in this plan may rest on those statements until a person has checked them.

## 5. Roles

| Role | What it does | Who |
| --- | --- | --- |
| Author of the tool | Writes and changes the code and the pages | Open: who. The repository shows one maintainer (`docs/plan/assurance-data-pack.md`, section 4, row "Quality assurance") |
| Author of the kit items | Writes items 1 to 4 and 6 | Open: who |
| Reviewer | Reads and corrects each item that people write | Open: who |
| Quality assurance | Checks that the process was followed. Not the person who did the work | Open: who. One maintainer cannot give it alone |
| Owner | Decides the open points of this kit | Open: the person. `AGENTS.md` says that secrets, tags, releases and repository settings are the owner's, and `tools/docs/claims_exceptions.json` says that the owner approves each claims exception |
| Project's tool qualification lead | Proposes the qualification to the authority, with this evidence | The project |
| Project's certification liaison | Deals with the authority | The project |

Open: Does the maker offer independent review, and who does it? The plan puts this as a decision for the owner (`docs/plan/editions.md`, decision 9). The draft does not answer it.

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

Open: What classes of problem does the maker use, and who assigns them? The generator leaves the class for people (`docs/qualification-kit.md`, row "Problem reports").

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

Open: Are there deviations from the process of section 7 that a project should know? For example, a change that went into `develop` without a test. The repository has no list of them.

## 10. Schedule

Open: The dates of the plan, the review and the sign-off. The repository has no schedule.

## 11. Independence

Open: Whether any of the reviews or checks is independent of the author, and the way the project will judge that. The repository shows one maintainer and no independent review.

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
| 2. Who writes and who reviews the items, and whether independence is offered | Not decided |
| 3. The first requirements: which topics | Not decided. Item 3 is a proposal |
| 4. Whether to tag tests with requirement identifiers | Not decided |
| 5. How long evidence is kept | Not decided |
| 6. Who checks the statements about the standards, and when | Not decided |
| 7. Whether a pack is a document set, a repository or a service | Not decided |

Open: The decisions in the table that are not decided. They have to be decided before this plan can be signed.
