# Quality assurance record

Status: DRAFT. Drafted on 2026-12-17, from the repository at commit b79a57f. No person has reviewed it. It is not evidence until people have read, corrected and signed it.

| Field | Entry |
| --- | --- |
| Written by | |
| Reviewed by | |
| Date written | |
| Date reviewed | |
| Version of the tool this is for | |
| Commit this is for | |

Item 5 of the qualification kit. The plan is `docs/plan/assurance-data-pack.md` (section 4, row "Quality assurance"). That row says: evidence that the process was followed, by someone who is not the person who did the work. Today the repository has branch protection and a merge queue that require the checks to pass. It has one maintainer, and it has no independent review.

## 1. What this record is

A quality assurance record says that the process was followed for this version, who checked it, and whether the person who checked it was independent of the person who did the work. A person must write it. This draft holds what the repository shows about the process, and the blanks that a person fills in.

This draft does not say that the process was followed for a version. It cannot, because no person has checked it.

## 2. What the repository shows

### The process rules, and how each is enforced

| Rule | Source | Enforced by |
| --- | --- | --- |
| A change goes into `develop` by pull request, by squash merge, through a merge queue. Nobody pushes to `develop` or `main` directly | `CONTRIBUTING.md`; `AGENTS.md`; `docs/repository-settings.md` | The rulesets `develop-protection`, `merge-queue-develop` and `main-release-only` |
| The checks `CI Status` and `Scan dependency diff` pass before a change merges | `docs/repository-settings.md`, "The rulesets" | The ruleset `develop-protection`. The aggregator job `CI Status` fails when any job that the planner asked for failed, was cancelled or was skipped (`docs/ci.md`, "Required checks") |
| A branch has the name `feature/`, `bugfix/`, `docs/`, `chore/` or `agent/` and a short name | `CONTRIBUTING.md` | The Policy job; the ruleset `branch-names`; the `pre-push` hook |
| Commit messages and pull request text carry no attribution of any kind | `CONTRIBUTING.md` | The Policy job; the `commit-msg` hook |
| A change that a user would notice has a changelog fragment, or the label `no-changelog` | `CONTRIBUTING.md`; `changelog.d/README.md` | The Policy job |
| New behaviour has a test. A bug fix has the test that failed before | `CONTRIBUTING.md` | Not enforced by a check. The coverage gate is a floor and does not test this |
| A warning is an error | `CONTRIBUTING.md`; `AGENTS.md` | Every first-party target builds with warnings as errors |
| No preprocessor conditional or definition in the code; no operating system header outside the platform layer | `CONTRIBUTING.md`; `docs/platform-isolation.md` | The test `platform.isolation`; the Policy job (`tools/preprocessor-baseline.json`) |
| Line and branch coverage of the portable code is at least 90 and 80 percent | `docs/testing.md`, "Coverage" | The job `Coverage (Linux, GCC)` |
| Every test that a coverage row names exists | `docs/testing.md` | The test `docs.traceability` (`tools/ci/check_traceability.py`) |
| No page says that the tool is certified, qualified, compliant, approved or guaranteed, and the names of the two standards appear only on the pages that the owner lists | `docs/ci.md`, "The claims" | The test `docs.claims` (`tools/ci/check_claims.py`) |
| Every message that the code shows, and every exit code, is in the user's guide | `docs/testing.md` | The test `docs.messages` (`tools/ci/check_messages.py`) |
| A workflow's actions are pinned to a full commit hash | `AGENTS.md` | The Policy job |
| A release is built, tested, packaged, signed and attested by the release workflow | `docs/releasing.md` | The release workflow |
| Nothing changes the secrets, tags, releases or rulesets except the owner | `AGENTS.md` | By rule, and in part by files. The rulesets are in the repository as files and the tag ruleset lets only an organisation admin or the release bot create a tag. `CODEOWNERS` has one line (`* @iainchesworth`) and enforces nothing, because `develop-protection` asks for 0 approvals and no code owner review. The rulesets are applied by `admin/apply.sh` of the separate repository `icl-common-infra`, so no test compares the files with the live settings. Workflows start with `permissions: {}`. The repository does not show who the organisation admins are or who holds the secrets. Nothing checks this rule. A quality assurance check lists the live settings and the admins (section 3) |

### Review

