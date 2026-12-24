# Contributing

This guide tells you how a change to ARINC Data Loader is made. It gives the rules that you cannot see in the code.

## Outside contributions are not accepted for now

The project does not accept pull requests from external sources at this time. It has no contributor agreement. Until it has
one, it does not accept code from external sources. This keeps the copyright of the code simple. This page will tell you when
that changes.

Reports are welcome. Open an issue for:

- a defect
- a place where the code reads a standard differently from your equipment or your tool
- a gap in the guide

A security problem is the exception. Report it privately, as the [security policy](SECURITY.md) tells you.

The remaining sections tell you how to make a change to the project. The maintainer and the automated contributors
follow them. A contribution will follow them when the project accepts contributions.

## Before you start

If a change is more than a typo fix, open an issue first. Tell us what you want to do. Then we can agree on the procedure before you
start the work. Report a security problem privately, not in an issue ([security policy](SECURITY.md)). The
[code of conduct](CODE_OF_CONDUCT.md) applies to each person who does work on the project.

Read [docs/roadmap.md](docs/roadmap.md) and [docs/architecture.md](docs/architecture.md). They tell you what the project plans, and
what it does not build at this time on purpose.

Automated contributors also follow [AGENTS.md](AGENTS.md).

## Branching model

Development is trunk-based:

- **`develop`** is the trunk and the default branch. Target your pull request here. The branch is protected. Nobody pushes to it
  directly, and each pull request goes through the merge queue ([docs/repository-settings.md](docs/repository-settings.md)).
- **`main`** holds published releases only. The release workflow moves it to the tagged commit. Nobody opens a pull request into it
  ([docs/releasing.md](docs/releasing.md)).
