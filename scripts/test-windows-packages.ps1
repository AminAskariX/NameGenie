$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$root = Split-Path -Parent $PSScriptRoot
$work = Join-Path $env:RUNNER_TEMP ("NameGenie-test-" + [Guid]::NewGuid().ToString('N'))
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
    Expand-Archive -Path (Join-Path $root 'out/NameGenie-windows-x64.zip') -DestinationPath $portable
    $env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"
    Remove-Item Env:QT_PLUGIN_PATH,Env:QT_QPA_PLATFORM_PLUGIN_PATH -ErrorAction SilentlyContinue
    foreach ($file in @('NameGenie.exe','Qt6Core.dll','Qt6Widgets.dll','platforms/qwindows.dll','sqldrivers/qsqlite.dll')) {
        if (!(Test-Path (Join-Path $portable $file))) { throw "Portable missing $file" }
    }
    Invoke-CheckedProcess (Join-Path $portable 'NameGenie.exe') @('--smoke-test','--language=en','--expect-language=en') $portable
    Invoke-CheckedProcess (Join-Path $portable 'NameGenie.exe') @('--smoke-test','--language=fa','--expect-language=fa','--dark') $portable
    foreach ($lang in @('english','farsi')) {
        $expected = if ($lang -eq 'farsi') { 'fa' } else { 'en' }
        $installed = Join-Path $work $lang
    Invoke-CheckedProcess (Join-Path $root 'out/NameGenie-Setup-x64.exe') @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART','/SP-','/TASKS=sendtoicon',("/LANG=" + $lang),("/DIR=" + '"' + $installed + '"')) $work
    $shortcut = Join-Path ([Environment]::GetFolderPath('SendTo')) 'NameGenie.lnk'
    if (!(Test-Path $shortcut)) { throw 'Explorer Send to shortcut missing' }
    if (!(Test-Path (Join-Path $installed 'installer-language.ini'))) { throw 'Installer language preference missing' }
    Invoke-CheckedProcess (Join-Path $installed 'NameGenie.exe') @('--smoke-test',("--expect-language=" + $expected)) $installed
    $uninstaller = Get-ChildItem -LiteralPath $installed -Filter 'unins*.exe' | Select-Object -First 1
    if (!$uninstaller) { throw 'Uninstaller missing' }
    Invoke-CheckedProcess $uninstaller.FullName @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART') $work
    # Inno Setup may delegate uninstall to a temporary child process.
    $deadline = (Get-Date).AddSeconds(30)
    while ((Test-Path (Join-Path $installed 'NameGenie.exe')) -and (Get-Date) -lt $deadline) { Start-Sleep -Milliseconds 250 }
    if (Test-Path (Join-Path $installed 'NameGenie.exe')) { throw 'Executable was not uninstalled' }
    if (Test-Path $shortcut) { throw 'Explorer shortcut was not removed' }
    }
    Write-Host 'English and Persian portable and installed launches, language handoff, RTL/LTR switching, theme switching, preview, 1,600-item rapid-edit and folder-switch stress tests, SQLite checks, and uninstall succeeded.'
} finally {
    $env:PATH = $oldPath
    $env:QT_PLUGIN_PATH = $oldQtPluginPath
    $env:QT_QPA_PLATFORM_PLUGIN_PATH = $oldQpaPlatformPluginPath
    if (Test-Path $work) { Remove-Item -LiteralPath $work -Recurse -Force -ErrorAction SilentlyContinue }
}
