param([Parameter(Mandatory)][string]$Archive)
$ErrorActionPreference = 'Stop'
$Archive = (Resolve-Path -LiteralPath $Archive).Path
$recorded = ((Get-Content -LiteralPath "$Archive.sha256" -Raw).Trim() -split '\s+')[0]
if ((Get-FileHash -LiteralPath $Archive -Algorithm SHA256).Hash -ne $recorded) { throw 'ZIP hash mismatch.' }
$scratch = Join-Path $PSScriptRoot "dist/새 폴더 $([guid]::NewGuid().ToString('N').Substring(0, 8))"
Expand-Archive -LiteralPath $Archive -DestinationPath $scratch
$manifest = Get-Content -LiteralPath (Join-Path $scratch 'manifest.json') -Raw | ConvertFrom-Json
foreach ($file in $manifest.files) {
    if ((Get-FileHash -LiteralPath (Join-Path $scratch $file.path) -Algorithm SHA256).Hash -ne $file.sha256) { throw "Hash mismatch: $($file.path)" }
}
if (Test-Path -LiteralPath (Join-Path $scratch 'feedback')) { throw 'Package must not contain verdicts.' }
$exe = Join-Path $scratch 'LabConsole.exe'
# 창 프로그램이라 파이프로 받아야 끝날 때까지 기다린다.
function Invoke-Console([string]$Argument, [int]$Expected) {
    $output = & $exe $Argument 2>&1 | Out-String
    if ($LASTEXITCODE -ne $Expected) { throw "$Argument returned $LASTEXITCODE. $output" }
    $output.Trim()
}
$encoding = [Console]::OutputEncoding
[Console]::OutputEncoding = [Text.Encoding]::UTF8
try {
    if ((Invoke-Console '--version' 0) -ne $manifest.version) { throw 'Version mismatch.' }
    Invoke-Console '--self-test' 0
    $before = Invoke-Console '--status' 0
    if (([regex]::Matches($before, '미검증')).Count -ne 2) { throw "Fresh package must be unverified. $before" }
    Invoke-Console '--check' 0
    $after = Invoke-Console '--status' 0
    if ($after -match '미검증' -or ([regex]::Matches($after, '사람 확인 안 함')).Count -ne 2) { throw "Automatic and human states mixed. $after" }
    Invoke-Console '--unknown' 2 | Out-Null
} finally { [Console]::OutputEncoding = $encoding }
Write-Output 'PASS: archive and payload hashes, version, self-test, item checks, separate automatic/human states, error exit code.'
Write-Output "Extracted package: $scratch"
