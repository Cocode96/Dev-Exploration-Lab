param([string]$DataHome = (Join-Path $env:LOCALAPPDATA 'PersonalWorkContext'))
$ErrorActionPreference = 'Stop'
$installation = Get-Content -LiteralPath (Join-Path $DataHome 'installation.json') -Raw | ConvertFrom-Json
$url = 'http://127.0.0.1:8766/'
$running = $false
try {
    $page = Invoke-WebRequest -Uri $url -UseBasicParsing -TimeoutSec 2
    if ($page.Content -notmatch 'PERSONAL WORK CONTEXT') { throw 'Port 8766 belongs to another application.' }
    $running = $true
} catch {
    if ($_.Exception.Message -like '*belongs to another*') { throw }
}
if (!$running) {
    $script = Join-Path $installation.release 'context_store.py'
    Start-Process -FilePath $installation.python -ArgumentList @('-X','utf8',('"'+$script+'"'),'--home',('"'+$DataHome+'"'),'serve') -WindowStyle Hidden -RedirectStandardOutput (Join-Path $DataHome 'dashboard.out.log') -RedirectStandardError (Join-Path $DataHome 'dashboard.err.log') | Out-Null
    $ready = $false
    for ($attempt = 0; $attempt -lt 20; $attempt++) {
        Start-Sleep -Milliseconds 150
        try {
            $page = Invoke-WebRequest -Uri $url -UseBasicParsing -TimeoutSec 1
            if ($page.Content -match 'PERSONAL WORK CONTEXT') { $ready = $true; break }
        } catch { }
    }
    if (!$ready) { throw 'Dashboard did not start. Check dashboard.err.log in DataHome.' }
}
Start-Process $url
