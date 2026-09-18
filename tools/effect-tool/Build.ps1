param(
    [ValidateSet('Debug', 'Release')][string]$Configuration = 'Release',
    [string]$MabinogiRoot = $env:MABINOGI_ROOT,
    [switch]$Package
)
$ErrorActionPreference = 'Stop'
$toolBin = Join-Path $PSScriptRoot 'Bin'
$buildRoot = Join-Path $PSScriptRoot 'build'
$localProps = Join-Path $PSScriptRoot 'Default/Mabinogi.local.props'
if (-not $MabinogiRoot -and (Test-Path -LiteralPath $localProps)) {
    [xml]$settings = Get-Content -LiteralPath $localProps -Raw
    $MabinogiRoot = [string]$settings.Project.PropertyGroup.MabinogiRoot
}
if (-not $MabinogiRoot) { throw 'Pass -MabinogiRoot with the local Mabinogi-Project folder, or set MABINOGI_ROOT.' }
$MabinogiRoot = (Resolve-Path -LiteralPath $MabinogiRoot).Path
foreach ($relative in @('Engine/Default/Engine.vcxproj', 'Engine/Public/GameInstance.h', 'Client/IMGUI/private/imgui.cpp', 'Client/Bin/Resources/Textures/Snow/Snow.png', 'FBX_Converter/Output/EffectMesh')) {
    if (-not (Test-Path -LiteralPath (Join-Path $MabinogiRoot $relative))) { throw "Missing Mabinogi dependency: $relative" }
}
if (-not (Select-String -LiteralPath (Join-Path $MabinogiRoot 'Engine/Default/Engine.vcxproj') -Pattern 'EffectToolBuild' -Quiet)) {
    throw 'This engine needs EFFECT_TOOL support (Mabinogi commit 847b7af8 or a compatible later revision).'
}
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$msbuild = & $vswhere -latest -products * -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (-not $msbuild) { throw 'Visual Studio MSBuild was not found.' }
$sdkRoot = Join-Path ${env:ProgramFiles(x86)} 'Windows Kits/10/bin'
$fxc = Get-ChildItem -LiteralPath $sdkRoot -Directory |
    Sort-Object Name -Descending |
    ForEach-Object { Join-Path $_.FullName 'x64/fxc.exe' } |
    Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
if (-not $fxc) { throw 'Windows SDK fxc.exe was not found.' }
New-Item -ItemType Directory -Path $toolBin, $buildRoot -Force | Out-Null
$escapedRoot = [Security.SecurityElement]::Escape($MabinogiRoot)
"<Project><PropertyGroup><MabinogiRoot>$escapedRoot</MabinogiRoot></PropertyGroup></Project>" | Set-Content -LiteralPath $localProps -Encoding utf8
$version = (Get-Content -LiteralPath (Join-Path $PSScriptRoot 'VERSION') -Raw).Trim()
if ($version -notmatch '^\d+\.\d+\.\d+$') { throw 'VERSION must contain a major.minor.patch number.' }
$versionHeader = "#pragma once`n#define EFFECT_TOOL_VERSION_WIDE L`"$version`"`n"
$versionHeaderPath = Join-Path $buildRoot 'define_version.h'
if (-not (Test-Path -LiteralPath $versionHeaderPath) -or (Get-Content -LiteralPath $versionHeaderPath -Raw) -cne $versionHeader) {
    [IO.File]::WriteAllText($versionHeaderPath, $versionHeader)
}
# Keep engine output and intermediate files in this tool; do not run the game's SDK copy step.
$engineIntermediate = Join-Path $buildRoot "Engine/$Configuration"
& $msbuild (Join-Path $MabinogiRoot 'Engine/Default/Engine.vcxproj') /m:4 "/p:Configuration=$Configuration" /p:Platform=x64 /p:EffectToolBuild=true /p:PostBuildEventUseInBuild=false "/p:OutDir=$toolBin\" "/p:IntDir=$engineIntermediate\" /v:quiet
if ($LASTEXITCODE -ne 0) { throw 'Engine build failed.' }
& $msbuild (Join-Path $PSScriptRoot 'Default/EffectTool.vcxproj') /m:4 "/p:Configuration=$Configuration" /p:Platform=x64 /v:quiet
if ($LASTEXITCODE -ne 0) { throw 'EffectTool build failed.' }

