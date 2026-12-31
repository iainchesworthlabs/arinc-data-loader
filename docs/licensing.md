# Licensing

This page is an engineering inventory. It lists the licence that applies to the project, what the project uses,
and what is not decided. It is not legal advice, and it does not change the licence. It covers this
repository only. The paid tools of Pro and Enterprise are not in this repository, and they have their own terms.

## Summary

1. **The project is GPL-3.0-or-later** (`LICENSE`, `vcpkg.json`). Source files (C++, QML, CMake, Python, shell
   and PowerShell) contain a one-line SPDX comment that names GPL-3.0-or-later. `REUSE.toml` gives all other
   files the same licence and the copyright holder, and it gives the fonts their own licence. `reuse lint`
   checks this. The licence texts are in `LICENSES/`. The project also offers two parts, the licence library
   and the owner's licence tool, under the BSD 2-Clause licence (item 7).
2. **The third-party code in use is a build tool (vcpkg) and a test framework
   (Catch2, BSL-1.0).** The project does not link the two of them into something that it distributes. At build
   time, the two RTOS test programs (`tests/platform/zephyr`, `tests/platform/freertos`) and the two
   target examples (`examples/`) fetch these components. They link them into those programs only,
   and the project distributes none of them. The components are Zephyr (Apache-2.0) and its
   littlefs module (BSD-3-Clause), FreeRTOS-Kernel (MIT), lwIP (BSD-3-Clause) and littlefs (BSD-3-Clause).
   The project does not copy it into this repository.
   The ESP32 example (`examples/esp-idf`) builds with ESP-IDF (Apache-2.0, with parts under other licences) in the same way.

   If a product links the platform layer to one of them, the product distributes that component. The component's own
   licence applies to it, adjacent to this project's GPL-3.0-or-later. The product also contains the notice of the
   component.

   The project copies one library into this repository: Monocypher 4.0.2 (`third_party/monocypher`), unmodified. It
   is under the BSD 2-Clause licence or CC0 1.0, at your selection (`REUSE.toml` and `LICENSES/` name the two). It
   does the Ed25519 signature check of a licence file in `libs/licence`. The three applications link `libs/licence`,
   and so do the commands `adl_load`, `adl_mock`, `adl_make_set` and `adl_licence`. Because of this, Monocypher is
   in the notices that the applications show (`notices/fragments/monocypher.txt`). The vendored directory is not in
   the rule that holds the preprocessor count at zero (`tools/preprocessor-exclude.txt`), because the code is C and
   uses the preprocessor.

   The applications ship Qt (item 3) and the Archivo and Noto Sans Hebrew typefaces (item 6) from others. On
   Windows, they also ship the runtime files that Qt's deployment tool places adjacent to Qt. The notices
   that the applications show list all of it, with the text of its terms (below).
3. **The three applications link Qt 6.12**, dynamically, under the GNU
   Lesser General Public License, version 3. The offer of the source, the right to
   replace the libraries and the LGPL text are in the notices. The deployment places one
   module, `Qt6Quick3DUtils` (loaded by the QML profiler plugin). Qt offers this module
   under the GPL 3 rather than the LGPL. The project's own GPL-3.0-or-later
   satisfies that.
4. **Tracy is opt-in** (`ADL_ENABLE_TRACY`) and is not part of a release build.
5. **The ARINC standards are not this project's to license, and are not in the
   repository.** See below.
6. **The applications bundle Archivo and Noto Sans Hebrew**, the two under the
   SIL Open Font License 1.1.
   - Archivo: `libs/ui/fonts/Archivo-Regular.ttf`, `-Medium.ttf`, `-SemiBold.ttf`
     and `-ExtraBold.ttf`, with the licence text in `libs/ui/fonts/OFL.txt`. The
     faces are resources of each application. The project does not change them.
   - Noto Sans Hebrew, for the Hebrew and Yiddish windows (Archivo has no Hebrew letters):
     `libs/ui/fonts/NotoSansHebrew-Regular.ttf`, `-Medium.ttf`, `-SemiBold.ttf` and
     `-ExtraBold.ttf`, with the licence text in `libs/ui/fonts/NotoSansHebrew-OFL.txt`. They are
     static instances made from the variable font that the Noto Project publishes. The project
     does not change the letters in a different way. They are resources of each application too.

   The About dialogs name Archivo and its licence. The Licences dialog contains
   the two OFL texts.

