$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    if (!(Test-Path -LiteralPath '.venv/Scripts/python.exe')) {
        & uv venv .venv --python 3.12
        if ($LASTEXITCODE -ne 0) { throw 'Python environment creation failed' }
    }
    & uv pip install --python .venv/Scripts/python.exe torch==2.9.1 --index-url https://download.pytorch.org/whl/cu128
    if ($LASTEXITCODE -ne 0) { throw 'CUDA PyTorch installation failed' }
    & uv pip install --python .venv/Scripts/python.exe -r requirements-lock.txt
    if ($LASTEXITCODE -ne 0) { throw 'Training dependency installation failed' }
    & ./.venv/Scripts/python.exe -u lab.py doctor
    if ($LASTEXITCODE -ne 0) { throw 'CUDA runtime validation failed' }
} finally { Pop-Location }
