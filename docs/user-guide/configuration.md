# Configuration reference

The programs keep some settings between runs. This page lists each setting: its name in the settings store, what it holds, its default and its range. [Preferences and the other dialogs](preferences.md) describes the windows in which you change the settings.

## Where the settings are kept

Each program keeps its settings under the organisation name `iainchesworthlabs` and its own name:

| Program | Name |
| --- | --- |
| The data loader | `ARINC Data Loader` |
| The media set generator | `ARINC Media Set Generator` |
| The mock target | `ARINC Mock Target` |

The place is the system's per-user settings store:

- **Windows:** the registry key `HKEY_CURRENT_USER\Software\iainchesworthlabs\` and the program's name.
- **Linux and macOS:** the place that Qt uses for the system. No one checked this.
- **A folder that you choose:** if the environment variable `ADL_SETTINGS_DIR` names a folder when a program starts, all three programs use that folder. They read and write an ini file below the folder, and nothing in the usual place. Set the variable before the program starts. The programs make the folder if it is not there.

The programs write each change at the same time.

| To | Do this |
| --- | --- |
| Start a program from its first launch again | Close the program, then delete its key. On Windows, in a command prompt: `reg delete "HKCU\Software\iainchesworthlabs\ARINC Data Loader" /f` |
| Use no settings of your own | Set `ADL_SETTINGS_DIR` to an empty folder. |

## What all three programs keep

| Key | Holds |
| --- | --- |
| `window/x`, `window/y`, `window/width`, `window/height` | The position and size of the window, written when it closes |
| `window/maximized`, `window/placed` | If the window was maximised, and if the program put the window in its position |
| `language/code` | The language you selected |
| `licence/dismissed` | The licence notice that you dismissed: the licence number and its state, such as `ADL-2026-000123\|expiring` |
| `licence/remindAfter` | The day on which you selected **Remind me tomorrow** for a licence in its grace period |

## What the data loader also keeps

| Preferences name | Key | Default | Range |
| --- | --- | --- | --- |
| (the first-run screen) | `app/firstRunComplete` | false | true or false |
| Last media set | `mediaSet/lastDirectory` | empty | A folder path |
| Default address | `target/defaultAddress` | empty | An IPv4 address, as text |
| Default THW_ID_POS | `target/defaultThwIdPos` | empty | Text, 1 to 240 characters when used |
| (the last target) | `target/lastAddress`, `target/lastThwIdPos` | empty until you start an operation | As above |
| Control port | `loader/controlPort` | 59 | 1 to 65535 |
| Download folder | `download/directory` | `ArincDownloads` in your Documents folder (in your home folder if there is no Documents folder) | A folder path |
| Find the target automatically | `target/autoFindBeforeOperation` | off | on or off |
| Check the media set as soon as it is chosen | `mediaSet/validateOnOpen` | on | on or off |
| Activity lines kept | `log/capacity` | 2000 | 100 to 1 000 000 |

The window does not accept a value not in its range. If a value in the store is not in its range, the program uses the default.

## What the generator and the mock target do not keep

The generator and the mock target keep only the window and the language. You set their other fields, such as the output folder, the ports and the faults, each time that you start them. [Make a media set](make-a-media-set.md) and [Run the mock target](mock-target.md) list these fields, with their defaults.

## Licence files

[Your licence and edition](licence.md#where-licence-files-go) describes the licence folders, the clock file and the limits on them. The limits are 64 files from each folder and 64 KiB for a file. The programs not read a licence from anywhere else.

## Environment variables

| Variable | Used by | What it does |
| --- | --- | --- |
| `ADL_SETTINGS_DIR` | All three programs with windows. Also `adl_licence` and `adl_load`, which have no settings and use the variable only to find the licence files | Keeps the settings in an ini file below this folder, as above. Keeps the [licence folders and the clock file](licence.md#where-licence-files-go) there too: `licences`, `machine-licences` and `licence-clock.json` |
| `QT_QUICK_CONTROLS_STYLE` | All three programs | If the variable is not set, the programs use Qt's Fusion style. If it is set, Qt uses its own value |

The programs have no other environment variable of their own. On Linux and macOS, the system's variables, such as `HOME`, say where the folders of the user are. Qt reads its own variables.

## Command-line options

See [Command line and exit codes](command-line.md).
