<#
.SYNOPSIS
    1-click Windows build & MO2 packaging script for Spellwright (CommonLibSSE-NG SKSE plugin).
.REQUIREMENTS
    - Visual Studio 2022 (Desktop development with C++)
    - CMake 3.24+ & Ninja
    - VCPKG_ROOT environment variable set to your vcpkg directory
#>

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
Set-Location $Root

if (-not $env:VCPKG_ROOT) {
    Write-Error "VCPKG_ROOT is not set. Install vcpkg and set `$env:VCPKG_ROOT before running."
}

Write-Host "[1/3] Configuring CMake (CommonLibSSE-NG x64 Release)..." -ForegroundColor Cyan
cmake --preset windows-release

Write-Host "[2/3] Compiling Spellwright.dll..." -ForegroundColor Cyan
cmake --build --preset windows-release --config Release

Write-Host "[3/3] Packaging MO2/Vortex archive..." -ForegroundColor Cyan
$Stage = Join-Path $Root "dist\Spellwright"
New-Item -ItemType Directory -Force -Path "$Stage\SKSE\Plugins\Spellwright\specs" | Out-Null
New-Item -ItemType Directory -Force -Path "$Stage\Source\Scripts" | Out-Null

$DllPath = Get-ChildItem -Path (Join-Path $Root "build") -Filter "Spellwright.dll" -Recurse | Select-Object -First 1
if (-not $DllPath) { Write-Error "Spellwright.dll not found in build output." }

Copy-Item $DllPath.FullName "$Stage\SKSE\Plugins\Spellwright.dll" -Force
Copy-Item "$Root\specs\*.json" "$Stage\SKSE\Plugins\Spellwright\specs\" -Force -ErrorAction SilentlyContinue
Copy-Item "$Root\papyrus\Source\Scripts\*.psc" "$Stage\Source\Scripts\" -Force

$ZipOut = Join-Path $Root "dist\Spellwright-v0.1.0-MO2.zip"
Compress-Archive -Path "$Stage\*" -DestinationPath $ZipOut -Force
Write-Host "Done! Install $ZipOut in MO2 or Vortex." -ForegroundColor Green
