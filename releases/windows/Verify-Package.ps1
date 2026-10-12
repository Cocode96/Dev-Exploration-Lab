#Requires -Version 7.0
param([Parameter(Mandatory)][string]$Archive, [Parameter(Mandatory)][string]$Python)
$ErrorActionPreference = 'Stop'
$Archive = (Resolve-Path -LiteralPath $Archive).Path
$Python = (Resolve-Path -LiteralPath $Python).Path
$expectedHash = ((Get-Content -LiteralPath "$Archive.sha256" -Raw).Trim() -split '\s+')[0]
if ((Get-FileHash -LiteralPath $Archive).Hash -ne $expectedHash) { throw 'ZIP checksum mismatch.' }
$checkRoot = Join-Path ([IO.Path]::GetTempPath()) ("dev-lab-release-check-" + [guid]::NewGuid().ToString('N'))
Expand-Archive -LiteralPath $Archive -DestinationPath $checkRoot
$folders = @(Get-ChildItem -LiteralPath $checkRoot -Directory)
if ($folders.Count -ne 1) { throw 'Expected one package root.' }
$package = $folders[0].FullName
$manifest = Get-Content -LiteralPath (Join-Path $package 'manifest.json') -Raw | ConvertFrom-Json
foreach ($file in $manifest.files) {
    $path = [IO.Path]::GetFullPath((Join-Path $package $file.path))
    if (-not $path.StartsWith($package + [IO.Path]::DirectorySeparatorChar)) { throw 'Manifest path leaves package.' }
    if ((Get-FileHash -LiteralPath $path).Hash -ne $file.sha256) { throw "Package hash mismatch: $($file.path)" }
}
function Invoke-Checked([string]$Executable, [string[]]$Arguments, [string]$Directory, [int]$Timeout = 60) {
    $launch = @{FilePath=$Executable;WorkingDirectory=$Directory;WindowStyle='Hidden';PassThru=$true}
    if ($Arguments.Count) { $launch.ArgumentList = $Arguments }
    $process = Start-Process @launch
    if (-not $process.WaitForExit($Timeout * 1000)) {
        Stop-Process -Id $process.Id
        throw "Timed out: $Executable"
    }
    if ($process.ExitCode -ne 0) { throw "Exit $($process.ExitCode): $Executable" }
}
$wboit = Join-Path $package 'WBOIT/x64/Release'
Invoke-Checked (Join-Path $wboit 'WboitBenchmark.exe') @('--benchmark', '--frames=6', '--warmup=2', '--instances=256', '--camera=2') $wboit
$rows = Import-Csv (Join-Path $package 'WBOIT/reports/local/windowed/windowed_benchmark.csv')
if ($rows.Count -ne 6) { throw 'Incomplete WBOIT benchmark.' }
$renderer = Join-Path $package 'Runtime-Renderer-Swap/x64/Release'
Invoke-Checked (Join-Path $renderer 'EffectTests.exe') @() $renderer
Invoke-Checked (Join-Path $renderer 'real_dx_switch.exe') @('--benchmark', '--iterations=3', '--warmup=1', '--effects=128', '--test=3') $renderer
$rows = Import-Csv (Join-Path $renderer 'reports/renderer_benchmark.csv')
if ($rows.Count -ne 4) { throw 'Incomplete DLL layout/backend benchmark.' }
$update = Join-Path $package 'Update-Break-Even/x64/Release'
Invoke-Checked (Join-Path $update 'Dx11UpdateBreakEven.exe') @() $update
foreach ($entry in @{raw_results=70;summary_results=10;bone_palette_raw_results=56;bone_palette_summary_results=8}.GetEnumerator()) {
    $rows = Import-Csv (Join-Path $package "Update-Break-Even/reports/$($entry.Key).csv")
    if ($rows.Count -ne $entry.Value) { throw "Incomplete Update/Bone CSV: $($entry.Key)" }
}
$boss = Join-Path $package 'Containment'
Invoke-Checked (Join-Path $boss 'build/Release/Containment.exe') @('--test') $boss
Invoke-Checked (Join-Path $boss 'build/Release/Containment.exe') @('--smoke') $boss
Push-Location $boss
try {
    & $Python -m unittest discover -s training -p 'test_*.py' -v
    if ($LASTEXITCODE -ne 0) { throw 'Packaged training tests failed.' }
    & $Python training/train.py --training league --mode QTABLE --episodes 2 --eval-every 2 --eval-games 1 --snapshot-every 1 --run runs/package-check
    if ($LASTEXITCODE -ne 0) { throw 'Packaged league training failed.' }
    $result = Get-Content runs/package-check/finished.json -Raw | ConvertFrom-Json
    if ($result.player_updates -le 0 -or $result.updates -le 0) { throw 'No learning updates in packaged league.' }
} finally { Pop-Location }
$runner = Join-Path $package 'Python-Benchmark-Runner'
Push-Location $runner
try {
    & $Python run_experiment.py sample_experiment.json
    if ($LASTEXITCODE -ne 0) { throw 'Packaged sample runner failed.' }
    $sample = Get-ChildItem results -Directory -Filter 'sample-delay-comparison-*' | Sort-Object LastWriteTime -Descending | Select-Object -First 1
    $sampleRows = @(Import-Csv (Join-Path $sample.FullName 'raw_results.csv'))
    if ($sampleRows.Count -ne 10 -or @($sampleRows | Where-Object { $_.success -ne 'True' -or $_.return_code -ne '0' }).Count) {
        throw 'Sample runner recorded failed or missing runs.'
    }
    & $Python dx_dll_adapter.py --executable ../Runtime-Renderer-Swap/x64/Release/real_dx_switch.exe --format runtime --mode separate --backend 12
    if ($LASTEXITCODE -ne 0) { throw 'Packaged DLL adapter failed.' }
} finally { Pop-Location }
[ordered]@{version=$manifest.version;package=$package;archiveSha256=$expectedHash;verifiedFiles=$manifest.files.Count;result='PASS'} |
    ConvertTo-Json | Tee-Object -FilePath (Join-Path $checkRoot 'verification.json')
