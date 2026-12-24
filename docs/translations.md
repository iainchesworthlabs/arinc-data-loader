# Translations and right-to-left layout

This page tells you how the translation of the three programs works. It covers the change of
language, the mirrored window for the right-to-left scripts, and the steps when you add or change
text. The user's view is in [Languages and colour](user-guide/languages-and-colour.md).

## What is there

The loader, the generator and the mock target all have a language picker (the loader's is in Preferences, the other
two's in the header, adjacent to About) and offer the same eight languages: English (the source), French, Spanish,
German, Yiddish, Hebrew, Simplified Chinese and Japanese. Each program keeps its own selection (QSettings,
`language/code`) and applies it to the open window immediately. On a first start, the program uses the language of
the system if it is one of these.

Chinese is `zh_CN`, the name of its catalogue and of the saved selection. Release 0.1.0 saved `zh`, which continues
to select it. The catalogue is Simplified Chinese, so a system set to Traditional Chinese starts in English.

**The seven translations are machine-drafted first versions.** They were written for this project without a
translator. No speaker of French, Spanish, German, Yiddish, Hebrew, Chinese or Japanese read them. Yiddish and Hebrew
have no agreed avionics vocabulary, so a review of these two is the most important. Each message has a translation (a test
holds it to that), which is a smaller claim than that each translation is right. The terms to look at first are in
[the notes for a reviewer](#for-a-reviewer).

## How it is built

| Catalogue | Source of the strings | File |
| --- | --- | --- |
| Shared interface | `libs/ui/qml` (dialogs, log view, check tile, language picker, licences, the Licence and Support dialogs) and `libs/ui/licence_model.cpp` (the words of the licence, in the context `adl::ui::LicenceModel`: translated when read, so `retranslate()` on the model makes the windows read them again) | `libs/ui/translations/adl_ui_<code>.ts` |
| Loader | `apps/app/qml`, `apps/app/core` | `apps/app/translations/adl_app_<code>.ts` |
| Generator | `apps/media_gen/qml`, `apps/media_gen/core` | `apps/media_gen/translations/adl_media_gen_<code>.ts` |
| Mock target | `apps/mock_target/qml`, `apps/mock_target/core` (its model). The activity lines of the 615A engine are not translated | `apps/mock_target/translations/adl_mock_target_<code>.ts` |

Each family has one file for each language (`de es fr he ja yi zh_CN`) and an English file, `_en.ts`,
which holds only the plural forms (see below). `cmake/AdlUi.cmake` (`adl_add_app_translations`,
`adl_generate_ui_translations`) runs lupdate with `-no-obsolete`, compiles the files with lrelease and
embeds the `.qm` in `:/i18n`. The shared interface's are embedded in each program by
`adl_add_ui_support`. `adl::ui::LanguageManager` (`libs/ui/language_manager.cpp`, shared by the three
programs) installs Qt's own catalogue, the shared one and the program's for the language, sets the
application's layout direction and typeface, and calls `QQmlEngine::retranslate()`.

### Counts

A count is a plural message: `qsTr("%n load(s)", "", n)` in QML,
`Message::translated(&Class::tr, QT_TR_N_NOOP("%n load(s)"), {}, n)` in C++ (see below). Each
language has the forms that Qt's rules give it. French, Spanish, German, Hebrew and Yiddish have
two.

Chinese and Japanese have one. English has no catalogue for ordinary strings but must have one
for these, because the source holds only the "(s)" form: `_en.ts` is lupdate's output through
`lconvert -pluralonly`, installed like the others.

A sentence can have only one `%n`. "Checked media set %1: 2 loads, 3 files" is thus a sentence with
two arguments, each of which is a plural phrase of its own.

### Text the engine says

The engine and the models make their text on the engine's thread, and the window shows it for some time. A `QString`
made with `tr()` at that moment stays in the language of that moment. `adl::ui::Message`
(`libs/ui/include/adl/ui/message.hpp`) keeps the untranslated source, the count and the arguments, and translates them
at each read. These are Messages: the log lines, the end of a job (`outcome`, `detail`, `hint`) and the failure on
show. The detail of the check, the status of the loads and the result of the generator are also Messages.

`retranslate()` on the models makes the window read them again. Each `main()` connects it to
`LanguageManager::currentLanguageChanged`. `adl::app::Wording` gives words to the 615A library's enumerations
(outcomes, statuses, transfer outcomes, notices). The library keeps naming them in English for logs and tests.

These are **not** translated, and stay English in each language:

- the findings of the ARINC 665 library (`clause: message`), and the names of its errors and of the media tree's
  errors
- the error codes of the platform in parentheses
- what the target itself sends (names, descriptions, its status words in a description)
- the names of the standard's check-value algorithms
- the log lines of the mock target's 615A engine
- the failure text of the `HostFactory` (made when the job starts)
- the two native dialogs of Qt (the file and folder pickers follow the language of the system)

### Adding or changing a string

1. Write it with `qsTr()` (QML) or, in C++, with `tr()` of a class with `Q_OBJECT` or
   `Q_DECLARE_TR_FUNCTIONS`. Text that outlives the moment is a `Message`. A count is a `%n`
   message with "(s)" for the plural, with the count given. Do not build a plural with
   `n == 1 ? a : b`. Then there are two plain messages, and the two do not follow the plural forms of
   the language. The headline of the Upload view is one such message,
   `qsTr("Upload %n load(s) to %1", "", n)`.
2. `cmake --build <dir> --target update_translations` extracts each catalogue. A new or reworded
   string arrives `unfinished`.
3. Give it its translation in the seven languages (and its two forms in `_en.ts` if it is plural),
   and remove `unfinished`. `tests/unit/translations_test.cpp` fails until each message is
   completed and well-formed. The `translations.current.*` tests fail when a catalogue no longer
   agrees with the sources (lupdate is run on a copy and compared, ignoring `<location>` lines).
4. Commit the `.ts` files.

To add a language:

- Add a `.ts` file in each of the four directories with lupdate. Make sure that its `language="..."` attribute is the
  bare code, because lupdate gets it from the file name (`adl_ui_fr.ts` gave `ui_fr`).
- Add the code to `ADL_TRANSLATED_LANGUAGES` (`cmake/AdlUi.cmake`).
- Add its line, with its typeface, to the table in `libs/ui/language_manager.cpp`.
- Add it to the list in `tests/unit/translations_test.cpp` and to the code lists in `apps/app/tests/qml_test.cpp`.

`qml_test.cpp` names the codes in two places. The first checks the layout direction that Qt gives each code. It has a list
of the left-to-right codes, and a separate check for Hebrew and Yiddish. The second is the loop for the seven
languages. It installs each catalogue in the open window and checks the text, the layout direction and the typeface.
The generator's and the mock target's window tests loop on Hebrew and Yiddish only, so no change is necessary there for a new left-to-right language.

## Right to left

Hebrew and Yiddish read right to left. `QGuiApplication::setLayoutDirection` alone mirrors nothing in
Qt Quick, so each window root sets

```qml
LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
LayoutMirroring.childrenInherit: true
```

and all below it, which includes dialogs and popups (they hang from the window's overlay), follows.
The rail moves to the right edge. The items of a row, the columns of a layout, the actions of the
header and the segments of a segmented control change sides. `Row`/`RowLayout`, `anchors.left/right`
and their margins mirror. `Layout.leftMargin` is the margin on the start edge, and the layouts
mirror it with the item. For example, a 26 px indent below a check box is on the right in Hebrew,
with no code of ours.

What does not mirror by itself is a position written as an `x`, a `leftPadding`/`rightPadding` or
an indicator placed from `control.width`. Those are written from the start or end edge:
`TaskProgress` fills its bar from the start. Its width follows `position`, not `visualPosition`,
which a mirrored bar turns round.

The others are the note of `AppCheckBox`, and the chevron and padding of `AppComboBox`. They are
also the steppers and padding of `AppSpinBox`, and the unit and padding of `AppTextField`.
`SegmentedControl` interchanges Left and Right with `mirrored`, so the arrow that goes to the
neighbour on the right continues to do so. When you add a control, place things with anchors or layouts,
or test `control.mirrored` (or `LayoutMirroring.enabled` on a plain item) for the one `x` you
cannot prevent.

`tests/ui/qml/tst_right_to_left.qml` changes the language through the real manager and checks the
real `Main.qml`. The rail is on the right, and the actions of the header and the segments change
sides. The box of a check box is on the right of its label, and the detail line has its indent on
the right. The steppers of a spin box are on the left.

A progress bar fills from the right (10 % is 10 %, not 90 %). The window comes back when you select
English. The generator's and the mock target's window tests check that their header (the picker in
it) mirrors. `app.qml` checks that Qt's own locale data calls Hebrew and Yiddish right to left.

![The loader in Hebrew](images/app-workbench-hebrew.png)

![The generator in Hebrew](images/gen-hebrew.png)

![The mock target in Hebrew](images/mock-hebrew.png)

(These pictures are of the real programs. The capture script `tools/docs/capture_screenshots.ps1`
took them with the language set to Hebrew ([the screenshots](screenshots.md)). The offscreen window
tests (`adl_app_qml_test`, `adl_gen_qml_test` and `adl_mock_qml_test`) can save a right-to-left
picture of their own if you give them a picture path. This page does not show those pictures.)

## Typefaces

Archivo has no Hebrew letters and no Chinese or Japanese characters.

- **Hebrew and Yiddish** are set in **Noto Sans Hebrew** (SIL OFL 1.1), bundled: four static
  instances (Regular, Medium, SemiBold, ExtraBold, in `libs/ui/fonts`) cut from the Noto Project's
  variable font, registered by `register_fonts()`. `LanguageManager` makes it the application's
  typeface for those two languages and `Theme.headingFamily` follows the layout direction. Its
  licence and copyright are in `libs/ui/fonts/NotoSansHebrew-OFL.txt`, and in About > Licences
  (`notices/fragments/fonts.txt`).
- **Chinese and Japanese** are drawn in the system's own CJK fonts (Archivo stays for the Latin
  letters). No CJK face is bundled: one is some megabytes for each script and the desktops the
  programs run on ship them. A system without a CJK font (a minimal Linux install or container)
  shows empty boxes for those two languages. Install a font such as Noto Sans CJK. On a real Windows
  desktop, the fallback fonts of the system draw the two. A line can mix glyph weights where the
  fallback changes font. The pictures below are in the light scheme, and there is no dark picture of
  the two. **The offscreen window tests cannot draw them**: Qt's offscreen platform has no fallback
  fonts on Windows, so a picture made there shows boxes for Chinese and Japanese. The tests check
  the text, not the glyphs. The pictures below come from the real Windows platform.

![The loader in Japanese](images/app-workbench-japanese.png)

![The loader in Chinese](images/app-workbench-chinese.png)

## For a reviewer

The terms selected for each language are listed in [the translation
glossaries](translation-glossaries.md), by language. The domain words (load, media set, target,
upload, download, abort, check value) are what a speaker will recognise or not, so read them first.

The words of the Pro tools (the list, the three buttons, the run dialog and the sentences that say how a tool's call
ended, `ProTools*.qml` and `apps/app/core/src/companion_model.cpp`) are machine drafts like the others, and none was
reviewed. Read the sentences that name an exit code or the licence first: they are the ones that tell a person what to do. A tool's
own sentence stays English, quoted, and is not in a catalogue.

Read these next: the small status chips (SET, FOUND, SELECTED, ...), the fault-injection labels of
the mock target and the sentences with more than one count. The chips are single words, and their
grammatical gender agrees with what they label. A review is a pull request that edits the `.ts`
file of its language. If a term changes, edit each message that uses it. The tests above keep the
placeholders, the plural forms and the identifiers correct.
