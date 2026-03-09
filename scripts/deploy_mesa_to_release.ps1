$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $PSScriptRoot
$mesaX64 = Join-Path $root "runtime\mesa\x64"
$releaseDir = Join-Path $root "build\Release"

if (-not (Test-Path $mesaX64)) {
    throw "Mesa x64 folder not found. Run scripts\\setup_mesa_fallback.ps1 first."
}

if (-not (Test-Path $releaseDir)) {
    throw "Release directory not found. Build the project first."
}

Write-Host "[STEP] Copying Mesa x64 runtime to Release..." -ForegroundColor Cyan
Get-ChildItem $mesaX64 -File | ForEach-Object {
    Copy-Item $_.FullName -Destination (Join-Path $releaseDir $_.Name) -Force
}

Write-Host "[DONE] Mesa runtime copied to $releaseDir" -ForegroundColor Green
Write-Host "Run build\\Release\\GameApp.exe directly for software OpenGL fallback." -ForegroundColor Green
