param([string]$Executable = (Join-Path $PSScriptRoot '../Bin/EffectTool.exe'))
$ErrorActionPreference = 'Stop'
$sourceBin = Split-Path -Parent ([IO.Path]::GetFullPath($Executable))
$testRoot = Join-Path ([IO.Path]::GetTempPath()) ('DevLabEffectTest-' + [guid]::NewGuid().ToString('N'))
$testBin = Join-Path $testRoot 'EffectTool/Bin'
$inputs = Join-Path $testRoot 'Input'
$imported = Join-Path $testBin 'Resources/Textures/EffectTexture/Imported'
New-Item -ItemType Directory -Path $testBin, $inputs, $imported, (Join-Path $testBin 'DataFiles/EffectPresets') -Force | Out-Null
foreach ($name in @('EffectTool.exe', 'Engine.dll', 'fmod.dll', 'image-source.json')) {
    Copy-Item -LiteralPath (Join-Path $sourceBin $name) -Destination $testBin
}
Copy-Item -LiteralPath (Join-Path $sourceBin 'ShaderFiles') -Destination $testBin -Recurse
$textures = Join-Path $testBin 'Resources/Textures'
Copy-Item -LiteralPath (Join-Path $sourceBin 'Resources/Textures/Snow') -Destination $textures -Recurse
Copy-Item -LiteralPath (Join-Path $sourceBin 'Resources/Textures/VFX_Distortion_Screen_Mask_02.dds') -Destination $textures
$modelFolder = Join-Path $testBin 'Resources/Models/EffectMesh'
New-Item -ItemType Directory -Path $modelFolder -Force | Out-Null
Copy-Item -Path (Join-Path $sourceBin 'Resources/Models/EffectMesh/*') -Destination $modelFolder

$valid = Join-Path $inputs '테스트%image.PNG'
$invalid = Join-Path $inputs 'invalid.png'
$unsupported = Join-Path $inputs 'unsupported.txt'
Copy-Item -LiteralPath (Join-Path $sourceBin 'Resources/Textures/Snow/Snow.png') -Destination $valid
[IO.File]::WriteAllText($invalid, 'not an image')
[IO.File]::WriteAllText($unsupported, 'unsupported extension')
$sourceHash = (Get-FileHash -LiteralPath $valid).Hash

function Invoke-Smoke([string[]]$Imports = @()) {
    $arguments = @('--smoke-test')
    foreach ($file in $Imports) { $arguments += @('--import', ('"' + $file + '"')) }
    $resultPath = Join-Path $testBin 'smoke-result.json'
    [IO.File]::WriteAllText($resultPath, '{}')
    $process = Start-Process -FilePath (Join-Path $testBin 'EffectTool.exe') -ArgumentList $arguments -WindowStyle Hidden -PassThru
    if (-not $process.WaitForExit(50000)) {
        Stop-Process -Id $process.Id -Force
        throw "Smoke timeout. Evidence: $testRoot"
    }
    if ($process.ExitCode -ne 0) { throw "Smoke exit $($process.ExitCode). Evidence: $testRoot" }
    $result = Get-Content -LiteralPath $resultPath -Raw | ConvertFrom-Json
    if ($result.frames -ne 120 -or -not $result.shutdown) { throw 'Smoke did not finish 120 frames.' }
}

Invoke-Smoke -Imports @($valid, $valid, $invalid, $unsupported)
$catalogPath = Join-Path $imported 'catalog.json'
$catalog = Get-Content -LiteralPath $catalogPath -Raw | ConvertFrom-Json
if ($catalog.version -ne 2 -or @($catalog.images).Count -ne 2) { throw 'Expected exactly two imported images.' }
$files = @($catalog.images | ForEach-Object { $_.file })
if (@($files | Select-Object -Unique).Count -ne 2) { throw 'Duplicate names were not separated.' }
foreach ($file in $files) {
    if ((Get-FileHash -LiteralPath (Join-Path $imported $file)).Hash -ne $sourceHash) { throw 'Imported image bytes changed.' }
}
if (Test-Path -LiteralPath (Join-Path $imported 'invalid.png')) { throw 'Invalid image was retained.' }
if (Test-Path -LiteralPath (Join-Path $imported 'unsupported.txt')) { throw 'Unsupported file was retained.' }
if ((Get-FileHash -LiteralPath $valid).Hash -ne $sourceHash) { throw 'Source image changed.' }
Write-Output 'PASS: Unicode and percent paths, duplicate names, invalid and unsupported files, source preservation'

$savedCatalog = (Get-FileHash -LiteralPath $catalogPath).Hash
Invoke-Smoke
if ((Get-FileHash -LiteralPath $catalogPath).Hash -ne $savedCatalog) { throw 'Restart rewrote the catalog.' }
Invoke-Smoke -Imports @((Join-Path $imported $files[0]))
if (@((Get-Content -LiteralPath $catalogPath -Raw | ConvertFrom-Json).images).Count -ne 2) { throw 'Existing image was imported twice.' }
Write-Output 'PASS: restart and reuse of an imported image'

[IO.File]::WriteAllText($catalogPath, '{invalid catalog')
$damagedCatalog = (Get-FileHash -LiteralPath $catalogPath).Hash
Invoke-Smoke
if ((Get-FileHash -LiteralPath $catalogPath).Hash -ne $damagedCatalog) { throw 'Invalid catalog was overwritten.' }
Write-Output 'PASS: damaged catalog preserved without crashing'
Write-Output "Evidence retained at: $testRoot"
