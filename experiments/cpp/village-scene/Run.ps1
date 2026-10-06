param([ValidateSet('Debug','Release')][string]$Configuration='Release', [switch]$Verify, [switch]$BuildOnly)
$ErrorActionPreference='Stop'
$vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$msbuild=& $vswhere -latest -products * -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (!$msbuild) { throw 'Visual Studio C++ v145 is required.' }
& $msbuild (Join-Path $PSScriptRoot 'VillageDemo.vcxproj') /m /nologo /verbosity:minimal "/p:Configuration=$Configuration" /p:Platform=x64
if ($LASTEXITCODE -ne 0) { throw 'Village build failed' }
if (!$BuildOnly) {
    $options=@{FilePath=(Join-Path $PSScriptRoot "x64/$Configuration/VillageDemo-0.1.1.exe");PassThru=$true;WindowStyle='Normal'}
    if ($Verify) { $options.WindowStyle='Hidden'; $options.ArgumentList='--verify' }
    $app=Start-Process @options
    $appHandle=$app.Handle
    $app.WaitForExit()
    if ($app.ExitCode -ne 0) { throw "Village execution failed: $($app.ExitCode)" }
    if ($Verify) { Get-Content (Join-Path $PSScriptRoot "x64/$Configuration/village-verification.txt") }
}
