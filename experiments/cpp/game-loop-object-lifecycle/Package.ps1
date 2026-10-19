param([string]$OutputRoot = (Join-Path $PSScriptRoot 'dist'))
$ErrorActionPreference = 'Stop'
& (Join-Path $PSScriptRoot 'Build.ps1') -Configuration Release
$executable = Join-Path $PSScriptRoot 'build/Release/LifecycleLab.exe'
& $executable --self-test
if ($LASTEXITCODE -ne 0) { throw 'Release self-test failed.' }
$version = (Get-Content -LiteralPath (Join-Path $PSScriptRoot 'VERSION') -Raw).Trim()
if ($version -notmatch '^\d+\.\d+\.\d+$') { throw 'Invalid VERSION.' }
$name = "LifecycleLab-v$version-win64"
$release = Join-Path $OutputRoot $name
$archive = "$release.zip"
if ((Test-Path -LiteralPath $release) -or (Test-Path -LiteralPath $archive)) {
    throw 'This version already exists. Preserve it; increment VERSION or specify a fresh OutputRoot.'
}
New-Item -ItemType Directory -Path $release -Force | Out-Null
Copy-Item -LiteralPath $executable -Destination $release
New-Item -ItemType Directory -Path (Join-Path $release 'Licenses') | Out-Null
Copy-Item -LiteralPath (Join-Path $PSScriptRoot '../dx11-wboit-benchmark/ThirdParty/imgui/LICENSE.txt') -Destination (Join-Path $release 'Licenses/Dear-ImGui.txt')
foreach ($name in @('README.md', 'NOTICE.txt', 'VERSION')) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination $release
}
New-Item -ItemType Directory -Path (Join-Path $release 'reports') | Out-Null
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'reports/reference') -Destination (Join-Path $release 'reports/reference') -Recurse
@'
@echo off
start "" "%~dp0LifecycleLab.exe"
'@ | Set-Content -LiteralPath (Join-Path $release 'START.cmd') -Encoding ascii
$files = @(Get-ChildItem -LiteralPath $release -File -Recurse | ForEach-Object {
    [ordered]@{ path = [IO.Path]::GetRelativePath($release, $_.FullName).Replace('\', '/'); sha256 = (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash }
})
$sources = @(Get-ChildItem -LiteralPath $PSScriptRoot -File | Where-Object { $_.Extension -in '.cpp', '.h', '.ps1', '.vcxproj' -or $_.Name -eq 'VERSION' } | ForEach-Object {
    [ordered]@{ path = $_.Name; sha256 = (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash }
})
[ordered]@{
    product = 'LifecycleLab'; version = $version; configuration = 'Release'; architecture = 'x64'
    runtime = 'Static MSVC runtime; Windows Direct3D 11; Windows Malgun Gothic font'; createdUtc = [DateTime]::UtcNow.ToString('o')
    files = $files; sources = $sources
    dependencies = @(Get-ChildItem -LiteralPath (Join-Path $PSScriptRoot '../dx11-wboit-benchmark/ThirdParty/imgui') -File -Recurse | ForEach-Object {
        [ordered]@{ path = [IO.Path]::GetRelativePath($PSScriptRoot, $_.FullName).Replace('\', '/'); sha256 = (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash }
    })
} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $release 'manifest.json') -Encoding utf8
Get-ChildItem -LiteralPath $release -File -Recurse | ForEach-Object {
    "$( (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash )  $([IO.Path]::GetRelativePath($release, $_.FullName).Replace('\', '/'))"
} | Set-Content -LiteralPath (Join-Path $release 'SHA256SUMS.txt') -Encoding ascii
Compress-Archive -Path (Join-Path $release '*') -DestinationPath $archive
"$((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash)  $([IO.Path]::GetFileName($archive))" |
    Set-Content -LiteralPath "$archive.sha256" -Encoding ascii
Write-Output "Package: $archive"
