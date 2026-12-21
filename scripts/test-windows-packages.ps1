param([string]$LegacyInstaller = "")
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$root = Split-Path -Parent $PSScriptRoot
$work = Join-Path $env:RUNNER_TEMP ("RenameX-test-" + [Guid]::NewGuid().ToString('N'))
$portable = Join-Path $work 'portable'
$installed = Join-Path $work 'installed'
$oldPath = $env:PATH
$oldQtPluginPath = $env:QT_PLUGIN_PATH
$oldQpaPlatformPluginPath = $env:QT_QPA_PLATFORM_PLUGIN_PATH
function Invoke-CheckedProcess([string]$File, [string[]]$Arguments, [string]$Directory) {
    $p = Start-Process -FilePath $File -ArgumentList $Arguments -WorkingDirectory $Directory -PassThru
    if (!$p.WaitForExit(180000)) {
        Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
        throw "Process timed out: $File"
    }
    if ($p.ExitCode -ne 0) { throw "Process failed: $File (exit $($p.ExitCode))" }
}
try {
    New-Item -ItemType Directory -Force $work | Out-Null
    Expand-Archive -Path (Join-Path $root 'out/RenameX-windows-x64.zip') -DestinationPath $portable
    $env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"
    Remove-Item Env:QT_PLUGIN_PATH,Env:QT_QPA_PLATFORM_PLUGIN_PATH -ErrorAction SilentlyContinue
    foreach ($file in @('RenameX.exe','Qt6Core.dll','Qt6Widgets.dll','platforms/qwindows.dll','sqldrivers/qsqlite.dll')) {
        if (!(Test-Path (Join-Path $portable $file))) { throw "Portable missing $file" }
    }
    Invoke-CheckedProcess (Join-Path $portable 'RenameX.exe') @('--smoke-test','--language=en','--expect-language=en') $portable
    Invoke-CheckedProcess (Join-Path $portable 'RenameX.exe') @('--smoke-test','--language=fa','--expect-language=fa','--dark') $portable
    foreach ($lang in @('english','farsi')) {
        $expected = if ($lang -eq 'farsi') { 'fa' } else { 'en' }
        $installed = Join-Path $work $lang
    Invoke-CheckedProcess (Join-Path $root 'out/RenameX-Setup-x64.exe') @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART','/SP-','/TASKS=sendtoicon',("/LANG=" + $lang),("/DIR=" + '"' + $installed + '"')) $work
    $shortcut = Join-Path ([Environment]::GetFolderPath('SendTo')) 'RenameX.lnk'
    if (!(Test-Path $shortcut)) { throw 'Explorer Send to shortcut missing' }
    if (!(Test-Path (Join-Path $installed 'installer-language.ini'))) { throw 'Installer language preference missing' }
    Invoke-CheckedProcess (Join-Path $installed 'RenameX.exe') @('--smoke-test',("--expect-language=" + $expected)) $installed
    $uninstaller = Get-ChildItem -LiteralPath $installed -Filter 'unins*.exe' | Select-Object -First 1
    if (!$uninstaller) { throw 'Uninstaller missing' }
    Invoke-CheckedProcess $uninstaller.FullName @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART') $work
    # Inno Setup may delegate uninstall to a temporary child process.
    $deadline = (Get-Date).AddSeconds(30)
    while ((Test-Path (Join-Path $installed 'RenameX.exe')) -and (Get-Date) -lt $deadline) { Start-Sleep -Milliseconds 250 }
    if (Test-Path (Join-Path $installed 'RenameX.exe')) { throw 'Executable was not uninstalled' }
    if (Test-Path $shortcut) { throw 'Explorer shortcut was not removed' }
    }

    if ($LegacyInstaller) {
        if ((Get-FileHash -LiteralPath $LegacyInstaller -Algorithm SHA256).Hash.ToLower() -ne '5a53121833eae87045a9b26d48af686e814d993e3b1772701511fd241fe911d1') { throw 'Previous installer hash mismatch' }
        $installed = Join-Path $work 'upgrade'
        $legacyShortcut = Join-Path ([Environment]::GetFolderPath('SendTo')) 'NameGenie.lnk'
        $renamedShortcut = Join-Path ([Environment]::GetFolderPath('SendTo')) 'RenameX.lnk'
        $params = @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART','/SP-','/TASKS=sendtoicon','/LANG=english',("/DIR=" + '"' + $installed + '"'))
        Invoke-CheckedProcess $LegacyInstaller $params $work
        if (!(Test-Path (Join-Path $installed 'NameGenie.exe')) -or !(Test-Path $legacyShortcut)) { throw 'Legacy installation missing' }
        # Keep previous application directory; install with identical AppId, without forcing /DIR.
        Invoke-CheckedProcess (Join-Path $root 'out/RenameX-Setup-x64.exe') @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART','/SP-','/TASKS=sendtoicon','/LANG=farsi') $work
        if (Test-Path (Join-Path $installed 'NameGenie.exe')) { throw 'Legacy executable remained after upgrade' }
        if (Test-Path $legacyShortcut) { throw 'Legacy Send To shortcut remained after upgrade' }
        if (!(Test-Path (Join-Path $installed 'RenameX.exe')) -or !(Test-Path $renamedShortcut)) { throw 'Upgrade location or Send To shortcut incorrect' }
        Invoke-CheckedProcess (Join-Path $installed 'RenameX.exe') @('--smoke-test','--expect-language=fa') $installed
        $uninstaller = Get-ChildItem -LiteralPath $installed -Filter 'unins*.exe' | Select-Object -First 1
        if (!$uninstaller) { throw 'Upgrade uninstaller missing' }
        Invoke-CheckedProcess $uninstaller.FullName @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART') $work
        $deadline = (Get-Date).AddSeconds(30)
        while ((Test-Path (Join-Path $installed 'RenameX.exe')) -and (Get-Date) -lt $deadline) { Start-Sleep -Milliseconds 250 }
        if ((Test-Path (Join-Path $installed 'RenameX.exe')) -or (Test-Path $renamedShortcut)) { throw 'Upgrade uninstall did not clean up' }
        Write-Host 'Verified legacy installer upgrade, executable and shortcut migration, and uninstall succeeded.'
    }
    Write-Host 'English and Persian portable and installed launches, language handoff, RTL/LTR switching, theme switching, preview, 1,600-item rapid-edit and folder-switch stress tests, SQLite checks, and uninstall succeeded.'
} finally {
    $env:PATH = $oldPath
    $env:QT_PLUGIN_PATH = $oldQtPluginPath
    $env:QT_QPA_PLATFORM_PLUGIN_PATH = $oldQpaPlatformPluginPath
    if (Test-Path $work) { Remove-Item -LiteralPath $work -Recurse -Force -ErrorAction SilentlyContinue }
}
