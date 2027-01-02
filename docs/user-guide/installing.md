# Installing and starting the programs

## Getting the programs

Each [release on GitHub](https://github.com/iainchesworthlabs/arinc-data-loader/releases) has portable packages. From
1.0.0-rc.2, it also has installers for Windows and Linux. All of them hold the same programs and the Qt files that the
programs use. Select one:

- **An installer** puts the programs on the computer for all its users, with menu entries. It must have an
  administrator. [Installers](#installers) describes what it does.
- **A portable package** is a folder that you unpack. It changes nothing else on the computer, and an administrator is not
  necessary.

### Installers

| System | Installer | To install |
| --- | --- | --- |
| Windows (x86-64) | `arinc-data-loader-<version>-windows-x86_64-setup-testsigned.exe` | Run it. Then open **ARINC Data Loader** from the Start menu |
| Debian 13, Ubuntu 24.04 or newer (x86-64) | `arinc-data-loader_<version>-1_amd64.deb` | `sudo apt install ./arinc-data-loader_<version>-1_amd64.deb` |
| Fedora and Red Hat (x86-64, glibc 2.38 or newer) | `arinc-data-loader-<version>-1.x86_64.rpm` | `sudo dnf install ./arinc-data-loader-<version>-1.x86_64.rpm` |

The names of the Linux packages of a pre-release are slightly different: `arinc-data-loader_1.0.0.rc.4-1_amd64.deb` and
`arinc-data-loader-1.0.0-0.rc.4.x86_64.rpm`. In 1.0.0-rc.4 and earlier, the name of the Windows installer does not have
`-setup`: `arinc-data-loader-1.0.0-rc.4-windows-x86_64-testsigned.exe`. For macOS, use the disk image below.

**The Windows installer:**

- puts the programs in `C:\Program Files\ARINC Data Loader`, and adds Start menu entries and an entry in *Installed apps*
- installs the Microsoft Visual C++ runtime that the programs use
- can add the folder to the system PATH, so that you can run `adl_load` and the other command-line programs from any
  terminal. The box is not ticked by default.

To upgrade, run the installer of the new version. It removes the earlier version first and keeps the PATH entry. Your settings, licence
and downloads stay. The installer does not close a program for you, because that could stop a load. If a
program runs from the folder, the installer asks you to close it. To remove the programs, use *Installed apps*.

For an unattended install, run the installer with `/S`. Add `/ADDTOPATH=1` for the PATH entry. `/D=<folder>` selects a
different folder. It must be the last option, with no quotation marks. The exit code is 5 if a program runs from the folder, and then nothing
changes. For an unattended uninstall, run `Uninstall.exe /S` from the folder.

**The Linux packages** put the programs in `/opt/arinc-data-loader`, with links in `/usr/bin`, launcher entries and
icons. They use their own Qt. The package manager installs the other libraries. To remove the programs, use
`sudo apt remove arinc-data-loader` or `sudo dnf remove arinc-data-loader`. The packages come from the release page and not from a package
repository, so the system does not update them.

### Portable packages

| System | Package | To start |
| --- | --- | --- |
| Windows (x86-64) | `arinc-data-loader-<version>-windows-x86_64-testsigned.zip` | Unpack the folder. Double-click `adl_app.exe` (or `adl_media_gen.exe`, `adl_mock_target.exe`). If Windows says that `MSVCP140.dll` or `VCRUNTIME140.dll` is missing, run `vc_redist.x64.exe` from the folder one time |
| Linux (x86-64, glibc 2.38 or newer) | `arinc-data-loader-<version>-linux-x86_64.tar.gz` | Unpack the archive. Run `bin/adl_app`. The archive also has `.desktop` files and icons for a launcher |
| macOS 14.4 or newer (Apple silicon) | `arinc-data-loader-<version>-macos-arm64.dmg` | Open the disk image. Drag the applications onto the `Applications` link. The command-line programs are in the `tools` folder of the image |

### What the packages must have

**The Linux packages must have glibc 2.38 and the C++ library of GCC 13, or newer versions of the two.** The package
has its own Qt, but it uses the C library and the C++ library of the system. Ubuntu 24.04, Debian 13, Fedora 39 and
newer releases have them. Ubuntu 22.04 and Debian 12 do not: the programs exit immediately with a message such as
``version `GLIBC_2.38' not found``. The project checked this on Ubuntu 22.04 and Ubuntu 26.04. On an older system,
build the programs from the source code.

The packages are **not signed for the store of an operating system**. Windows SmartScreen, macOS Gatekeeper and equivalent
checks can warn you the first time a program starts. The reason is that the project has no certificate that they trust.
On Windows 10 and 11, SmartScreen says "Windows protected your PC" for a package that you downloaded with a browser.
Press *More info*, then *Run anyway*.
You can check a download with these other items: a PGP signature, a checksum list, a build attestation and a bill of
materials. [Verifying a release](../verifying-releases.md) describes these checks. If the warning matters to you, do the
checks before the first start.

You can also build the programs from the source code. Build them one time, on the computer that will use them.
[Building](../building.md) lists the necessary tools (CMake, Ninja, a C++23 compiler and the Qt 6.12 libraries) and gives the
commands. For work, use a Release build: `windows-msvc-release` on Windows, `linux-gcc-release` on Linux and
`macos-clang-release` on a Mac. The Debug builds are for developers. On Windows, the Debug builds cannot open the file
dialogs of the system (see [Building](../building.md#presets)).

A build puts these programs in `build/<preset>/bin`. A package has the same 8 programs:

| File | Program |
| --- | --- |
| `adl_app` | ARINC Data Loader |
| `adl_media_gen` | ARINC Media Set Generator |
| `adl_mock_target` | ARINC Mock Target |
| `adl_write_payloads` | A command-line tool that writes sample media sets to a folder. You can use the sets to try other loaders |
| `adl_mock` | A command-line mock target with no window. You can use it in test rigs and CI jobs |
| `adl_make_set` | A command-line tool that makes a media set from a description file. It also checks a media set and says what the set holds |
| `adl_load` | A command-line program that runs one operation on one target with no window. With `serve`, it runs some operations at the same time. Scripts and other programs use it |
| `adl_licence` | A command-line tool that shows the licence on this computer. It also imports or removes a licence file ([Your licence and edition](licence.md#with-the-command-line)) |

A build from the current source also makes `adl_target`, an example of a target. No release package holds it. See
[The command adl_target](../target-command.md).

On Windows, the build copies the Qt libraries adjacent to the programs. You can start each program from all folders.
Double-click the program, or run it from a shell. A Linux build finds Qt where the build found it. The Linux package
has its own Qt. On a Mac, the programs are application bundles that contain Qt.

When you start a program, its window opens. The programs accept one option, `--smoke-test`. The option draws the first
frame, prints `smoke-test: first frame drawn` and exits with code 0. It is not necessary for you.

`adl_write_payloads`, `adl_mock`, `adl_make_set`, `adl_load` and `adl_licence` are command-line programs. See
[Sample media sets](choose-a-media-set.md#sample-media-sets), [Command line and exit codes](command-line.md#adl_mock),
[its section on adl_make_set](command-line.md#adl_make_set), [its section on adl_load](command-line.md#adl_load) and
[the licence command](command-line.md#adl_licence). `adl_mock`, `adl_make_set` and `adl_load` keep no settings.
`adl_licence` has no settings of its own.

Each program with a window keeps its settings in the per-user settings store of the system. To keep the settings in a
folder, set the environment variable `ADL_SETTINGS_DIR` to that folder. You can do this when the programs run from a
USB drive, for example. See [Where files go](files-and-limits.md#where-files-go). When you close the window, the
program ends. If the loader is busy, it asks first (see [the
loader](loader.md#closing-the-window-during-an-operation)).

## The first time you start each program

**The loader** opens on a *first-run* screen. The screen has:

- a short statement of what the window does
- a button **Start loading** that opens the workbench
- a second button **Choose a media set...** that opens the workbench and the folder chooser together
- a folded **Defaults** section (**Set up defaults**) where you can type a default target address, a default
  `THW_ID_POS` and a download folder

You can change all of these subsequently in [Preferences](preferences.md). You see the first-run screen one time. Each
subsequent start goes straight to the workbench.

![The loader's first-run screen](../images/app-first-run.png)

**The generator and the mock target** open directly on their only window.

## What the firewall asks

The programs communicate over UDP. The first time a program listens on the network, the firewall of the operating
system can stop and ask you if you accept the program. The firewall asks the questions and you give the answers. The
programs do not change a firewall setting.

The helper scripts in this section (`tools/network-access/`) are in the source
tree. They are not in a release package. Get them from the repository at the tag of the release that you use. This
table shows what each program opens:

| Program | Listens on | When |
| --- | --- | --- |
| Mock target | UDP 1001 (FIND) and 59 (the loader's requests). Then a port of 40000 or higher for each transfer | while it is *SERVING* |
| Loader | UDP 1001 during a FIND. Its **control port** (59 unless you change it in [Preferences](preferences.md)). A port that the system picks for each transfer | only while it is busy |
| Generator | nothing | no |

A target on a different computer contacts the ports of the loader. Because of this, the computer of the loader must
let those datagrams in. A transfer selects its ports when it starts (TFTP, RFC 1350). For this reason, the helper
scripts below open the firewall for a *program* and not a list of port numbers.

### The demonstration needs no prompt

When the loader and the mock target run on the same computer, all data stays on the computer. Do these steps:

1. Tick **This computer only (127.0.0.1)** in the *Ports* block of the mock target.
2. Press **Start**.
3. Type `127.0.0.1` as the target address of the loader.

Then the mock target binds 127.0.0.1 and not each interface. If the target of the loader is a loopback address, the
loader does the same for its own sockets.

On Windows, a program that listens on no network interface causes no firewall prompt. The project checked this by
starting a program from 2 new folders. The bind to 0.0.0.0 made Windows make a rule. The bind to 127.0.0.1 did not.

For this reason, an unattended run of the programs does not stop on a prompt that nobody answers. A loader on a *different*
computer cannot communicate with a mock target when this box is ticked. For that case, untick the box.

### Windows

**What you see.** Windows Defender Firewall can show "Allow *adl_mock_target* to communicate on these networks?" It
shows this question when a program at a new path listens on a non-loopback address for the first time. Each new folder
is a new path. Examples are a different build, a copy of the programs and the same programs after a move.

Windows 10 shows 2 boxes, *Private networks* and *Public networks*, and ticks *Public networks* by default. For a loader
on a private network, untick *Public networks* and tick *Private networks*, or better, press *Cancel* and make the
narrow rule below. Windows 11 shows no boxes, and *Allow* opens the two types of network. While the prompt waits for an
answer, Windows adds rules that block the program on the public networks.

If you press *Allow access*, Windows makes an inbound rule for that path only. The rule is for **TCP and UDP, any
port, on the private and public networks**. This rule gives more access than is necessary for the programs. The window stays in front of
other programs until you answer it.

**Make the narrow rule first.** The script `tools/network-access/windows/adl_firewall.ps1` makes one rule for each
program path. The rule accepts inbound **UDP only**, on the **Private** profile only, from the **local subnet** only.
Open PowerShell as administrator (right-click, *Run as administrator*). Run the script with the folder that holds the
programs:

```powershell
.\tools\network-access\windows\adl_firewall.ps1 -BinDir .\build\windows-msvc-release\bin
```

| Command | Does |
| --- | --- |
| `... -BinDir <folder>` | Adds (or replaces) the rule of each program in the folder |
| `... -Action Show` | Lists each inbound rule that names a program, and also the broad rules that the prompt made. An administrator is not necessary |
| `... -Action Remove -BinDir <folder>` | Removes the rules that this script made for that folder |
| `... -WhatIf` | Shows the changes that the script will make. It does not make them |
| `-Profile Private,Public`, `-RemoteAddress Any` | Widens the rule. The defaults are the safe values |

The default rule does not cover a network that Windows calls *Public*. The script tells you if your current network is a
*Public* network. To fix this, make the network *Private* (Settings, Network and internet). Or increase the range of the rule and accept
the effect. You can remove the rules that the prompt made in *Windows Defender Firewall with Advanced Security*
(`wf.msc`), in *Inbound Rules*. To list the rules, use `-Action Show`.

**An administrator is not necessary for ports 59 and 1001 on Windows.** A usual account can bind each port, and Windows shows no UAC
prompt (checked). If a port fails with *permission denied* on Windows, the system reserves that port. The command
`netsh interface ipv4 show excludedportrange protocol=udp` lists the reserved ports. Select a different port.

### Linux

In the commands below, `build/linux-gcc-release/bin` is the folder where a build from source puts the programs. In the
release package, the programs are in `bin/` (`bin/adl_app`, `bin/adl_mock_target`).

**Ports below 1024.** Linux lets only root (or a program with the `CAP_NET_BIND_SERVICE` capability) bind ports below
1024. The mock target must have ports 59 and 1001. The loader must have its control port, which is **59 by default**. On
a usual account, the loader fails at the start of an operation. To fix this, do one of these options (the project
checked options 1 and 2 on Ubuntu 26.04):

1. **Give the programs the capability.** Do this one time for each file, as root. Nothing else changes:

   ```bash
   sudo setcap cap_net_bind_service=+ep build/linux-gcc-release/bin/adl_mock_target
   sudo setcap cap_net_bind_service=+ep build/linux-gcc-release/bin/adl_app
   ```

   `getcap` shows the capability. `setcap -r` removes it. A new build replaces the file, and the capability is lost
   with it. After you build again, repeat the commands.

   The programs of the release package find the Qt libraries in the `lib/` folder of the package, through a path
   relative to the program. The project did not check if this path works for a program that has a capability. Try it
   before you rely on it. The capability has no effect on a filesystem that you mount with `nosuid` (many `/tmp`
   mounts). The build folder is usually satisfactory.

   The system also ignores `LD_LIBRARY_PATH` for such a program. The system does not find a Qt that is available only
   through that variable. Install Qt where the dynamic linker of the system looks, or record its folder in the RPATH of
   the program.
2. **Lower the limit for the full computer.** Then all users can bind ports of 59 or higher:

   ```bash
   echo 'net.ipv4.ip_unprivileged_port_start=59' | sudo tee /etc/sysctl.d/60-adl-ports.conf
   sudo sysctl --system
   ```

   To cancel the change, delete the file. Then run `sudo sysctl --system`. This change applies to the full system.
3. **Use a higher port for the loader.** Set the *Control port* of the loader to 5900 (Preferences). The target
   continues to use port 59. Because of this, a mock target must have option 1 or 2.

**What the mock target says.** If the mock target cannot bind a port, it stays *STOPPED* and shows
`the FIND port could not be bound: port 1001: permission denied (a port below 1024 may need extra
privilege; see Troubleshooting)`. The dialog of the loader reads "The loader could not use the network or
its port...". The log line of the loader ends with `(permission denied)`.

**The Linux firewall.** Most desktops have no firewall that blocks the programs. If `ufw` is on, let your local
network in with a command such as `sudo ufw allow from 192.168.1.0/24 proto udp`. Use your own subnet. If you use
`firewalld`, put the subnet in a trusted zone. The project did not try these two methods with these programs.

**AppArmor.** On Ubuntu, Debian and SUSE, a profile can limit each program to the necessary actions. These actions
are: draw a window, keep its settings, use UDP, bind a low port and access the user's own files. The profile of the
generator has no network access.

The script `tools/network-access/linux/install_apparmor.sh` writes the 3 profiles for a
build folder. It loads the profiles in **complain** mode. In this mode, nothing is blocked. The system logs each
action that the profile refuses:

```bash
sudo tools/network-access/linux/install_apparmor.sh \
    --bin-dir "$PWD/build/linux-gcc-release/bin" --qt-dir ~/Qt/6.12.0/gcc_64
# use the programs through a whole session, then read what would have been denied:
sudo aa-logprof              # or: sudo journalctl -k | grep 'apparmor="ALLOWED"'
# when it is quiet, enforce (the same command with --enforce), or take them away:
sudo tools/network-access/linux/install_apparmor.sh --remove
```

The option `--print` shows the completed profile and checks that `apparmor_parser` accepts it. It installs nothing.
Put your changes in `/etc/apparmor.d/local/adl_app` (or `adl_mock_target`, `adl_media_gen`). A new installation keeps
these files.

The profiles let a program write in all parts of these folders: the home folder of the user, `/media`, `/run/media`,
`/mnt` and `/tmp`. The reason is that the operator selects where media sets and downloads go. To narrow this, edit the
`owner @{HOME}/** rwk,` lines of the template to the folders that you use. The project **parsed, installed and removed**
the profiles on Ubuntu 26.04 on WSL 2. The kernel of WSL 2 has no AppArmor, so the project did **not enforce** the
profiles against a running program. Do the complain-mode session above before you trust the profiles.

**SELinux.** A program that you start from your own session runs in the unconfined domain. SELinux changes nothing for
that program.

A confined domain (for example a service that you wrote, or a container) must have a label on the port.
Use `sudo semanage port -a -t <type> -p udp 59` (and 1001). A denial shows in the output of
`sudo ausearch -m avc -ts recent`. The project ships no SELinux policy.

### macOS

**The application firewall** (System Settings, Network, Firewall) shows "Do you want the application
*adl_mock_target* to accept incoming network connections?" It shows this question when the firewall is on and a
program starts to listen. This applies to a program that no trusted developer signed. Answer *Allow*. Or register
the programs before they start, with `sudo tools/network-access/macos/adl_macos_firewall.sh add <each .app>`
(`status` lists them). The firewall does not filter loopback traffic, so the setting of the demonstration prevents
the question.

**Ports below 1024.** Since macOS 10.14, a program can bind a low port without root, but only to *all* interfaces
(0.0.0.0). A bind of a low port to a single address such as 127.0.0.1 is possibly permitted only for root. For this reason, on a Mac the
**This computer only** setting of the mock target can fail with *permission denied* on ports 59 and 1001. Do not
set it, or run the mock target as root.

These 2 macOS statements come from the documentation of Apple and from reports of other projects. This project did **not
try them** on a Mac.

## Windows that remember

Each program remembers its window size and position between runs. The loader also remembers its
[Preferences](preferences.md), the last media set folder and the last target. The place where the system keeps this data
is different for each system (on Windows, the registry in `HKEY_CURRENT_USER\Software\iainchesworthlabs\`). See
[Where files go](files-and-limits.md#where-files-go).

## The colours

The windows use the light or dark setting of the desktop. There is no switch in the programs. See
[Languages and colour](languages-and-colour.md).

Next: [the demonstration](demonstration.md).
