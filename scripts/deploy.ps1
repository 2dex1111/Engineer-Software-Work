[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release')]
    [string]$Config = 'Release',
    [string]$Destination = '',
    [string]$QtBin = 'C:\Qt\Qt5.14.2\5.14.2\msvc2017_64\bin'
)

$ErrorActionPreference = 'Stop'
$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$binDir = Join-Path $projectRoot "build\bin\$Config"
if ([string]::IsNullOrWhiteSpace($Destination)) {
    $Destination = Join-Path $projectRoot 'dist\TAS'
}
$Destination = [System.IO.Path]::GetFullPath($Destination)

$exeName = 'TASApp.exe'
$sourceExe = Join-Path $binDir $exeName
if (-not (Test-Path $sourceExe)) {
    throw "未找到构建产物：$sourceExe。请先执行 scripts\build.ps1。"
}

New-Item -ItemType Directory -Path $Destination -Force | Out-Null
Copy-Item $sourceExe (Join-Path $Destination $exeName) -Force

foreach ($dllName in @('FITKCore.dll', 'FITKAppFramework.dll')) {
    $sourceDll = Join-Path $binDir $dllName
    if (Test-Path $sourceDll) {
        Copy-Item $sourceDll (Join-Path $Destination $dllName) -Force
    }
}

$windeployqt = Join-Path $QtBin 'windeployqt.exe'
if (-not (Test-Path $windeployqt)) {
    throw "未找到 windeployqt.exe：$windeployqt。请用 -QtBin 指定 Qt bin 目录。"
}

& $windeployqt --release --no-translations --no-system-d3d-compiler --no-opengl-sw (Join-Path $Destination $exeName)
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

# windeployqt 只分析 TASApp.exe 的直接依赖，FastCAE 的 FITKAppFramework.dll 还依赖 Qt5Network.dll。
$qtNetwork = Join-Path $QtBin 'Qt5Network.dll'
if (-not (Test-Path $qtNetwork)) {
    throw "未找到 Qt5Network.dll：$qtNetwork"
}
Copy-Item $qtNetwork (Join-Path $Destination 'Qt5Network.dll') -Force

$sample = Join-Path $projectRoot 'Models\sample_three_bar_truss.tasproj'
if (Test-Path $sample) {
    Copy-Item $sample (Join-Path $Destination 'sample_three_bar_truss.tasproj') -Force
}

Write-Host "Deployment ready: $Destination"
Write-Host "Run: $(Join-Path $Destination $exeName)"
exit 0
