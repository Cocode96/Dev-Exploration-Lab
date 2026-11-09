param([string]$Python = 'python', [string]$OutputRoot = (Join-Path $PSScriptRoot '../../../dist'))
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    & $Python -X utf8 -m unittest -v
    if ($LASTEXITCODE -ne 0) { throw 'Tests failed' }
    & $Python -m py_compile context_store.py dashboard.py install.py test_context.py
    if ($LASTEXITCODE -ne 0) { throw 'Syntax check failed' }
    $version = (Get-Content VERSION -Raw).Trim()
    $folder = Join-Path $OutputRoot "PersonalWorkContext-v$version"
    $zip = "$folder.zip"
    if ((Test-Path $folder) -or (Test-Path $zip)) { throw 'Release already exists' }
    New-Item -ItemType Directory -Path $folder -Force | Out-Null
    $files = @('VERSION','context_store.py','dashboard.py','index.html','install.py','test_context.py','Open-Dashboard.ps1','Package.ps1','README.md','VALIDATION.md')
    foreach ($file in $files) { Copy-Item -LiteralPath $file -Destination (Join-Path $folder $file) }
    $hashes = foreach ($file in $files) { "$((Get-FileHash (Join-Path $folder $file) -Algorithm SHA256).Hash)  $file" }
    $hashes | Set-Content (Join-Path $folder 'SHA256SUMS.txt') -Encoding ascii
    Compress-Archive -Path (Join-Path $folder '*') -DestinationPath $zip
    "$((Get-FileHash $zip -Algorithm SHA256).Hash)  $([IO.Path]::GetFileName($zip))" | Set-Content "$zip.sha256" -Encoding ascii
    Write-Output $zip
} finally { Pop-Location }
