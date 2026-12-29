# Your licence and edition

ARINC Data Loader is free software, and each function of the programs works without a licence. A
**licence file** records that a paid **edition** was bought: **Pro** or **Enterprise**. With no
licence, or with one that has ended, the programs are the **Community** edition.

A licence file does not change the terms of the programs ([licensing](../licensing.md)). A licence
file switches nothing off in a program. The programs show what the licence says. A paid edition adds support,
data packs and paid tools ([Pricing](../pricing.md)). The paid tools are separate programs.
A paid edition adds no function to the programs that this guide describes.

One licence file on a computer serves all of the windowed programs: the loader, the media set generator
and the mock target. Each of them shows the edition in the same places. `adl_write_payloads` has no window
and shows nothing. `adl_licence` also has no window. It is the command line for the same licence files.
Use it on a computer with no display, and in scripts ([With the command line](#with-the-command-line)). The paid
tools read the same licence files.

ARINC Data Loader checks a licence on this computer and does not send data to a server. It sends nothing and counts
nothing. It reads the name of the computer only to compare it with the computers a licence names.

## Where the programs show it

| Where | What it shows |
| --- | --- |
| The **edition chip**, at the right of the status bar | The edition. When the licence is ending or has ended, the chip also shows how much time is left. Press it to open the Licence window |
| The **Licence** window | Which edition this is, who has the licence and for how long. What the licence includes. All licence files found. The buttons that import and remove one |
| The **notice** below the header | One line. It shows when a licence ends soon, is in its grace period or has ended. It also shows when the date of the computer looks incorrect. It does not block anything |
| The loader's **log** and **receipt** | One line, `Edition: ...`, at the start of each transfer and below the last line of its receipt. It gives the edition that the program ran as and, when a licence is in force, its number ([The log and the receipt](log-and-receipt.md#the-receipt)). `adl_load` writes the same facts in its operation record ([The licence in a record](../file-reference.md#the-licence-in-a-record)) |
| **About** | The line **Edition**, and a **Licence...** button. The **Licences** button of About shows the third-party notices, which is a different thing |
| The **Support** window | What the licence says about support, what to send when you request help, and the details of this copy |

The words **Licence** and **Licences** mean two things. **Licence** is your edition. **Licences**, in About, is
the list of the software of other persons that the programs contain, with their licences.

## The edition chip

| The chip says | When |
| --- | --- |
| **Community** | No licence file, or a licence that has ended, has not started, is not valid or cannot be judged |
| **Pro** or **Enterprise** | A licence in its term. A trial says **Pro trial** or **Enterprise trial** |
| **Pro, *n* days left** | The licence ends in 30 days or fewer (a trial: 3 days or fewer) |
| **Pro, ends today** | The last day |
| **Pro, licence ended** | The licence has ended and is in its grace period |

The chip is a button. Tab moves the focus to it, and Enter or Space opens the Licence window. It shows its state
with a mark and with a colour.

## What the Licence window says

The window has the edition in large letters, a chip with the state, and one sentence about it. Below these are the rows
of the licence. The rows are **Licensed to** (the holder), the **Licence number**, the **Term**, the **Seats** and the
**Computers** it names. The window does not include a row that has nothing to say.

![The Licence window for a Pro licence that ends in nine days](../images/app-licence-window.png)

| State | Chip | Sentence |
| --- | --- | --- |
| None | **Community** | No licence is installed. This is the Community edition. Every function of the programs is available without a licence. |
| Valid | **Valid** | Valid until *date*. |
| Ends soon | **Ends soon** | Valid until *date*. *n* days left. On the last day: Valid until *date*. It ends today. |
| Grace period | **Ended** | Ended on *date*. The grace period lasts until *date*. |
| Ended | **Ended** | Ended on *date*. This is the Community edition again. Nothing you made is lost: media sets, receipts and logs are unchanged. |
| Not started | **Not started** | Starts on *date*. |
| The date looks incorrect | **Check the date** | The date on this computer looks wrong, so the licence cannot be judged until the date is right. |
| Not valid | **Not valid** | One of the sentences below |

A licence that is **not valid** says why:

| Why | Sentence |
| --- | --- |
| The file is damaged, incomplete or not a licence | This file is not a valid ARINC Data Loader licence. It may be damaged or incomplete. Ask for the file again. |
| It was made for a newer version, or with a key this version does not know | This licence needs a newer version of ARINC Data Loader. Install the latest version, then import the licence again. |
| It was withdrawn | This licence was withdrawn. Contact support. |
| It names other computers | This licence is for other computers. This computer is *name*. Ask your administrator for a licence that names it. |
| It is for a different product | This licence is for another product. Ask for an ARINC Data Loader licence. |

The window shows dates in the language and the time zone of the computer. The **Seats** row says **Site licence**
for a licence that has no seat count. If not, it says the number: *n* seats. For Pro, one seat
is two computers ([Pricing](../pricing.md)). The programs count nothing.

### What this edition includes

A licence names the features that it gives. The edition alone grants nothing. The window lists two features, and
says why one is not available. Each paid tool must have a feature too, and the window does not list those.

| Feature | Not available because | Sentence |
| --- | --- | --- |
| **Support**, **Data packs** | There is no licence | Needs a Pro or Enterprise licence. (Data packs: Needs an Enterprise licence.) |
| Either | The licence does not list it | Your licence does not include this. |
| Either | The licence has ended | Your licence ended on *date*. |
| Either | The licence has not started | Your licence starts on *date*. |
| Either | The date looks incorrect | The date on this computer looks wrong. |
| Either | The licence is for other computers | Your licence is for other computers. |
| Either | The licence is not valid | The installed licence is not valid. |

A licence in its grace period continues to count. A feature that is not available does not switch anything off in the
programs. **Support** and **Data packs** are a service and documents. Thus no function in a program stops without
them.

## Pro tools

The Pro tools are separate programs that the loader can start ([Pro tools](pro-tools.md)). They keep the record of an
operation in an archive, compare it with a baseline and run a load plan. The Licence window has a **Pro tools** button
in two cases. In one case, the loader found a Pro package on this computer. In the other case, the licence in force is
a Pro or an Enterprise licence. With no Pro package and no paid licence, the window shows nothing about them.

A licence switches no button of the loader on or off. The loader shows a button for a Pro tool when it found and
checked a tool for that role. The button is there with or without a licence. If no licence covers a Pro tool that you
start, the tool says so. The loader shows the tool's sentence and a **Show the licence** button.

## The notice under the header

![The loader with the notice under its header and the edition chip in the status bar](../images/app-licence-notice.png)

| When | Words | Button that puts it away |
| --- | --- | --- |
| The licence ends in 30 days or fewer (a trial: 3) | Your licence ends on *date*. | **Dismiss** |
| The licence is in its grace period | Your licence ended on *date*. Its grace period ends on *date*. | **Remind me tomorrow** |
| The licence has ended | Your licence has ended. This is the Community edition again, and nothing you made is lost. | **Dismiss** |
| The date looks incorrect | The date on this computer looks wrong, so the licence cannot be judged. | **Dismiss** |

Each notice has a **Licence** button that opens the Licence window. A notice is not a dialog and does not get
the focus. **Dismiss** keeps it away for that licence in that state. The program remembers that between runs,
in its settings. The date warning stays away only until the program closes. **Remind me tomorrow** hides the
grace period notice for the day.

## Import a licence

1. Press **Import licence...** in the Licence window. A file chooser opens with the filter **Licence files
   (\*.adllic)**.
2. Choose the file. The program checks it on this computer. The program copies a file into your licence folder
   only if this program can use it. The original stays where it was.
3. The window says what occurred.

| Result | What the window says |
| --- | --- |
| A licence in its term | Licence imported. This is now the *edition* edition. |
| The same file is there | Licence imported: That licence is already installed. |
| A licence that has ended | This licence ended on *date*. It was imported, but it includes nothing now. |
| A licence in its grace period | This licence ended on *date*. It was imported, and its grace period lasts until *date*. |
| A licence that has not started | This licence starts on *date*. |
| The date looks incorrect | The date on this computer looks wrong, so the licence cannot be judged yet. It was imported. |
| A list of withdrawn licences | List of withdrawn licences imported: The list was imported. A licence on it is shown as withdrawn. |
| A file the program cannot use | Could not import the licence, and the sentence for the reason from the table above. Nothing is copied |
| A file that cannot be opened | Could not import the licence: ARINC Data Loader could not read *file*. Check that the file still exists and that you are allowed to open it. |
| The licence folder is full | Could not import the licence: The licence folder already holds 64 files. Remove one, then import again. |
| The folder cannot be written | Could not import the licence: The licence could not be saved in *folder*. Check that the folder can be written. |

An import does not replace a file and does not delete an older one. The program does not let a refused file replace a
valid licence.

The program also imports a licence that has ended or has not started. The file is yours, and the window says
which state it is in. The program refuses a licence that is withdrawn or that names other computers.

### Several licence files

If the window finds more than one file, it lists them in **Licence files on this computer**. The program uses one of
them. It selects in this order: a licence in its term, then one in its grace period, then one that has ended. In one of
these groups, Enterprise comes before Pro, and then the licence with the last end date comes first. A file that an
administrator put in the machine folder has the mark **Installed by an administrator**, and has no **Remove** button.

### Remove a licence

**Remove licence** removes the licence file in use from your licence folder, after it asks: **Remove this
licence?** The default answer keeps the file. The program is then the Community edition again. Media sets,
receipts and logs do not change. Keep the licence file, so that you can import it again. The program does not
remove a file in the machine folder.

When the program cannot remove a file, the window says: Could not remove the licence. The file *name* could not be removed from *folder*.

## With the command line

`adl_licence` does what the Licence window does, with no window ([Command line and exit codes](command-line.md#adl_licence)).
It reads and writes the same files in the same folders, so a licence imported with one is there for the other.

| To | Run |
| --- | --- |
| See the edition, the licence in force and each licence file | `adl_licence show` |
| Import a licence file, or a list of withdrawn licences | `adl_licence import <file>` |
| Check a file as a program does, and keep nothing | `adl_licence verify <file>` |
| Remove a file from your licence folder | `adl_licence remove <name>` |

The sentences that it prints for an import are the ones of [the table above](#import-a-licence), in English only. Two
things are different from the window. First, `show` and `verify` do not write a file, and this includes the clock
file. The windows keep the latest time they have seen, and the command line does not. Second, `import` and `verify`
judge a file with the signed lists of withdrawn licences that are in your folders. So the command refuses a licence
that one of them withdraws, and does not import it.

`adl_licence show` prints the state as one word. The word is the same in each language, so that a script can read
it: `none`, `valid`, `expiring`, `grace`, `expired`, `not_yet_valid`, `clock_suspect` or `invalid`.

## Where licence files go

| What | Windows | Linux | macOS |
| --- | --- | --- | --- |
| Your licence folder (an import goes here) | `%LOCALAPPDATA%\ARINC Data Loader\licences` | `$XDG_DATA_HOME/arinc-data-loader/licences`, or `~/.local/share/arinc-data-loader/licences` | `~/Library/Application Support/ARINC Data Loader/licences` |
| The machine folder (read only: an administrator puts a licence for each user here) | `%ProgramData%\ARINC Data Loader\licences` | `/etc/arinc-data-loader/licences` | `/Library/Application Support/ARINC Data Loader/licences` |
| The clock file | `licence-clock.json` in the folder above your licence folder | the same | the same |

The Licence window shows the two folders of this computer. The programs read the files in them that end in
`.adllic` (a licence) and `.adlrev` (a signed list of withdrawn licences). They read in name order, with a maximum of **64 files
from each folder**. They read nothing larger than **64 KiB**. The window lists a file that is larger, or damaged,
as not valid. Such a file hides nothing else.

`ADL_SETTINGS_DIR` moves the licence folders and the clock file together with the settings. A test run then does not
read a real licence. Your licence folder becomes `licences`. The machine folder becomes `machine-licences`. The clock
file becomes `licence-clock.json`. All three are in the folder that the variable names.

## The date

The program keeps the latest time it has seen in the clock file. It also knows the date of the commit of its source, and
the issue date of a licence. It does not accept a computer clock that is more than 48 hours behind the latest of these
times. In that case the program judges the licence **Check the date**. This occurs when someone has set the clock of the
computer back.

The check finds honest mistakes. It is not a lock. The clock file is a plain file, and deleting it only makes the program
forget the time. A computer with no licence file keeps no clock file.

It is possible that a clock was much too fast in the past and that the program remembers that. Then the owner can send a licence that contains a
reset token. When you import it, the program sets the stored time back to the issue date of the licence, one
time.

A test bench can lose its clock when its power is off. It can then show **Check the date**. A licence switches nothing
off, so this changes only what the window says. The licence file stays valid.

## A licence the program cannot check

The program checks a licence against the public keys that it contains. These are the six keys of ARINC Data
Loader: four that sign licences and two that sign lists of withdrawn licences. This version cannot check a licence
that a different key made. It cannot tell such a licence from a licence for a newer version, which a key from a
newer release signed. So it shows this sentence:

**This licence needs a newer version of ARINC Data Loader. Install the latest version, then import the licence again.**

A file in a licence folder shows **Not valid** with the same sentence, and the chip says **Community**. The programs
work as they did before. A licence has no effect on the programs.

A copy of the program that has no key in its list can check no file at all, and says:

**This version of ARINC Data Loader cannot check licence files yet, so it accepts none. The Community edition works as it always did.**

A release contains the keys, so you do not see that sentence in one.

A computer with no licence file at all shows the Licence window like this:

![The Licence window with no licence file: the Community edition](../images/app-licence-none.png)

## The Support window

The **Support** window opens from a button in the Licence window. It has three cards. It copies text to the clipboard
and does nothing else. It opens no web browser and no mail program, and it sends nothing. ARINC Data Loader does not
send data itself. You select what to share.

![The Support window for a licence that includes support](../images/app-licence-support.png)

| What the licence says | Chip | Words |
| --- | --- | --- |
| It lists support and is in its term or grace period | **Support included** | Your *edition* licence includes support until *date*. Write to the support address you were given with the licence, and quote your licence number, *number*. |
| It lists support and has ended | **Support ended** | Support ended with your licence on *date*. |
| Anything else | **Community support** | No licence that includes support is installed. Read the guide first, then open an issue on the project's GitHub page. The Community edition has no support promised; the maintainer is one person. |

**Before you write** gives three lines. The first says the correct result and what occurred. The second says which
program and which operation it occurred with. The third says to add the details of this copy and the text of the
activity log.

**This copy of ARINC Data Loader** gives the lines that a person who helps you requests first. It shows them in a fixed
font, with a **Copy details** button. The lines are **Version**, **Edition**, **Licence number** (when there is one) and
**Built for** (the target system of the build).

The buttons **Copy licence number**, **Copy issues address** and **Copy project address** copy that text to the
clipboard. Each says so (for example, Licence number copied.).

## Words

A licence is a **licence file**, with a **licence number**. The licensee is the holder named in the **Licensed to** row.
The editions are **Community**, **Pro** and **Enterprise**. A licence that has stopped has **ended**. The grace period
is the time after the end during which what the licence includes continues to count.

There is no activation and no registration, and nothing to unlock. The programs say none of those words, because none
of them occurs.

## What the programs keep and send

- **Kept**: the licence files you import (a copy), the clock file, and in the program's settings which notice you
  put away. See [privacy](../privacy.md).
- **Sent**: nothing. The program reads files on this computer and does not open a connection to check a licence.

See also: [the command line](command-line.md) (`adl_licence`, and the programs' options, which do not change), [privacy](../privacy.md),
[where files go](files-and-limits.md) and [the configuration reference](configuration.md).