- The rulesets require **no approving review**. The project has one maintainer (`CONTRIBUTING.md`, "Opening a pull request").
- On 2026-12-17 the drafter listed the merged pull requests of the public repository with `gh pr list`. There were 137. None had a review recorded. The authors were one maintainer account (119) and Dependabot (18). The drafter did not read the pull requests, comments or reviews, only the counts.
- `docs/user-guide/safety-of-use.md` says: no person independent of the author reviewed any part of the programs.
- The repository has instructions for automated contributors (`AGENTS.md`). Commit messages and pull request text carry no attribution (`CONTRIBUTING.md`), so the repository does not record which change was written by an automated contributor.

The repository does not say which parts of the code and the pages an automated contributor wrote. A person who judges independence has to assume that any part may have been written or changed with one, and that the one maintainer is the owner of every change.

The owner decided on 2026-12-17 how to count the merge queue and the required checks. They are automated checks of the process rules above. They are not quality assurance for this kit, because the plan says that one maintainer cannot give independent review alone (`docs/plan/assurance-data-pack.md`, section 4). They are evidence that a rule was enforced, and a quality assurance check (section 3) may use them.

### Checks that ran on the public repository

The checks of `ci.yml` and the nightly workflows are in `docs/ci.md` and `docs/static-analysis.md`. They are: Policy, the planner, `clang-format`, platform isolation, the documentation build, the build legs on Windows, Linux and macOS (with the sanitizers), coverage, workflow analysis, the dependency scan, a fuzz regression replay, and the nightly clang-tidy, MSVC Code Analysis, CodeQL and fuzzing. The records of these runs are the GitHub run logs. GitHub keeps them for as long as its settings allow (`docs/plan/assurance-data-pack.md`, section 4, row "Verification results").

The records for the version of a pack are the run logs of the CI run and of the release run of the tagged commit. A pack names each of them by its run number and address. The results that the generator takes are those of a build of the tagged commit (`05-verification/results`). Nothing in the repository keeps these runs as a managed record; GitHub keeps them as long as its settings allow. How long a project's evidence is kept is decision 8 of `docs/plan/editions.md`, and it is not decided.

## 3. What a quality assurance check of a version should look at

This list is the drafter's proposal. It is built from the items of the plan and from `docs/plan/assurance-data-pack.md`, sections 4 and 6. A person decides the list.

| Check | Result | Checked by | Date |
| --- | --- | --- | --- |
| The pack is for one tag, and the checkout is that tag | | | |
| The results in the pack are the results of a build of that commit | | | |
| The CI run of the commit passed all the required checks | | | |
| Each item that people write has no template sentence left (`To be written by people.`), and has a named writer and a named reviewer | | | |
| Each item that people write has been read and corrected by a person other than its writer | | | |
| Each `Open:` line of the drafts has an answer or is carried to the accomplishment summary | | | |
| The test names in the requirements exist in the source (`docs.traceability` covers the coverage rows, not the requirements) | | | |
| The claims check passes on the pages of the pack (`tools/ci/check_claims.py`) | | | |
| The problem reports of the version are classified | | | |
| The baseline in the pack is the one intended | | | |
| The signature of the pack verifies | | | |
| The live settings of the rulesets and the list of organisation admins match what `docs/repository-settings.md` says (the rule that only the owner changes secrets, tags, releases and rulesets) | | | |
| The pack says what was not run (real equipment, boards, the private repository, macOS by hand) | | | |

## 4. Review log

| Item and version | Reviewer | Independent of the writer? | Date | What was found | What was done |
| --- | --- | --- | --- | --- | --- |
| Item 1, intended use | | | | | |
| Item 2, failure analysis | | | | | |
| Item 3, requirements | | | | | |
| Item 4, plan | | | | | |
| Item 5, this record | | | | | |
| Item 6, accomplishment summary | | | | | |
| Item 7, sign-off | | | | | |

## 5. Statement of independence

To be written by a person.

| Field | Entry |
| --- | --- |
| Who did the work | |
| Who checked it | |
| How the checker is independent of the person who did the work (not the same person, not reporting to them, and so on) | |
| What the checker did not check | |

The owner decided on 2026-12-17 (decision 9 of `docs/plan/editions.md`, decision 2 of the plan for the kit): the maker offers independent review as a paid extra of the Enterprise edition. No reviewer is named, no price is set, and nobody has done such a review. When a pack names an independent reviewer, the table above holds the name and the way the person is independent. When it does not, the pack states that no check in it is independent. The comment at the top of `docs/qualification-kit.md` still says that the independence that the maker offers is not decided; that page has to be changed to match.

## 6. Findings of quality assurance

To be written by the person who does the checks of section 3. The drafter ran no check for this draft.
