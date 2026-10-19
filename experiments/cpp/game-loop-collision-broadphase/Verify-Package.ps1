param([Parameter(Mandatory)][string]$Archive)
$ErrorActionPreference='Stop'
$Archive=(Resolve-Path -LiteralPath $Archive).Path
if ((Get-FileHash -LiteralPath $Archive).Hash -ne ((Get-Content -LiteralPath "$Archive.sha256" -Raw).Trim() -split '\s+')[0]) {throw 'Archive hash mismatch'}
$scratch=Join-Path $PSScriptRoot "dist/verification-$([guid]::NewGuid().ToString('N'))"
Expand-Archive -LiteralPath $Archive -DestinationPath $scratch
$manifest=Get-Content -LiteralPath (Join-Path $scratch 'manifest.json') -Raw|ConvertFrom-Json
foreach($file in $manifest.files){
 $path=[IO.Path]::GetFullPath((Join-Path $scratch $file.path))
 if(-not $path.StartsWith([IO.Path]::GetFullPath($scratch).TrimEnd('\')+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Invalid payload path'}
 if((Get-FileHash -LiteralPath $path).Hash -ne $file.sha256){throw "Payload mismatch: $($file.path)"}
}
$exe=Join-Path $scratch ($manifest.product+'.exe')
if((& $exe --version) -ne $manifest.version -or $LASTEXITCODE -ne 0){throw 'Version mismatch'}
& $exe --self-test
if($LASTEXITCODE -ne 0){throw 'Extracted self-test failed'}
& $exe --benchmark (Join-Path $scratch 'new results')
if($LASTEXITCODE -ne 0){throw 'Extracted benchmark failed'}
$rows=Import-Csv -LiteralPath (Join-Path $scratch 'new results/summary.csv')
switch($manifest.product){
 'BroadphaseLab' {if($rows.Count -ne 90 -or @($rows|Where-Object {$_.equal -ne '1'}).Count){throw 'Collision equality failed'}}
 'ResourceLoadingLab' {if($rows.Count -ne 24 -or @($rows|Where-Object {$_.uploaded -ne $_.count}).Count){throw 'Resource count failed'}}
 'InputReplayLab' {
  if($rows.Count -ne 9 -or @($rows|Where-Object {$_.tick_replay_equal -ne '1'}).Count){throw 'Replay equality failed'}
  if((Get-FileHash (Join-Path $scratch 'new results/summary.csv')).Hash -ne (Get-FileHash (Join-Path $scratch 'reports/reference/summary.csv')).Hash){throw 'Replay baseline mismatch'}
 }
 default {throw 'Unknown product'}
}
& $exe --unknown
if($LASTEXITCODE -ne 2){throw 'Argument validation failed'}
& $exe --benchmark (Join-Path $scratch 'VERSION')
if($LASTEXITCODE -ne 1){throw 'Output validation failed'}
"PASS: archive/payload hashes, version, extracted self-test and benchmark ($($rows.Count) rows), error exits."
"Extracted package: $scratch"
