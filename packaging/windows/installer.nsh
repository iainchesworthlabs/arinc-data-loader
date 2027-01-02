; SPDX-License-Identifier: GPL-3.0-or-later
;
; What the Windows installer does besides copying files. CPack's NSIS template includes this file
; and calls its functions (packaging/windows/installer.cmake):
;
;   - it stops when a program of ours runs from the install folder. Windows cannot replace a program
;     that runs, and closing the loader for the person could cut off a load to a target. A silent
;     install or uninstall ends with exit code 5;
;   - it runs vc_redist.x64.exe, the Microsoft C++ runtime that the programs need;
;   - it offers to add the folder to the PATH of the machine: a page with a box that is not ticked,
;     and the switch /ADDTOPATH=1 for a silent install. The uninstaller takes the folder out again.
;
; An upgrade runs the uninstaller of the earlier version with /ADLUPGRADE=1 (nsis-template.cmake).
; Only that switch makes an uninstall keep the PATH entry. If the upgrade is then cancelled, or fails,
; the installer takes the entry out itself.
;
; CPack's own PATH code is not used: it keeps the PATH in an NSIS string, which stops at 1024
; characters. edit-path.ps1 works on the registry value.

!ifndef ADL_TEMPLATE_PASSES_UPGRADE_SWITCH
  !error "This installer was not built from the template that passes /ADLUPGRADE=1 (packaging/windows/nsis-template.cmake). Check CPACK_MODULE_PATH."
!endif

