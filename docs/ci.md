# CI, text policy and local hooks

This page is what runs on each change, what each job proves, and what keeps the rules when GitHub
cannot. The policy checks, the change planner and the setup actions are shared with the organisation's
other repositories and live in
[icl-common-infra](https://github.com/iainchesworthlabs/icl-common-infra) (its usage page describes
them). The settings above the workflows (rulesets, labels, the merge queue) are in [Repository
settings](repository-settings.md).

## What enforces what

GitHub blocks a merge or a push that breaks a rule when the rulesets are applied. The same rules are
also kept before a push, locally.

| Rule | Kept by | Also kept locally by |
| --- | --- | --- |
| Builds, tests, formatting, platform isolation, documentation | `CI Status` (the jobs of `ci.yml`) | `ctest` (includes the isolation and documentation checks) |
| Branch names (`feature/`, `bugfix/`, `docs/`, `chore/`, `agent/`) | the Policy job. The `branch-names` ruleset refuses the push | `tools/hooks/pre-push` |
| No attribution in commit and pull request text | the Policy job | `tools/hooks/commit-msg` |
| A user-visible change has a changelog fragment | the Policy job | `python3 tools/ci/precheck.py` |
| SPDX licence and REUSE, action pinning, preprocessor rule, vcpkg baseline in the fork | the Policy job | `python3 tools/ci/precheck.py` |
| Pull request required, no push without a pull request, no force push | the `develop-protection` ruleset | - |
| Merge queue in front of `develop` | the `merge-queue-develop` ruleset | - |

Install the hooks one time for each clone with `git config core.hooksPath tools/hooks`. Run
`python3 tools/ci/precheck.py` before a push: it finds `icl-common-infra` adjacent to this repository (or
in `ICL_COMMON_INFRA`) and runs the Policy checks, and tells you what the gate will plan. It reads
committed work only.

## Workflows

