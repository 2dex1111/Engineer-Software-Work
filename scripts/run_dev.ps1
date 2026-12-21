[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release')]
    [string]$Config = 'Release',
    [string]$ProjectFile = '',
    [string]$QtBin = 'C:\Qt\Qt5.14.2\5.14.2\msvc2017_64\bin'
)

$ErrorActionPreference = 'Stop'
$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$exe = Join-Path $projectRoot "build\bin\$Config\TASApp.exe"
if (-not (Test-Path $exe)) {
    throw "TASApp.exe 不存在：$exe。请先执行 scripts\build.ps1。"
}

if (Test-Path $QtBin) {
    $env:PATH = "$QtBin;$env:PATH"
} else {
    Write-Warning "未找到 Qt bin 目录：$QtBin。若 TASApp 无法启动，请用 -QtBin 指定 Qt 的 bin 路径。"
}

$appArgs = @()
if (-not [string]::IsNullOrWhiteSpace($ProjectFile)) {
    if (-not (Test-Path $ProjectFile)) {
        throw "工程文件不存在：$ProjectFile"
    }
    $appArgs += (Resolve-Path $ProjectFile).Path
}

& $exe @appArgs
exit $LASTEXITCODE
