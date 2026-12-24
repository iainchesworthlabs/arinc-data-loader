# Repository settings

*For the maintainer. What CI runs is [CI](ci.md). How a release is made is [Releasing](releasing.md).*

The settings that GitHub does not keep in the code (branch rules, the merge queue, labels, repository
options) are files in this repository, applied by one script, `admin/apply.sh` of
[icl-common-infra](https://github.com/iainchesworthlabs/icl-common-infra). Nothing is changed by hand
in the settings pages, so the files are the record.

| File | Holds |
| --- | --- |
| `.github/rulesets/*.json` | The six rulesets below |
| `.github/labels.json` | The label set |
| `.github/repo-settings.json` | This repository's description, homepage and topics. All other settings come from the defaults of the script. Squash merge is the only method, auto-merge is on, and a merge deletes the branch. The workflow token is read-only, and SHA pinning is necessary. Secret scanning with push protection, Dependabot security updates and private vulnerability reporting are on. Actions builds Pages. The script's `environments` step is not used here ([Environments and secrets](#environments-and-secrets)) |

## The branch model

`develop` is the trunk and the default branch. Each change goes to it by pull request through the merge
queue. `main` holds published releases: the release workflow moves it to the tagged commit with the
release bot, so `main` is always an ancestor of `develop`. Nobody opens a pull request into `main`.

`site` is the third long-lived branch. It holds the source that the documentation site is built from. The release bot
moves it to the tag of each final release. The bot also moves it with one commit of site files when `publish-site.yml`
publishes between releases ([Publishing](ci.md#publishing)). Between releases it can have commits that `develop` does
not have. Nobody opens a pull request into it.

## The rulesets

| Ruleset | Does |
| --- | --- |
| `develop-protection` | No deletion, no force push, linear history, a pull request that is squash-merged with its conversations resolved, and the required checks below. No bypass |
| `merge-queue-develop` | Merge queue: squash, `ALLGREEN`, a maximum of 4 builds at the same time |
| `main-release-only` | Only the release bot can move `main`. No deletion, no force push |
| `site-publish-only` | Only the release bot can make or move `site`. No deletion, no force push. The company site's deploy role trusts a push to this branch, so it is the one branch that can publish the documentation |
| `tags` | A `v*` tag cannot be moved or deleted. It is made by the maintainer or the release bot |
| `branch-names` | A branch can be made only as `develop`, `main`, `site`, `feature/*`, `bugfix/*`, `docs/*`, `chore/*`, `agent/*`, `release/*`, `dependabot/*` or the queue's `gh-readonly-queue/*` |

The required checks are `CI Status` and `Scan dependency diff`, the two defined in `ci.yml`. A check from
a called workflow is reported as `<caller job> / <called job>`, so the aggregator job `CI Status` is what
the ruleset names. It fails when a job that the plan requested failed, was cancelled or was skipped
([CI](ci.md#required-checks)). Each workflow that gives a required check also triggers on
`merge_group`, because the queue evaluates the checks on its own temporary ref.

## Applying the settings

Run from a checkout of this repository, with `icl-common-infra` adjacent to it and a token
with administration rights for the repository (`gh auth login` is sufficient):

```sh
export OWNER_USER=iainchesworth RELEASE_BOT_APP_ID=<numeric id of the release app>
steps=settings,actions,security,pages,labels,rulesets,variables                           # every step but `environments`
../icl-common-infra/admin/apply.sh --repo iainchesworthlabs/arinc-data-loader --only $steps            # dry run: prints each call
../icl-common-infra/admin/apply.sh --repo iainchesworthlabs/arinc-data-loader --only $steps --apply
```

It is idempotent. `--only` limits it to some of
`settings,actions,security,pages,environments,labels, rulesets,variables`. `environments` is not included, because it adds a required reviewer ([Environments and secrets](#environments-and-secrets)).

The script makes and updates. It does not delete. A ruleset that is no longer in the files, such as the old
`main-protection`, is removed in **Settings, Rules**. Check afterwards with
`gh api repos/iainchesworthlabs/arinc-data-loader/rulesets`.

## Environments and secrets

| Environment | Holds | Who has access to it | Waits for |
| --- | --- | --- | --- |
| `release` | nothing. The shared signing secrets are organisation secrets | jobs on `v*` tags only | nothing |
| `github-pages` | nothing | jobs on `main` only (`Publish the site` in `docs.yml`) | nothing |
| `site-release` | nothing. The release bot's two secrets are organisation secrets | the job `release` of `publish-site.yml`, which runs for `develop` only | nothing ([CI](ci.md#publishing-the-site-between-releases)) |

No deployment waits for an approval: the owner decided that an approval is not necessary for a release or for a publish of the site.
The pull request into `develop` is the review of a page. The push of a `v*` tag is the decision to release. In the `tags`
ruleset, it is permitted only for the maintainer and the release bot. The `environments` step of `apply.sh` adds the
maintainer as the required reviewer of `release`. Do not include it here: pass `--only` with the other steps. If it is
run by mistake, remove the reviewer again in **Settings, Environments, release**.

[Releasing](releasing.md) has the release secrets and variables (`SIGN_WINDOWS`, `SIGN_MACOS`). The
Dependabot secret `MERGE_QUEUE_TOKEN` lets the auto-merge workflow put a Dependabot pull request in the
queue.

## Dependabot pull requests

Dependabot opens its pull requests against `develop` from `dependabot/*` branches. They go through the
same required checks and the same queue as all other pull requests. Nothing is bypassed. Minor and
patch updates of the Actions and the CI tooling are queued by `dependabot-auto-merge.yml` when the
checks pass. A major update, and each vcpkg baseline update, waits for a person.

## Other scanners

`scorecard.yml` publishes a score from `develop`, the default branch. It is not a check. CodeQL results come into
view in **Security, Code scanning**. CodeQL runs nightly, with clang-tidy, MSVC Code Analysis, a Clang ASan/UBSan
build and the optional SonarQube scan ([Nightly static and dynamic analysis](static-analysis.md)). None of them is a
required check, so none of them contains `merge_group`.
