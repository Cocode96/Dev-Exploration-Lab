$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    & uv venv --python 3.13.14 .venv
    if ($LASTEXITCODE) { throw 'Python environment creation failed' }
    & uv pip sync --require-hashes --python .venv/Scripts/python.exe requirements-lock.txt
    if ($LASTEXITCODE) { throw 'Dependency install failed' }
    & dotnet restore csharp/BenchServer.csproj --locked-mode
    if ($LASTEXITCODE) { throw '.NET restore failed' }
    & dotnet publish csharp/BenchServer.csproj -c Release --no-restore -o publish
    if ($LASTEXITCODE) { throw 'Release publish failed' }
} finally { Pop-Location }
