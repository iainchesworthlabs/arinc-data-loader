# Languages and colour

## Language

All three programs can change language. In the loader, use **Preferences > Language**. In the generator
and the mock target, use the language box in the header, beside About. The list has eight languages: English,
French (Français), Spanish (Español), German (Deutsch), Yiddish (ייִדיש), Hebrew (עברית), Simplified
Chinese (简体中文) and Japanese (日本語). The choice applies to the open window at once. Each program
remembers its own choice.

On the first start, the loader uses the system's language if it is one of these. If it is not, the loader
uses English. If the system language is Traditional Chinese, the loader starts in English, because the
only Chinese in the programs is Simplified Chinese.

**What is and is not translated.** The three programs have a translation of every piece of text into
the seven languages. The translations are a **machine-drafted first version that no native speaker
has reviewed**. An engineer can use other words for some text, especially in Hebrew and Yiddish. A
speaker who wants to improve a translation can do so: see [Translations](../translations.md).

Some text stays in English in every language, because it does not belong to the window:

- the standard's findings about a media set
- the names of the errors of the ARINC 665 library
- what the target itself says (its names and its descriptions)
- the names of the check-value algorithms
- error codes of the system, in parentheses
- the activity lines that the mock target writes about its own protocol work

A change of language also changes this text that is already on screen:

- the result of the last operation
- the log
- a failure that the window shows

**Hebrew and Yiddish** run right to left. The whole window changes to this direction. The
context column moves to the right. The buttons of the header, and a choice between segments, swap
sides. Check boxes are on the right of their labels. A progress bar fills from the right.

![The loader in Hebrew](../images/app-workbench-hebrew.png)

![The generator in Hebrew](../images/gen-hebrew.png)

![The mock target in Hebrew](../images/mock-hebrew.png)

**Typefaces.** The programs use the Archivo typeface, which has no Hebrew letters. Hebrew and Yiddish
use the Noto Sans Hebrew typeface that comes with the programs.

Noto Sans Hebrew has no Chinese or Japanese characters, and no typeface for these characters comes with
the programs. Chinese and Japanese need a Chinese or Japanese font on the system. Windows, macOS and
ordinary Linux desktops have such a font. A bare container does not have one, and it shows boxes.

![The loader in Japanese](../images/app-workbench-japanese.png)

## Colour

The three programs follow the desktop's colour scheme: light when the desktop is light, and dark when
it is dark. There is no switch inside the programs. To change the scheme, change the setting of the
system (on Windows, *Settings > Personalisation > Colours > Choose your mode*). The programs follow the
setting while they run. If a program does not follow it, restart the program.

![The loader in the dark scheme](../images/app-upload-complete-dark.png)

The set of colours is small on purpose: neutral greys and one red. Every state has a mark of its own
and a word, so the meaning never depends on the difference between two colours. The marks are:

- a check for success ("COMPLETE", in the neutral colour)
- a warning triangle for a warning
- a cross on a filled red chip for a failure
- a play mark while something runs

The activity log names its severity in words (INFO, NOTE, WARN, ERROR).

The programs follow the desktop's "reduce motion" setting. If the setting is on, the busy mark and the
sweeping progress bar do not move.

The programs have no text size setting of their own yet.
