# Where files go, and limits

## Where files go

| What | Where |
| --- | --- |
| A media set the **generator** writes | `<output folder>/<media set part number>/member_001/...` (one `member_NNN` for each member). If that folder is not empty, the generator uses `<part number>_2`, `_3` ... The generator does not overwrite anything |
| Files a **download** fetches | `<download folder>/DNLD_DATA_<THW_ID_POS>_<number>/`. The download folder is a [Preference](preferences.md) (default `Documents/ArincDownloads`). Each download makes a new folder. `<number>` is the lowest free number, from 1. If a download gets no file, the loader removes its empty folder, and the number is free again. The loader writes a file with a temporary name that ends in `.part`. It renames the file when the full file arrives. The loader does not overwrite a file that is there |
| What an upload puts in the **mock target** | `<storage folder>/<load part number>/<file name>` |
| What a download can fetch from the mock target | the files in `<storage folder>/holds`. The mock target reads them when it starts. You make the `holds` folder. The mock target does not make it |
| **Licence files** and the clock file | Your licence folder, the machine folder that an administrator keeps, and `licence-clock.json` adjacent to your licence folder: [where licence files go](licence.md#where-licence-files-go). An imported licence is a copy in your licence folder. The initial file stays where it was |
| The loader's **activity log** | In memory only. The loader does not write it to a file. The program loses the log when it closes. The log keeps the last 2000 lines, unless you change that number in Preferences. Copy the necessary text before you close the program |
| **Settings** (Preferences, last media set, last target, language, window size and position, if you passed the first-run screen) | The system's per-user settings store, one for each program. On Windows the place is `HKEY_CURRENT_USER\Software\iainchesworthlabs\ARINC Data Loader` (and `ARINC Media Set Generator`, `ARINC Mock Target`). To start from the first launch again, close the program. Then delete the key (`reg delete "HKCU\Software\iainchesworthlabs\ARINC Data Loader" /f`). On other systems the place is the one that Qt's settings use, and the project did not check it. If the environment variable `ADL_SETTINGS_DIR` names a folder when a program starts, all three programs keep their settings in an ini file below that folder. They write nothing to the usual place |

The programs send data only to the target, and send the FIND broadcast on the local network.
They have no telemetry, no update check and no account. They open a web page (the GNU licence or
the project's repository) only when you click such a link in About.

## Limits

A licence file is at most 64 KiB. The programs read 64 files from each licence folder ([Your licence and edition](licence.md#where-licence-files-go)). One table on [Limits and known issues](limits.md#limits) lists the other limits of the programs. They include the members in a media set and the length of a file name or `THW_ID_POS`. They also include the targets that one FIND lists, the time-outs, the ports and the others.

## What has not been checked

This is one of the first releases. The project did not check the programs against real equipment. It checked them against [one other implementation](../status.md#checked-against-another-implementation) of the two standards. [What has been checked](../status.md) says what the project checked at each level. [Limits and known issues](limits.md#not-checked) lists what the project did not check, with the selections where the standards are unclear. [Safety of use](safety-of-use.md) says what you must not rely on the programs for.
