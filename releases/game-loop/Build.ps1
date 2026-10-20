#Requires -Version 7.0
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
foreach ($name in @('timestep', 'update-order', 'object-lifecycle', 'collision-broadphase', 'resource-loading', 'input-replay')) {
    $source = Join-Path $root "experiments/cpp/game-loop/$name"
    & (Join-Path $source 'Package.ps1')
    $version = (Get-Content -LiteralPath (Join-Path $source 'VERSION') -Raw).Trim()
    $archive = @(Get-ChildItem -LiteralPath (Join-Path $source 'dist') -File -Filter "*-v$version-win64.zip")
    if ($archive.Count -ne 1) { throw "Expected one package for $name version $version." }
    & (Join-Path $source 'Verify-Package.ps1') -Archive $archive[0].FullName
}
