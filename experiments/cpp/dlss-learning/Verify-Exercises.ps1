$ErrorActionPreference = 'Stop'
$vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$msbuild= & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
& $msbuild (Join-Path $PSScriptRoot 'Tools/VerifyExercises.vcxproj') /m /nologo /verbosity:minimal /p:Configuration=Release /p:Platform=x64
if ($LASTEXITCODE -ne 0) { throw 'Exercise test build failed' }
$savedLocalData=$env:LOCALAPPDATA
try {
    # Only this test process tree sees the isolated draft directory.
    $env:LOCALAPPDATA=Join-Path $PSScriptRoot ('x64/ExerciseTests/data-' + [Guid]::NewGuid().ToString('N'))
    & (Join-Path $PSScriptRoot 'x64/ExerciseTests/VerifyExercises.exe') $PSScriptRoot
    if ($LASTEXITCODE -ne 0) { throw 'Exercise integration tests failed' }
} finally { $env:LOCALAPPDATA=$savedLocalData }
