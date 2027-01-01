#!/usr/bin/env pwsh
# SPDX-License-Identifier: GPL-3.0-or-later
#requires -Version 7.0
#
# Installs, upgrades and removes the Windows installer silently, and checks what the machine looks like after each
# step. It changes the machine it runs on (Program Files, the system PATH, the Start menu), so it is for the
# release workflow's runner or a test machine, as an administrator.
#
#   Test-Installer.ps1 -Installer <arinc-data-loader-VERSION-windows-x86_64-setup-....exe> -Version <VERSION>
#
# What must hold:
#   install      /S /ADDTOPATH=1 puts the programs, the Start menu entries, the Installed apps entry and one PATH entry
#                in place, and the programs start (Test-Package.ps1 -Installed)
#   in use       while a program runs from the folder, the installer and the uninstaller stop with exit code 5 and
#                change nothing
#   upgrade      a second install keeps the PATH entry, and the companions folder, which is not the installer's
#   uninstall    nothing is left, and the PATH is what it was
#
# Exit: 0 = good, 1 = not (the reason is printed), 2 = bad invocation.

[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Installer,
    [Parameter(Mandatory)][string]$Version,
    [int]$Seconds = 300
)

$ErrorActionPreference = 'Stop'

if (-not (Test-Path -LiteralPath $Installer -PathType Leaf)) {
    [Console]::Error.WriteLine("no such installer: $Installer")
    exit 2
}
$Installer = (Resolve-Path -LiteralPath $Installer).Path
$folder = Join-Path $env:ProgramFiles 'ARINC Data Loader'
$uninstaller = Join-Path $folder 'Uninstall.exe'
# The installer is a 32-bit program, so its registry entries are in the 32-bit view.
$key = 'HKLM:\Software\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\ARINCDataLoader'
$startMenu = Join-Path $env:ProgramData 'Microsoft\Windows\Start Menu\Programs\ARINC Data Loader'
$programs = 'adl_app', 'adl_media_gen', 'adl_mock_target', 'adl_mock', 'adl_write_payloads', 'adl_make_set', 'adl_load', 'adl_licence'

# A silent installer that waits for an answer must end in a reason and not in a run that is stopped.
function Invoke-Bounded([string]$File, [string[]]$Arguments, [int]$Expected, [string]$What) {
    $watch = [System.Diagnostics.Stopwatch]::StartNew()
    $process = Start-Process -FilePath $File -ArgumentList $Arguments -PassThru
    if (-not $process.WaitForExit($Seconds * 1000)) {
        Get-CimInstance Win32_Process | Select-Object ProcessId, ParentProcessId, Name, CommandLine | Format-Table -AutoSize -Wrap | Out-Host
        & taskkill.exe /T /F /PID $process.Id | Out-Null
        throw "$What did not finish in $Seconds seconds."
    }
    if ($process.ExitCode -ne $Expected) { throw "$What exited with $($process.ExitCode), not $Expected." }
    Write-Host ("  ok    {0} (exit code {1}, {2:N0} s)" -f $What, $Expected, $watch.Elapsed.TotalSeconds)
}

function Get-PathEntries { @([Environment]::GetEnvironmentVariable('Path', 'Machine').Split(';') | Where-Object { $_ }) }

