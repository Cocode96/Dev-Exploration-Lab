param([string]$OutputRoot=(Join-Path $PSScriptRoot '../../dist'))
$ErrorActionPreference='Stop'
$root=(Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$items=@(
 @('timestep','TimestepLab','시간 간격과 보간'),
 @('update-order','UpdateOrderLab','갱신 순서'),
 @('object-lifecycle','LifecycleLab','객체 수명'),
 @('collision-broadphase','BroadphaseLab','충돌 후보'),
 @('resource-loading','ResourceLoadingLab','리소스 로딩'),
 @('input-replay','InputReplayLab','입력 재생')
)
$version=(Get-Content (Join-Path $PSScriptRoot 'VERSION') -Raw).Trim()
$release=Join-Path $OutputRoot "GameLoopLabs-v$version-win64"
$archive="$release.zip"
if((Test-Path -LiteralPath $release) -or (Test-Path -LiteralPath $archive)){throw 'Preserve the previous suite; use a new output folder/version.'}
New-Item -ItemType Directory -Path $release -Force|Out-Null
$menu=[Collections.Generic.List[string]]::new()
$menu.Add('@echo off');$menu.Add('chcp 65001 >nul');$menu.Add(':menu');$menu.Add('cls');$menu.Add('echo 게임 루프 비교 실험실');$menu.Add('echo.')
$products=@()
for($i=0;$i -lt $items.Count;$i++){
 $item=$items[$i];$source=Join-Path $root ("experiments/cpp/game-loop/"+$item[0])
 $appVersion=(Get-Content (Join-Path $source 'VERSION') -Raw).Trim()
 $zip=Join-Path $source ("dist/"+$item[1]+"-v"+$appVersion+"-win64.zip")
 if((Get-FileHash -LiteralPath $zip).Hash -ne ((Get-Content "$zip.sha256" -Raw).Trim() -split '\s+')[0]){throw 'App archive hash mismatch'}
 Expand-Archive -LiteralPath $zip -DestinationPath (Join-Path $release $item[1])
 $products+=@{product=$item[1];version=$appVersion;archiveHash=(Get-FileHash $zip).Hash}
 $menu.Add("echo $($i+1). $($item[2])")
}
$menu.Add('echo Q. 종료');$menu.Add('choice /C 123456Q /N /M "실험 번호: "');$menu.Add('if errorlevel 7 exit /b')
for($i=$items.Count-1;$i -ge 0;$i--){$menu.Add("if errorlevel $($i+1) goto app$($i+1)")}
for($i=0;$i -lt $items.Count;$i++){
 $app=$items[$i][1];$menu.Add(":app$($i+1)");$menu.Add('start "" "%~dp0'+$app+'\'+$app+'.exe"');$menu.Add('goto menu')
}
[IO.File]::WriteAllLines((Join-Path $release 'START.cmd'),$menu,[Text.UTF8Encoding]::new($false))
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'README.md') -Destination (Join-Path $release 'README.md')
Copy-Item -LiteralPath (Join-Path $root 'experiments/cpp/game-loop/common/README.md') -Destination (Join-Path $release 'UI-README.md')
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'VALIDATION.md') -Destination (Join-Path $release 'VALIDATION.md')
$products|ConvertTo-Json|Set-Content (Join-Path $release 'products.json') -Encoding utf8
Get-ChildItem -LiteralPath $release -File -Recurse|ForEach-Object{
 "$( (Get-FileHash -LiteralPath $_.FullName).Hash )  $([IO.Path]::GetRelativePath($release,$_.FullName).Replace('\','/'))"
}|Set-Content (Join-Path $release 'SHA256SUMS.txt') -Encoding ascii
Compress-Archive -Path (Join-Path $release '*') -DestinationPath $archive
"$((Get-FileHash $archive).Hash)  $([IO.Path]::GetFileName($archive))"|Set-Content "$archive.sha256" -Encoding ascii
"Suite: $archive"
