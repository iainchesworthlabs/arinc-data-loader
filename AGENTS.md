# Instructions for coding agents

This file applies to all automated contributors. Read it, and [CONTRIBUTING.md](CONTRIBUTING.md), before
changing the repository.

## Working rules

- Work on a branch named `<prefix>/<slug>` with the prefix `feature`, `bugfix`, `docs`, `chore` or `agent`, and a
  lower-case slug with hyphens. Do not commit to `develop` or `main` directly.
- Commit with `git commit -s`. Write the subject in the imperative, 72 characters or fewer, and the body as a plain
  description of what changed and why.
- Open pull requests against `develop`, as drafts until the work is complete. Fill in the pull request template.
  Squash merge is the only method.
- Run `python3 tools/ci/precheck.py` before pushing. It runs the checks of the Policy job on committed work.
- Build and test with the presets in `CMakePresets.json` ([docs/building.md](docs/building.md)). A change to code runs
  `linux-debug` and `linux-asan-ubsan` locally before the pull request. A change that touches threads, the standard
  library or platform code also must have a run on macOS and Windows before you queue it:
  `gh workflow run ci.yml --ref <branch> -f legs=macos,windows`.
- Do not make or edit secrets, tags, releases, repository settings or rulesets. The owner does those.
- Do not edit `cmake/icl/`. Change `icl-common-infra` and run `tools/ci/repin.py`.
- Do not change a public interface (the `adl` CMake package and its targets, the command-line options, the file
  formats, what the programs write) as part of a different change. Say so and ask.

## Code rules

- C++23. The code has no preprocessor conditionals and no definitions. Do not add one. CMake selects the operating system.
  The code for it is in `libs/platform/<name>/`, behind the interfaces in `libs/platform/interfaces/`
  ([docs/platform-isolation.md](docs/platform-isolation.md)). `tools/preprocessor-baseline.json` holds the count at zero.
- Names are this repository's own, not the template's. Use `snake_case` for namespaces, functions, methods, variables,
  constants and enumerators. Use `PascalCase` for types. Private members have a trailing underscore (`name_`).
  `.clang-tidy` states this and the nightly run checks it
  ([docs/architecture.md](docs/architecture.md#names-in-the-code)). The properties, signals, slots and invokable functions that QML
  sees are `camelCase`. Use Allman braces. Run `clang-format` on changed files (`.clang-format` is the template's).
- Return `std::expected` for recoverable errors in library code. Do not throw across a library boundary.
- Each new behaviour has a test with a label (`unit`, `integration`, `system`, `ui`). Each function that parses
  bytes from external sources has a fuzz harness ([docs/fuzzing.md](docs/fuzzing.md)).
- A warning is an error. Correct the cause. Do not silence it.

## If you change X, update Y

| You change | Also update |
|---|---|
| A user-visible behaviour | A fragment in `changelog.d/` ([changelog.d/README.md](changelog.d/README.md)) |
| A public header in `libs/*/include` | The tests, and [docs/architecture.md](docs/architecture.md) when the layout changes |
| What a parser accepts | Its fuzz seeds if they no longer decode (`python3 tools/fuzz/make_seeds.py`) |
| A window's text | The catalogues in each `translations/` directory (`update_translations`), and the screenshots if the picture changes |
| A dependency in `vcpkg.json` | Nothing else. Dependabot and the baseline check cover the fork |
| A CMake option or preset | [docs/building.md](docs/building.md) |
| Test labels | [docs/testing.md](docs/testing.md) |
| A workflow in `.github/workflows` | [docs/ci.md](docs/ci.md). Pin each `uses:` to a full SHA with a version comment |
| Which paths make a build necessary | `.github/ci/plan.json` |
| A benchmark | `perf-budget.json` through `tools/ci/perf_compare.py --update` ([docs/performance.md](docs/performance.md)) |
| A platform | `libs/platform/<name>/platform.cmake` and [docs/platform-abstraction.md](docs/platform-abstraction.md) |
| A message the code shows (a `tr()` in C++) or an exit code | The guide: [docs/user-guide/messages.md](docs/user-guide/messages.md) or the page that describes it, and [docs/user-guide/command-line.md](docs/user-guide/command-line.md). `python3 tools/ci/check_messages.py` fails until it is there |
| A page that says something about assurance, certification or support (`docs/assurance.md`, `docs/editions.md`, `docs/support.md`) | The page must not say that the tool is certified, qualified, compliant, approved or guaranteed. A use that is a denial goes in `tools/docs/claims_exceptions.json` for the owner to approve. Run `python3 tools/ci/check_claims.py` |
| A row of the "Section by section" table of a coverage page | Its Tests column: a test file and, in brackets, test case names that are there (`python3 tools/ci/check_traceability.py`) |
| A page's address, or if a page is published (`mkdocs.yml`, `exclude_docs`, a file name in `docs/`) | `tools/docs/site_layout.json`: the old address must keep leading somewhere ([docs/ci.md](docs/ci.md#the-site-layout)) |
| A front page of the site (a page with `template: marketing.html`) | Nothing else. The page has no script, no inline style and no `mailto:`, and it uses relative links ([docs/ci.md](docs/ci.md#the-rules-for-the-pages)). Say only what the code, a test or a golden file shows |
| A colour of the site | `docs/theme.css` only, then `python3 tools/ci/check_site_kit.py` |
| The company kit copy in `tools/docs/site-kit/` | Do not edit it. Copy the newer kit on top of it and name its version in the pull request |
| The site's address | Do not: it is fixed at `https://iainchesworthlabs.com/adl/`. Ask |
| A new source file | The SPDX line, copied from an existing file |
