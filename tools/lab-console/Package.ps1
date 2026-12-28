param([string]$OutputRoot = (Join-Path $PSScriptRoot 'dist'))
$ErrorActionPreference = 'Stop'
$version = (Get-Content -LiteralPath (Join-Path $PSScriptRoot 'VERSION') -Raw).Trim()
if ($version -notmatch '^\d+\.\d+\.\d+$') { throw 'Invalid VERSION.' }
$release = Join-Path $OutputRoot "LabConsole-v$version-win64"
$archive = "$release.zip"
if ((Test-Path -LiteralPath $release) -or (Test-Path -LiteralPath $archive)) {
    throw 'This version already exists. Preserve it; increment VERSION or specify a fresh OutputRoot.'
}
& (Join-Path $PSScriptRoot 'Build.ps1') -Configuration Release
& (Join-Path $PSScriptRoot 'build/Release/LabConsole.exe') --self-test | Write-Output
if ($LASTEXITCODE -ne 0) { throw 'Release self-test failed.' }
& (Join-Path $PSScriptRoot 'Stage.ps1') -Configuration Release -Destination $release
$files = @(Get-ChildItem -LiteralPath $release -File -Recurse | ForEach-Object {
    [ordered]@{ path = [IO.Path]::GetRelativePath($release, $_.FullName).Replace('\', '/'); sha256 = (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash }
})
[ordered]@{
    product = 'LabConsole'; version = $version; configuration = 'Release'; architecture = 'x64'
    runtime = 'Static MSVC runtime; Windows Direct3D 11; Windows Malgun Gothic font'; files = $files
} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $release 'manifest.json') -Encoding utf8
Compress-Archive -Path (Join-Path $release '*') -DestinationPath $archive
"$((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash)  $([IO.Path]::GetFileName($archive))" |
    Set-Content -LiteralPath "$archive.sha256" -Encoding ascii
Write-Output "Package: $archive"
