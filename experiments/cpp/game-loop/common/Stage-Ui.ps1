param([Parameter(Mandatory)][string]$Directory,[Parameter(Mandatory)][string]$Release)
$ErrorActionPreference='Stop'
$licenses=Join-Path $Release 'Licenses'
$source=Join-Path $Release 'Source'
New-Item -ItemType Directory -Path $licenses,$source -Force|Out-Null
Copy-Item -LiteralPath (Join-Path $PSScriptRoot '../../dx11-wboit-benchmark/ThirdParty/imgui/LICENSE.txt') -Destination (Join-Path $licenses 'Dear-ImGui.txt')
Get-ChildItem -LiteralPath $Directory -File | Where-Object {$_.Extension -in '.cpp','.h','.json'} | Copy-Item -Destination $source
Copy-Item -LiteralPath (Join-Path $Directory 'build/code_catalog.h') -Destination $source
New-Item -ItemType Directory -Path (Join-Path $source 'SharedUi') -Force|Out-Null
Get-ChildItem -LiteralPath $PSScriptRoot -File | Where-Object {$_.Extension -in '.cpp','.h','.ps1','.props','.filters'} | Copy-Item -Destination (Join-Path $source 'SharedUi')
