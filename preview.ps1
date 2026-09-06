#Requires -Version 5.1
[CmdletBinding()]
param(
    [Parameter(Position = 0)]
    [ValidateSet('normal', 'storm', 'long-text', 'offline', 'offline-startup', 'missing-weather', 'missing-calendar', 'empty-calendar', 'missing-quote', 'night', 'wind', 'unknown')]
    [string]$Scenario = 'normal',
    [switch]$BuildOnly
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere)) {
    throw 'Install Visual Studio 2022 or 2026 (or Build Tools) with Desktop development with C++, including the Windows SDK and C++ CMake tools for Windows.'
}

$vsArgs = @('-latest', '-products', '*', '-version', '[17.0,19.0)', '-requires', 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64')
$vsPath = & $vswhere @vsArgs -property installationPath
if (-not $vsPath) {
    throw 'In Visual Studio Installer, add Desktop development with C++ to Visual Studio 2022 or 2026, including the Windows SDK and C++ CMake tools for Windows. Wait for installation to finish before running the preview.'
}
$vsVersion = [version](& $vswhere @vsArgs -property installationVersion)
$generator = if ($vsVersion.Major -eq 18) { 'Visual Studio 18 2026' } else { 'Visual Studio 17 2022' }

$cmake = Join-Path $vsPath 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
if (-not (Test-Path -LiteralPath $cmake)) {
    $cmakeCommand = Get-Command cmake -ErrorAction SilentlyContinue
    if ($cmakeCommand) { $cmake = $cmakeCommand.Source }
}
if (-not (Test-Path -LiteralPath $cmake)) {
    throw 'Add C++ CMake tools for Windows in Visual Studio Installer, or install CMake and add it to PATH (3.24+ for VS 2022; 4.2+ for VS 2026).'
}

$sourceDir = Join-Path $PSScriptRoot 'simulator'
$buildDir = Join-Path $sourceDir 'build'
& $cmake -S $sourceDir -B $buildDir -G $generator -A x64 "-DCMAKE_GENERATOR_INSTANCE=$vsPath"
if ($LASTEXITCODE -ne 0) {
    throw 'Preview configuration failed. The first build needs internet access to download LVGL 9.5.0.'
}

& $cmake --build $buildDir --config Release --parallel
if ($LASTEXITCODE -ne 0) {
    throw 'Preview build failed; see the compiler output above.'
}

if (-not $BuildOnly) {
    & (Join-Path $buildDir 'Release\dashboard_preview.exe') $Scenario.ToLowerInvariant()
    if ($LASTEXITCODE -ne 0) {
        throw "Preview exited with code $LASTEXITCODE."
    }
}
