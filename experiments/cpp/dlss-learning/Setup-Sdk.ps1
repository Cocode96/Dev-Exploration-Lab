$ErrorActionPreference = 'Stop'
$sdkCommit = '374959484e79a640feaba44c93ac8cfb0a03f5b5'
$sdkRoot = Join-Path $PSScriptRoot 'external/DLSS'
$sdkFiles = [ordered]@{
    'include/nvsdk_ngx.h' = 'DC38E7467CF415379C9D12AE1B6E4A494C453ED92720FB53E92AECB523E7B848'
    'include/nvsdk_ngx_defs.h' = 'EA23F33497CD274860D1C25A97644FCE807DCB0037C594547203343103FAD03E'
    'include/nvsdk_ngx_params.h' = '943BC8CC5CDAE03B6303016FBAD3183636F2335AE27A2D18776798C3B4EFABBC'
    'lib/Windows_x86_64/x64/nvsdk_ngx_d.lib' = '4B6CECAD7F1906571C94010241F650E4A5457E64FAD49DDACCB82DE79F6C2999'
    'lib/Windows_x86_64/x64/nvsdk_ngx_d_dbg.lib' = '712F18162C8C8766C92C98031B52D2BA34EE0AD027BA79731278EE6B63CD3E02'
    'lib/Windows_x86_64/rel/nvngx_dlss.dll' = '3975567B8943C53ACCE397F2B72380092F84F162D00B0D2C7D08A1025C563983'
    'LICENSE.txt' = 'D4216E39EBEF5F9B50A6712EBB37BEEB5379862A67733A9999C651F21592AAF0'
}
foreach ($sdkFile in $sdkFiles.GetEnumerator()) {
    $destination = Join-Path $sdkRoot $sdkFile.Key
    if ((Test-Path -LiteralPath $destination) -and
        ((Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash -eq $sdkFile.Value)) {
        Write-Output "Verified: $($sdkFile.Key)"
        continue
    }
    New-Item -ItemType Directory -Force -Path (Split-Path $destination) | Out-Null
    Invoke-WebRequest "https://raw.githubusercontent.com/NVIDIA/DLSS/$sdkCommit/$($sdkFile.Key)" -OutFile $destination
    if ((Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash -ne $sdkFile.Value) {
        throw "SDK checksum mismatch: $($sdkFile.Key)"
    }
    Write-Output "Downloaded and verified: $($sdkFile.Key)"
}
