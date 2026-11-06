param(
    [string]$ContextConfig = (Join-Path $PSScriptRoot 'data/private/work-context.json'),
    [string]$AgentConfig = (Join-Path $PSScriptRoot 'data/private/code-agent.json'),
    [string]$Adapter = '',
    [string]$Scope = 'game-ai'
)
$ErrorActionPreference = 'Stop'
if (!(Test-Path -LiteralPath $ContextConfig)) {
    throw 'Copy data/work-context.example.json to data/private/work-context.json and set your project paths.'
}
$Host.UI.RawUI.WindowTitle = 'Qwen Companion - Work Context'
[Console]::InputEncoding = [System.Text.UTF8Encoding]::new()
[Console]::OutputEncoding = [System.Text.UTF8Encoding]::new()
$runArgs = @('talk', '--scope', $Scope, '--work-context-config', (Resolve-Path -LiteralPath $ContextConfig).Path)
if ($Adapter) { $runArgs += @('--adapter', $Adapter) }
if (Test-Path -LiteralPath $AgentConfig) {
    $runArgs += @('--agent-config', (Resolve-Path -LiteralPath $AgentConfig).Path)
    $Host.UI.RawUI.WindowTitle = 'Qwen Companion - Code Agent'
}
& (Join-Path $PSScriptRoot 'Run.ps1') @runArgs