; The details that Windows shows for the installer. NSIS writes them in the uninstaller too. VERSION is the version of the
; package (CPack's template), and the number cannot hold the "-rc.1" of a pre-release.
!searchparse "${VERSION}-" "" ADL_VERSION_NUMBERS "-"
VIProductVersion "${ADL_VERSION_NUMBERS}.0"
VIAddVersionKey "ProductName" "ARINC Data Loader"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "FileDescription" "Setup of ARINC Data Loader"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "CompanyName" "Iain Chesworth Labs"
VIAddVersionKey "LegalCopyright" "Free software under the GNU General Public License, version 3 or later"

!include "nsDialogs.nsh"
!include "LogicLib.nsh"
!include "FileFunc.nsh"
!include "WinMessages.nsh"

!insertmacro GetParameters
!insertmacro GetOptions
!insertmacro un.GetParameters
!insertmacro un.GetOptions

!define ADL_UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\${ADL_REGISTRY_KEY}"

Var AdlPathWanted
Var AdlPathCheckbox
Var AdlIsUpgrade      ; 1 in an uninstaller that an installer started for an upgrade
Var AdlUpgradeFolder  ; the folder of the version that this installer uninstalled, or empty

; ---- a program that runs ---------------------------------------------------------------------------

; Puts the name in $R8 when that program runs from the folder $R9: a program that runs cannot be
; opened for writing. Nothing is written.
!macro AdlCheckProgram name
  ${If} ${FileExists} "$R9\${name}"
    ClearErrors
    FileOpen $R7 "$R9\${name}" a
    ${If} ${Errors}
      StrCpy $R8 "${name}"
    ${Else}
      FileClose $R7
    ${EndIf}
  ${EndIf}
!macroend

; The folder to check is on the stack.
!macro AdlDefineRequireClosed un
Function ${un}AdlRequireClosed
  Exch $R9
  Push $R8
  Push $R7
again:
  StrCpy $R8 ""
  !insertmacro AdlCheckProgram "adl_app.exe"
  !insertmacro AdlCheckProgram "adl_media_gen.exe"
  !insertmacro AdlCheckProgram "adl_mock_target.exe"
  !insertmacro AdlCheckProgram "adl_mock.exe"
  !insertmacro AdlCheckProgram "adl_write_payloads.exe"
  !insertmacro AdlCheckProgram "adl_make_set.exe"
  !insertmacro AdlCheckProgram "adl_load.exe"
  !insertmacro AdlCheckProgram "adl_licence.exe"
  ${If} $R8 != ""
    MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "$R8 is running from $R9, so its files cannot be changed.$\r$\n$\r$\nIf it is loading a target, let it finish. Close it, then press Retry." /SD IDCANCEL IDRETRY again
    SetErrorLevel 5
    Abort "$R8 is running from $R9. Nothing was changed."
  ${EndIf}
  ClearErrors
  Pop $R7
  Pop $R8
  Pop $R9
FunctionEnd
!macroend
!insertmacro AdlDefineRequireClosed ""
!insertmacro AdlDefineRequireClosed "un."

; ---- the C++ runtime -------------------------------------------------------------------------------

; Exit code 0: installed or already there. 3010: installed, Windows wants a restart. 1638: a newer one
; is there. The uninstaller leaves the runtime, because other programs use it.
Function AdlInstallRuntime
  Push $0
  ${If} ${FileExists} "$INSTDIR\vc_redist.x64.exe"
    DetailPrint "Installing the Microsoft Visual C++ runtime."
    ExecWait '"$INSTDIR\vc_redist.x64.exe" /install /quiet /norestart' $0
    DetailPrint "Microsoft Visual C++ runtime: exit code $0."
    ${If} $0 == 3010
      SetRebootFlag true
    ${ElseIf} $0 != 0
    ${AndIf} $0 != 1638
      MessageBox MB_OK|MB_ICONEXCLAMATION "ARINC Data Loader is installed, but the Microsoft Visual C++ runtime is not (code $0). The programs may not start.$\r$\n$\r$\nRun $INSTDIR\vc_redist.x64.exe to try again." /SD IDOK
    ${EndIf}
  ${EndIf}
  ClearErrors
  Pop $0
FunctionEnd

; ---- the PATH --------------------------------------------------------------------------------------

; Runs edit-path.ps1. $0 is its exit code afterwards. The installer is a 32-bit program, so it reaches
; the 64-bit PowerShell through Sysnative. An inherited PSModulePath (from PowerShell 7) is cleared.
!macro AdlRunEditPath script action folder log
  ExecWait '"$WINDIR\Sysnative\cmd.exe" /C set "PSModulePath=" & "$WINDIR\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "${script}" -Action ${action} -Directory "${folder}" > "${log}" 2>&1' $0
!macroend

!macro AdlTellPathChanged
  SendMessage ${HWND_BROADCAST} ${WM_WININICHANGE} 0 "STR:Environment" /TIMEOUT=5000
!macroend

Function AdlPathSwitch
  Push $0
  Push $1
  ${GetParameters} $0
  ${GetOptions} $0 "/ADDTOPATH=" $1
  ${If} $1 == "1"
    StrCpy $AdlPathWanted 1
  ${Else}
    StrCpy $AdlPathWanted 0
  ${EndIf}
  ClearErrors
  Pop $1
  Pop $0
FunctionEnd

Function AdlPathPageCreate
  Call AdlPathSwitch
  !insertmacro MUI_HEADER_TEXT "Command line" "Lets you run the command-line programs from any terminal."
  nsDialogs::Create 1018
  Pop $0
  ${If} $0 == error
    Abort
  ${EndIf}

  ${NSD_CreateCheckbox} 0 0 100% 12u "Add ARINC Data Loader to the PATH for all users"
  Pop $AdlPathCheckbox
  ${If} $AdlPathWanted == 1
    ${NSD_Check} $AdlPathCheckbox
  ${EndIf}

  ${NSD_CreateLabel} 12u 18u 94% 48u "This puts the install folder at the end of the system PATH, so that adl_load, adl_mock and the other command-line programs run from any terminal that you open afterwards. Nothing else in the PATH changes. The uninstaller takes the folder out again. For a silent install, use /S /ADDTOPATH=1."
  Pop $0
  nsDialogs::Show
FunctionEnd

Function AdlPathPageLeave
  ${NSD_GetState} $AdlPathCheckbox $0
  ${If} $0 == ${BST_CHECKED}
    StrCpy $AdlPathWanted 1
  ${Else}
    StrCpy $AdlPathWanted 0
  ${EndIf}
FunctionEnd

; Installs the script (the uninstaller uses it) and, when chosen, adds the folder.
Function AdlInstallPath
  Push $0
  ${If} $AdlPathWanted == ""
    Call AdlPathSwitch
  ${EndIf}

  SetOutPath "$INSTDIR"
  File "${__FILEDIR__}\edit-path.ps1"

  ; The remover in CPack's template reads this value, and must not touch the PATH.
  WriteRegStr SHCTX "${ADL_UNINSTALL_KEY}" "DoNotAddToPath" "1"

  ${If} $AdlPathWanted == 1
    DetailPrint "Adding $INSTDIR to the PATH."
    !insertmacro AdlRunEditPath "$INSTDIR\edit-path.ps1" "Add" "$INSTDIR" "$INSTDIR\path-setup.log"
    ${If} $0 == 0
      Delete "$INSTDIR\path-setup.log"
      !insertmacro AdlTellPathChanged
    ${Else}
      MessageBox MB_OK|MB_ICONEXCLAMATION "ARINC Data Loader is installed, but its folder was not added to the PATH (code $0). The PATH was not changed.$\r$\n$\r$\nThe reason is in $INSTDIR\path-setup.log" /SD IDOK
    ${EndIf}
  ${EndIf}
  Pop $0
FunctionEnd

; Takes the PATH entry of the folder $R0 out, with this installer's own copy of the script.
Function AdlForgetPath
  Push $0
  InitPluginsDir
  File "/oname=$PLUGINSDIR\edit-path.ps1" "${__FILEDIR__}\edit-path.ps1"
  !insertmacro AdlRunEditPath "$PLUGINSDIR\edit-path.ps1" "Remove" "$R0" "$PLUGINSDIR\path-setup.log"
  !insertmacro AdlTellPathChanged
  Pop $0
FunctionEnd

; ---- the end of an upgrade -------------------------------------------------------------------------

; Done: when the new version went to another folder, the PATH entry of the old one is of no use.
Function AdlUpgradeDone
  Push $R0
  StrCpy $R0 $AdlUpgradeFolder
  StrCpy $AdlUpgradeFolder ""
  ${If} $R0 != ""
  ${AndIf} $R0 != $INSTDIR
    Call AdlForgetPath
  ${EndIf}
  Pop $R0
FunctionEnd

; Windows keeps the icon of a program in a cache. Without this an upgrade can go on showing the earlier one.
Function AdlRefreshIcons
  ${RefreshShellIcons}
FunctionEnd

; Cancelled or failed after the earlier version was uninstalled: its PATH entry goes too, and its
; uninstaller, which could not delete itself.
Function AdlUndoUpgrade
  Push $R0
  StrCpy $R0 $AdlUpgradeFolder
  StrCpy $AdlUpgradeFolder ""
  ${If} $R0 != ""
    Call AdlForgetPath
    Delete "$R0\Uninstall.exe"
    RMDir "$R0"
  ${EndIf}
  Pop $R0
FunctionEnd

Function AdlOnUserAbort
  Call AdlUndoUpgrade
FunctionEnd

Function .onInstFailed
  Call AdlUndoUpgrade
FunctionEnd

; ---- the uninstaller -------------------------------------------------------------------------------

Function un.AdlReadUpgrade
  Push $0
  Push $1
  StrCpy $AdlIsUpgrade ""
  ${un.GetParameters} $0
  ${un.GetOptions} $0 "/ADLUPGRADE=" $1
  ${If} $1 == "1"
    StrCpy $AdlIsUpgrade 1
  ${EndIf}
  ClearErrors
  Pop $1
  Pop $0
FunctionEnd

Function un.AdlRemovePath
  Push $0
  ${If} $AdlIsUpgrade != 1
  ${AndIf} ${FileExists} "$INSTDIR\edit-path.ps1"
    DetailPrint "Taking $INSTDIR out of the PATH."
    !insertmacro AdlRunEditPath "$INSTDIR\edit-path.ps1" "Remove" "$INSTDIR" "$INSTDIR\path-setup.log"
    ${If} $0 == 0
      !insertmacro AdlTellPathChanged
    ${Else}
      MessageBox MB_OK|MB_ICONEXCLAMATION "The folder $INSTDIR could not be taken out of the PATH (code $0). You can take it out in the environment variables of the system." /SD IDOK
    ${EndIf}
  ${EndIf}
  ; CPack's list of installed files does not hold these two.
  Delete "$INSTDIR\path-setup.log"
  Delete "$INSTDIR\edit-path.ps1"
  ClearErrors
  Pop $0
FunctionEnd
