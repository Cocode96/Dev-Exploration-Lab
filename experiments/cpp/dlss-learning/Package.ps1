$ErrorActionPreference = 'Stop'
& (Join-Path $PSScriptRoot 'Run.ps1') -Configuration Release -SmokeTest
$packageName = 'DlssLearning-0.2.0-scaffold'
$packageRoot = Join-Path $PSScriptRoot 'packages'
$packageDirectory = Join-Path $packageRoot $packageName
New-Item -ItemType Directory -Force -Path $packageDirectory | Out-Null
foreach ($packageFile in @('DlssLearning.exe', 'nvngx_dlss.dll', 'NVIDIA-DLSS-LICENSE.txt', 'Dear-ImGui-LICENSE.txt', 'Scene.hlsl')) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot "x64/Release/$packageFile") -Destination $packageDirectory -Force
}
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'README.md') -Destination $packageDirectory -Force
New-Item -ItemType Directory -Force -Path (Join-Path $packageDirectory 'Docs') | Out-Null
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'Docs/render-targets.png') -Destination (Join-Path $packageDirectory 'Docs') -Force
@'
@echo off
"%~dp0DlssLearning.exe"
pause
'@ | Set-Content -LiteralPath (Join-Path $packageDirectory 'START.cmd') -Encoding ascii
$archive = Join-Path $packageRoot "$packageName.zip"
Compress-Archive -LiteralPath $packageDirectory -DestinationPath $archive -Force
Get-FileHash -LiteralPath $archive -Algorithm SHA256
