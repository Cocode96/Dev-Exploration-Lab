$ErrorActionPreference = 'Stop'
$downloadRoot = Join-Path $PSScriptRoot 'external/Kenney'
New-Item -ItemType Directory -Force -Path $downloadRoot | Out-Null
$packs = @(
    @{Name='characters'; Url='https://kenney.nl/media/pages/assets/animated-characters-protagonists/608191acc4-1774773108/kenney_animated-characters-protagonists.zip'; Hash='EC3787DE70FA2200256848D74201B10F6B6C3126594E9857BF989753312C2B84'},
    @{Name='village'; Url='https://kenney.nl/media/pages/assets/city-kit-suburban/2c871b7af2-1745479373/kenney_city-kit-suburban_20.zip'; Hash='5869C35CF30B1C87BDB2D197B6D325EEBADD2EF08EA27F04797E8E08D77A9A39'}
)
foreach ($pack in $packs) {
    $archive = Join-Path $downloadRoot ($pack.Name + '.zip')
    if (!(Test-Path -LiteralPath $archive)) { Invoke-WebRequest $pack.Url -OutFile $archive }
    if ((Get-FileHash -LiteralPath $archive).Hash -ne $pack.Hash) { throw 'Asset archive hash mismatch' }
    Expand-Archive -LiteralPath $archive -DestinationPath (Join-Path $downloadRoot $pack.Name) -Force
}
$ufbxRoot = Join-Path $PSScriptRoot 'external/ufbx'
New-Item -ItemType Directory -Force -Path $ufbxRoot | Out-Null
$commit = '1d097696e33b367bb3152b175aeb2d95193f9b6e'
foreach ($file in @('ufbx.h','ufbx.c','LICENSE')) {
    if (!(Test-Path -LiteralPath (Join-Path $ufbxRoot $file))) {
        Invoke-WebRequest "https://raw.githubusercontent.com/ufbx/ufbx/$commit/$file" -OutFile (Join-Path $ufbxRoot $file)
    }
}
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$msbuild = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (!$msbuild) { throw 'Visual Studio C++ v145 tools are required.' }
& $msbuild (Join-Path $PSScriptRoot 'Tools/BakeVillage.vcxproj') /m /nologo /verbosity:minimal /p:Configuration=Release /p:Platform=x64
if ($LASTEXITCODE -ne 0) { throw 'Asset converter build failed' }
$baker = Join-Path $PSScriptRoot 'x64/AssetTools/BakeVillage.exe'
$destination = Join-Path $PSScriptRoot 'Assets/Village'
New-Item -ItemType Directory -Force -Path $destination | Out-Null
foreach ($name in @('building-type-a','building-type-c','building-type-f','building-type-i','tree-large','tree-small','fence','planter')) {
    & $baker (Join-Path $downloadRoot "village/Models/FBX format/$name.fbx") (Join-Path $destination "$name.mesh")
    if ($LASTEXITCODE -ne 0) { throw "Failed to bake $name" }
}
foreach ($clip in @('idle','run')) {
    & $baker (Join-Path $downloadRoot 'characters/Model/characterMedium.fbx') (Join-Path $destination "$clip.mesh") (Join-Path $downloadRoot "characters/Animations/$clip.fbx")
    if ($LASTEXITCODE -ne 0) { throw "Failed to bake $clip" }
}
Copy-Item -LiteralPath (Join-Path $downloadRoot 'village/Models/FBX format/Textures/colormap.png') -Destination $destination -Force
foreach ($skin in @('skaterMaleA','skaterFemaleA','criminalMaleA')) {
    Copy-Item -LiteralPath (Join-Path $downloadRoot "characters/Skins/$skin.png") -Destination $destination -Force
}
Copy-Item -LiteralPath (Join-Path $downloadRoot 'village/License.txt') -Destination (Join-Path $destination 'Kenney-City-LICENSE.txt') -Force
Copy-Item -LiteralPath (Join-Path $downloadRoot 'characters/License.txt') -Destination (Join-Path $destination 'Kenney-Characters-LICENSE.txt') -Force
Copy-Item -LiteralPath (Join-Path $ufbxRoot 'LICENSE') -Destination (Join-Path $destination 'ufbx-LICENSE.txt') -Force