| Workflow | Purpose | Runs on a private copy? |
| --- | --- | --- |
| `ci.yml` | The gate: Policy, the planner, `clang-format`, `platform-isolation`, the documentation build, the build legs, coverage, workflow analysis, the dependency scan and the aggregator `CI Status`. The RTOS simulators run adjacent to it ([The jobs](#the-jobs-in-ciyml)) | yes |
| `fuzz.yml` | Fuzzes each target for 60 seconds on a push to `develop`, and for ten minutes each night in three shards. A crash fails the run, and the nightly run opens an issue ([Fuzzing](fuzzing.md)) | yes |
| `clusterfuzzlite.yml` | Fuzzes the code that a pull request changes for ten minutes with ClusterFuzzLite. It is not a required check ([Fuzzing](fuzzing.md#in-ci)) | yes |
| `docs.yml` | Builds the site and deploys it to the company site when the branch `site` moves. It makes a preview for a pull request that changes the documentation. When `main` moves, it publishes the pages that forward the old GitHub Pages addresses ([Documentation site](#documentation-site)) | yes |
| `publish-site.yml` | Runs on a push to `develop` that changes a site file, and by hand. It lists the changes, then adds one commit of site files to the branch `site`. This publishes the documentation without a release ([Publishing the site between releases](#publishing-the-site-between-releases)) | yes - it stops at the first job when there is no `site` branch |
| `codeql.yml` | CodeQL static analysis of the C++, Python and workflows, each night and on a ready pull request that changes them. It is not a required check | no - skipped |
| `release-acceptance.yml` | Runs after the project publishes a release, and by hand (`-f tag=<tag>`). It downloads the release on the three systems and checks it as a user does: signatures, sums and attestations. It starts the windowed programs, and runs the command-line programs against the mock target through real sockets ([The release acceptance](#the-release-acceptance)). It publishes nothing | yes |
| `release.yml` | The Release build on the three systems, packages, SBOM, signing, attestations and the draft release. A manual run and a packaging pull request do a rehearsal ([Releasing](releasing.md)) | yes |
| `static-analysis.yml` | The nightly clang-tidy, MSVC Code Analysis, Clang ASan/UBSan and optional SonarQube runs | yes |
| `scorecard.yml` | OpenSSF Scorecard score, from the default branch | no - skipped |
| `dependabot-auto-merge.yml` | Queues Dependabot's minor and patch updates of the Actions and the CI tooling when the checks pass | yes |
| `strip-footers.yml` | Removes the footer that Claude Code on the web adds to a pull request description, an issue, a comment or a review ([Commit and pull request text](#commit-and-pull-request-text)) | yes |
| Dependabot (`.github/dependabot.yml`) | Actions pins, the pinned CI tooling, the ClusterFuzzLite base image, the vcpkg baseline | yes |

Each workflow declares `permissions: {}` at the top and gives each job only the permissions that it names. Each
checkout sets `persist-credentials: false`. Each third-party action has a pin to a full commit SHA, with its version
in a trailing comment. This also applies to each reusable workflow and action of icl-common-infra. The Policy job
checks this. Pull request data gets to scripts through `env:`, and a script does not put `${{ }}` in a shell command. `zizmor` analyses
the workflows on each pull request.

### Public-only workflows

`codeql.yml` and `scorecard.yml` operate only in a public repository (or with a paid plan). Each of their jobs contains
`if: ${{ !github.event.repository.private }}`, so they are **skipped, not red**, while the repository is
private and run when it is public. `Scan dependency diff` must have the repository's dependency graph
switched on.

## Nightly static analysis

A schedule, and a manual dispatch, work only for a workflow on the default branch (`develop`). The
same holds for everything GitHub reads only from the default branch: Dependabot
(`.github/dependabot.yml`), `scorecard.yml`, the issue templates and `SECURITY.md`'s
private-reporting link.

`static-analysis.yml` and `codeql.yml` run on a nightly schedule, not on a push. `codeql.yml` also runs on a ready
pull request that changes the code that it scans. These two are not required checks. The maintainer reads a red night in
the morning, and an analyzer does not hold a merge.

The jobs are clang-tidy on the libraries (`libs/` and `apps/`), and MSVC Code Analysis on the libraries, tests and
Qt applications. The other jobs are a Clang ASan/UBSan build and test run, and CodeQL's C++ queries. There is also an
optional SonarQube scan, which does not run until the owner sets it up. The reason for each, the local presets and the
suppression rules are in [Nightly static and dynamic analysis](static-analysis.md).

## Documentation site

The pages in `docs/` are built into a static site with MkDocs and Material (`mkdocs.yml` at the root of the
repository). The site is the `/adl/` section of <https://iainchesworthlabs.com/adl/>, one of the company's sites for
its programs. The Markdown stays the source and stays readable on GitHub.

Locally:

```sh
python -m pip install --require-hashes -r .github/requirements/docs.txt
mkdocs serve                                  # read it while editing
mkdocs build --strict                         # what CI runs; writes ./site
cmake --build <build dir> --target docs       # the same, into <build dir>/site
```

**What strict means here.** The strict mode of MkDocs fails on warnings. But it reports some faults at a level that
strict mode does not stop. These are a link to a missing page, a link to a missing heading, and a page that is not in
the navigation. The `validation` block of `mkdocs.yml` changes all of them to warnings, so each fails the build. A page
that is added to `docs/` must also be added to `nav` in `mkdocs.yml`, or to `not_in_nav` if it is a front page.

### The pages of the site

The site has three types of page.

- **Front pages** (the home page, and the other pages for persons who are deciding if to use the programs). They are
  Markdown with `template: marketing.html` in the front matter. That template (`tools/docs/theme/marketing.html`) is
  plain HTML on the company shell. It does not extend Material and ships no script, apart from a JSON-LD data block on
  the home page. Their links are relative. They are laid out as a product site: Products (the library and each tool,
  in `docs/products/`), Platforms, Solutions, Developers (the developer pages), Assurance (with the qualification
  kit), Resources and Pricing. The menus of the app bar are one list in `tools/docs/theme/partials/links.html`. Each
  menu opens as a native `<details>`, so it works with no script. Below 64rem, the menus become one Menu. The
  editions, prices and the kit on these pages are the owner's to decide: each open point is an `OWNER DECISION`
  comment. The build takes these comments out, so they are in the Markdown and not in the source of the published page.
- **The guide** (`/adl/guide/`, the files of `docs/user-guide/` and some pages adjacent to them) and **the pages for
  programmers** (`/adl/developers/`). They are Material pages, with Material's colours set from the palette
  (`docs/assets/guide.css`). The menu holds these two groups only.
- **Pages that are in the repository only.** The pages for the persons who work on the project (CI, releasing, the
  repository's settings, the design records, the translations) are not published. `exclude_docs` in `mkdocs.yml` lists
  them, and a link to one from a published page becomes a link to the file on GitHub (`tools/docs/mkdocs_hooks.py`).
  The standards (`docs/specs/*.pdf`) are third-party documents ([Licensing](licensing.md)). The site does not include
  them, and the build fails if a PDF is in the site.

`docs/README.md` is the index of `docs/` for persons reading it on GitHub. The site's home page is `docs/index.md`.

### The site layout

The files of `docs/` do not move: the code, the tests, `CONTRIBUTING.md` and the other pages cite them by path. The
site's addresses are different. The user's guide is `/adl/guide/`, which is the folder `docs/user-guide/`, and the
pages for programmers are in `/adl/developers/`.

`tools/docs/site_layout.json` is the table. It has a row for each page of the first site (release 0.1.1, on GitHub
Pages). The row gives the old address, the file that serves it at this time and its address on the new site. The address is
`null` if the page is on GitHub only.

- `tools/docs/site_layout_hook.py` applies the table while the site is built, and stops the build when it and `exclude_docs` disagree.
- `tools/ci/check_site_layout.py` checks the built site against the table. No page is lost, and each canonical address
  is correct. No page is at an old address that belongs to a different page. Each old address with a destination has a
  forwarding page.
- An entry is not necessary for a new page: it is at the address its file name gives. Move a page, or stop publishing one, by
  changing its entry (and `exclude_docs`), not by deleting the entry: the old address must keep leading somewhere.

### The site address

The address is fixed: `https://iainchesworthlabs.com/adl/`. The company site serves each program below one path. The
role that deploys this repository can write to that path only.

`site_url` in `mkdocs.yml` is the one place that holds it. A page writes `{{ site_url }}` where it must have the
address, and `tools/docs/site_address_hook.py` fills it in. `tools/ci/check_site_address.py` fails when `site_url` is
a different address. It fails when a page of `docs/` other than this one writes the host or the old address. It also
fails when `README.md` links to the documentation at a different address.

### The company kit and the palette

The pages use the company shell: its stylesheet, header and footer. `tools/docs/site-kit/v1/` is a pinned copy of the
company's kit (version 1.3.0, from the company site's repository at commit `a362bc6`). Nothing is fetched when the
site is built or checked, and the files are not edited.

`tools/ci/check_site_kit.py` fails when a file is different from the hash in the copy's own `SHA256SUMS.txt` (it does
not compare line endings). It fails when a file is missing or added. It also fails when the palette does not pass the
company's checker. To move to a newer kit, copy its files on top of the copy (all of `/assets/v1/`, same layout), run
the check and say the version in the pull request.

The palette is `docs/theme.css`: one rule, `[data-app="adl"]`, and the eight colour roles, each
`light-dark(light, dark)`. The company checker (`kit/check-palette.mjs`, Node 20 or newer) holds it to WCAG 2.2 AA
contrast, light and dark, against the shell's own neutrals. The checker must have the file in a folder with the
name of the program, so the check copies it into one. The palette is Graphite: graphite for buttons and the hero,
and the programs' Signal orange-red (`libs/ui/qml/Theme.qml`) for rules and marks only.

Change a colour in `docs/theme.css` and run `python tools/ci/check_site_kit.py`. The check does not cover the guide's
own pages (code blocks, admonitions, search). Their colours come from Material, and a person looks at them in the
browser.

### The rules for the pages

`tools/ci/check_site_pages.py` reads the built site. It builds the site itself when it is not given one
(`--site <folder>` checks a site that is built). Each page must have a title, a canonical address and one `h1` that is
the first heading of its content. The headings do not skip a level. Each picture has an alternative text. Each link
goes to a file of the site and to an anchor in it.

A link that starts with `/` belongs to the company shell (`/`, `/support/`, `/assets/v1/...`), and the check does not
follow it. In a page's own content, a link must not start with `/adl/`. The pages use relative links, so that they
work below a preview address. The company header and footer are part of the kit, and link to `/adl/` as each page of
the company site does. The check does not look at their links.

The front pages (`tools/docs/theme/marketing.html`) are held to more, because a preview blocks each script and the
company's contract requests plain pages: The page has `lang="en-AU"`, a title and a description that no other front
page has, and a width and a height on each picture. It has no `script` but not a JSON-LD data block, and no `style`
element or attribute (the rules are in `docs/assets/adl.css`). It loads nothing from a different host. It has no
`mailto:` link, because the owner's address is private. It has one contact form at most (below).

Stylesheets must not `@import` or load from an address. The check also makes sure that the pages of the company's
contract, and the pages that other pages link to, are there (`FIXED` in the script). The front pages are Markdown with
`template: marketing.html` in the front matter. Some pages are HTML in the file, with links relative to the page's
built address, such as `../guide/`. Others are Markdown with `layout: prose`, with links to the source files
(`faq.md`).

The contact form (`docs/support.md`, "Talk to us") is the only form that a front page can hold. It posts to
`/api/contact` on the company site, which is the same origin, so the page uses no script and no other host.
The endpoint, its fields and limits, and the bot defences are in the design record `contact-form.md` of
`iainchesworthlabs/icl-site`. The check holds the form to that contract: These are `method="post"` with that action
only, the eight field names, the list of topics, and `required` and `maxlength` as they must be for the endpoint.

Each field has a `label for`. A honeypot field (`ref_code`) is in an `aria-hidden` element and out of the tab
order. The consent box has a link to the company's privacy text. When the endpoint's contract changes, the `FORM_*`
constants of `tools/ci/check_site_pages.py` and the form change with it. A pull-request preview cannot send the
form (its Content-Security-Policy `sandbox` blocks it), so the form is tried on the live site only.

### The messages and exit codes

`tools/ci/check_messages.py` holds the user's guide to what the code can say. Each text in the C++ code that says
something to the user must be in the guide. This is a catalogue entry that has a `.cpp` or `.hpp` file as its source, and not
the label of a window. Each finding of the ARINC 665 checks must also be in the guide. These are the literals of the
`add(findings, ...)` calls in `libs/arinc665/src`, which `docs/user-guide/findings.md` lists.

The same is true for each exit code and each text that `adl_write_payloads` prints. `adl_mock` has no Qt and thus no
catalogue. Its exit codes (`exit_*` in its `command.hpp`) must be rows of its own section of
`docs/user-guide/command-line.md`. The string literals of its sources (`MOCK_SOURCES` in the script) must be in that
page. The same holds for each sentence that `adl_load` builds (the string literals of more than one word in
`apps/load/src` and the lines of its usage text), which must be in `docs/user-guide/command-line.md`.

The comparison ignores case, emphasis and spacing, and a placeholder (`%1`, `%n`) agrees with all text. The check looks for
each part of six characters or more between placeholders. It runs in `docs-site` and as the CTest test
`docs.messages`, and `docs/user-guide/messages.md` is where a new message is described. It checks that the description
is there, and not that it is good.

The owner's licence tool is not in the packages or the guide. It has a page of its own, `docs/licence-owner-tool.md`.
By the same rules, each sentence of `tools/licence/src/messages.hpp` and each `exit_*` constant of
`tools/licence/src/owner.hpp` must be on it. `adl_licence` is a program of the guide, and its sentences are in a
header of its own. By the same rules, `docs/user-guide/command-line.md` must have each sentence of
`libs/licence_cli/src/messages.hpp`. It must also have each `exit_*` constant of
`libs/licence_cli/include/adl/licence_cli/licence_cli.hpp`.

`adl_make_set` has no Qt and thus no catalogue. The check uses the section of `docs/user-guide/command-line.md` that has `adl_make_set` in its heading. Each `exit_*` constant of `apps/make_set/include/adl/make_set/command.hpp` must be a row of the table in that section. By the same rules, the section must have each string literal of `apps/make_set/src/command.cpp`, `options.cpp` and `description.cpp`. It must also have those of `libs/set_maker/src/validate.cpp`, which are the sentences of the rules for a description. The check ignores comments and `#include` lines.

### The claims

`tools/ci/check_claims.py` fails a page that makes a claim that the project cannot support. Such a claim is that the
tool passed a certification, a qualification or an approval. It is also a claim that the tool obeys a standard, or a
promise without a limit. It looks for five words (the list is `WORDS` in the script), full words, and it ignores case. It
reads `README.md`, `SECURITY.md`, `CONTRIBUTING.md`, `CHANGELOG.md`, the changelog fragments and each page of `docs/`
but not `docs/plan/` (the plans are not published, and must discuss qualification). A use that
`tools/docs/claims_exceptions.json` lists passes: a file, the words around the word, and why it is not a claim (a
denial such as "no guarantee of a response time", or a warning that GnuPG prints). **The owner signs off an
exception** by writing a name in its `approved_by`.

The check passes while exceptions wait for that, and says how many there are. With `--strict`, they fail the check.
Thus a release can make a list necessary that the owner signed off in full. The names of the two standards that a user's own programme can apply must be only in the files that the list names (`standards_named_in`: the Assurance page). It runs
in `docs-site` and as the CTest test `docs.claims`.

### The traceability

`tools/ci/check_traceability.py` compares the "Section by section" tables of `docs/arinc665-coverage.md` and
`docs/arinc615a-coverage.md` with the tests. Each test file in the "Tests" column is a test source file of the
repository. Each test case after it is in that file.

Each row has a test or says why not (`n/a`, `by construction`, or `as` a different row). It prints the gaps,
and `--report` lists each. There are no requirement identifiers at this time. The section number is the identifier
([the plan](plan/traceability.md)). It runs in `docs-site` and as the CTest test `docs.traceability`.

### The requirement tags

`tools/ci/check_tor_tags.py` holds the Catch2 test cases to the requirements table of the qualification draft
(`docs/plan/assurance-drafts/03-requirements/tool-operational-requirements.md`). A test case that a row names in its
"Checked by" cell contains the tag `[ADL-TOR-nnn]` of that row. The check fails when a named test case does not have
its tag, and when a tag is not an identifier of the table. It also fails when a tag is on a test case that its row
does not name. This can occur after a test case gets a new name. A name in quotes that is not a test case, such as the
title of a section of a page, is ignored.

A test name that is in two files is told apart by the last test file that the cell names before it. QtTest functions
and CTest tests cannot contain a tag, so only the table names them. `--report` lists the requirements that no Catch2
test case checks. It runs in `docs-site` and as the CTest test `docs.tor_tags`. Its own test is `ci.check_tor_tags`.

### Links out of `docs/`

A page can link to the README, the changelog or a source file with a relative link (`../README.md`), which works on GitHub. The site has no
such file, so `tools/docs/mkdocs_hooks.py` turns the link into one to the file on GitHub (`blob/develop/...`, or `tree/develop/...` for a
folder). The pages are published from `develop`, and `main` is at the last final release. So a link to `main` can point to a file that is not there. If the target of a link is not there, the hook does not change the link, and the build fails on it.

**Icon.** The logo and the favicon are the loader's icon. The same hook adds it to the site as `icon.svg`, from
`packaging/linux/icons/adl_app.svg`, where the Linux package gets it, so there is one copy. That is the address the company's contract
gives an app's icon (`/adl/icon.svg`).

### In CI

`.github/actions/docs-site` installs MkDocs from the hash-locked `.github/requirements/docs.txt`
(`uv pip install --require-hashes --no-build`) and builds strictly. Then it checks the result.

The home page and the user's guide are there, there is no PDF, and there is a minimum number of pages. Then it runs the
four checks of this section (`check_site_kit.py`, `check_site_address.py`, `check_site_layout.py`,
`check_site_pages.py`). It then runs the four checks of the pages against the code and the tests
(`check_messages.py`, `check_claims.py`, `check_traceability.py` and `check_tor_tags.py`). It does not run them on
the branch `site`. They read files that are not site files, and on `site` those files are at the last release
([Publishing the site between releases](#publishing-the-site-between-releases)). Three workflows use it, so they
cannot disagree:

- `ci.yml`, job `Docs build (strict)`: on each pull request and queue entry. It has no path filter, because a
  required check that does not run blocks the pull request. After the build, it runs
  `tools/checks/check_doc_links.ps1` and `tools/checks/check_doc_paths.ps1` on each Markdown file. These are the
  scripts of the CTest tests `docs.links` and `docs.paths`. A change to documentation alone runs no CTest
  ([above](#the-planner-and-documentation-only-changes)), so this job checks its links, anchors and paths. The scripts
  also check `README.md`, which is not in the site.
- `docs.yml`: it builds the site again with the same checks and keeps it as an artifact. Then it does one of three
  things (below). It deploys the site when the branch `site` moves (a release and `publish-site.yml` move it). It
  deploys a preview for a pull request that changes the documentation. When `main` moves after a release, it publishes
  the pages that forward the old addresses to GitHub Pages.
- `release.yml`, job `Docs (strict)`: the first job after *Prepare*, before the three builds. Thus a release with a
  broken page stops in a minute and not after an hour.

The checks' own tests are the CTest test `ci.site_checks` (`tools/ci/test_site_checks.py`): each check passes a good tree and fails, with a
reason, on a bad one. The test of the release data is `ci.site_release` (`tools/ci/test_site_release.py`, see [Release data for the Downloads
page](#release-data-for-the-downloads-page)). The test of publishing the site is `ci.publish_site` (`tools/ci/test_publish_site.py`). The job
`Docs build (strict)` also runs all three files, because a change to site files alone plans no build and so no CTest.

### Publishing

- **GitHub Pages: the old address.** Release 0.1.1's documentation was at
  `https://iainchesworthlabs.github.io/arinc-data-loader/`. The job `Publish the site` of `docs.yml` publishes a small
  page at each address of that site. The page has a link and a refresh to the new address
  (`tools/docs/make_old_address_stubs.py`, from the table above). A page that is on GitHub only forwards to the file
  on GitHub. The pictures and the public key (`signing-key.asc`) are files, not pages, and the site does not forward
  them. The key is also attached to each release. The job uses the Pages "GitHub Actions" source and not a `gh-pages`
  branch (the `branch-names` ruleset refuses a branch with a name not in its list), runs in the `github-pages`
  environment (deployment branches: `main` only) and waits for the repository variable `PUBLISH_DOCS` to be `true`
  ([Releasing](releasing.md#setup)).
- **iainchesworthlabs.com/adl/: the deploy.** The company site gives each program a role that can write to its own path
  only. The reusable workflow `docs-deploy-aws.yml` of `icl-common-infra` (version 0.1.26 or newer, pinned here to
  0.1.43) gets the role through OIDC, with no stored key. It syncs the built site to `adl/` of the company's bucket and
  invalidates its cache.

  `docs.yml` calls it in three cases:

  - A push to the branch `site` deploys the production site (`production-ref: refs/heads/site`, so no other ref can).
  - A pull request from this repository that changes the documentation deploys a preview to `/_preview/adl/pr-<number>/`
    and comments the address on the pull request. Each person with the link can see the preview. It has `noindex`
    and runs no script, so it has no search.
  - A closed pull request removes its preview.

  A pull request from a fork gets no secrets and no preview. A run that does not have a secret skips the deploy with a warning
  and does not fail.
- **The `site` branch.** `site` holds the source that the site is built from, not built pages (this is not a
  `gh-pages` branch). Two things move it, the two with the release bot's App token, and each push starts `docs.yml`,
  which deploys it. A final release moves it to the tag: the job `Publish the documentation` of `release.yml` does
  that when `main` is there, and a pre-release moves nothing ([Releasing](releasing.md#publish-the-documentation)).
  Between releases, `publish-site.yml` adds one commit that holds site files only ([Publishing the site between
  releases](#publishing-the-site-between-releases)). Nothing is forced. To publish again the commit that `site` holds, re-run the last `Docs` run of the push to `site`. A run that you start by hand cannot deploy, because
  the role of the company site trusts only a push to `site`. Two rules in `.github/rulesets/` make sure of this:
  `branch-names` accepts the name `site`, and `site-publish-only` lets only the release bot make, move or delete
  it ([Repository settings](repository-settings.md#the-rulesets)).
- **What the owner does before it can run** (none of it is in this repository, and none is done by the agents that work on it):
    1. Apply the rulesets: `admin/apply.sh --only rulesets` of `icl-common-infra` ([Repository
       settings](repository-settings.md#applying-the-settings)). It updates `branch-names` and makes
       `site-publish-only`.
    2. In the company site's repository, add `adl` to `infra/lib/apps.ts` with this repository's name and numeric id,
       a role name, and **`publishRef: 'site'`**. The default is `develop`, and this workflow deploys production from
       `site` only. Update the site's list of protected prefixes and its tests as the company site's README says, and
       run `cdk deploy`. That makes the production role and the preview role.
    3. Customise this repository's OIDC subject claim as the company site's README says.
    4. Set four repository secrets, each from an output of that deploy: `DOCS_ROLE_ARN`, `DOCS_PREVIEW_ROLE_ARN`, `DOCS_BUCKET` and
       `DOCS_DISTRIBUTION_ID`.
    5. Run `publish-site.yml` on `develop` one time, and check `https://iainchesworthlabs.com/adl/` and a
  preview. Until then the site is read locally (`mkdocs serve`) and the strict build is the check.

The pages that forward are built from `main`, so they are the ones of the latest release, while the site is whatever
`site` holds. There is one version of the site. The pages of old releases are in the tree of the tag on GitHub.

**Not used.** Zensical, the successor to Material for MkDocs, reads the same `mkdocs.yml`. It was tried and
does not run MkDocs hooks, so each link out of `docs/` fails its strict build. MkDocs is held below 2.0,
which removes hooks and the theme API this configuration uses.

### Publishing the site between releases

A release moves `site`, so without this workflow a correction to a page waits for the next release. `publish-site.yml`
("Publish site") puts a change that touches site files live without a release. It does not run the application CI, and
it does not wait for an approval. The pull request that brought the change to `develop` is the review.

The work is shared. `publish-site.yml`, `site-guard.yml` and `site-move.yml` of `icl-common-infra` do it for each repository that has a
site, and [its guide to the shared workflows](https://github.com/iainchesworthlabs/icl-common-infra/blob/develop/docs/using.md) describes
them. This repository holds the list of site files and the three jobs that call those workflows.

**The site files.** `tools/docs/site_paths.json` is the one list of what the site is made of:

- `docs/**` and `mkdocs.yml`
- `.github/requirements/docs.*`, the hash-locked MkDocs install
- `tools/docs/**`: the hooks, the theme, the company kit copy, the layout table and the claims exceptions
- `.github/actions/docs-site/**`, the action that builds the site
- the site's own checks and their tests in `tools/ci/`: `site_*.py`, `check_site_*.py`, `test_site_*.py` and `test_publish_site.py`.

A pattern is relative to the root of the repository. `*` stays in one folder name and `**` crosses folders. The
`paths:` of the push trigger in `publish-site.yml` is the same list, and each pattern is in the `docs` list of
`.github/ci/plan.json`. `tools/ci/test_publish_site.py` fails when one of the three is different.

How the list was decided: it is what the build of `docs.yml` reads, and nothing else.

- The build reads `docs/`, `mkdocs.yml`, the hooks and the theme in `tools/docs/`, and the pinned MkDocs install. The action
  `docs-site` and the four `check_site_*.py` checks run after it. They read the same files.
- `check_messages.py`, `check_claims.py`, `check_traceability.py` and `check_tor_tags.py` are not site files. They read
  the code, the tests, `README.md`, `CHANGELOG.md` and the changelog fragments. On `site` those files are at the last
  release, and a page that is right can fail a check against old code. So `docs-site` skips these four checks on a build
  of the branch `site` only. They run for the same pages on each pull request and on a release.
- The build also reads three files that are not site files: `CMakeLists.txt` for the version, `packaging/linux/icons/adl_app.svg` for
  the icon, and the files that are not in `docs/` but that the pages link to. They stay at the last release, so the version on the site is the
  version of the last release.
- The workflows, the build files, `README.md`, `CHANGELOG.md` and the application are not site files. They go to `site` with a release.

A page about a code or build change (a new command, a new option) goes out with the release that has the
change. When a page links to a file that is not in `docs/` and is there only on `develop`, the build of `site` fails and
nothing deploys (see "When a publish is wrong" below).

**What the workflow does.** A push to `develop` that changes a site file starts it. A run by hand from `develop`
(`gh workflow run publish-site.yml --ref develop`) publishes the site files of the last commit of `develop`. A run from a
different branch does nothing.

1. `plan` compares the site files of the pushed commit with the site files of `site`. It writes into the job summary the files that a publish changes: A is added, M is changed and D is deleted. When nothing is different, it says so and the
   run ends. When the branch is not there at this time, it says that and ends. The first release makes the branch.
2. `release` runs in the environment `site-release`, which has no required reviewer, so the job starts immediately. It
   makes one commit: the tree of `site`, with each site file replaced by its version in the pushed commit. A site file
   that the pushed commit no longer has is deleted. `site` is the only parent. Only the site files change. The job pushes the commit to `site` with the release bot's App token (`RELEASE_BOT_APP_ID` and
   `RELEASE_BOT_PRIVATE_KEY`, the secrets that `release.yml` uses). The push is not forced, so it is a fast-forward or
   it fails. The token goes to git through the environment and is masked, so it is on no command line. The job summary
   lists the commit and the files.
3. The push starts `docs.yml`. It builds the site and deploys it, as it does for a release.

Runs go one at a time, in the order of the pushes (`concurrency: publish-site`). A run in progress is not cancelled by a
subsequent run. A run that is queued behind it is replaced by a newer queued run. Each run publishes the site files of
the commit that started it. A run with a commit that is in the history of `site` (a release was cut after it) publishes
nothing.

**The guard.** The rulesets decide who can push to `site`. `docs.yml` also checks each push to it before it deploys.
The job `guard` calls the shared `site-guard.yml`.

The push passes when each file it changed is a site file. It also passes when the tree of the new last commit is the tree of a
tag that agrees with `v*`. That is the move of a release: a fast-forward to the tag, or the merge commit given below.
A push that makes the branch passes. All other pushes cause the job to fail and lists the files that are not site files. The
`deploy` job must have the guard, so it does not run.

A push to `site` runs the copy of `docs.yml` that `site` holds, and that copy is the last release's. Thus the guard
works on `site` from the first release that has it. Until then, the rulesets are the only check, and only the release
bot can push.

**The environment `site-release`.** The workflow names the environment. It has no required reviewer and no wait
timer, so the `release` job does not wait. No approval is necessary for a publish.

GitHub makes an environment with no reviewer when a workflow names one that is not there, so there is nothing to set
up. If you add a required reviewer to the environment in **Settings, Environments**, each publish waits for that
person. The owner decided against one.

The release bot must be permitted to push to `site`. The `site-publish-only` ruleset lets
it ([Repository settings](repository-settings.md#the-rulesets)).

**How a release continues to move `site`.** The job `Publish the documentation` of `release.yml` runs for a final release only.
It reads where `site` is and asks the compare API how the tag stands to it. When the tag is `ahead` or `identical`
(nothing was published in between), it moves `site` to the tag. When `site` has commits that the tag does not have, it
makes a merge commit through the API.

The merge commit has the tree of the tag, and the current `site` and the tag as parents. Its message is "Publish the
site from <tag>". The job moves `site` to that commit with `force=false`. The site files that were published in between
are in the tag, because they came from `develop`. When the tag is `behind`, `site` is past it (a re-run of an old
release finds it so), and the job does not change `site` and says so. A pre-release moves nothing. See
[Releasing](releasing.md#publish-the-documentation).

**When a publish is wrong.**

- *A page on the live site is wrong.* Fix it on `develop` with a pull request, as for each page. The push to `develop` starts a new run,
  which publishes the fix. A revert is a pull request too.
- *You do not want a change to publish.* Nothing holds a run when the change is on `develop`, so stop it before that.
  Keep the pull request a draft, or out of the queue, until the pages are correct. You can cancel a run on its page in
  Actions before the `release` job pushes. After that, publish a correction.
- *`Docs` is red after a publish.* The deploy must have the build, so nothing was deployed and the live site is the
  one before. Open the `Build site` job. The usual cause is a page that links to a file that is not in `docs/` and is not
  on `site` at this time. A check that reads a file that is not a site file is a different cause. Fix it on
  `develop`, or remove the link, and publish again. A subsequent publish copies the site files of the newer commit
  on top of the incorrect ones.
- *The `guard` job is red.* A push to `site` changed a file that is not a site file, and no tag has that tree. Only the release bot can
  push there, so look at the run that made the push and at `git log site`. Nothing was deployed.
- *`site` has a commit that you want gone.* Do not force the branch: the ruleset refuses it. Publish a correction on top.

`tools/ci/test_publish_site.py` tests the connections. The list, the paths of the trigger and `plan.json` agree. The
deploy waits for the guard, and only a final release moves `site`. The build of `site` skips the four checks.

The three calls name the same commit of `icl-common-infra`. The tests of what the publish and the guard do with a
repository are in `icl-common-infra`. The workflows run only on GitHub.

### Release data for the Downloads page

The Downloads page (`docs/downloads.md`) does not type the version, the date or the files of a release. They come from two files in
`tools/docs/release/`. The folder is not in `docs/`, so MkDocs does not publish the files as they are.

| File | What it is | Who writes it |
|---|---|---|
| `release.json` | The newest release of the repository: its tag and date, its address on GitHub, and if it is a pre-release. It also has each file with its name, size and address | `tools/docs/refresh_release.py` |
| `download_rules.json` | How the files of the release are sorted on the page: the group of each file, its label and the order. A rule with `skip: true` keeps files off the page (the software bills of materials of the Qt modules are not listed, and stay on the release) | A person |

`tools/docs/site_release_hook.py` uses them when the site is built:

- It replaces `<!-- releases:downloads -->` in a page's Markdown with the files. There is one table for each group,
  with the size of each file and a link to its `.asc` signature. A `.asc` file is the Signature link of its file and
  not a row of its own. It also replaces `<!-- releases:version -->` (`1.0.0-alpha.1`), `<!-- releases:tag -->`
  (`v1.0.0-alpha.1`), `<!-- releases:date -->` (`9 December 2026`), `<!-- releases:kind -->` (`final release`,
  `release candidate` or `pre-release`) and `<!-- releases:url -->` (the release on GitHub). All other `releases:`
  markers stop the build. The same values are in `config.extra.release` for the templates.
- It refuses an address that is not one of this repository's releases (`repo_url` of `mkdocs.yml`), so the page can link only to them.

**Who refreshes them.** The action `docs-site` does, on a push to `site` and on no other event: a step before the build runs
`python3 tools/docs/refresh_release.py` with the job's own token (`GH_TOKEN: ${{ github.token }}` and `contents: read`). The step is in
the action because the action is a site file. `site` runs the `docs.yml` of the last final release, so a step in `docs.yml` waits for the next one. A pull request, a push
to `develop` and the `Docs (strict)` job of the release workflow build from the files as they are committed. The refresh in the `Docs` run is
not committed, so the committed `release.json` is only as new as the last time someone committed it. Only a final release (and
`publish-site.yml`) moves `site`, so after a pre-release the page shows it at the next push to `site`. To show it before that, refresh by hand,
commit `release.json` and let the change publish:

```sh
python tools/docs/refresh_release.py
```

This is the one command that uses the network. The site build, its checks and the tests do not. `tools/ci/test_site_release.py` (CTest
`ci.site_release`) tests the hook and the refresh, and holds the committed data and the rules to each other.

## The release workflow

`release.yml` is given in [Releasing](releasing.md) and checked independently by
[Verifying a release](verifying-releases.md). Where it sits in the others:

- It is not a required check and contains no `merge_group` trigger. On a pull request, it runs only when the change
  touches the packaging. This is `cmake/`, `packaging/`, `libs/platform/*/platform.cmake`, `tools/release/`, the Qt
  installer, the presets or the workflow itself. It builds, tests, packages and writes the SBOM on the three systems,
  and it has no secrets. It is the only place the Release configuration is compiled, and the only place
  `system.install_consumer` runs, before a release.
- On a version tag it also signs, attests and verifies, in the shared `release-publish.yml` of
  `icl-common-infra`. That job runs in the environment `release`, which accepts `v*` tags only and
  has no required reviewer, so it does not wait.
- The workflow pins each action like the others. `permissions: {}` is its default, and each job names the permissions that it uses.
  Nothing in it runs on `pull_request_target`.

## The release acceptance

`release-acceptance.yml` runs when the project publishes a release or a pre-release. You can also start it by hand for
a tag (`gh workflow run release-acceptance.yml -f tag=v1.0.0-rc.2`). On a pull request that changes its checks, it
runs on the newest release. On each of the three systems it downloads the runtime package from the release, not from
the build, so it checks what a user gets:

- Linux only: `tools/release/verify_release.sh` over each file of the release (signatures, sums, attestations).
- `tools/release/Test-Package.ps1`: the windowed programs start from the unpacked package.
- `tools/release/acceptance.py`: the package's sum, then `adl_load`, `adl_mock`, `adl_make_set` and `adl_licence` from
  a folder that has a space and letters not in ASCII in its name. It checks the versions and the Community edition with no
  licence. It checks that the programs refuse a licence that the test key signed, and that two runs make media sets
  with the same bytes. It runs Information, upload and download against `adl_mock`, with their exit codes and the
  record. It runs a mock scenario two times and `adl_load serve` with two targets. It also ends a loader during an
  upload, and uses a media set with a Japanese file name. The script prints one line for each check and a summary. Run
  it on a package you downloaded with `python3 -I tools/release/acceptance.py --package <file> --sums SHA512SUMS`.

On Linux the job lets an unprivileged user open ports 59 and 1001 (`net.ipv4.ip_unprivileged_port_start=0`) and
installs the libraries that Qt's offscreen platform uses. On macOS, it adds `127.0.0.2` and `127.0.0.3` to the
loopback interface. It runs the script with `--high-ports`, which gives the mocks and the loader ports above 1024.
FIND is not checked here, because a loader and a target on one computer cannot share port 1001 ([the mock
target](mock-target.md)). What must have a person, the windows themselves and a real network, stays in a manual
check before a final release.

## The jobs in `ci.yml`

A pull request, drafts included, runs the static jobs. A ready pull request also builds the **fast** legs and measures
coverage. Four events build **each** leg and run the RTOS simulators. They are the merge queue, a push to `develop`, a
manual run and a pull request with the `deep` label. Thus CI finds a failure that only a subsequent tier can find one
time, on the merged tree, and not on each pull request.

| Job | Runs on | What a green run proves |
| --- | --- | --- |
| `Policy` | ubuntu-24.04 | The shared static checks of icl-common-infra's `policy.yml`. They cover the branch name, the commit and pull request text, the text of the committed files and the preprocessor rule (`tools/preprocessor-*`). They also cover the pins of the actions, the changelog fragment and REUSE, and they check that the vcpkg baseline is in the fork. It runs each check also after one fails, so one run lists all of them. Runs on drafts. |
| `Plan` | ubuntu-24.04 | `cmake/icl` is the copy of the commit that the workflows pin (`tools/ci/sync_cmake.py --check`). The plan says what the change touches (`.github/ci/plan.json`: documentation only, no build, build, Qt necessary, or the gate itself), and which legs to build. |
| `clang-format` | ubuntu-24.04 | Each `.cpp`/`.hpp` (and sibling extensions) in `libs/`, `apps/` and `tests/` is the same as the output of the repository's `.clang-format`, with one pinned clang-format release (`.github/requirements/lint.txt`). Each difference causes a failure. The log names the file and the line. |
| `platform-isolation` | ubuntu-24.04 | `tools/checks/check_platform_isolation.ps1` finds a preprocessor conditional, a `#define`, and an OS header or OS-querying API that is not in `libs/platform/`. It also finds an OS test in CMake that is not in the selector, and a platform source that no fragment names. Fast, and deliberately not behind the build legs. |
| `Docs build (strict)` | ubuntu-24.04 | The documentation site builds with `mkdocs build --strict`. The company kit, the palette, the address and the layout of the site pass their checks. Each relative link and path in the Markdown files goes to a file that is there ([Documentation site](#documentation-site)). |
| `Linux (GCC, Release)` | ubuntu-26.04 | Preset `linux-release` with GCC 16 builds warning-free (`-Wall -Wextra -Wpedantic -Werror ...`) with the hardening options, and all of ctest passes. **Fast.** |
| `Linux (Clang, ASan and UBSan)` | ubuntu-26.04 | Preset `linux-asan-ubsan` with Clang 23 at `-O1`, and all of ctest passes. **Fast.** |
| `Linux (GCC, Debug)` | ubuntu-26.04 | Preset `linux-debug`, no sanitizers. |
| `Linux (Clang, TSan)` | ubuntu-26.04 | Preset `linux-tsan` with Clang 23: the platform, engine and library tests are free of data races. The tests that run Qt's event loop and threads are left out ([Building](building.md#the-standard-presets)). |
| `macOS (AppleClang, Release)` | macos-26 (Apple silicon) | Preset `macos-release`: AppleClang from Xcode builds warning-free and all of ctest passes. |
| `Windows (MSVC, Release)` | windows-2025-vs2026 | Preset `windows-msvc-release` builds warning-free (`/W4 /WX`) and all of ctest passes. |
| `Windows (MSVC, ASan)` | windows-2025-vs2026 | Preset `windows-msvc-asan`: the same with AddressSanitizer. |
| `Benchmarks (Linux, GCC)` | ubuntu-26.04 | Preset `linux-perf`: the micro-benchmarks of the check values, the header file, the media set and the TFTP packets run. None is more than its limit in `perf-budget.json` ([Performance](performance.md)). The budget reports, and does not fail, until it has the figures of this runner. Full tier. |
| `Fuzz regression (Linux, Clang)` | ubuntu-26.04 | Preset `linux-fuzz` builds the libFuzzer harnesses with Clang 23, and each seed input and each past crash replays without a finding ([Fuzzing](fuzzing.md)). **Fast.** |
| `Coverage (Linux, GCC)` | ubuntu-26.04 | Preset `linux-coverage` passes each test and **has the project minimum of 90% lines and 80% branches of the portable code**. This is the ARINC 665 and 615A libraries, the second TFTP implementation, the runner, the media tree, the loader core and the samples. It also includes the payload writer, the command-line loader (`apps/load`) and the platform interfaces. The conformance suite covers the OS fragments. `cmake/CoverageReport.cmake` runs gcovr and fails the job if one of the two figures is too low. The `coverage-report` artifact holds the HTML, `summary.json` and `cobertura.xml`, and the job summary has the table. A **second pass** measures the logic of the applications that has no window. This is `apps/app/core`, `apps/mock_target/core`, `apps/media_gen/core` and the engine in `libs/mock_target_core`, without the files that Qt makes. The limit is lower, a small quantity below what the suite measures ([testing](testing.md#coverage)), and the pass fails when it measures less. For this reason, the job installs the Qt kit and configures with `-DADL_BUILD_APP=ON`. The windows' QML cannot be measured and is covered by the UI suite on the build legs. **Fast.** |
| `Workflow analysis` | ubuntu-24.04 | `zizmor` finds nothing in the workflows. |
| `Scan dependency diff` | ubuntu-24.04 | The change adds no moderate-or-worse known vulnerability (GitHub Actions and the vcpkg manifest). |
| `CI Status` | ubuntu-24.04 | Each job above that the plan requested ran and succeeded. |
| `Zephyr (native_sim)` | ubuntu-26.04 | The platform layer for Zephyr builds with the warning set of the project. It uses Zephyr 4.4.2's kernel, its IPv4/UDP stack through its loopback interface, and littlefs on simulated flash, as a host process. It passes the platform conformance suite and the 615A engine tests (`tests/platform/zephyr`, through `tools/ci/zephyr_native_sim.sh`). Full tier. **Not in `CI Status`.** |
| `FreeRTOS (POSIX simulator)` | ubuntu-26.04 | The platform layer for FreeRTOS builds. It uses the POSIX simulator port of FreeRTOS-Kernel V11.2.0, lwIP 2.2.1's UDP sockets through its loopback interface, and littlefs on a RAM block device. It passes the same two suites (`tests/platform/freertos`, through `tools/ci/freertos_posix_sim.sh`). Then the target example (`examples/freertos`) is built and the data loader of the same commit loads it across a TAP interface (`tools/ci/freertos_target.sh`). Full tier. **Not in `CI Status`.** |
| `Zephyr (QEMU, SDK toolchain)` | ubuntu-26.04 | The platform layer and the 665/615A libraries build with the Zephyr SDK's own GCC 14 and picolibc, without exceptions, for a Cortex-M3. A smoke program (`tests/platform/zephyr_smoke`, through `tools/ci/zephyr_qemu_smoke.sh`) runs in QEMU. It uses the clock, memory, threads at each priority, a mutex, a queue and UDP through Zephyr's loopback interface. Then the full test program (Catch2, the platform conformance suite and the 615A engine tests: 231 test cases and 36 355 assertions) is built for the Cortex-A9 board `qemu_cortex_a9` with the same toolchain, with exceptions, and runs in the SDK's QEMU (`tools/ci/zephyr_qemu_suite.sh`). Full tier. **Not in `CI Status`.** |
| `ESP32 (ESP-IDF, QEMU)` | ubuntu-26.04 | The ESP-IDF component (`esp-idf/adl`) and the example loader build with ESP-IDF v6.1's compilers for the ESP32-S3 and the ESP32-P4. The data loader of the same commit loads an ESP32-S3 in Espressif's emulator: a good image, images for a different chip and a different project, a damaged image and a power cut (`tools/ci/esp32_target.sh`). Full tier. **Not in `CI Status`.** |

The plan is to add the four simulator jobs to `CI Status` when they are green for some time. They get their tools as
the other legs do, with the pins in [What CI pins](#what-ci-pins): CMake comes from the shared `setup-cmake`, and west
from `.github/requirements/zephyr.txt`. Zephyr comes from `tests/platform/zephyr/west.yml`, a shallow `west update` of
Zephyr and the three modules that the program uses.

CMake fetches FreeRTOS, lwIP, littlefs and Catch2. The versions and hashes are in
`tests/platform/freertos/components.cmake` and, for Catch2, in `CMakeLists.txt` adjacent to it. They run on
`ubuntu-26.04`. The Zephyr job installs `device-tree-compiler` and `gperf` with apt.

The ctest of a build leg contains these tests:

- The Catch2 suites: unit, engine, platform, and `mock.engine`, `mock.core`, `mock.cli` and `mock.command`.
- The application tests (`app.tests`, `mock.model`, `media_gen.tests`, QtTest).
- The QML loads of the three windows (`app.qml`, `mock.qml`, `media_gen.qml`). They use the offscreen platform and the
  software renderer, so a GPU or a display is not necessary for them.
- The Qt Quick Test suites, which operate the real `Main.qml` with mouse and key events. They are
  `ui.tst_main_window`, `ui.tst_dialogs`, `ui.tst_first_run`, `ui.tst_window_close`, `ui.tst_right_to_left`,
  `ui.tst_keyboard`, `ui.tst_navigation`, `ui.tst_accessibility`, `ui.tst_layout` and `ui.tst_tones`.
- `ui.window_state`: the window geometry that the three programs share, on a bare window.
- `loopback.integration`: the loader's runner through real sockets on 127.0.0.1, against the mock target's engine.
- The system smoke tests, which start the three application programs, and `system.notices`.
- `tools.write_payloads` and `tools.adl_mock`.
- `translations.current.*`: lupdate on a copy of each set of catalogues. They fail when the catalogues do not agree
  with the sources.
- `platform.fragments` (each platform fragment satisfies the platform contract, on all hosts) and `platform.selector`.
- `platform.isolation`, the same script as the `platform-isolation` job.
- `docs.links` (each relative link, `#anchor` and picture of the Markdown files is there) and `docs.paths`
  (each repository path in a code span is there).

The last three use `pwsh`, which each hosted image has.

The tests that load or drive a window contain the label `ui` (`ctest -L ui`). The application, UI, loopback and system
tests contain a time-out each, and the job has its own (60 minutes), so a hung test cannot hold a runner.
`system.install_consumer` is not on this list: it runs only against an optimised build without a sanitizer, so only in
`release.yml`.

If the build or the tests of a leg fail, the leg uploads the `ctest-logs-<leg>` artifact for 14 days. It holds a JUnit
report and the CTest log (`Testing/Temporary/LastTest.log`), with the output of each test. A green leg uploads
nothing. A test that fails on CI and not on a person's machine can then be read after the fact and not re-run.

### Toolchain choices

- **Compilers.** The floor is GCC 16, Clang 23 and MSVC toolset 14.51 (spec D7), pinned in
  `.github/toolchain-versions.json`. The shared `setup-gcc` and `setup-llvm` install them on Ubuntu 26.04. Until the
  distribution packages a release, it can contain a pre-release snapshot of a floor compiler. Each leg prints the
  full version at the top. `setup-msvc-env` loads the Visual Studio environment and checks the toolset. The macOS
  leg uses the AppleClang of the image. The `Show the toolchain` step puts the version in the log.
- **CMake** is installed from PyPI by `setup-cmake` at the `cmake` pin, so each runner has the same
  4.x. Ninja is the runner image's.
- **ccache** (`setup-ccache`) caches the compilations of each build leg, keyed by leg. MSVC objects
  are cached because the Windows presets set `CMAKE_MSVC_DEBUG_INFORMATION_FORMAT=Embedded`.
- **Release and sanitizer builds.** The Release presets build in the fast and full tiers, so a
  Release-only warning (`-Wnull-dereference`, for one) shows up on the pull request and not on release day.
- **Qt, on the build legs when the change touches the GUI.** CI builds and tests the Qt 6.12 applications
  (`-DADL_BUILD_APP=ON`). A change that touches no GUI builds the libraries alone, without Qt. Qt is the prebuilt kit,
  not vcpkg. The composite action `.github/actions/install-qt` installs it with `install_qt.py`. This short script
  reads the kit's package list from download.qt.io (`win64_msvc2022_64`, `linux_gcc_64`, `clang_64`) and downloads
  each archive. It **refuses an archive if its SHA-256 is not the one in `.github/requirements/qt-archives.sha256`**,
  and only then unpacks it. aqtinstall did this before. It cannot read the repository's layout for Windows from Qt
  6.11 on. Like Qt's own installer, it checks an archive only against a hash from the same server. Thus a person who
  can replace an archive can also replace its hash. The script must have one Python package, `py7zr`.
  `uv pip install --require-hashes --no-build` installs it from the hash-locked `.github/requirements/qt.txt`. Thus
  each wheel is the one that the project reviewed, and nothing builds from a source distribution. The install uses a
  `uv venv --python 3.13`, because the newest Python on an image can be newer than the wheels. The script tries the
  install two more times, because download.qt.io is a mirror network. It does not try again after a hash mismatch. The
  cache holds the kit with this key: the version, the architecture, and the hashes of the lock files and the
  script. On Linux the action installs the system libraries that a prebuilt Qt uses, and it sets `QT_ROOT_DIR`, which
  `cmake/FindQt6.cmake` looks in first. The Qt version is the `qt` pin of `.github/toolchain-versions.json`, which
  `ci.yml`, `release.yml` and `static-analysis.yml` read.

  **A change to a different Qt version** is deliberate and reviewed: change the `qt` pin, then, with the
  network and Python 3.10 or newer,

  ```sh
  uv venv /tmp/qt-venv && uv pip install --python /tmp/qt-venv/bin/python --require-hashes -r .github/requirements/qt.txt
  /tmp/qt-venv/bin/python .github/actions/install-qt/install_qt.py lock 6.12.1 windows linux mac --pins .github/requirements/qt-archives.sha256
  ```

  which downloads each archive, checks each against the SHA-256 the repository publishes adjacent to it,
  and rewrites the pins. Read the diff of the pins file like a dependency update, and commit it with the
  version change. Until then CI fails with "do not cover the archives", on purpose.
- **Local composite actions are referenced as `./.github/actions/...`.** They work on each runner and are
  understood by actionlint. Each job that uses one checks the repository out first.

### The planner and documentation-only changes

`Plan` reads the files the pull request or queue entry changes (against the base, or for a queue entry
the commit it is built on) and `.github/ci/plan.json` sorts them: `docs` (documentation, the site's
tooling, which includes the site's own checks in `tools/ci/`, and the two workflows that publish it, `docs.yml` and `publish-site.yml`), `no_build` (templates, ruleset files, licence files), `build` (the sources, tests, CMake and
packaging), `gui` (Qt necessary), and `machinery` (the gate's own files: everything runs). A path that none
of the lists names builds everything, because a false skip is silent and a false build costs minutes.

- A change to documentation alone, or to files no build reads, runs the static jobs and no build:
  `build` is skipped and `CI Status` accepts it because the plan did not request it.
- A change that touches no GUI builds the libraries without Qt (`gui=false`).
- A push, a manual run and an empty file list plan everything.
- **A site update runs no build, and publishing it runs no CI.** Some changes plan no build: pages, the theme,
  `mkdocs.yml`, the company kit copy, `docs.yml` and `publish-site.yml`. The pull request and its queue entry then run
  only the static jobs, the workflow analysis and `Docs build (strict)`. Publishing it afterwards ([Publishing the
  site between releases](#publishing-the-site-between-releases)) is a push to the branch `site`, and the only workflow
  that a push to `site` starts is `docs.yml` (`ci.yml` runs for pull requests, the queue and `develop`, and
  `release.yml` for tags). The site files are the paths in `tools/docs/site_paths.json`, and each of them is in the
  `docs` list of `.github/ci/plan.json`. A change to the application, to `CMakeLists.txt`, to the other files of
  `tools/ci/` or to the gate itself builds everything first, as before. The site's icon is
  `packaging/linux/icons/adl_app.svg`, a file of the application, so a change to it builds too.

`Docs build (strict)` runs for each change, because a change to code can break a link to it.

### Running some legs by hand

A manual dispatch can name only the necessary legs. Use it to try a change to threads, the
standard library or platform code on macOS and Windows before you queue it. Macos minutes are
billed at a multiple, so name the leg:

```sh
gh workflow run ci.yml --ref <branch> -f legs=macos
gh workflow run ci.yml --ref <branch> -f legs=clang-format,linux
```

`legs` is comma-separated with no spaces: `clang-format`, `platform-isolation`, `docs`, `fuzz`, `perf`, `windows`,
`linux`, `tsan`, `macos`, `coverage`, `zephyr`, `freertos`, `esp32`, or `all` (the default). An unknown name fails the run
rather than running nothing.

A dispatched run reports its aggregator as `dispatch - CI Status`. This is not the name of the required check, on
purpose. Thus a run that skips legs cannot satisfy that check on the head commit of the branch. The `deep` label on
a pull request builds each leg on that pull request.

A push to a branch other than `develop` gets no CI. Open a pull request, or dispatch the workflow on the branch.

## Required checks

Two checks are necessary on `develop`: `CI Status` and `Scan dependency diff`, the two jobs defined in `ci.yml` with
those names, because a check from a called workflow is reported as `<caller job> / <called job>`. `CI Status` is the
aggregator. It fails when a job that the plan requested failed, was cancelled or did not run. It passes when a job
did not run because the plan did not request it.

If a required check does not report, it holds a pull request for ever. For this reason, the two workflows do not filter
on paths.

`ci.yml` also triggers on `merge_group`, because the queue evaluates the checks on its temporary
`gh-readonly-queue/...` ref and GitHub only runs workflows that opt in there. A workflow that has **no** required
check must not contain `merge_group`, because each queue entry then runs it for nothing. For this reason, `codeql.yml`
(which has a `pull_request` trigger) and `static-analysis.yml` do not have it.

## The changelog fragment

A pull request that changes what a user sees adds `changelog.d/<name>.<category>.md`
([changelog.d/README.md](../changelog.d/README.md)). The `no-changelog` label skips the check. The
Policy job runs the check, and a malformed fragment fails also with the label. Pull requests from
`dependabot/*` branches are not checked. A release assembles the fragments into `CHANGELOG.md`
([Releasing](releasing.md)).

## The vcpkg checkout and its caches

Dependencies come from vcpkg in manifest mode (the only one CI uses is Catch2, behind the `tests` feature - Tracy is
behind the opt-in `profiling` feature, which no CI job turns on). Each job that runs vcpkg starts with the shared
`setup-vcpkg` action of `icl-common-infra`. The action clones the labs' fork, checks out the commit of
`builtin-baseline` and bootstraps it. It exports `VCPKG_ROOT`, which `cmake/icl/IclVcpkgRoot.cmake` uses. It gets
the binary and download caches of vcpkg with `actions/cache`. The last step of the job, `save-vcpkg-cache`
(`if: always()`, so a red leg keeps what it built), saves them again when something was added.

The keys contain the runner OS and architecture, the baseline commit and the manifest. Thus a new baseline starts
from the nearest older entry and builds only the packages that changed. An Actions cache entry is readable only from
its own ref, the base branch of a pull request and the default branch. Thus `develop` makes the cache that each pull
request starts from.

The next push does not cancel a push to `develop` or `main` (`cancel-in-progress` is off for them). The first run on
a new branch is cold. Catch2 is the only port that CI builds, so a cold run costs minutes, not hours. The cache
helps most on macOS.

## What the Zephyr jobs cache, and what they never ask the GitHub API

`Zephyr (native_sim)` and `Zephyr (QEMU, SDK toolchain)` keep two things with `actions/cache`. The key of each comes
from the file that pins it. Thus a change to the pin is a new key, and the job does not get old data:

| Cached | Key | Where it comes from when there is no entry |
| --- | --- | --- |
| The west workspace (`.west`, `zephyr`, `modules`) | `zephyr-workspace-<os>-` + hash of `tests/platform/zephyr/west.yml` | `west update --narrow --fetch-opt=--depth=1`, a shallow git clone of Zephyr and three modules |
| The Zephyr SDK's Arm toolchain and host tools (the QEMU job only, about 1.2 GB unpacked) | `zephyr-sdk-<os>-` + hash of `tools/ci/zephyr_sdk.sha256` | `tools/ci/install_zephyr_sdk.sh`, which downloads three release files by URL |

To clear a cache, change its key: the Zephyr `revision` or the module list in `west.yml`, or the version and hashes in
`zephyr_sdk.sha256`. You can also delete the entry (Actions, Caches, or `gh cache delete <key>`). A cache that is
missing, evicted or unreadable causes a download and nothing else: the cache is not necessary for the two jobs.

The SDK is **not** installed with `west sdk install`. That command gets the list of files of a release from the GitHub
releases API, unauthenticated. The API accepts only some dozen such requests in one hour from one address. The address
of a shared runner had used them when a merge queue run failed with "fetch_releases API rate limit exceeded ... 403".
`install_zephyr_sdk.sh` knows the file names, and gets the pinned SHA-256 of each from `tools/ci/zephyr_sdk.sha256`. It
downloads them from `github.com/.../releases/download/<tag>/<file>` (a download, not an API call, and with retries)
and refuses a file if its checksum is different. So no token is passed and none is necessary.

Nothing else in the Zephyr or FreeRTOS jobs calls `api.github.com` on its own account: `west update` and the CMake
downloads of the FreeRTOS job are `git clone` and archive downloads. `lukka/get-cmake` and `astral-sh/setup-uv` are
the actions that the other legs use, and they authenticate with the workflow token. The Python packages come from
PyPI.

## What CI pins

| | Pinned to | Kept current by |
| --- | --- | --- |
| Each GitHub Action, and the composite actions in `.github/actions` | A full commit SHA, version in a trailing comment | Dependabot, weekly, grouped, 7-day cooldown |
| clang-format, gcovr, west | `==` in `.github/requirements/*.txt` | Dependabot (`pip`), weekly |
| clang-tidy (nightly analysis) | `==` in `.github/requirements/static-analysis.txt` | Dependabot (`pip`), weekly |
| Zephyr (and its modules littlefs, cmsis and cmsis_6) | `revision` in `tests/platform/zephyr/west.yml` (v4.4.2) | By hand |
| The Zephyr SDK (the Arm toolchain and QEMU of the QEMU job) | File names and SHA-256 in `tools/ci/zephyr_sdk.sha256` (1.0.1, which is what Zephyr v4.4.2's `SDK_VERSION` names). `install_zephyr_sdk.sh` refuses a mismatch | By hand, with Zephyr |
| FreeRTOS-Kernel, lwIP, littlefs, Catch2 (the simulator programs) | URL and SHA-256 in `tests/platform/freertos/components.cmake` (V11.2.0, 2.2.1, v2.11.3) and `CMakeLists.txt` adjacent to it (Catch2 v3.15.3) | By hand |
| ESP-IDF, its compilers and Espressif's QEMU | One commit in `tools/ci/install_esp_idf.sh` (v6.1). ESP-IDF's installer checks each tool against the SHA-256 in that commit. Its Python packages come from PyPI, in the versions that Espressif's constraints file permits | By hand |
| py7zr and its dependencies (unpack Qt) | `==` with each wheel's SHA-256 in `.github/requirements/qt.txt`, compiled from `qt.in`, installed with `--require-hashes --no-build` | Dependabot (`pip`), weekly |
| MkDocs, Material and their dependencies (build the documentation site) | `==` with each wheel's SHA-256 in `.github/requirements/docs.txt`, compiled from `docs.in` with a one-week cooldown (`--exclude-newer`; a security fix is exempt, as it is for Dependabot: `certifi` is held at the release that fixes GHSA-6q48-6c7w-9gw2), installed with `--require-hashes --no-build` | Dependabot (`pip`), weekly |
| The Qt archives | The SHA-256 of each, in `.github/requirements/qt-archives.sha256` | By hand: `install_qt.py lock` |
| Qt | the `qt` pin in `.github/toolchain-versions.json` (6.12.0), read by `ci.yml`, `release.yml` and `static-analysis.yml` | By hand, together with the Qt archive pins |
| icl-common-infra (the workflows and actions `ci.yml` calls, and `cmake/icl/`) | One commit, with the tag in a trailing comment. `cmake/icl/SOURCE` records the same commit and `Plan` checks it | By hand: `python3 tools/ci/repin.py --infra ../icl-common-infra --version vX.Y.Z` moves the `uses:` lines and `cmake/icl` together. Dependabot ignores these pins (`ignore` in `dependabot.yml`), because it can change the workflows and not `cmake/icl`, and then the pull request fails `Plan` |
| The compilers, CMake, the MSVC toolset and NSIS | `gcc`, `llvm`, `cmake`, `msvc_toolset` and `nsis` in `.github/toolchain-versions.json` | By hand |
| vcpkg and the ports | `builtin-baseline` in `vcpkg.json` (a commit of the fork) | Dependabot (`vcpkg`, monthly), or by hand |
| Runner images | The label (`ubuntu-24.04`, `ubuntu-26.04`, `windows-2025-vs2026`, `macos-26`) | By hand |

Not pinned: Ninja, AppleClang, and anything an image gives (`pwsh`, `jq`, `git`).

## Commit and pull request text

**The rule.** Commit messages, pull request titles and pull request bodies
contain *no attribution of all types*:

- no `Co-authored-by` trailers (or any mention of one).
- no "generated with / by / using ..." lines.
- no mention of a code-generation tool, an assistant, or the vendor behind one
  - its name, a model name, a noreply address, or a phrase crediting it with
  the work.

**Where it is applied.**

- The Policy job (`check_text_policy.py` of icl-common-infra) reads the pull request title, the pull request body and
  *each* commit message in the range. Git's rule applies to a trailer: a last paragraph made only of `Word: value`
  lines is read as trailers, and only `Signed-off-by` is permitted. That covers the pull request body too, because the
  squash merge uses it as the commit message. A `Word: value` line is permitted in all other places. To end a body
  with such a line, put a sentence after it. If you run the job again, it does not read an edited body again. If you
  close and reopen the pull request, it does.
- `strip-footers.yml` removes the footer that Claude Code on the web adds each time it writes a description, an issue, a
  comment or a review. It calls the shared workflow of icl-common-infra, which removes only lines that are attribution
  and deletes a comment that holds nothing else. It does not change commit messages. GitHub starts no
  workflow for its edit. Thus a Policy job that failed on the footer stays failed until the next push, or until you mark
  a draft as ready for review.
- `tools/hooks/commit-msg` applies the attribution rule to the message being committed, with
  `tools/policy/check_text_policy.ps1`. It accepts text as `-Text`, `-Path` or stdin and exits `0` (clean), `1`
  (violations) or `2` (incorrect invocation). It makes its deny-list at run time from short fragments. Thus the file itself
  contains none of the names that it refuses, and it passes its own check (`tools/policy/test_check_text_policy.ps1`
  runs it on itself).

**Rewording.** The generic "generated with/by/using" pattern is deliberately blunt: a sentence such as
"the header is generated by CMake" trips it. Say "CMake writes the header". The check looks at lines,
so a markdown heading is checked like all other lines.

## Local hooks

The hooks live in `tools/hooks/` and are plain POSIX `sh` (they run in the shell of Git
for Windows) that call `pwsh` where they must have the policy script.
Set them to operate one time for each clone:

```sh
git config core.hooksPath tools/hooks
```

| Hook | Does | If `pwsh` is missing |
| --- | --- | --- |
| `commit-msg` | Runs the text policy on the message, and refuses the commit on a violation. | Says so and lets the commit through - the pull request check applies the same rule. |
| `pre-push` | Refuses to push a branch if its name is not `main`, `develop` or `feature/`, `bugfix/`, `docs/`, `chore/`, `agent/`, `release/` plus a name. Tags and branch *deletions* are not checked (deleting is how a bad name is removed). | Not necessary: it is pure `sh`. |

You can bypass the two with `--no-verify`. They tell you quickly, but they are
not the enforcement. The enforcement is the pull request checks and the rulesets.

Two repository details are important for the hooks: they must keep **LF** line endings
(a CRLF checkout breaks the `#!/bin/sh` line), and they must be **executable**
in the index (git ignores a hook that is not, with a warning).

## When the first run goes red

When a leg goes red, the usual causes, with the most possible one first:

1. **Warnings as errors** on a compiler version nobody has tried: `-Werror` with
   `-Wconversion`, `-Wsign-conversion`, `-Wold-style-cast` and friends will say
   which line.
2. **A timing-dependent test**: the loopback tests run real sockets and a real
   clock on a shared runner. A test can fail when the runner has a high load and
   the other end answers slowly. That is a defect to fix in the test or the
   engine, not a re-run: read the log first.
3. **The sanitizer runtime**: ASan/UBSan on the hosted image (on Windows, the ASan runtime
   DLL that `adl_deploy_sanitizer_runtime` copies adjacent to the tests, found adjacent to
   the compiler). ThreadSanitizer reports of Qt's or glib's own hand-off between threads are
   not this project's races. The TSan test preset does not include those tests.
4. **The vcpkg checkout**: the baseline commit missing from the fork (the fork's nightly sync usually
   prevents it), or a store directory left half-made by an interrupted configure.
5. **Coverage**: gcovr refusing a counter, or a figure below the minimum. The
   report step passes `--gcov-ignore-parse-errors negative_hits.warn_once_per_file`
   for the known gcov bug, and the coverage preset updates counters atomically. The
   artifact names the file and line below the minimum. Add the test that covers it,
   or remove the dead code.

## What CI does not do

- **Run on a board.** The FreeRTOS and Zephyr ports and the ESP32 example run on simulators only. No job builds the QNX, VxWorks or
  Green Hills INTEGRITY ports
  ([platform abstraction](platform-abstraction.md) says where each stands).
- **Build the libraries without exceptions and RTTI with a desktop compiler.** The `Zephyr (QEMU, SDK toolchain)` job
  builds them that way for a Cortex-M3, and its smoke program does not run them. No job does it with MSVC, GCC or
  AppleClang on a desktop.
- **Run the program against real equipment or a different implementation** ([Testing](testing.md#known-gaps)). CI
  reads media sets that a different implementation wrote.

The Release presets are built, tested and packaged by `release.yml` (see above), and clang-tidy and the
remaining part of the static analysis run nightly ([static-analysis.md](static-analysis.md)).
