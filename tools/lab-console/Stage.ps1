param([Parameter(Mandatory)][string]$Configuration, [Parameter(Mandatory)][string]$Destination)
$ErrorActionPreference = 'Stop'
$repo = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
$loop = Join-Path $repo 'experiments/cpp/game-loop'
$order = Join-Path $loop 'update-order'
$replay = Join-Path $loop 'input-replay'
$sample = Join-Path $PSScriptRoot 'samples/input-replay-attach'
$map = [ordered]@{
    '.' = @("$PSScriptRoot/build/$Configuration/LabConsole.exe", "$PSScriptRoot/README.md", "$PSScriptRoot/NOTICE.txt", "$PSScriptRoot/VERSION")
    'apps/update-order' = @("$order/build/$Configuration/UpdateOrderLab.exe", "$order/VERSION", "$order/Simulation.h", "$order/Simulation.cpp")
    'apps/input-replay' = @("$replay/build/$Configuration/InputReplayLab.exe", "$replay/VERSION")
    'modules/input-replay' = @("$replay/Experiment.h", "$replay/Experiment.cpp")
    'samples/input-replay-attach' = @("$sample/build/$Configuration/InputReplayAttach.exe", "$sample/main.cpp")
    'evidence/update-order' = @("$order/reports/reference/2026-10-04/summary.csv", "$order/reports/reference/2026-10-19/comparison.png")
    'evidence/input-replay' = @("$replay/reports/reference/summary.csv", "$replay/reports/reference/2026-10-19/comparison.png")
    'Licenses' = @()
}
foreach ($folder in $map.Keys) {
    $target = Join-Path $Destination $folder
    New-Item -ItemType Directory -Path $target -Force | Out-Null
    foreach ($file in $map[$folder]) { Copy-Item -LiteralPath $file -Destination $target -Force }
}
Copy-Item -LiteralPath (Join-Path $repo 'experiments/cpp/dx11-wboit-benchmark/ThirdParty/imgui/LICENSE.txt') -Destination (Join-Path $Destination 'Licenses/Dear-ImGui.txt') -Force
New-Item -ItemType Directory -Path (Join-Path $Destination 'items') -Force | Out-Null
Copy-Item -Path (Join-Path $PSScriptRoot 'items/*.txt') -Destination (Join-Path $Destination 'items') -Force
$commit = (& git -C $repo rev-parse HEAD).Trim()
if ($LASTEXITCODE -ne 0) { $commit = 'unknown' }
$dirty = if (& git -C $repo status --porcelain) { 'yes' } else { 'no' }
@(
    "version: $((Get-Content -LiteralPath (Join-Path $PSScriptRoot 'VERSION') -Raw).Trim())"
    "configuration: $Configuration"
    "commit: $commit"
    "uncommitted_changes: $dirty"
    "built_utc: $([DateTime]::UtcNow.ToString('yyyy-MM-ddTHH:mm:ssZ'))"
) | Set-Content -LiteralPath (Join-Path $Destination 'BUILD_INFO.txt') -Encoding utf8
@"
@echo off
start "" "%~dp0LabConsole.exe"
"@ | Set-Content -LiteralPath (Join-Path $Destination 'START.cmd') -Encoding ascii
