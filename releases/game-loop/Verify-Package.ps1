#Requires -Version 7.0
param([Parameter(Mandatory)][string]$Archive)
$ErrorActionPreference = 'Stop'
$Archive = (Resolve-Path -LiteralPath $Archive).Path
$expected = ((Get-Content -LiteralPath "$Archive.sha256" -Raw).Trim() -split '\s+')[0]
if ((Get-FileHash -LiteralPath $Archive).Hash -ne $expected) { throw 'Suite ZIP hash mismatch.' }
$scratch = Join-Path ([IO.Path]::GetTempPath()) ('game-loop-suite-' + [guid]::NewGuid().ToString('N'))
Expand-Archive -LiteralPath $Archive -DestinationPath $scratch
foreach ($line in (Get-Content -LiteralPath (Join-Path $scratch 'SHA256SUMS.txt'))) {
    if ($line -notmatch '^([0-9A-Fa-f]{64})  (.+)$') { throw 'Invalid hash line.' }
    $hash = $Matches[1]
    $path = [IO.Path]::GetFullPath((Join-Path $scratch $Matches[2]))
    if (-not $path.StartsWith($scratch + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) { throw 'Payload path leaves extraction folder.' }
    if ((Get-FileHash -LiteralPath $path).Hash -ne $hash) { throw "Payload mismatch: $path" }
}
$products = @(Get-Content -LiteralPath (Join-Path $scratch 'products.json') -Raw | ConvertFrom-Json)
if ($products.Count -ne 6) { throw 'Expected six labs.' }
$launcher = Get-Content -LiteralPath (Join-Path $scratch 'START.cmd') -Raw
foreach ($product in $products) {
    $relative = "$($product.product)\$($product.product).exe"
    $exe = Join-Path $scratch $relative
    if (-not $launcher.Contains($relative)) { throw "Launcher target missing: $relative" }
    if ((& $exe --version) -ne $product.version -or $LASTEXITCODE -ne 0) { throw 'App version mismatch.' }
    & $exe --self-test
    if ($LASTEXITCODE -ne 0) { throw "Self-test failed: $relative" }
}
"PASS: suite archive and payload hashes, six versions/self-tests and launcher targets. Extracted: $scratch"
