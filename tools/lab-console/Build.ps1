param([ValidateSet('Debug', 'Release')][string]$Configuration = 'Release')
$ErrorActionPreference = 'Stop'
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere)) { throw 'Install Visual Studio with Desktop development with C++ and the Windows SDK.' }
$msbuild = & $vswhere -latest -products * -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (-not $msbuild) { throw 'Visual Studio MSBuild was not found.' }
& $msbuild (Join-Path $PSScriptRoot 'All.proj') /m:4 "/p:Configuration=$Configuration" /v:minimal /nologo
if ($LASTEXITCODE -ne 0) { throw 'Lab Console build failed.' }
# 실행 폴더를 만든다. feedback 폴더는 건드리지 않는다.
$stage = Join-Path $PSScriptRoot "build/stage/$Configuration"
& (Join-Path $PSScriptRoot 'Stage.ps1') -Configuration $Configuration -Destination $stage
Write-Output "Executable: $(Join-Path $stage 'LabConsole.exe')"
