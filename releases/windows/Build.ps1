$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$msbuild = & $vswhere -latest -products * -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (-not $msbuild) { throw 'Visual Studio C++ build tools are required.' }
foreach ($project in @(
    'experiments/cpp/dx11-wboit-benchmark/Dx11WboitBenchmark.sln',
    'experiments/cpp/dx11-update-break-even/Dx11UpdateBreakEven.sln',
    'experiments/cpp/windows/dll/q004-runtime-renderer-swap/RuntimeRendererSwap.sln',
    'experiments/cpp/windows/dll/q004-runtime-renderer-swap/EffectTests.vcxproj'
)) {
    & $msbuild (Join-Path $root $project) /t:Rebuild /m:4 /p:Configuration=Release /p:Platform=x64 /v:minimal /nologo
    if ($LASTEXITCODE -ne 0) { throw "Release build failed: $project" }
}
& (Join-Path $root 'experiments/cpp/qlearning-boss-arena/build.cmd')
if ($LASTEXITCODE -ne 0) { throw 'Containment Release build failed.' }
