param([Parameter(Mandatory)][string]$Archive)
$ErrorActionPreference = 'Stop'
$Archive = (Resolve-Path -LiteralPath $Archive).Path
$recordedHash = ((Get-Content -LiteralPath "$Archive.sha256" -Raw).Trim() -split '\s+')[0]
if ((Get-FileHash -LiteralPath $Archive -Algorithm SHA256).Hash -ne $recordedHash) { throw 'ZIP hash mismatch.' }
$scratch = Join-Path $PSScriptRoot "dist/verification-$([guid]::NewGuid().ToString('N'))"
Expand-Archive -LiteralPath $Archive -DestinationPath $scratch
$manifest = Get-Content -LiteralPath (Join-Path $scratch 'manifest.json') -Raw | ConvertFrom-Json
foreach ($file in $manifest.files) {
    $filePath = [IO.Path]::GetFullPath((Join-Path $scratch $file.path))
    $prefix = [IO.Path]::GetFullPath($scratch).TrimEnd('\') + '\'
    if (-not $filePath.StartsWith($prefix, [StringComparison]::OrdinalIgnoreCase)) { throw 'Manifest path escaped package.' }
    if ((Get-FileHash -LiteralPath $filePath -Algorithm SHA256).Hash -ne $file.sha256) { throw "Hash mismatch: $($file.path)" }
}
$exe = Join-Path $scratch 'LifecycleLab.exe'
if ((& $exe --version) -ne $manifest.version -or $LASTEXITCODE -ne 0) { throw 'Version mismatch.' }
& $exe --self-test
if ($LASTEXITCODE -ne 0) { throw 'Extracted self-test failed.' }
Push-Location $scratch
try {
    & $exe --benchmark 'new results'
    if ($LASTEXITCODE -ne 0) { throw 'Extracted benchmark failed.' }
    $expected = Get-ChildItem -LiteralPath (Join-Path $scratch 'reports') -Filter 'frames.csv' -Recurse | Select-Object -First 1
    if (-not $expected) { throw 'Reference measurements missing.' }
    & (Join-Path $PSScriptRoot 'Verify-Results.ps1') -Directory (Join-Path $scratch 'new results') -ReferenceDirectory $expected.DirectoryName
    & $exe --unknown
    if ($LASTEXITCODE -ne 2) { throw 'Bad argument exit code mismatch.' }
    & $exe --benchmark 'VERSION'
    if ($LASTEXITCODE -ne 1) { throw 'Invalid output path should fail.' }
} finally { Pop-Location }
Write-Output 'PASS: archive hash, payload hashes, version, extracted self-test, deterministic CSV fields, measured timing fields, error exit codes.'
Write-Output "Extracted package: $scratch"
