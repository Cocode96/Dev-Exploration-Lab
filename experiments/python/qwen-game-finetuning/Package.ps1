param([string]$OutputRoot = (Join-Path $PSScriptRoot '../../../dist'))
$ErrorActionPreference = 'Stop'
$version = (Get-Content -LiteralPath (Join-Path $PSScriptRoot 'VERSION') -Raw).Trim()
$name = "QwenGameFinetuning-v$version"
$package = Join-Path $OutputRoot $name
$zip = "$package.zip"
if ((Test-Path -LiteralPath $package) -or (Test-Path -LiteralPath $zip)) {
    throw 'This release already exists. Use a new version or output directory.'
}
Push-Location $PSScriptRoot
try {
    & uv run --no-project --python 3.12 python -m unittest -v
    if ($LASTEXITCODE -ne 0) { throw 'Data validation tests failed' }
    & uv run --no-project --python 3.12 python -m py_compile lab.py project_context.py decision_memory.py conversation_data.py companion.py work_context.py code_agent.py evaluate_personalization.py test_data.py test_project_context.py test_decision_memory.py test_conversation_learning.py test_work_context.py test_code_agent.py
    if ($LASTEXITCODE -ne 0) { throw 'Python compilation failed' }
    New-Item -ItemType Directory -Path (Join-Path $package 'data') -Force | Out-Null
    $files = @('VERSION','config.json','requirements.in','requirements-lock.txt','lab.py','project_context.py','decision_memory.py','conversation_data.py','companion.py','evaluate_personalization.py','test_data.py','test_project_context.py','test_decision_memory.py','test_conversation_learning.py','Setup.ps1','Run.ps1','README.md','PROJECT_CONTEXT.md','DECISION_MEMORY.md','CONVERSATION_LEARNING.md','VALIDATION.md','data/project.example.json','data/decision.example.json','data/smoke.jsonl','data/probe.txt',
        'reports/reference/2026-11-06/smoke-run.json','reports/reference/2026-11-06/baseline.txt',
        'reports/reference/2026-11-06/after-smoke.txt','reports/reference/2026-11-06/probe-comparison.cpp')
    $files += @('work_context.py','test_work_context.py','Start-Companion.ps1','data/work-context.example.json')
    $files += @('code_agent.py','test_code_agent.py','Setup-CodeSandbox.ps1','templates/GameSandbox.vcxproj','templates/main.cpp')
    foreach ($file in $files) {
        New-Item -ItemType Directory -Path (Split-Path (Join-Path $package $file)) -Force | Out-Null
        Copy-Item -LiteralPath (Join-Path $PSScriptRoot $file) -Destination (Join-Path $package $file)
    }
    $hashes = foreach ($file in $files) {
        "$((Get-FileHash -LiteralPath (Join-Path $package $file) -Algorithm SHA256).Hash)  $file"
    }
    $hashes | Set-Content -LiteralPath (Join-Path $package 'SHA256SUMS.txt') -Encoding ascii
    Compress-Archive -Path (Join-Path $package '*') -DestinationPath $zip
    "$((Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash)  $([IO.Path]::GetFileName($zip))" |
        Set-Content -LiteralPath "$zip.sha256" -Encoding ascii
    Write-Output $zip
} finally { Pop-Location }
