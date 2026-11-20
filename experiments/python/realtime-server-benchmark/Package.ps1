param([string]$OutputRoot=(Join-Path $PSScriptRoot '../../../dist'))
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
    & dotnet publish csharp/BenchServer.csproj -c Release --no-restore -o publish
    if ($LASTEXITCODE) { throw 'Release publish failed' }
    & .venv/Scripts/python.exe -m unittest -v test_loadgen
    if ($LASTEXITCODE) { throw 'Load-generator fault tests failed' }
    & .venv/Scripts/python.exe verify.py reports/local/package-validation
    if ($LASTEXITCODE) { throw 'Protocol validation failed' }
    & .venv/Scripts/python.exe audit_results.py reports/reference/2026-11-20/matrix
    if ($LASTEXITCODE) { throw 'Measurement accounting validation failed' }
    & .venv/Scripts/python.exe package.py --output $OutputRoot
    if ($LASTEXITCODE) { throw 'Packaging failed' }
} finally { Pop-Location }
