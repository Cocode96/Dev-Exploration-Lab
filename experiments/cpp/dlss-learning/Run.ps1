param([ValidateSet('Debug', 'Release')][string]$Configuration = 'Debug',
    [ValidateSet('Museum', 'Integration')][string]$Experience = 'Museum', [switch]$BuildOnly, [switch]$Verify)
$ErrorActionPreference = 'Stop'
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
if (!(Test-Path -LiteralPath $vswhere)) { throw 'Visual Studio Installer was not found.' }
$msbuild = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (!$msbuild) { throw 'MSBuild was not found. Install the Visual Studio C++ desktop workload.' }
$museum = if ($Experience -eq 'Museum') { 'true' } else { 'false' }
& $msbuild (Join-Path $PSScriptRoot 'DlssLearning.vcxproj') /m /nologo /verbosity:minimal "/p:Configuration=$Configuration" /p:Platform=x64 "/p:Museum=$museum"
if ($LASTEXITCODE -ne 0) { throw "Build failed: $LASTEXITCODE" }
if (!$BuildOnly) {
    if ($Verify -and $Experience -ne 'Museum') { throw 'Verification is available for Museum only.' }
    $relativePath = if ($Experience -eq 'Museum') { "x64/${Configuration}Museum/DlssMuseum-0.5.1-museum.exe" } else { "x64/$Configuration/DlssLearning.exe" }
    $startOptions = @{ FilePath=(Join-Path $PSScriptRoot $relativePath); PassThru=$true; Wait=$true; WindowStyle='Normal' }
    if ($Verify) { $startOptions.WindowStyle='Hidden'; $startOptions.ArgumentList='--verify' }
    $app = Start-Process @startOptions
    if ($app.ExitCode -ne 0) { throw "Application execution failed: $($app.ExitCode)" }
    if ($Verify) { Get-Content -LiteralPath (Join-Path (Split-Path $startOptions.FilePath) 'museum-verification.txt') }
}
