param(
    [Parameter(Position=0, Mandatory=$true)]
    [ValidateSet('doctor','validate','smoke','train','chat','project-scan','ask-project','remember','memory-list','memory-retract','recall','ask-memory','collect-conversations','talk')][string]$Command,
    [Parameter(ValueFromRemainingArguments=$true)][string[]]$LabArgs
)
$ErrorActionPreference = 'Stop'
$python = Join-Path $PSScriptRoot '.venv/Scripts/python.exe'
if (!(Test-Path -LiteralPath $python)) { throw 'Run ./Setup.ps1 first to prepare the isolated Python environment.' }
Push-Location $PSScriptRoot
try {
    & $python -X utf8 -u lab.py $Command @LabArgs
    if ($LASTEXITCODE -ne 0) { throw "Qwen lab failed (exit $LASTEXITCODE). See the error above." }
} finally { Pop-Location }
