# The loader, screen by screen

The **ARINC Data Loader** has one working window, the **workbench**, plus some dialogs. This page
shows the layout of the workbench. The tasks have their own pages.

![The workbench, nothing chosen yet](../images/app-workbench-empty.png)

## The header

At the top, the header has the **ADL** mark and the name, a **readiness chip**, and the buttons
[Preferences](preferences.md) and **About**. The readiness chip says **SETUP** on the first-run screen. Then it says
**NOT READY** or **READY**. It says **RUNNING** while a job runs. After the job, it says **COMPLETE** or **FAILED** until
the next job starts. The status bar at the bottom says the same.

Below the header, a [licence notice](licence.md#the-notice-under-the-header) can show. It shows when a licence ends soon
or is in its grace period. It also shows when a licence has ended, or when the date of the computer looks incorrect. The
notice is not a dialog. At the right of the status bar, the **edition chip** says which edition this is (**Community**,
**Pro** or **Enterprise**). When you press the chip, it opens the [Licence window](licence.md).

## The rail (left): what you are working with

The rail has 2 numbered blocks. The rail scrolls automatically when the window is short. The action bar
does not scroll.

**01 Target** is the equipment that the loader communicates with.

- A chip says **SET** when the loader can use the address and the `THW_ID_POS`. If not, it says
  **NOT SET**.
- **Find** looks for targets on the network (FIND). See
  [Find a target](find-a-target.md). **FOUND** lists the targets that answered. Click
  a target to fill in its address and `THW_ID_POS`. The row of the target then says **SELECTED**.
- **Address** is for the IPv4 address of the target. This is 4 numbers from 0 to 255 with dots between them
  (`10.0.0.2`). **THW_ID_POS** is for the identifier of the target (`HNPFMS_L`). Type these values for a target
  that does not answer FIND, or for a target that you use through AFDX. AFDX has no broadcast.
- **Properties...** shows what the loader knows about the target ([Preferences and the other
  dialogs](preferences.md#target-properties)).

**02 Media set** is what the loader uploads. See [Select and check a media set](choose-a-media-set.md).

- A chip says **NOT CHOSEN**, **CHECKING**, **CHECKED**, **INVALID** or **UNCHECKED**.
- **Choose folder...** selects the folder. **Re-check** reads and checks
  the set again. **Properties...** shows everything in the set.
- **LOADS** lists the loads in the set, each with a check box. **All** and **None** tick and
  untick each load. An upload sends the ticked loads. While an upload runs, each ticked load
  shows its own progress bar, percentage and status here.
- **WARNING** lines list the places where the set is different from the recommendations of the standard.

## The work area (right)

A strip at the top, **TRANSFER**, has the switch **Upload / Download**. You cannot change the switch
while a job runs. Only the chip in the header says if the loader can work. The panels say what is
missing. The receipt of a completed transfer says how the transfer ended.

- **Upload** shows these items. See [Upload](upload.md).
  - The plan ("Upload 1 load to HNPFMS_L").
  - The 3 **preflight tiles** (Target, Media set, Loads). Each tile has a chip that says if it is in place.
  - A banner that says what to do next or "Ready to upload".
  - The **payload**: the loads that the loader will send, with their contents and status.
  - After a transfer, the **receipt**.
- **Download** shows the mode (**Media defined** or **Operator defined**), the files, and the
  destination folder. See [Download](download.md).

## The dock (below the work area)

The dock has 2 tabs. **ACTIVITY** is the log of what the target said and what the loader noticed.
**TARGET CONFIGURATION** shows the hardware and parts that a target reported when you pressed **Read
information**. **Clear** empties the log. **Hide** / **Show** closes and opens the dock. See [The
log, the receipt and failures](log-and-receipt.md).

## The action bar (bottom)

You can always see the action bar. On the left, it shows the current task of the loader, or what is missing. It also
shows a progress bar with a percentage while a job runs. An example of the text is "Upload needs a checked media set,
at least one ticked load and a target." On the right, it has these buttons:

- **Read information** (Upload view only) asks the target what it holds.
- The primary button, **Upload** or **Download**, stays dimmed until the loader has all the data for the job.
- **Abort** is available only while an operation runs (not during a FIND or a media set check).

## The footer

The footer shows the state (**Idle**, a description of the current job, **Complete** or **Failed**), the target, the
media set folder and the version.

## Closing the window during an operation

If a job runs, the loader asks first when you close the window.

![The question asked when the window is closed during an operation](../images/app-close-dialog.png)

**Keep working** closes the question. **Abort and close** asks the target to abort. The loader closes when the
target confirms. This can continue for a maximum of 13 seconds.

## What a first start looks like

See [Installing and starting the programs](installing.md#the-first-time-you-start-each-program).
