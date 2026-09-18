param([switch]$SmokeTest)
$ErrorActionPreference = 'Stop'
$executable = Join-Path $PSScriptRoot 'Bin/EffectTool.exe'
if (-not (Test-Path -LiteralPath $executable)) { throw 'Run Build.ps1 -MabinogiRoot <project path> first.' }
if ($SmokeTest) {
    '{}' | Set-Content -LiteralPath (Join-Path $PSScriptRoot 'Bin/smoke-result.json') -Encoding utf8
    $process = Start-Process -FilePath $executable -ArgumentList '--smoke-test' -WindowStyle Hidden -PassThru
    if (-not $process.WaitForExit(50000)) {
        Stop-Process -Id $process.Id -Force
        throw 'EffectTool smoke test timed out.'
    }
    if ($process.ExitCode -ne 0) { throw "EffectTool exited with $($process.ExitCode)." }
    $result = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'Bin/smoke-result.json') -Raw | ConvertFrom-Json
    if ($result.frames -ne 120 -or -not $result.shutdown) { throw 'Smoke test did not complete 120 frames.' }
    Write-Output 'PASS: 120 frames and clean shutdown'
} else {
    Start-Process -FilePath $executable
}
