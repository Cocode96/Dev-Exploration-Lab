#Requires -Version 7.0
param([string]$OutputRoot = (Join-Path $PSScriptRoot 'packages'), [switch]$SkipBuild)
$ErrorActionPreference = 'Stop'
$version = (Get-Content -LiteralPath (Join-Path $PSScriptRoot 'VERSION')).Trim()
$packageRoot = $OutputRoot
$packageDirectory = Join-Path $packageRoot "Containment-$version"
$archive = "$packageDirectory.zip"
if ((Test-Path -LiteralPath $packageDirectory) -or (Test-Path -LiteralPath $archive)) {
    throw 'Package already exists; preserve it or bump VERSION before packaging again'
}
if (-not $SkipBuild) {
    & (Join-Path $PSScriptRoot 'build.cmd')
    if ($LASTEXITCODE -ne 0) { throw 'Release build failed' }
}
New-Item -ItemType Directory -Path (Join-Path $packageDirectory 'build/Release') -Force | Out-Null
foreach ($name in @('Containment.exe', 'ArenaTraining.dll')) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot "build/Release/$name") -Destination (Join-Path $packageDirectory 'build/Release')
}
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$runtime = & $vswhere -latest -products * -find 'VC\Redist\MSVC\*\x64\Microsoft.VC*.CRT\msvcp140.dll' |
    Sort-Object { [version](($_ -split '[\\/]')[-4]) } -Descending | Select-Object -First 1
if (-not $runtime) { throw 'MSVC redistributable runtime not found.' }
Get-ChildItem -LiteralPath (Split-Path $runtime) -Filter '*.dll' -File |
    Copy-Item -Destination (Join-Path $packageDirectory 'build/Release')
New-Item -ItemType Directory -Path (Join-Path $packageDirectory 'training') | Out-Null
Get-ChildItem -LiteralPath (Join-Path $PSScriptRoot 'training') -File | Where-Object { $_.Extension -in @('.py', '.txt') } | Copy-Item -Destination (Join-Path $packageDirectory 'training')
foreach ($name in @('README.md', 'VERSION', 'run.cmd', 'setup-training.cmd')) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination $packageDirectory
}
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'docs') -Destination $packageDirectory -Recurse
Copy-Item -LiteralPath (Join-Path $PSScriptRoot '../dx11-wboit-benchmark/ThirdParty/imgui/LICENSE.txt') -Destination (Join-Path $packageDirectory 'Dear-ImGui-LICENSE.txt')
$files = @(Get-ChildItem -LiteralPath $packageDirectory -File -Recurse | ForEach-Object {
    [ordered]@{path=[IO.Path]::GetRelativePath($packageDirectory,$_.FullName).Replace('\','/');sha256=(Get-FileHash -LiteralPath $_.FullName).Hash}
})
[ordered]@{product='Containment';version=$version;configuration='Release';architecture='x64';files=$files} |
    ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $packageDirectory 'manifest.json') -Encoding utf8
Compress-Archive -LiteralPath $packageDirectory -DestinationPath $archive
$checksum = Get-FileHash -LiteralPath $archive -Algorithm SHA256
"$($checksum.Hash)  $([System.IO.Path]::GetFileName($archive))" | Set-Content -LiteralPath "$archive.sha256" -Encoding ascii
$checksum
