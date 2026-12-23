# Keyboard

You can use the windows without a mouse. This page says what works in the **loader**. The loader had a keyboard pass
and has automated tests for it. The generator and the mock target follow the same rules, but they did not have that
pass at this time. No one checked this with a screen reader. The controls carry accessible names that are the text on
the screen, so a screen reader can announce them, but no one tested this.

## Moving around

- **Tab** moves to the next control. **Shift+Tab** moves to the previous control. Each control that you
  can press is a tab stop. **Tab** and **Shift+Tab** skip a dimmed (disabled) control. A 2 pixel ring
  outlines the control that has the focus, also in a text field, a drop-down list or a number field.
- **Space** or **Return** presses a button and ticks or unticks a check box.
- These controls are one tab stop each:
  - the **Upload / Download** switch
  - the **ACTIVITY / TARGET CONFIGURATION** tabs
  - the **Media defined / Operator defined** selection
  - the **targets FIND lists**
- In these controls, use the **arrow keys** (and **Home** and **End**) to select between their parts. The
  focus moves with the selection. The selection takes effect immediately. If you press the part that is
  selected, it stays selected. In the list of targets, **Return** or **Space** selects the target that
  you are on.
- In the first three, **Up** and **Down** go to the previous part and the next part in each language.
  In left-to-right languages, **Left** and **Right** do the same. In Hebrew and Yiddish, **Left** and
  **Right** interchange: **Right** goes to the previous part.
- In the list of targets, **Left** always goes to the previous target and **Right** goes to the next
  target.
- The **activity log**, the **target configuration** and the lists in the media set properties are tab
  stops of their own. **Up**, **Down**, **Page Up**, **Page Down**, **Home** and **End** scroll them.
  **Ctrl+C** (**Cmd+C** on a Mac) in the activity log (the loader's and the mock target's) copies each
  line, as "time  SEVERITY  message".
- A page that is longer than the window scrolls to the control that you tab to.
- In a drop-down list (a check value, the language, the refusal selection of the mock target), the
  arrow keys move through the entries. **Return** or **Space** opens the list, and confirms an entry.
- In a number field (a port, a time, a count), type the number. You can also use the **up** and
  **down** arrow keys, or the **−** and **+** buttons.

The **edition chip** at the right of the status bar is a button: Tab reaches it, and Enter or Space opens the
[Licence window](licence.md).

## Dialogs

A dialog (Preferences, the properties pages, About, Licences, the question and error dialogs) keeps the
keyboard to itself while it is open. A dialog opens with the focus in it: on the first field in
Preferences, and on the primary button in the other dialogs. **Esc** closes a dialog without applying
anything. On the error dialog, **Esc** acknowledges the failure, as **OK** does. When a dialog closes,
the focus goes back to the control that you opened it from.

In a dialog, **Return** or **Enter** presses the primary button (the filled button: Save, Close or
OK). If the focus is on a different button, or on a control that uses the key, the key acts on that
button or control.

There is one exception: the question that you see when you close the loader during a transfer. The focus starts on
**Keep working**, so **Return** does not stop the transfer. To stop the transfer, you must press Tab to move to
**Abort and close**.

The folder and file choosers (the media set, the download folder, the generator's files and output
folder) are the choosers of the operating system. They use the usual keys of the operating system.

## Shortcuts

| Shortcut | Window | What it does |
| --- | --- | --- |
| **Ctrl+F** (on a Mac, **Cmd+F**) | Loader | Runs FIND (when nothing else runs) |
| The system's *Preferences* key (on a Mac, **Cmd+,**) | Loader | Opens Preferences |
| The system's *Quit* key (**Ctrl+Q** on Linux, **Cmd+Q** on a Mac) | All three | Closes the window |

On a Mac, these are **Cmd+F** and **Cmd+C**. The loader declares its Find shortcut as Ctrl+F. Qt turns
Ctrl+F into the Command key on a Mac, and the programs do not switch that off. The copy shortcut of the
log is the system's standard Copy key. No one tried this on a Mac.

On Windows, the system defines no Quit key. To close a window, use its close button or **Alt+F4**. If
the loader is busy, it asks before it closes.

## Voice control and automation

A screen reader or a voice control can use a "set value" action to set a text or number field from
external sources. UI Automation can also set the field. The loader takes the new text as if you
typed it.
