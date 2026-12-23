# Preferences and the other dialogs

## Preferences

**Preferences** (the button at the top right of the loader) opens a page of selections in two
columns. The loader keeps the selections between runs. **Save** writes your changes and closes the
page. **Cancel** and the Esc key close the page and leave all selections as they were. The language
is the one exception: it changes immediately (see [Languages and colour](languages-and-colour.md)).

![Preferences](../images/app-preferences.png)

| Setting | Default | What it does |
| --- | --- | --- |
| **Language** | The system's language, if there is a translation for it. If there is not, English | The language of the window. See [Languages and colour](languages-and-colour.md) |
| **Default address** | empty | The IPv4 address that the loader puts in the **Address** field of the workbench when the loader starts, until you start an operation. After an operation, the loader puts the last target back instead (see below). The loader also uses this address again when you clear the field |
| **Default THW_ID_POS** | empty | The same default for the target identifier (for example `HNPFMS_L`) |
| **Find the target automatically** | off | If you press **Read information**, **Upload** or **Download** with no target selected, the loader runs FIND first. If only one target answers, the loader uses it and the operation continues. If the `THW_ID_POS` of that target is unusable, the loader stops the operation and shows a message. If no target answers, or some answer, nothing starts. The loader lists the answers under **FOUND** and waits for you to select ([details](find-a-target.md#find-a-target-find)) |
| **Check the media set as soon as it is chosen** | on | A media set must pass the check before an upload. If this is off, press **Re-check** in the media set block |
| **Last media set** | (shown, read-only) | The folder that you selected last time. The loader opens it again, without a message, when the loader starts |
| **Control port** | 59 | The UDP port on which the loader answers the target during an operation (1 to 65535). The standard says 59. **If the target runs on the same computer as the loader, change the port**, for example to 5900. The target uses 59. The loader sends any value other than 59 to the target as an option in the request. A target that follows the standard then moves its file traffic to that port |
| **Download folder** | `Documents/ArincDownloads` | The folder in which each download makes its own `DNLD_DATA_<THW_ID_POS>_<number>` folder. Press **Choose folder...** to select it. The loader makes the folder if it is not there |
| **Activity lines kept** | 2000 | The number of lines that the [activity log](log-and-receipt.md#the-activity-log) keeps (100 to 1 000 000). The loader removes the oldest lines first |

The loader also remembers the **last target** that you started an operation against (Read information,
Upload or Download), without asking. The next time it starts, the loader puts that target back in the
Address and `THW_ID_POS` fields, and not the defaults above. The loader also remembers its window size
and position. At start, the loader uses the defaults only when there is no last target.

## Media set properties

**Properties...** in the media set block opens a page with all that the loader learned when it
read the set. The page shows:

![Media set properties](../images/app-media-set-properties.png)

- the **part number**, and the number of **members**, **loads**, **files** and **batches**
- the folder that the loader read the set from
- each **load**, with its header file, the numbers of its data and support files, and the target
  hardware IDs that it is for
- each file listed in `FILES.LUM`, with its **name**, the **member** that it is on, its **path**
  in the member, and its **CRC**
- the **warnings**: the places where the set is different from what the standard recommends

The warnings do not stop an upload.

## Target properties

**Properties...** in the target block shows what the loader knows about the target. It shows the
current address and `THW_ID_POS`. If you selected the target from a FIND answer, it also shows
everything that the target said. This is the address, hardware ID, type, position, name and
manufacturer code. If you typed the target by hand, the page says that the loader used no FIND answer.

![Target properties](../images/app-target-properties.png)

## About, and the licences

**About** shows what the window is for, the version, the build that the program came from, the
licence and the repository address. The build information has the release, commit, branch, target and
Qt version. It also has a note if the build had uncommitted changes. The software is free software
under the GNU General Public License, version 3 or later, and it comes with **no warranty**. A line
**Edition** says which edition this is. It has a **Licence...** button that opens the
[Licence window](licence.md).

![About](../images/app-about.png)

The **Licences** button of About does not show your edition. For your edition, use **Licence...**, above.
**Licences** lists the third-party components in the program, each with its licence. The components are:

- Qt (under the LGPL, with the offer of its source)
- the Archivo and Noto Sans Hebrew typefaces (SIL Open Font License)
- Monocypher, which checks the signature of a licence file
- the other runtime files that come with the program

![The third-party licences](../images/app-licences.png)

The generator and the mock target have the same About box.

## Dialogs that ask or tell

- **An operation is running.** If you close the window while a job runs, the loader asks first. The
  selections are **Keep working** and **Abort and close**. **Abort and close** asks the target to abort
  and waits for the target to confirm. This can take a maximum of 13 seconds. The window stays open
  until then.
- **The operation failed.** Each failed operation opens one dialog. The dialog shows what occurred and
  the detail. If the loader knows what you can do about the failure, the dialog also shows it. See
  [The log, the receipt and failures](log-and-receipt.md#failures).
- **Choose folder...** (the media set, the download folder) is the system's own folder
  chooser.
