# SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Puts a new portable copy of OpenLumiere in place of the running one, then
# opens it. Started by the app (update_installer_windows.cpp) right before it
# quits; runs hidden from %TEMP%.
#
#   -ProcessId  the app, which must close first
#   -App        its folder, e.g. C:\Users\me\Apps\OpenLumiere
#   -New        the new copy, unpacked next to it (same drive: moves are renames)
#   -Staging    folder holding -New, removed at the end
#
# OL_UPDATE_LAUNCH, if set, is passed to the copy it opens (the CI test uses
# --self-test, so that the copy closes by itself).
#
# Whatever fails, the user is left with a copy that opens: until the new one
# has started, the old folder is only renamed (to "<App>.old"), never deleted.
# The user's data (data\ and portable.flag) moves across with it.
param(
    [Parameter(Mandatory)][int]$ProcessId,
    [Parameter(Mandatory)][string]$App,
    [Parameter(Mandatory)][string]$New,
    [Parameter(Mandatory)][string]$Staging
)

$ErrorActionPreference = 'Stop'
$log = Join-Path $env:TEMP 'openlumiere-update.log'
$exe = 'openlumiere.exe'
$old = "$App.old"
$kept = @('data', 'portable.flag')
$Launch = @($env:OL_UPDATE_LAUNCH -split ' ' | Where-Object { $_ })

function Log([string]$message) {
    Add-Content -Path $log -Value ('{0:s} {1}' -f (Get-Date), $message) -ErrorAction SilentlyContinue
}

# Antivirus scanners and Explorer windows hold files for a moment.
function Retry([scriptblock]$action) {
    for ($i = 0; ; $i++) {
        try { & $action; return }
        catch { if ($i -ge 40) { throw }; Start-Sleep -Milliseconds 500 }
    }
}

function Start-App([string]$folder, [string[]]$arguments) {
    $path = Join-Path $folder $exe
    if ($arguments.Count -gt 0) { $process = Start-Process -FilePath $path -ArgumentList $arguments -PassThru }
    else { $process = Start-Process -FilePath $path -PassThru }
    # Without holding the handle, ExitCode stays empty once it has exited.
    $null = $process.Handle
    $process
}

function Move-Kept([string]$from, [string]$to) {
    foreach ($name in $kept) {
        $source = Join-Path $from $name
        if (Test-Path -LiteralPath $source) { Retry { Move-Item -LiteralPath $source -Destination (Join-Path $to $name) -Force } }
    }
}

# Back to the old copy: used when the new one cannot be put in place or does
# not start.
function Restore {
    if (Test-Path -LiteralPath $App) {
        Move-Kept $App $old
        Retry { Remove-Item -LiteralPath $App -Recurse -Force }
    }
    Retry { Rename-Item -LiteralPath $old -NewName (Split-Path $App -Leaf) }
}

Log "update $App from $New"
$swapped = $false
try {
    $running = Get-Process -Id $ProcessId -ErrorAction SilentlyContinue
    if ($running -and -not $running.WaitForExit(60000)) { throw 'the app did not close' }

    if (Test-Path -LiteralPath $old) { Retry { Remove-Item -LiteralPath $old -Recurse -Force } }
    Retry { Rename-Item -LiteralPath $App -NewName (Split-Path $old -Leaf) }
    $swapped = $true
    Retry { Move-Item -LiteralPath $New -Destination $App }
    Move-Kept $old $App

    # A copy that dies at once (missing DLL, blocked by antivirus) is not kept.
    $started = Start-App $App $Launch
    if ($started.WaitForExit(8000) -and $started.ExitCode -ne 0) {
        throw "the new copy exited with $($started.ExitCode)"
    }
    Retry { Remove-Item -LiteralPath $old -Recurse -Force }
    Log 'done'
} catch {
    Log "failed: $_"
    try {
        if ($swapped) { Restore }
        if (-not (Get-Process -Id $ProcessId -ErrorAction SilentlyContinue)) { Start-App $App $Launch | Out-Null }
    } catch { Log "could not restore: $_" }
    exit 1
} finally {
    if (Test-Path -LiteralPath $Staging) { Remove-Item -LiteralPath $Staging -Recurse -Force -ErrorAction SilentlyContinue }
}
