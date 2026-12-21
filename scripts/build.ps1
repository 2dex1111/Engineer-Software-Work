[CmdletBinding()]
param(
    [string]$QtPrefix = 'C:/Qt/Qt5.14.2/5.14.2/msvc2017_64',
    [string]$FastCAERoot = '',
    [string]$BuildDir = '',
    [ValidateSet('Debug', 'Release')]
    [string]$Config = 'Release',
    [switch]$NoFastCAE
)

$ErrorActionPreference = 'Stop'
$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
if ([string]::IsNullOrWhiteSpace($BuildDir)) {
    $BuildDir = Join-Path $projectRoot 'build'
}

if (-not $NoFastCAE -and [string]::IsNullOrWhiteSpace($FastCAERoot)) {
    $candidates = @()
    if ($env:FASTCAE_ROOT) {
        $candidates += $env:FASTCAE_ROOT
    }
    $candidates += (Join-Path $projectRoot '..\FITK_Apps\APPRadioss')

    foreach ($candidate in $candidates) {
        if ($candidate -and (Test-Path (Join-Path $candidate 'FITK_Kernel\FITKAppFramework\FITKAppFramework.h'))) {
            $FastCAERoot = (Resolve-Path $candidate).Path
            break
        }
    }
}

$cmake = 'C:\mingw64\bin\cmake.exe'
if (-not (Test-Path $cmake)) {
    $cmake = 'cmake'
}

$configureArgs = @(
    '-S', $projectRoot,
    '-B', $BuildDir,
    '-G', 'Visual Studio 17 2022',
    '-A', 'x64',
    "-DCMAKE_PREFIX_PATH=$QtPrefix"
)

if ($NoFastCAE) {
    $configureArgs += '-DTAS_ENABLE_FASTCAE=OFF'
    Write-Host 'Building TAS in standalone Qt mode (FastCAE disabled).'
} else {
    if ([string]::IsNullOrWhiteSpace($FastCAERoot)) {
        throw 'FastCAE root not found. Use -FastCAERoot <APPRadioss path> or set FASTCAE_ROOT, or use -NoFastCAE.'
    }
    $configureArgs += "-DTAS_FASTCAE_ROOT=$FastCAERoot"
    Write-Host "FastCAE root: $FastCAERoot"
}

Write-Host "Configuring TAS: $projectRoot -> $BuildDir"
& $cmake @configureArgs
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

Write-Host "Building TAS ($Config)..."
& $cmake --build $BuildDir --config $Config --parallel 8
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

Write-Host "Build succeeded: $(Join-Path $BuildDir "bin\$Config\TASApp.exe")"
exit 0
