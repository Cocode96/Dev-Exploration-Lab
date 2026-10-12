#Requires -Version 7.0
param(
    [string]$OutputRoot = (Join-Path $PSScriptRoot '../../dist'),
    [switch]$SkipBuild
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$version = (Get-Content (Join-Path $PSScriptRoot 'VERSION') -Raw).Trim()
if ($version -notmatch '^\d+\.\d+\.\d+$') { throw 'Invalid release VERSION.' }
$name = "Dev-Exploration-Lab-v$version-win64"
$package = [IO.Path]::GetFullPath((Join-Path $OutputRoot $name))
$archive = "$package.zip"
if ((Test-Path -LiteralPath $package) -or (Test-Path -LiteralPath $archive)) {
    throw 'Preserve the existing package. Use a new version or OutputRoot.'
}
if (-not $SkipBuild) { & (Join-Path $PSScriptRoot 'Build.ps1') }
$projects = [ordered]@{
    WBOIT = 'experiments/cpp/dx11-wboit-benchmark'
    'Update-Break-Even' = 'experiments/cpp/dx11-update-break-even'
    'Runtime-Renderer-Swap' = 'experiments/cpp/windows/dll/q004-runtime-renderer-swap'
    Containment = 'experiments/cpp/qlearning-boss-arena'
}
$binaries = @{
    WBOIT = @('WboitBenchmark.exe', 'Shader_Transparency.hlsl')
    'Update-Break-Even' = @('Dx11UpdateBreakEven.exe', 'ComputeUpdate.hlsl')
    'Runtime-Renderer-Swap' = @('real_dx_switch.exe', 'EffectTests.exe', 'RealDxCombinedRenderer.dll', 'RealDx11Renderer.dll', 'RealDx12Renderer.dll')
    Containment = @('Containment.exe', 'ArenaTraining.dll')
}
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$runtime = & $vswhere -latest -products * -find 'VC\Redist\MSVC\*\x64\Microsoft.VC*.CRT\msvcp140.dll' |
    Sort-Object { [version](($_ -split '[\\/]')[-4]) } -Descending | Select-Object -First 1
if (-not $runtime) { throw 'MSVC redistributable runtime not found.' }
$runtime = Split-Path $runtime
New-Item -ItemType Directory -Path $package -Force | Out-Null
foreach ($entry in $projects.GetEnumerator()) {
    $source = Join-Path $root $entry.Value
    $target = Join-Path $package $entry.Key
    $binaryRelative = if ($entry.Key -eq 'Containment') { 'build/Release' } else { 'x64/Release' }
    $binaryTarget = Join-Path $target $binaryRelative
    New-Item -ItemType Directory -Path $binaryTarget -Force | Out-Null
    foreach ($file in $binaries[$entry.Key]) {
        Copy-Item -LiteralPath (Join-Path $source "$binaryRelative/$file") -Destination $binaryTarget
    }
    Get-ChildItem -LiteralPath $runtime -Filter '*.dll' -File | Copy-Item -Destination $binaryTarget
    Copy-Item -LiteralPath (Join-Path $source 'README.md') -Destination $target
    Get-ChildItem -LiteralPath $source -Directory | Where-Object { $_.Name -ieq 'docs' } |
        Copy-Item -Destination $target -Recurse
    if (Test-Path -LiteralPath (Join-Path $source 'reports/reference')) {
        New-Item -ItemType Directory -Path (Join-Path $target 'reports') -Force | Out-Null
        Copy-Item -LiteralPath (Join-Path $source 'reports/reference') -Destination (Join-Path $target 'reports') -Recurse
    }
}
$renderer = Join-Path $package 'Runtime-Renderer-Swap/x64/Release'
foreach ($folder in @('Texture', 'Presets')) {
    Copy-Item -LiteralPath (Join-Path $root "experiments/cpp/windows/dll/q004-runtime-renderer-swap/$folder") -Destination $renderer -Recurse
}
$boss = Join-Path $root $projects.Containment
$bossTarget = Join-Path $package 'Containment'
New-Item -ItemType Directory -Path (Join-Path $bossTarget 'training') | Out-Null
Get-ChildItem -LiteralPath (Join-Path $boss 'training') -File | Where-Object { $_.Extension -in '.py', '.txt' } |
    Copy-Item -Destination (Join-Path $bossTarget 'training')
foreach ($file in @('VERSION', 'run.cmd', 'setup-training.cmd')) {
    Copy-Item -LiteralPath (Join-Path $boss $file) -Destination $bossTarget
}
$runner = Join-Path $package 'Python-Benchmark-Runner'
New-Item -ItemType Directory -Path $runner | Out-Null
Get-ChildItem -LiteralPath (Join-Path $root 'tools/benchmark-runner') -File |
    Where-Object { $_.Extension -in '.py', '.json', '.md' } | Copy-Item -Destination $runner
Copy-Item -LiteralPath (Join-Path $root 'tools/benchmark-runner/reports') -Destination $runner -Recurse
$configPath = Join-Path $runner 'dx_dll_experiment.json'
$config = Get-Content -LiteralPath $configPath -Raw | ConvertFrom-Json
foreach ($variant in $config.variants) {
    $exeIndex = [Array]::IndexOf($variant.command, '--executable') + 1
    $variant.command[$exeIndex] = '../Runtime-Renderer-Swap/x64/Release/real_dx_switch.exe'
}
$config | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $configPath -Encoding utf8
$licenses = Join-Path $package 'Licenses'
New-Item -ItemType Directory -Path $licenses | Out-Null
Copy-Item -LiteralPath (Join-Path $root 'experiments/cpp/dx11-wboit-benchmark/ThirdParty/imgui/LICENSE.txt') -Destination (Join-Path $licenses 'Dear-ImGui.txt')
Copy-Item -LiteralPath (Join-Path $root 'experiments/cpp/windows/dll/q004-runtime-renderer-swap/ThirdParty/nlohmann/json.hpp') -Destination (Join-Path $licenses 'nlohmann-json.hpp')
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'START.cmd') -Destination $package
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'README.md') -Destination $package
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'VERSION') -Destination $package
$sourcePaths = @($projects.Values) + @('tools/benchmark-runner', 'releases/windows')
$sources = @(foreach ($scope in $sourcePaths) {
    foreach ($relative in @(git -C $root ls-files --cached --others --exclude-standard -- $scope)) {
        $path = Join-Path $root $relative
        if (Test-Path -LiteralPath $path -PathType Leaf) {
            [ordered]@{path=$relative; sha256=(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash}
        }
    }
})
[ordered]@{
    product='Dev-Exploration-Lab'; version=$version; configuration='Release'; platform='x64'
    sourceCommit=(git -C $root rev-parse HEAD); createdUtc=[DateTime]::UtcNow.ToString('o')
    sourceFiles=$sources
    files=@(Get-ChildItem -LiteralPath $package -Recurse -File | ForEach-Object {
        [ordered]@{path=[IO.Path]::GetRelativePath($package,$_.FullName).Replace('\','/'); sha256=(Get-FileHash -LiteralPath $_.FullName).Hash}
    })
} | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $package 'manifest.json') -Encoding utf8
$checksums = @(Get-ChildItem -LiteralPath $package -Recurse -File | ForEach-Object {
    "$((Get-FileHash -LiteralPath $_.FullName).Hash)  $([IO.Path]::GetRelativePath($package,$_.FullName).Replace('\','/'))"
})
$checksums | Set-Content -LiteralPath (Join-Path $package 'SHA256SUMS.txt') -Encoding ascii
Compress-Archive -LiteralPath $package -DestinationPath $archive
"$((Get-FileHash -LiteralPath $archive).Hash)  $([IO.Path]::GetFileName($archive))" |
    Set-Content -LiteralPath "$archive.sha256" -Encoding ascii
Write-Output "Package: $archive"