function Assert-Installed([string]$When) {
    foreach ($file in @($programs | ForEach-Object { "$_.exe" }) + 'Uninstall.exe', 'edit-path.ps1', 'LICENSE.txt', 'NOTICES.txt') {
        if (-not (Test-Path -LiteralPath (Join-Path $folder $file))) { throw "$file is missing after the $When." }
    }
    foreach ($name in 'ARINC Data Loader', 'ARINC Media Set Generator', 'ARINC Mock Target') {
        if (-not (Test-Path -LiteralPath (Join-Path $startMenu "$name.lnk"))) { throw "The Start menu has no $name after the $When." }
    }
    $entry = Get-ItemProperty -LiteralPath $key
    if ($entry.DisplayName -ne 'ARINC Data Loader' -or $entry.DisplayVersion -ne $Version) {
        throw "Installed apps shows '$($entry.DisplayName)' '$($entry.DisplayVersion)' after the $When, not 'ARINC Data Loader' '$Version'."
    }
    # "<file>" or "<file>,<index>". The file must be there, or Installed apps shows no icon.
    if (-not $entry.DisplayIcon -or -not (Test-Path -LiteralPath ($entry.DisplayIcon.Trim('"') -replace ',\d+$', '') -PathType Leaf)) {
        throw "Installed apps has no icon after the $When ('$($entry.DisplayIcon)')."
    }
    if ((Get-PathEntries) -join ';' -ne (($pathBefore + $folder) -join ';')) { throw "The PATH after the $When is not the PATH before and the install folder." }
    if (Test-Path -LiteralPath (Join-Path $folder 'path-setup.log')) { throw "The $When left path-setup.log, which says the PATH could not be changed." }
    Write-Host "  ok    the programs, the Start menu, Installed apps and the PATH after the $When"
}

$held = $null
try {
    if (Test-Path -LiteralPath $folder) { throw "$folder is there already." }
    $pathBefore = Get-PathEntries

    Invoke-Bounded $Installer @('/S', '/ADDTOPATH=1') 0 'install'
    Assert-Installed 'install'
    & (Join-Path $PSScriptRoot 'Test-Package.ps1') -Installed $folder -Icons
    if ($LASTEXITCODE -ne 0) { throw 'The installed programs do not work.' }

    $env:QT_QPA_PLATFORM = 'offscreen'
    $env:QT_QUICK_BACKEND = 'software'
    $held = Start-Process -FilePath (Join-Path $folder 'adl_mock_target.exe') -PassThru
    Start-Sleep -Seconds 4
    if ($held.HasExited) { throw 'adl_mock_target ended by itself, so nothing ran from the folder.' }
    Invoke-Bounded $Installer @('/S') 5 'upgrade while a program runs'
    # _?= keeps the uninstaller in the folder, which is how its exit code can be seen.
    Invoke-Bounded $uninstaller @('/S', "_?=$folder") 5 'uninstall while a program runs'
    if ($held.HasExited) { throw 'The installer closed a program that ran.' }
    Assert-Installed 'refusals'
    $held.Kill()
    $held.WaitForExit()

    $companion = Join-Path $folder 'companions\kept.txt'
    New-Item -ItemType Directory -Path (Split-Path $companion) | Out-Null
    Set-Content -LiteralPath $companion -Value 'kept'
    Invoke-Bounded $Installer @('/S') 0 'upgrade'
    Assert-Installed 'upgrade'
    if (-not (Test-Path -LiteralPath $companion)) { throw 'The upgrade removed the companions folder.' }
    Remove-Item -LiteralPath (Split-Path $companion) -Recurse

    # The uninstaller copies itself to a temporary folder and returns at once.
    Invoke-Bounded $uninstaller @('/S') 0 'uninstall'
    $deadline = (Get-Date).AddSeconds($Seconds)
    while ((Test-Path -LiteralPath $folder) -and (Get-Date) -lt $deadline) { Start-Sleep -Seconds 1 }
    if (Test-Path -LiteralPath $folder) {
        Get-ChildItem -LiteralPath $folder -Recurse | Select-Object -First 20 FullName | Out-Host
        throw "$folder is still there after the uninstall."
    }
    if (Test-Path -LiteralPath $key) { throw 'Installed apps still has an entry.' }
    if (Test-Path -LiteralPath $startMenu) { throw 'The Start menu still has a folder.' }
    if ((Get-PathEntries) -join ';' -ne ($pathBefore -join ';')) { throw 'The PATH is not what it was before the install.' }
    Write-Host '  ok    the uninstall left nothing behind'
} catch {
    Write-Host "  FAIL  $($_.Exception.Message)" -ForegroundColor Red
    if ($held -and -not $held.HasExited) { $held.Kill() }
    exit 1
}
Write-Host "$(Split-Path $Installer -Leaf): good"
