---
template: marketing.html
title: Accessibility
title_tag: "Accessibility: ARINC Data Loader"
description: What the ARINC Data Loader programs and this website do for accessibility, and what has not been checked.
layout: prose
---
# Accessibility

This page says what the programs do for accessibility. It also says what the project did not check. It is not a statement of conformance with any standard. The project did not try a screen reader with the programs. Nobody made any check below on a platform other than the one named.

## What the programs do

**Keyboard.** The project did a keyboard pass on the data loader, with automated tests. A focused text field, number field, FIND answer or tab shows a ring 2 pixels wide. A dialog puts the focus in the dialog when it opens. It gives the focus back when it closes. Escape closes a dialog.

The FIND answers and the tabs are each one tab stop. They move with the arrow keys. The activity log scrolls with the keyboard. It copies with the system's Copy key. Ctrl+F runs FIND.

The media set generator and the mock target use the same controls. The project did not do a keyboard pass on them, and they have no automated keyboard test. The [keyboard page](user-guide/keyboard.md) lists the keys.

**Names for assistive technology.** Buttons, fields, drop-downs and number fields have names in the code. The name of each button is its text. For the loader, tests check the names of 9 buttons and of the identifier fields. They also check that a field set from external sources reaches the program.

The generator and the mock target have no test of names. In some places, their name is longer than the text on the screen. For example, the name of the About button is "About the generator".

Some lists have a name for the list and no name for each row. These are the activity log, the file lists of the generator and the mock target, and the 2 lists in the media set properties.

**Colour.** The programs follow the system's light or dark setting. Each status has a symbol, a word and a colour. A test checks that each type of status has its own symbol.

A test checks that the text of each status has a minimum contrast of 4.5 to 1 against its surface. The test also checks that borders and progress bars have a contrast of a minimum of 3 to 1. The test does this in the two schemes. The project used the WCAG 2.2 AA contrast ratios as a guide for the design. The project did not check the programs against the standard as a whole.

**Motion.** Two things animate. They are the busy mark and the sweep of a progress bar that has no known length. When the system requests reduced motion, the two stop. The code does this. No test sets the system preference.

**Languages.** The programs are available in 8 languages. Hebrew and Yiddish mirror the full window. Tests check this for the loader, and for the other 2 programs they check only the language picker. Of the translations, 7 are machine drafts that no speaker reviewed.

**Text size.** The type follows the display scaling of the system. The programs have no text size setting of their own. They do not use the system's text size setting. The project did not try any display scale other than 100 percent.

## What has not been checked, or does not exist

- The project did not try a screen reader: not NVDA, JAWS, Narrator, VoiceOver or Orca. The tests read the names in the program. They do not read what the system's accessibility service passes to a screen reader.
- The programs do not announce changes. We do not know if a screen reader speaks a banner when the banner comes into view.
- The programs have no high-contrast mode. They use fixed colours.
- The programs do not use the system's text size setting.
- The project used the programs by hand only on Windows. On Linux and macOS, continuous integration built and tested the programs. Nobody used the windows by hand.
- The project did not do a keyboard pass on the generator or the mock target.
- Nobody reviewed the translations.

## This website

The front pages are plain HTML. They use no script, follow the system's light or dark setting and underline their links. The project builds the guide and the pages for programmers with Material for MkDocs. Their search must have a script. The project checked the colours of the site's palette against the company's rules for contrast, in the two schemes. The project did not run the pages through an accessibility testing tool, and did not try them with a screen reader.

## Report a barrier

Use [Support](support.md). Say which program and which system you used. Say what you tried to do.