7. **The project offers the licence library and the owner's licence tool under two licences.** Their own files
   contain `GPL-3.0-or-later OR BSD-2-Clause`, and you can use them under one of the two. The files are:
   - The headers, the sources and the build files of `libs/licence`. The sources are the signed-file
     reader, the strict JSON reader, the Ed25519 wrapper, the licence states and the words.
   - Its tests in `tests/licence`.
   - The golden data its tests compare against. These are `tests/golden/golden_licence.hpp` and the
     script that writes it, `tests/golden/make_golden_licence.py`. The same goes for the manifest of a companion
     (`libs/licence/include/adl/licence/companion.hpp`): its tests in `tests/companion/companion_test.cpp`, and its golden
     data, `tests/golden/golden_companion.hpp` and `tests/golden/make_golden_companion.py`.
   - The fuzz harness in `libs/licence/fuzz` and its seeds.
   - [The owner's licence tool](licence-owner-tool.md) in `tools/licence`, with its fuzz harness and seeds.

   The texts are `LICENSES/GPL-3.0-or-later.txt` and `LICENSES/BSD-2-Clause.txt`. The reason for two
   licences is this. Software that is not in this repository, which is not under the GPL, uses the
   same files at a pinned commit. Three things in that part are not under the pair:
   - Monocypher (`third_party/monocypher`, item 2) keeps its own terms, BSD-2-Clause or CC0-1.0.
   - The Project Wycheproof vectors (`tests/licence/data/wycheproof`) are Apache-2.0, unchanged,
     from Google and the Wycheproof contributors.
   - Nothing changes that is not in the paths above. `libs/platform`, the other libraries, the programs and the remaining
     part of the tests stay GPL-3.0-or-later. That includes `libs/licence_platform`. It fills in the store's file
     interface with `adl::platform::FileSystem` and selects the product's folders. It uses the platform layer, so
     it is GPL-3.0-or-later only. Its tests are in `tests/licence_platform`. The same is true of
     `libs/licence_cli` and `apps/licence`, the commands and the program of `adl_licence`, with their tests in
     `tests/licence_cli`. They use the platform layer and the folders of this product. So is `libs/companion`,
     which checks the folder of a companion through `adl::platform::FileSystem`, with its tests in
     `tests/companion/folder_test.cpp`.

   The library includes nothing from this repository. It uses the C++ standard library and Monocypher.
   (`tests/licence` also uses Catch2, which is BSL-1.0.) Its CMake files use this repository's
   warning, sanitizer and coverage targets and `adl_add_fuzz_target`. A user of the code under the
   BSD terms writes their own build for it. `tools/fuzz/make_seeds.py` makes the seeds from the golden
   data. It is GPL-3.0-or-later like the other tools.

## The notices the applications carry

About > Licences (all three applications) shows `NOTICES.txt`. The build places the same
file, with `LICENSE.txt`, adjacent to the executables.

`cmake/Notices.cmake` assembles it at configure time from
`notices/fragments` and `notices/licences`. Because of this, the versions are the ones that the build used.
A missing fragment or licence file stops the configure. See
[notices/README.md](../notices/README.md) for how to add a component. The test `system.notices` checks
the generated file.

Each package contains `LICENSE.txt` and `NOTICES.txt`
([Releasing](releasing.md#what-a-release-contains)). The Qt part of `NOTICES.txt` says that a person can
replace the Qt libraries with a changed Qt 6. The changed Qt 6 must be binary-compatible with the version
that the package ships.

## The standards

`docs/specs/665-3.pdf` and `docs/specs/615A-3.pdf` are ARINC Report 665-3 and
ARINC Report 615A-3. Aeronautical Radio, Inc. publishes them. They are third-party
documents under the terms of their publisher. The project's licence does **not** cover them.

Do not think that you can distribute them again with the terms with which you got them. Check this first.
Most such standards do not let you do it.

A developer keeps them in `docs/specs/`. This lets the code and the comments cite them. Because `.gitignore`
contains `docs/specs/*.pdf`, they do not enter the repository or its history. Git contains only
`docs/specs/README.md`, which names them.

To work on the code, put your own copies there. Do not force them in
with `git add -f`. Also follow these rules:

- Do not copy their text into the source, tests or documentation. The exception is a section number and a value
  that is necessary to check an implementation. The CRC check values in the tests are of that type.
- Cite them by section, as the code does.

## Contributions

The project accepts contributions under its licence, GPL-3.0-or-later (see
[CONTRIBUTING.md](../CONTRIBUTING.md)).
