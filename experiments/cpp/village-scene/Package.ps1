$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'Run.ps1') -Configuration Release -BuildOnly
$name='VillageScene-0.1.1'
$destination=Join-Path $PSScriptRoot "packages/$name"
New-Item -ItemType Directory -Force -Path $destination | Out-Null
foreach ($file in @('VillageDemo-0.1.1.exe','Dear-ImGui-LICENSE.txt','Village.hlsl')) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot "x64/Release/$file") -Destination $destination -Force
}
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'Assets') -Destination $destination -Recurse -Force
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'README.md') -Destination $destination -Force
if (Test-Path (Join-Path $PSScriptRoot 'Docs')) { Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'Docs') -Destination $destination -Recurse -Force }
@'
@echo off
start "" "%~dp0VillageDemo-0.1.1.exe"
'@ | Set-Content -LiteralPath (Join-Path $destination 'START.cmd') -Encoding ascii
Compress-Archive -LiteralPath $destination -DestinationPath (Join-Path $PSScriptRoot "packages/$name.zip") -Force
Get-FileHash (Join-Path $PSScriptRoot "packages/$name.zip")
