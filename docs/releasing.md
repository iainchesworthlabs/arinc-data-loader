# Releasing

*For the maintainer. How a downloader checks a release is [Verifying a release](verifying-releases.md).
What CI runs on each change is [CI](ci.md).*

A release is a version tag on `develop`. Pushing the tag runs `.github/workflows/release.yml`, which builds and tests
the Release configuration on Windows, Linux and macOS, packages it and writes the SBOM. The shared publish workflow of
`icl-common-infra` then writes the checksums, signs each file with the organisation's release key and attests the
files. It runs `tools/release/verify_release.sh` on the result and drafts a GitHub release. Nothing is published
until the maintainer reads the draft and presses the button.

## What a release contains

| File | Holds |
| --- | --- |
| `arinc-data-loader-<v>-windows-x86_64[-unsigned|-testsigned].zip` | A portable folder: `adl_app.exe`, `adl_media_gen.exe`, `adl_mock_target.exe`, `adl_mock.exe`, `adl_write_payloads.exe`, `adl_make_set.exe`, `adl_load.exe`, `adl_licence.exe`, the Qt DLLs, plugins and QML modules Qt's `windeployqt` places adjacent to them, `README.txt`, `LICENSE.txt`, `NOTICES.txt` |
| `arinc-data-loader-<v>-linux-x86_64.tar.gz` | `bin/` (the eight programs), `lib/` and `plugins/` and `qml/` (the Qt files), `share/applications/*.desktop`, `share/icons/hicolor/scalable/apps/*.svg`, `share/doc/arinc-data-loader/{LICENSE,NOTICES}.txt` |
| `arinc-data-loader-<v>-macos-arm64.dmg` | The three application bundles (with Qt frameworks and QML modules, signed ad hoc, each with `LICENSE.txt` and `NOTICES.txt` in `Contents/Resources`), `tools/adl_mock`, `tools/adl_write_payloads`, `tools/adl_make_set`, `tools/adl_load` and `tools/adl_licence`, an `Applications` link to drag them onto, `README.txt`, `LICENSE.txt`, `NOTICES.txt` |
| `arinc-data-loader-<v>-windows-x86_64-setup[-unsigned|-testsigned].exe`, `arinc-data-loader_<v>-1_amd64.deb`, `arinc-data-loader-<v>-1.x86_64.rpm` | The same programs as an installer ([below](#the-installers)) |
| `arinc-data-loader-dev-<v>-<system>-<arch>.zip` / `.tar.gz` | The development package: headers, static libraries and the `adl` CMake package (below), `LICENSE.txt`, `NOTICES.txt` |
| `arinc-data-loader-<v>.spdx.json`, `.cdx.json` | The software bill of materials (SPDX 2.3, CycloneDX 1.6) |
| `arinc-data-loader-<v>-<leg>-qt<module>-6.12.0.spdx.json`, `.cdx.json` | The Qt kit's own SBOM documents for the modules the packages hold. The SPDX document refers to them |
| `arinc-data-loader-release-key.pgp` | The public release key (the same as `docs/signing-key.asc`) |
| `SHA512SUMS`, and `<file>.asc` for each file | The checksums, and the detached PGP signatures |

The runtime archive and the development archive unpack into a directory named
`arinc-data-loader-<v>-<system>-<arch>`, so extracting the two in one place gives one
tree.

No package holds the owner's licence tool, a library it signs with or a key file. `tools/release/Test-Package.ps1` runs
`tools/release/check_package_contents.py` on each package it unpacks, and *Test the packages* fails the release if it
finds one ([the tool](licence-owner-tool.md#the-package-check)).

### The development package

It holds the libraries that a program can use without Qt and without an operating-system header of its own. It also
holds the platform interfaces that they run on:

| Target | What it is |
| --- | --- |
| `adl::arinc665` | ARINC 665 media sets, loads, batch files and check values |
| `adl::arinc615a` | The ARINC 615A codec and the data loader's state machines (no sockets, no threads) |
| `adl::arinc615a_runner` | The runner that drives those state machines on `adl::platform`'s sockets, and a file source and sink on a directory |
| `adl::media_tree` | A media set as a directory tree on disk |
| `adl::loader_core` | What the loader does without its window. It reads a media set on disk and checks it into a report. It has the index of the files, the folder of a download and the address of a target. It also makes and runs one operation against a target |
| `adl::platform` | The platform interfaces (files, memory, threads, clock, UDP sockets, queues) and this host's implementation of them |

```cmake
find_package(adl 1.0 REQUIRED)
target_link_libraries(my_tool PRIVATE adl::media_tree)
```

They are static libraries, so the package uses no other files at run time. **Not** shipped, on
purpose: `adl::samples` and `adl::arinc615a_mini` are test fixtures (the second, independent TFTP
implementation is there to check the engine against, and is not an interface), and the code behind
the applications (`apps/app`, `libs/ui`, ...) is written for those programs and for Qt. The API is
not stable at this time: the package's version file accepts the same minor version only (`SameMinorVersion`).

### The installers

They hold the runtime component, the same files as the runtime archive, and have the same shape as the installers of
Virtual Serial Studio. [Installing](user-guide/installing.md#installers) says what they do for a user.

| Installer | Made by | Tested by |
| --- | --- | --- |
| Windows, `.exe` | CPack's NSIS generator, with `packaging/windows/`. NSIS is the `nsis` pin of `.github/toolchain-versions.json` | `tools/release/Test-Installer.ps1`: install, refuse while a program runs, upgrade and uninstall on the runner |
| Linux, `.deb` and `.rpm` | CPack, with `packaging/linux/system-packages.cmake` | `tools/release/test_linux_packages.sh`: install, run and remove in containers of Ubuntu 24.04, Ubuntu 26.04, Debian 13 and Fedora |

- The Linux packages contain the Qt of the release, in `/opt/arinc-data-loader`. A correction of Qt comes to the user with
  a new release of this project, and not with the distribution.
- The list of system libraries that they need is written out. If Qt changes, the container test shows a library that is missing from
  the list.
- NSIS makes `Uninstall.exe` while it makes the installer, and adds helper DLLs of its own. The workflow signs a copy of the
  DLLs, and runs `cpack` two times: the first run writes out the uninstaller, and the second run packs the signed one
  (`packaging/windows/installer-signing.cmake`). `tools/release/Test-InstallerSignatures.ps1` then unpacks the installer and stops the
  release if a program or a library in it has no signature.
- macOS has the disk image and no installer.

### The icons

The drawings in `packaging/linux/icons` are the masters of the icons of the three windows. `tools/icons/make_icons.py`
makes the files for Windows, for macOS and for a window that runs, and they are committed. After a change to a drawing, run it and
commit what it writes. A command-line program has the icon of the window that does the same work.
`tools/release/Test-Package.ps1 -Icons` stops the release if a Windows program or a macOS bundle has no icon.

### What is not shipped, and why

- **No AppImage.** It must have a build tool fetched at packaging time that this repository has no pin for. The
  tar.gz contains `.desktop` files and icons for anyone who wants to wrap it.
- **No trusted Authenticode signature, no Developer ID signature, no notarisation.** Certificates that the project does not have are necessary for them. The PGP signature and the attestation are what is
  offered. [Windows signing](#windows-signing) says what `SIGN_WINDOWS` does meanwhile.
- **Only the architectures CI builds:** Windows x86-64, Linux x86-64, macOS arm64. The macOS programs
  run on macOS 14.4 or newer (`CMAKE_OSX_DEPLOYMENT_TARGET`, Qt 6.12's own minimum), and on Apple
  silicon only.
- Tracy profiling is not in a release: the client opens a network listener, and the presets do not set it.

## Versions and tags

A version is Semantic Versioning. The tag is `v` and the version: `v0.1.1`, `v0.2.0-rc.1`. The numbers
in front of the suffix are the project version in `CMakeLists.txt` (`project(... VERSION x.y.z)`), which
`vcpkg.json` repeats.

The programs report it, and the packages are named for the full version. A suffix makes a
**pre-release**. While the project is 0.x, also tick *Set as a pre-release* on the draft of a final
release (the shared workflow sets it for a suffix only).

The workflow stops, and says why, when:

| The check | Because |
| --- | --- |
| the tag is `vMAJOR.MINOR.PATCH[-suffix]` and the commit is on `develop` | the packages and the programs must say what the tag says |
| `CMakeLists.txt` and `vcpkg.json` contain the version before the suffix | they are changed together |
| `CHANGELOG.md` has a `## [x.y.z]` section (a pre-release can use the fragments that are in `changelog.d`). A pre-release looks for the section of its version without the suffix: `v1.0.0-alpha.1` must have `## [1.0.0]` | the release has notes |

## Cutting a release

1. **Version and changelog, in one pull request to `develop`.** Use a branch with the name `release/<major>.<minor>`
   (`release/0.1`). The changelog check lets only a `release/` branch change `CHANGELOG.md`. Set the version in
   `CMakeLists.txt` (`project(ArincDataLoader VERSION 0.1.1 ...)`) and in `vcpkg.json`. In prose, `SECURITY.md`'s
   table of supported versions and the `find_package(adl 1.0 ...)` example above name the minor version. Change them
   when it changes. Then assemble the fragments:

   ```sh
   python3 <icl-common-infra>/scripts/changelog_tool.py assemble --version 0.1.1 --date YYYY-MM-DD
   ```

   It writes the dated section of `CHANGELOG.md` and deletes the fragments. Make sure that the section is below
   `## [Unreleased]`. Add the version's comparison link at the end of the file.

   If the release must have an introduction, write it below the heading. Then edit the text if necessary. A
   pre-release can skip this step: `changelog_tool.py notes --version 0.1.1 --allow-pending` prints the notes for it.
2. **Rehearse.** `gh workflow run release.yml --ref <branch>` builds, tests, packages and writes the
   SBOM on the three systems and publishes nothing (a pull request that touches the packaging does the
   same). Its packages are kept for 30 days on the run. Try them on a clean machine.
3. **Tag** the merge commit, for a trial first (`v0.1.1-rc.1`), then the release:

   ```sh
   git tag -a v0.1.1 -m "ARINC Data Loader 0.1.1"
   git push origin v0.1.1
   ```

4. **Monitor the run.** After the build, *Sign and publish* starts without waiting for an approval (the `release`
   environment has no required reviewer). The job signs the files and checks the signatures against
   `docs/signing-key.asc`. It runs `tools/release/verify_release.sh` on the signed files. Then it drafts the release
   with the notes from `CHANGELOG.md`. For a final release, it then moves `main` to the tag. This publishes the pages
   that forward the old documentation addresses ([Documentation site](ci.md#documentation-site)). It also moves the
   branch `site` to the tag, which publishes the documentation site ([below](#publish-the-documentation)). The site is
   the documentation of the release. Build it (`mkdocs serve`), and read the pages that changed before you push the
   tag.
5. **Publish the draft** on the Releases page after reading it.
6. **Check what was published.** When you publish, `release-acceptance.yml` starts. It downloads the release on the
   three systems and runs its programs as a user does ([The release acceptance](ci.md#the-release-acceptance)). A red
   run means a new patch version or release candidate, not a change to the published one.

A hotfix is the same, with its own fragment, tagged from `develop`.

To stop a release after you pushed the tag and before you published it, delete the draft. Delete the tag locally and
on GitHub, correct the fault, and tag again. When a release is published, it is not changed: a new patch version is.

### Publish the documentation

The documentation site, at {{ site_url }}, is published from the branch `site`. A final release moves `site` to the tag
(the job `Publish the documentation` of `release.yml`, after `main` moves), so the site follows each release, and a
pre-release does not change it. A change to the pages can also go up on its own, between releases. No action is necessary for
that:

- A change to a site file that goes to `develop` starts `publish-site.yml`. The job `plan` lists the files that a
  publish changes in its summary. The job `release` follows at the same time, in the environment `site-release`. There is no
  approval step.
- The workflow adds one commit to `site` that holds the site files only. The push starts `docs.yml`, which builds
  and deploys it. The application code, the build files, the workflows and `CHANGELOG.md` on `site` stay at the last release.
- To publish the site files of the last commit of `develop`, run `gh workflow run publish-site.yml --ref develop`. You can also use
  the Actions page (*Publish site*, *Run workflow*, branch `develop`).
- A final release continues to move `site` to the tag. When `site` has commits from between releases, the release job
  adds a merge commit that has the tree of the tag. A pre-release does not change `site`.

No application CI runs for a publish, and a pull request that changes only site files ran no build on its way to `develop`
([CI](ci.md#the-planner-and-documentation-only-changes)). Read the pages that changed (`mkdocs serve`, or the preview on
the pull request) before the pull request is merged: when it is on `develop` it is published. [Publishing the site
between releases](ci.md#publishing-the-site-between-releases) has the details and what to do when a publish is
incorrect.

## Setup

The repository settings, the `release` environment, the labels and the secrets come from
`icl-common-infra/admin/apply.sh` ([Repository settings](repository-settings.md)). Two more things
belong to this repository:

| What | Where | Setting |
| --- | --- | --- |
| Pages | Settings, Pages | Source: *GitHub Actions* |
| Variable `PUBLISH_DOCS` | Settings, Secrets and variables, Actions, Variables | `true`. Until it is set, `docs.yml` builds the site on `main` but does not publish the pages that forward the old addresses |
| Secrets `DOCS_ROLE_ARN`, `DOCS_PREVIEW_ROLE_ARN`, `DOCS_BUCKET`, `DOCS_DISTRIBUTION_ID` | Settings, Secrets and variables, Actions, Secrets | The values the company site's deploy gives for this repository ([CI](ci.md#publishing)). Until they are set, `docs.yml` skips the deploy and the previews with a warning |

The secrets are the organisation's `REPO_GPG_PRIVATE_KEY` and `REPO_GPG_PASSPHRASE` (the signing key) and
`RELEASE_BOT_APP_ID` and `RELEASE_BOT_PRIVATE_KEY` (the bot that moves `main` and `site`). The shared publish job reads
them, in the `release` environment. `publish-site.yml` reads the bot's two, in the environment `site-release`, to add a
commit to `site`, and only on `develop`. The two environments have no required reviewer ([Repository
settings](repository-settings.md#environments-and-secrets)).

### The signing key

The key is the organisation's. Its fingerprint is `FD13 CB8C AC83 1664 8CD9 74D0 8149 254C 4189 4DBE`. The public
key is [`signing-key.asc`](signing-key.asc), also attached to each release, and the organisation's `SECURITY.md`
and [this repository's](../SECURITY.md) publish the fingerprint. Rotation and revocation are the organisation's
to run.

When the key changes, replace `docs/signing-key.asc` and the fingerprint in `SECURITY.md`, [Verifying a
release](verifying-releases.md) and here. Releases a maximum of 0.1.0 were signed with an earlier,
repository-specific key, `C6B4 AD93 067E B501 F450 5BCF 3FF3 6825 5329 8A53`. They contain `SHA256SUMS`,
not `SHA512SUMS`.

### Windows signing

The repository variable `SIGN_WINDOWS` is `false` (the default), `test` or `production`. The Release
workflow signs the programs and the DLLs of NSIS before CPack packs them, then the uninstaller, and then the installer:

- `false`: nothing is signed. The Windows runtime package is named `...-windows-x86_64-unsigned.zip`, and the installer `...-unsigned.exe`. A run that Dependabot started always
  uses this, because Dependabot has no access to the signing secrets.
- `test`: signed with the organisation's test certificate (`WIN_TESTSIGN_PFX_BASE64` and
  `WIN_TESTSIGN_PFX_PASSWORD`). The package is `...-testsigned.zip`, and the installer `...-setup-testsigned.exe`. Windows trusts it only on a machine
  that has installed the test CA ([the test-signing page of `icl-common-infra`](https://github.com/iainchesworthlabs/icl-common-infra/blob/develop/docs/test-signing.md)).
  This project keeps `test` for final releases too, until there is a production certificate.
- `production`: not set up. The run fails until a signing service is selected.

## What the workflow trusts, and what it does not

- **Actions** are pinned to full commit SHAs that are a minimum of one week old, with the version in a comment, and
  Dependabot moves them. No job uses `pull_request_target`.
- **Qt** comes from `download.qt.io`, each archive checked against a SHA-256 pinned in this repository
  before it is unpacked. The Python package that unpacks it is hash-locked ([CI](ci.md)). The kit is
  Qt's own build: this project does not build Qt again.
- **The SBOM** lists what the build reported, and not a guess. It has the first-party programs and libraries, and Qt
  (by reference to the kit's own SPDX documents). It has the typefaces and the runtime files that Qt's deployment tool
  put in a package. It has the vcpkg packages of the tests (Catch2, which is in no package). It also has the compiler,
  CMake and Ninja of each leg. The two documents are checked against their schemas with hash-locked validators, and
  the SPDX document is checked to list each typeface in `libs/ui/fonts` (`tools/release/check_sbom_fonts.py`). The
  list of libraries in `tools/release/make_sbom.py` is checked against the libraries the development package installs
  by a test, `release.sbom_libraries` (`tools/release/check_sbom_libraries.py`).
- **The attestations and the signature are independent.** A compromised runner can make a package
  and an attestation of it that looks correct. A compromised key could sign anything. Together they say the
  maintainer's key signed what the maintainer's workflow built.
- **Not reproducible.** Two builds of the same commit are different in bytes (timestamps, the
  toolchain images). The attestation says where a file came from, not that it can be rebuilt
  identically.

## When something fails

| It says | Look at |
| --- | --- |
| *releases x, but ... is y* | `CMakeLists.txt` or `vcpkg.json` has a different version. Change it in a pull request, or tag the version the project declares |
| *has no release notes* | Assemble the changelog in a pull request (step 1) and tag the merge commit |
| A `Release` leg is red where the Debug legs are green | An optimised-build-only problem (a warning like `-Wnull-dereference`, a test that uses the debug runtime). Fix it on `develop` |
| *Test the packages* fails | The program that did not stay up, and its messages. Usually a Qt file the deploy step did not copy |
| *Install NSIS* fails | The version of the `nsis` pin is not on Chocolatey any more. Change the pin |
| *CPack's NSIS template of CMake ... does not hold this text* | CMake changed the template that `packaging/windows/nsis-template.cmake` edits. Update the text in that file |
| *do not cover the archives* / *SHA-256 ... is not the pinned* | `install_qt.py`: Qt re-published an archive, or the version changed. Re-lock deliberately ([CI](ci.md)) |
| *missing organisation secrets* | The organisation secrets are not available to this repository |
| *verification failed* on an attestation | It is possible that you cannot read a new attestation immediately (the shared job retries four times) |
