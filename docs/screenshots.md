# The screenshots

The pictures in the [user's guide](user-guide/index.md), the README and the application pages are in
[`docs/images`](images). They are pictures of the **real programs**. A script makes them, so you can
make them again when a window changes.

```powershell
# Windows only. Build the Release preset first, from a Developer PowerShell:
cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release

# then, from the repository root (PowerShell 7), and leave the machine alone while it runs:
pwsh tools/docs/capture_screenshots.ps1 -WorkDir 'C:\demo'
```

The scratch folder shows in the pictures (the media set's path is in the footer and the rail), so
use a short one such as `C:\demo`. The pictures that are in `docs/images` at this time come from a folder with a
longer name. That name shows in the footer and the rail of the loader's pictures. They also come
from before the footer of the generator and the mock target got the same state mark as the loader's.
Thus their footers show the older mark, a 6 px round dot, and not a play mark or a dot.

The two were not made again. `docs/images` holds 64 pictures, about 6.9 MB in all.

What it does:

1. Writes some sample files (fixed content) and starts `adl_media_gen`. It fills in the form
   and adds the files through the system's file dialog. Then it generates a media set and
   makes its pictures.
2. Starts `adl_mock_target` with a storage folder, then `adl_app`. It does the full demonstration
   of the [user's guide](user-guide/demonstration.md). This is the first run, preferences, FIND,
   the selection and the check of the set, Information, Upload, the two Downloads and the dialogs.
3. Runs the failures. These are a refused upload, a target that is not there, and each fault
   that the mock target can inject. It also closes the window during an operation on a silent
   target.
4. Opens a broken copy of the set and the sample set with a warning. It opens the loader in Hebrew (the window mirrors), in Japanese and in Chinese (the system's fonts). It opens the generator and the mock target in Hebrew.
5. Does it two times, in the light colours and in the dark. Only the pictures marked for it in the
   script are taken in the dark (there is no dark picture of the Hebrew, Japanese and Chinese
   windows).

The pictures are the **client area of the window** (`PrintWindow`), so they contain no title bar
and no other program. The windows are 1280 by 900 pixels. The generator is 1280 by 1200 and the
mock target 1280 by 1320 so that you can see their full rail. File names are stable
(`app-upload-complete.png`, `gen-ready.png`, `mock-faults.png`). The dark ones end in `-dark`.

## How the windows are driven

`tools/docs/ui_automation.ps1` is the library: Windows UI Automation finds a control by the
accessible name the program gave it or, for many of the loader's controls, by the object name the
program gives it (a table in the script maps the phrase the script uses, so that it reads like the
guide: "press *Upload the ticked loads*", to the object name or to the text now on the control),
presses buttons, types into fields as an operator does, and drives the system's file
and folder dialogs through the clipboard (typing long paths into them loses characters). Keys are
sent only while a window of the program in the test, or one of its own dialogs, is in front. The
script refuses to type into anything else.

Things to know:

- **Use a Release build.** The Debug presets run with AddressSanitizer, which makes the system file
  dialogs fail, so the script does not get past "Choose...".
- **Settings are saved and put back.** The programs keep their settings in the registry at
  `HKEY_CURRENT_USER\Software\iainchesworthlabs`. The script exports them, empties them so that each
  run starts at the first launch, and puts them back at the end, also when it fails. Your clipboard
  text is also put back.
- **Light and dark.** The programs follow the desktop. The light pictures start them with
  `QT_QPA_PLATFORM=windows:darkmode=0`. For the dark ones, the desktop itself must be in dark mode
  (if it is not, the script does not make them). Only the pictures marked as such in the script
  are taken in the dark.
- **One pixel for each pixel.** `QT_ENABLE_HIGHDPI_SCALING=0` and `QT_FONT_DPI=96` are set, so the display's scaling has no effect on the pictures.
- **A window of a different program that comes to the front** while a dialog opens can lose the keys. The
  script tries the file dialogs again some times. If this does not help, it stops with a picture of where it was
  (`<work folder>/failure.png`). A firewall prompt for a program that opens a port must be
  answered by you first, and the script cannot do it.
- **Parts.** `-Only generator`, `demo`, `faults`, `sets` or `language` (some with commas:
  `-Only 'faults,sets'`) run a part (the subsequent ones reuse the media set the generator
  made). The default is all five. The script's own help describes each part (`Get-Help` with the
  script's path and `-Parameter Only`). `-Scheme light` or `dark` runs one colour scheme.
  `-OutDir` and `-WorkDir` move the output and the scratch folder (default
  `build/docs-screenshots`).
- **Programs.** `-BuildDir` is the directory that holds `adl_app.exe`, `adl_media_gen.exe`,
  `adl_mock_target.exe` and `adl_write_payloads.exe`. The default is
  `build/windows-msvc-release/bin`, which is where the Release preset puts them. The script stops
  with a message if one of the four is missing.
- **Size.** When Python with Pillow is installed the script re-saves each picture with a
  256-colour palette (`tools/docs/optimise_png.py`), which keeps the flat colours and the text
  sharp. `-NoOptimise` does not change them. In `docs/images` 24 pictures are palette
  images of 36 to 57 KB (the 19 dark ones, and the loader in Hebrew, Japanese and Chinese and the
  generator and mock target in Hebrew) and 40 are truecolour images of 107 to 190 KB (the other
  light ones).

## Pictures from the test programs

The offscreen QML test programs can also save the picture of a window. The commands are
`adl_app_qml_test <workbench.png> <first-run.png> <right-to-left.png> <preferences.png> <about.png>`,
`adl_gen_qml_test <window.png> <right-to-left.png>` and `adl_mock_qml_test <window.png> <right-to-left.png>`.
`ADL_DARK=1` selects the dark scheme ([Testing](testing.md)).

The right-to-left picture of each program is the window drawn in Hebrew with Noto Sans Hebrew. These pictures draw the
windows with simulated data without a desktop, which is useful in CI. The guide and the pages do not use them. They
show the real programs. The Hebrew pictures in [Translations](translations.md#right-to-left)
(`app-workbench-hebrew.png`, `gen-hebrew.png` and `mock-hebrew.png`) come from the capture script, in its `language`
part (`Invoke-LanguagePass`), not from the test programs. So do the Japanese and Chinese ones.

## Adding a picture

Add a `Save-Shot $process 'name'` call where the window shows what you want (add `-Dark` if the
dark one is wanted), run the part (`-Only`), and reference `docs/images/name.png` from the page. The
`docs.links` test fails if a page points at a picture that is not there.
