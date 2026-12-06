# Find a target and read its information

## Find a target (FIND)

FIND asks the whole local network "who is a target?" and lists every target that answers. Press
**Find** in the **01 Target** block. You can also press **Ctrl+F** (**Cmd+F** on a Mac). See
[Keyboard](keyboard.md#shortcuts).

The loader says "Looking for targets (broadcast, three
seconds)...". It waits 3 seconds. Then it reports how many targets answered.

![The targets that answered a FIND](../images/app-find-results.png)

Each answer is a row under **FOUND**. The row has the `THW_ID_POS` of the target in bold, and under it the address, the
type name and the position. **Click a row** to choose it. The loader copies the address and the `THW_ID_POS` into the 2
fields, and the row says **SELECTED**. **Properties...** then shows everything that the target said: hardware ID, type
name, position, literal name and manufacturer code.

If the FIND answer gives a hardware ID and a position, the loader joins them with an underscore. The result is the
`THW_ID_POS` (`HNPFMS` at `L` becomes `HNPFMS_L`). If there is no position, the loader uses the hardware ID alone. This method follows the examples in the standard. The project did not check it against a real target. You can
always edit the field.

**If nothing answers.** FIND goes out as a broadcast. A broadcast does not cross routers, and a firewall can block it.
Some targets do not answer FIND at all, or you reach them over AFDX (a network that has no broadcast). To reach these
targets, type the address and the `THW_ID_POS` into the fields by hand.

The target must listen on UDP port 59, and the
identifier must be the one that the target expects. See [Troubleshooting](troubleshooting.md#find-finds-nothing).

**FIND and an operation together.** In [Preferences](preferences.md), the setting **Find the target automatically**
makes the loader run FIND by itself. This happens when you start an operation with no usable target (the chip says **NOT SET**).
The log says:
"No target is selected; looking for one first."
If exactly one target answers, the loader uses that target and
the operation starts.

If no target answers, or several targets answer, nothing starts and no dialog opens. **FOUND** lists the answers, and
the log says, for example, "2 targets answered." Pick a target from the list, or type one. Then start the operation
again.

If exactly one target answers but the loader cannot use its `THW_ID_POS`, nothing starts and a failure dialog opens.
The dialog gives the `THW_ID_POS` and the rule. The loader does not look again. A download also needs a `THW_ID_POS`
that can name a folder (no colon, asterisk, question mark, quotes, angle brackets or bar).

## Name a target by hand

Type the IPv4 address in **Address**. Type the identifier in **THW_ID_POS**. The chip says **SET** when the address is 4
numbers from 0 to 255 and the identifier is acceptable. An acceptable identifier has 1 to 240 characters. None of them
is a control character, a slash or a backslash.

Until then, the chip says **NOT SET**, the **Target** tile of the Upload view says **MISSING**, and **Read information**,
**Upload** and **Download** stay dimmed. If **Find the target automatically** is on, the tile says **AUTO**. Then the
buttons are not dimmed for this reason.
The loader remembers the last target that you started an operation against. It puts that target back next time.

## Read information

**Read information** (in the action bar, in the Upload view, and in the dock) runs the *Information* operation. The
loader asks the target to describe itself. The operation does not change anything on the target. The log shows "Asking
127.0.0.1 (HNPFMS_L) for its configuration...", then what the target answers and each status file that the target
writes.

When the operation ends, the **TARGET CONFIGURATION** tab of the dock lists the hardware of the target (with serial
numbers). It also lists the software parts in the target. The header chip says **COMPLETE** (or **FAILED**). A receipt appears in the
Upload view, as it does after an upload. The "loads ticked" on its last line counts only the ticks at that moment, because Information sends no load.

![The target's configuration](../images/app-information.png)

You can stop an Information operation with **Abort**, as you can stop the other operations.

Next: [choose and check a media set](choose-a-media-set.md).
