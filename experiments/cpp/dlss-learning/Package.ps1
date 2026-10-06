$ErrorActionPreference = 'Stop'
& (Join-Path $PSScriptRoot 'Run.ps1') -Configuration Release -Experience Museum -BuildOnly
$packageName = 'DlssMuseum-0.4.0-museum'
$packageRoot = Join-Path $PSScriptRoot 'packages'
$packageDirectory = Join-Path $packageRoot $packageName
New-Item -ItemType Directory -Force -Path $packageDirectory | Out-Null
foreach ($packageFile in @('DlssMuseum-0.4.0-museum.exe', 'Dear-ImGui-LICENSE.txt')) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot "x64/ReleaseMuseum/$packageFile") -Destination $packageDirectory -Force
}
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'README.md') -Destination $packageDirectory -Force
New-Item -ItemType Directory -Force -Path (Join-Path $packageDirectory 'Docs') | Out-Null
if (Test-Path -LiteralPath (Join-Path $PSScriptRoot 'Docs/museum.png')) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'Docs/museum.png') -Destination (Join-Path $packageDirectory 'Docs') -Force
}
@'
@echo off
start "" "%~dp0DlssMuseum-0.4.0-museum.exe"
'@ | Set-Content -LiteralPath (Join-Path $packageDirectory 'START.cmd') -Encoding ascii
$archive = Join-Path $packageRoot "$packageName.zip"
Compress-Archive -LiteralPath $packageDirectory -DestinationPath $archive -Force
Get-FileHash -LiteralPath $archive -Algorithm SHA256
