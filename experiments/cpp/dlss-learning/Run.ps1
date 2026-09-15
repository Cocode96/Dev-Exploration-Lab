param([ValidateSet('Debug', 'Release')][string]$Configuration = 'Debug', [switch]$SmokeTest)
$ErrorActionPreference = 'Stop'
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
if (!(Test-Path -LiteralPath $vswhere)) { throw 'Visual Studio Installer was not found.' }
$msbuild = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (!$msbuild) { throw 'MSBuild was not found. Install the Visual Studio C++ desktop workload.' }
& $msbuild (Join-Path $PSScriptRoot 'DlssLearning.vcxproj') /m /nologo /verbosity:minimal "/p:Configuration=$Configuration" /p:Platform=x64
if ($LASTEXITCODE -ne 0) { throw "Build failed: $LASTEXITCODE" }
if ($SmokeTest) {
    & (Join-Path $PSScriptRoot "x64/$Configuration/DlssLearning.exe") --smoke-test
} else {
    & (Join-Path $PSScriptRoot "x64/$Configuration/DlssLearning.exe")
}
if ($LASTEXITCODE -ne 0) { throw "Lesson execution failed: $LASTEXITCODE" }
