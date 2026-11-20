param(
    [ValidateSet('verify','pilot','matrix','analyze')][string]$Mode='verify',
    [string]$Output='',
    [int]$MaxClients=256,
    [int]$Duration=8,
    [int]$Warmup=3
)
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
    if (-not $Output) { $Output="reports/local/$(Get-Date -Format yyyyMMdd-HHmmss)-$Mode" }
    $python=Join-Path $PSScriptRoot '.venv/Scripts/python.exe'
    if ($Mode -eq 'verify') { & $python verify.py $Output }
    elseif ($Mode -eq 'analyze') { & $python analyze.py $Output }
    else { & $python runner.py $Mode --output $Output --max-clients $MaxClients --duration $Duration --warmup $Warmup }
    if ($LASTEXITCODE) { throw "Experiment failed: $Mode" }
} finally { Pop-Location }
