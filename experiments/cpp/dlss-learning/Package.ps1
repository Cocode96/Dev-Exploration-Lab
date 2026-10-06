$ErrorActionPreference = 'Stop'
& (Join-Path $PSScriptRoot 'Run.ps1') -Configuration Release -Experience Museum -BuildOnly
$packageName = 'DlssMuseum-0.9.0-museum'
$packageRoot = Join-Path $PSScriptRoot 'packages'
$packageDirectory = Join-Path $packageRoot $packageName
New-Item -ItemType Directory -Force -Path $packageDirectory | Out-Null
foreach ($packageFile in @('DlssMuseum-0.9.0-museum.exe', 'Dear-ImGui-LICENSE.txt')) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot "x64/ReleaseMuseum/$packageFile") -Destination $packageDirectory -Force
}
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'README.md') -Destination $packageDirectory -Force
foreach ($folder in @('Exercises')) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $folder) -Destination $packageDirectory -Recurse -Force
}
Copy-Item -LiteralPath (Join-Path $PSScriptRoot '../village-scene/Assets') -Destination $packageDirectory -Recurse -Force
Copy-Item -LiteralPath (Join-Path $PSScriptRoot '../village-scene/Village.hlsl') -Destination $packageDirectory -Force
foreach ($file in @('Run-Exercise.ps1')) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $file) -Destination $packageDirectory -Force
}
New-Item -ItemType Directory -Force -Path (Join-Path $packageDirectory 'Docs') | Out-Null
foreach ($imageName in @('museum.png', 'title.png', 'tutorial.png', 'village.png', 'exercise.png',
    'course-overview.png', 'motion-without-jitter.png', 'motion-with-jitter.png', 'history-rejection.png')) {
    $imagePath = Join-Path $PSScriptRoot "Docs/$imageName"
    if (Test-Path -LiteralPath $imagePath) {
        Copy-Item -LiteralPath $imagePath -Destination (Join-Path $packageDirectory 'Docs') -Force
    }
}
@'
@echo off
start "" "%~dp0DlssMuseum-0.9.0-museum.exe"
'@ | Set-Content -LiteralPath (Join-Path $packageDirectory 'START.cmd') -Encoding ascii
$archive = Join-Path $packageRoot "$packageName.zip"
Compress-Archive -LiteralPath $packageDirectory -DestinationPath $archive -Force
Get-FileHash -LiteralPath $archive -Algorithm SHA256