- The name of a branch starts with `feature/`, `bugfix/`, `docs/`, `chore/` or `agent/`. A short name of letters, digits, `.`, `_`
  and `-` follows. The Policy check refuses a pull request from a branch with a different name. A `pre-push` hook in `tools/hooks`
  tells you sooner ([below](#commits-and-pull-requests)).
- Pull requests are **squash-merged**. The title and the description of the pull request become the commit message. Write them as
  one.
- Sign off your commits (`git commit -s`, the Developer Certificate of Origin).

## Set up your build

[docs/building.md](docs/building.md) has the requirements, the presets and the options. On Windows, the short version is:

```sh
git clone https://github.com/iainchesworthlabs/arinc-data-loader
cd arinc-data-loader
cmake --preset windows-msvc-debug
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug
```

On the other systems, use `linux-gcc-debug` or `macos-clang-debug`. CI builds and tests all three. A problem on a compiler or a system
that CI does not cover is a useful report.

## Each change has a test

New behaviour comes with a test. A bug fix comes with the test that failed before it. [docs/testing.md](docs/testing.md) tells you where
each type of test is, and how to add one.

Debug builds run with AddressSanitizer. The compiler treats warnings as errors in all of the project's own targets. Thus a warning is a
build failure. Correct the cause. Do not silence the warning.

The nightly suite adds clang-tidy, MSVC Code Analysis and the sanitizers of Clang. A failed night does not block a pull request, but look
at the result ([docs/static-analysis.md](docs/static-analysis.md)).

## Platform code

CMake selects the operating system. The source does not. Code that is different between systems is in `libs/platform/<name>/`, behind a
header in `libs/platform/interfaces/`. The `platform.cmake` of the platform names the files that it compiles. These are the rules:

- The project's C++ has no preprocessor conditional (`#if`, `#ifdef`, `#ifndef`, `#elif`, `#else`, `#endif`), no `#define` and no
  `#undef`. This includes the platform folders.
- Code that is not in `libs/platform/` or `tests/platform/` has no operating system header (`<windows.h>`, `<unistd.h>`,
  `<sys/...>`). It also has no call that requests the name of the system (`QSysInfo`, `Q_OS_*`, `Qt.platform`).
- CMake files have no `WIN32`, `APPLE` or `UNIX` test, and no `CMAKE_SYSTEM_NAME`. The exceptions are `cmake/Platform.cmake`, the platform
  fragments and the toolchain files in `cmake/toolchains/`.

`tools/checks/check_platform_isolation.ps1` checks these rules. It also runs as the test `platform.isolation`, so you can see a violation
on your computer:

```sh
pwsh ./tools/checks/check_platform_isolation.ps1
```

[docs/platform-isolation.md](docs/platform-isolation.md) gives the reasons. It also tells you what to do as an alternative to an `#ifdef`,
and how to add a platform.

## Code style

- The language is C++23, with the compiler extensions off. The code uses `std::expected` for expected failures and does not throw for
  them. Follow the style of the code around your change.
- The repository's [`.clang-format`](.clang-format) sets the format. Run `clang-format` before you commit, or set your editor to run it
  when you save.
- [`.clang-tidy`](.clang-tidy) is the configuration for static analysis. The nightly analysis runs clang-tidy with
  warnings as errors ([docs/static-analysis.md](docs/static-analysis.md)). Each disabled check has its reason adjacent
  to it. Do the same if you disable one.
- Use `NOLINT` only for a finding from a system macro or for a known-safe call. Write the reason adjacent to it.
- Keep the libraries free of Qt and of platform code. Qt is only in the three applications (`apps/app`, `apps/media_gen`,
  `apps/mock_target`) and in the interface code that they share (`libs/ui`).

## Commits and pull requests

- Write each commit message as a short summary line in the imperative ("Add ...", "Fix ..."). If the reason is not clear from the
  change, add some lines that give it.
- **Commit messages, pull request titles and pull request descriptions contain no attribution of any type.** They have
  no co-author trailers. They do not credit a person or a tool with the text or the change, and they do not name the
  tools that made it. They describe the change and nothing else. A CI check applies this rule to each commit of a pull
  request ([docs/ci.md](docs/ci.md)).
- There are two hooks: `commit-msg` for the rule above and `pre-push` for the branch name. To turn them on, run this
  command one time for each clone:

  ```sh
  git config core.hooksPath tools/hooks
  ```

  The `commit-msg` hook must have PowerShell 7. Without it, the hook tells you so and lets the commit through. CI continues to check the commit.

- Keep each pull request to one subject. Do not add an unrelated refactor to a bug fix.
- If a person who uses the program can see the change, add a changelog fragment in the same pull request. A fragment is a small file,
  `changelog.d/<name>.<category>.md`, that holds the text of the entry. The categories are `added`, `changed`, `deprecated`, `removed`,
  `fixed` and `security`. Do not edit [CHANGELOG.md](CHANGELOG.md). The release makes it from the fragments
  ([changelog.d/README.md](changelog.d/README.md)).
- If a user cannot see the change (a test, a refactor, CI, a documentation fix), give the pull request the label
  `no-changelog`. The `Changelog fragment` check must have a fragment or the label.
- If you change what a window shows or does, change [the user's guide](docs/user-guide/index.md) also. Then make the pictures again
  ([docs/screenshots.md](docs/screenshots.md)).
- The `docs.links` test fails on a link or a picture that is not there. The `docs.paths` test fails on a path in a code
  span (`src/...`, `tools/...`) that is not in the repository.
- The pages in `docs/` are also the source of the website. The `Docs build (strict)` check fails on a link to a page or
  a heading that is not there. Before you push, build the site with `mkdocs build --strict` or
  `cmake --build <dir> --target docs` ([docs/ci.md](docs/ci.md#documentation-site)).
- Add a new page to `nav` in `mkdocs.yml`. If you move a page or stop its publication, add it to
  `tools/docs/site_layout.json`. Then its old address continues to go to a page.
- Do not commit a load, a media set or a capture from real equipment. Do not commit build output. The `.gitignore` keeps build output out.
- Do not commit the ARINC standards. The project cannot publish them. Keep your copies in `docs/specs/`, which git ignores
  ([docs/licensing.md](docs/licensing.md)).

## Opening a pull request

1. Push your topic branch. Open a pull request against `develop`.
2. Make sure that the checks pass. [docs/ci.md](docs/ci.md) tells you what runs.
   [docs/repository-settings.md](docs/repository-settings.md) tells you how the protected branches are set up.
3. Write what changed and why. Write what you ran to check it, and on which system.
4. Answer the review comments. An approving review is not necessary in the rulesets, because the project has one maintainer.
5. When the checks pass, add the pull request to the merge queue. The queue squash-merges it.

## Releases

The maintainer makes a release with a tag on `develop` ([docs/releasing.md](docs/releasing.md)). The release workflow builds, tests,
packages and signs it, and makes a draft. [docs/verifying-releases.md](docs/verifying-releases.md) describes the packages and how to check
them.

## Licence of contributions

The project is under GPL-3.0-or-later ([LICENSE](LICENSE) and [docs/licensing.md](docs/licensing.md)). The project does not accept contributions from external sources at this time. When that changes, this section will give the terms for a contribution.

If a part of this page is not clear or is not up to date, tell us in an issue.
