param([Parameter(Mandatory)][string]$Directory)
$ErrorActionPreference='Stop'
$Directory=(Resolve-Path -LiteralPath $Directory).Path
$items=Get-Content -LiteralPath (Join-Path $Directory 'code-map.json') -Raw -Encoding UTF8 | ConvertFrom-Json
$outputLines=[Collections.Generic.List[string]]::new()
$outputLines.Add('#pragma once')
$outputLines.Add('#include "Ui.h"')
$outputLines.Add('#include <array>')
$outputLines.Add('inline constexpr std::array<Lab::CodeSnippet, '+$items.Count+'> code_catalog{{')
foreach($item in $items){
    $lines=@(Get-Content -LiteralPath (Join-Path $Directory $item.file) -Encoding UTF8)
    $matches=@(0..($lines.Count-1)|Where-Object {$lines[$_].Contains($item.start)})
    if($matches.Count -ne 1){throw "Ambiguous source start: $($item.file) / $($item.start)"}
    $first=$matches[0]; $last=$lines.Count
    if($item.end){
        $ends=@(($first+1)..($lines.Count-1)|Where-Object {$lines[$_].Contains($item.end)})
        if($ends.Count -eq 0){throw "Missing source end: $($item.end)"}
        $last=$ends[0]
    }
    $code=($lines[$first..($last-1)] -join [Environment]::NewLine).TrimEnd()
    foreach($value in @($item.title,$item.file,$code,$item.focus)){
        if($value.Contains(')LABSRC"')){throw 'Raw-string delimiter collision'}
    }
    $outputLines.Add('{R"LABSRC('+$item.title+')LABSRC",R"LABSRC('+$item.file+')LABSRC",'+($first+1)+',R"LABSRC('+$code+')LABSRC",R"LABSRC('+$item.focus+')LABSRC"},')
}
$outputLines.Add('}};')
$result=($outputLines -join [Environment]::NewLine)+[Environment]::NewLine
$build=Join-Path $Directory 'build'
New-Item -ItemType Directory -Path $build -Force|Out-Null
$output=Join-Path $build 'code_catalog.h'
if(-not (Test-Path -LiteralPath $output) -or (Get-Content -LiteralPath $output -Raw -Encoding UTF8) -cne $result){
    [IO.File]::WriteAllText($output,$result,[Text.UTF8Encoding]::new($false))
}
Write-Output "Embedded $($items.Count) source excerpts."
