param(
    [Parameter(Mandatory=$true)][string]$Root,
    [string]$ConfigPath = (Join-Path $PSScriptRoot 'data/private/code-agent.json')
)
$ErrorActionPreference = 'Stop'
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$installation = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$installation) { throw 'Visual Studio C++ build tools are required.' }
$msbuild = Join-Path $installation 'MSBuild/Current/Bin/amd64/MSBuild.exe'
& (Join-Path $PSScriptRoot '.venv/Scripts/python.exe') -X utf8 (Join-Path $PSScriptRoot 'code_agent.py') --init-root $Root --config $ConfigPath --msbuild $msbuild
if ($LASTEXITCODE -ne 0) { throw 'Sandbox initialization failed.' }
