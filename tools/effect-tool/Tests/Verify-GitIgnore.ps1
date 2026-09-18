$ErrorActionPreference = 'Stop'
$repoRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../../..'))
$extensions = @('png', 'jpg', 'jpeg', 'dds', 'bmp', 'tif', 'tiff', 'tga', 'gif', 'webp', 'avif', 'hdr', 'exr', 'psd', 'svg', 'ico', 'ktx', 'ktx2')
foreach ($extension in $extensions) {
    foreach ($case in @($extension, $extension.ToUpperInvariant())) {
        # Check outside Bin as well, so an accidental copy next to code stays ignored.
        $path = "tools/effect-tool/Resources/ignore-check.$case"
        & git -C $repoRoot check-ignore --quiet --no-index -- $path
        if ($LASTEXITCODE -ne 0) { throw "Image extension is not ignored: $path" }
    }
}
$tracked = @(& git -C $repoRoot ls-files -- tools/effect-tool)
if ($LASTEXITCODE -ne 0) { throw 'Could not inspect tracked tool files.' }
foreach ($path in $tracked) {
    if ([IO.Path]::GetExtension($path).TrimStart('.').ToLowerInvariant() -in $extensions) {
        throw "Image already staged or tracked: $path"
    }
    if ($path -match '^tools/effect-tool/(Bin|build|dist|Default/x64)/' -or $path -like '*/Mabinogi.local.props') {
        throw "Local artifact already staged or tracked: $path"
    }
}
Write-Output 'PASS: 36 image extension cases ignored; no images, local paths or build artifacts in the index'