$shaderDestination = Join-Path $toolBin 'ShaderFiles'
New-Item -ItemType Directory -Path $shaderDestination -Force | Out-Null
Get-ChildItem -LiteralPath (Join-Path $PSScriptRoot 'Resources/ShaderFiles') -File | Copy-Item -Destination $shaderDestination -Force
foreach ($shader in Get-ChildItem -LiteralPath $shaderDestination -Filter '*.hlsl') {
    $compiled = [IO.Path]::ChangeExtension($shader.FullName, '.fxo')
    & $fxc /nologo /T fx_5_0 /O1 /Fo $compiled $shader.FullName
    if ($LASTEXITCODE -ne 0) { throw "Shader compilation failed: $($shader.Name)" }
}
$textures = Join-Path $toolBin 'Resources/Textures'
New-Item -ItemType Directory -Path (Join-Path $textures 'Snow') -Force | Out-Null
Copy-Item -Path (Join-Path $MabinogiRoot 'Client/Bin/Resources/Textures/Snow/*') -Destination (Join-Path $textures 'Snow') -Force
Copy-Item -LiteralPath (Join-Path $MabinogiRoot 'Client/Bin/Resources/Textures/VFX_Distortion_Screen_Mask_02.dds') -Destination $textures -Force
$imageSettings = Join-Path $toolBin 'image-source.json'
if (-not (Test-Path -LiteralPath $imageSettings)) {
    @{ projectRoot = (Join-Path $MabinogiRoot 'Client/Bin/Resources/Textures/EffectTexture') } | ConvertTo-Json | Set-Content -LiteralPath $imageSettings -Encoding utf8
}
# Seed only missing files, preserving edited presets and local model replacements.
foreach ($mapping in @(
    @{ Source = 'Client/Bin/DataFiles/EffectPresets'; Target = 'DataFiles/EffectPresets' },
    @{ Source = 'FBX_Converter/Output/EffectMesh'; Target = 'Resources/Models/EffectMesh' }
)) {
    $source = Join-Path $MabinogiRoot $mapping.Source
    $destinationRoot = Join-Path $toolBin $mapping.Target
    New-Item -ItemType Directory -Path $destinationRoot -Force | Out-Null
    foreach ($file in Get-ChildItem -LiteralPath $source -File -Recurse) {
        $relative = $file.FullName.Substring($source.Length + 1)
        $destination = Join-Path $destinationRoot $relative
        if (-not (Test-Path -LiteralPath $destination)) {
            New-Item -ItemType Directory -Path (Split-Path -Parent $destination) -Force | Out-Null
            Copy-Item -LiteralPath $file.FullName -Destination $destination
        }
    }
}
$soundDll = if ($Configuration -eq 'Debug') { 'fmodL.dll' } else { 'fmod.dll' }
Copy-Item -LiteralPath (Join-Path $MabinogiRoot "Engine/Bin/$soundDll") -Destination $toolBin -Force

if ($Package) {
    if ($Configuration -ne 'Release') { throw 'Release configuration is required for packaging.' }
    $dist = Join-Path $PSScriptRoot 'dist'
    $release = Join-Path $dist "EffectTool-v$version-win64"
    # Assemble in a fresh staging directory so previous local imports cannot enter a new package.
    $staging = Join-Path $dist ('staging-' + [guid]::NewGuid().ToString('N'))
    $releaseBin = Join-Path $staging 'Bin'
    New-Item -ItemType Directory -Path $releaseBin, (Join-Path $staging 'Default') -Force | Out-Null
    foreach ($name in @('EffectTool.exe', 'Engine.dll', 'fmod.dll')) {
        Copy-Item -LiteralPath (Join-Path $toolBin $name) -Destination $releaseBin
    }
    foreach ($folder in @('ShaderFiles', 'DataFiles')) {
        Copy-Item -LiteralPath (Join-Path $toolBin $folder) -Destination $releaseBin -Recurse
    }
    $releaseTextures = Join-Path $releaseBin 'Resources/Textures'
    New-Item -ItemType Directory -Path $releaseTextures -Force | Out-Null
    Copy-Item -LiteralPath (Join-Path $textures 'Snow') -Destination $releaseTextures -Recurse
    Copy-Item -LiteralPath (Join-Path $textures 'VFX_Distortion_Screen_Mask_02.dds') -Destination $releaseTextures
    Copy-Item -LiteralPath (Join-Path $toolBin 'Resources/Models') -Destination (Join-Path $releaseBin 'Resources') -Recurse
    # Each recipient connects their own image library. Do not distribute absolute local paths or imports.
    '{"projectRoot":""}' | Set-Content -LiteralPath (Join-Path $releaseBin 'image-source.json') -Encoding utf8
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'README.md') -Destination $staging
    $licenses = Join-Path $staging 'licenses'
    New-Item -ItemType Directory -Path $licenses -Force | Out-Null
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'ThirdParty/json/LICENSE.MIT') -Destination (Join-Path $licenses 'nlohmann-json.txt')
    # Retain previous packages instead of deleting user edits inside an extracted release folder.
    if (Test-Path -LiteralPath $release) {
        $backup = "$release-previous-$([guid]::NewGuid().ToString('N'))"
        $resolvedRelease = (Resolve-Path -LiteralPath $release).Path
        $resolvedDist = (Resolve-Path -LiteralPath $dist).Path.TrimEnd('\') + '\'
        if (-not $resolvedRelease.StartsWith($resolvedDist, [StringComparison]::OrdinalIgnoreCase)) { throw 'Release path escaped dist.' }
        Move-Item -LiteralPath $resolvedRelease -Destination $backup
    }
    $resolvedStaging = (Resolve-Path -LiteralPath $staging).Path
    $resolvedDist = (Resolve-Path -LiteralPath $dist).Path.TrimEnd('\') + '\'
    if (-not $resolvedStaging.StartsWith($resolvedDist, [StringComparison]::OrdinalIgnoreCase)) { throw 'Staging path escaped dist.' }
    Move-Item -LiteralPath $resolvedStaging -Destination $release
    Compress-Archive -Path (Join-Path $release '*') -DestinationPath "$release.zip" -Force
    $hash = (Get-FileHash -LiteralPath "$release.zip" -Algorithm SHA256).Hash
    "$hash  $([IO.Path]::GetFileName($release)).zip" | Set-Content -LiteralPath (Join-Path $dist 'SHA256SUMS.txt') -Encoding ascii
    Write-Output "Package: $release.zip"
}
Write-Output "Executable: $(Join-Path $toolBin 'EffectTool.exe')"
