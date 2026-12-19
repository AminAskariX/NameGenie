$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root 'out/windows-build'
$stage = Join-Path $root 'out/NameGenie-windows-x64'
foreach ($tool in @('qmake','mingw32-make','windeployqt')) { Get-Command $tool -ErrorAction Stop | Out-Null }
New-Item -ItemType Directory -Force $build,$stage | Out-Null
Push-Location $build
try {
    & qmake (Join-Path $root 'NameGenie.pro') 'CONFIG+=release' 'CONFIG-=debug'
    if ($LASTEXITCODE -ne 0) { throw 'qmake failed' }
    & mingw32-make -j2
    if ($LASTEXITCODE -ne 0) { throw 'Compilation failed' }
    Copy-Item 'release/NameGenie.exe' $stage -Force
    & windeployqt --release --no-translations (Join-Path $stage 'NameGenie.exe')
    if ($LASTEXITCODE -ne 0) { throw 'Deployment failed' }
    Copy-Item (Join-Path $root 'LICENSE') $stage -Force
    Copy-Item (Join-Path $root 'release-version.txt') $stage -Force
    Copy-Item (Join-Path $root 'installer/legal') (Join-Path $stage 'legal') -Recurse -Force
    Copy-Item (Join-Path $root 'installer/languages/LICENSE.txt') (Join-Path $stage 'legal/Inno-Farsi-LICENSE.txt') -Force
    Compress-Archive -Path "$stage/*" -DestinationPath "$stage.zip" -Force
    Get-FileHash "$stage.zip" -Algorithm SHA256 | ForEach-Object { "$($_.Hash.ToLower())  NameGenie-windows-x64.zip" } | Set-Content "$stage.zip.sha256" -Encoding ascii
} finally { Pop-Location }
