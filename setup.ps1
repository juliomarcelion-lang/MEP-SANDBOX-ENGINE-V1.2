# Setup script for downloading dependencies
# Run this script from the GameEngine directory

$ErrorActionPreference = "Stop"

Write-Host "Setting up Game Engine dependencies..." -ForegroundColor Green

# Create external directory
if (-not (Test-Path "external")) {
    New-Item -ItemType Directory -Path "external" | Out-Null
}

Set-Location "external"

# Clone GLFW if not present
if (-not (Test-Path "glfw")) {
    Write-Host "Cloning GLFW..." -ForegroundColor Yellow
    git clone --depth 1 https://github.com/glfw/glfw.git
} else {
    Write-Host "GLFW already exists, skipping..." -ForegroundColor Cyan
}

# Setup GLAD
if (-not (Test-Path "glad")) {
    Write-Host "Setting up GLAD..." -ForegroundColor Yellow
    New-Item -ItemType Directory -Path "glad/include/glad" -Force | Out-Null
    New-Item -ItemType Directory -Path "glad/include/KHR" -Force | Out-Null
    New-Item -ItemType Directory -Path "glad/src" -Force | Out-Null
    
    # Download GLAD files
    Write-Host "Downloading GLAD header..." -ForegroundColor Yellow
    Invoke-WebRequest -Uri "https://raw.githubusercontent.com/AidanSun05/ImGuiApp/main/external/glad/include/glad/glad.h" -OutFile "glad/include/glad/glad.h"
    
    Write-Host "Downloading KHR platform header..." -ForegroundColor Yellow
    Invoke-WebRequest -Uri "https://raw.githubusercontent.com/AidanSun05/ImGuiApp/main/external/glad/include/KHR/khrplatform.h" -OutFile "glad/include/KHR/khrplatform.h"
    
    Write-Host "Downloading GLAD source..." -ForegroundColor Yellow
    Invoke-WebRequest -Uri "https://raw.githubusercontent.com/AidanSun05/ImGuiApp/main/external/glad/src/glad.c" -OutFile "glad/src/glad.c"
} else {
    Write-Host "GLAD already exists, skipping..." -ForegroundColor Cyan
}

Set-Location ".."

Write-Host ""
Write-Host "Dependencies setup complete!" -ForegroundColor Green
Write-Host ""
Write-Host "To build the project:" -ForegroundColor Yellow
Write-Host "  mkdir build"
Write-Host "  cd build"
Write-Host "  cmake .."
Write-Host "  cmake --build . --config Release"
Write-Host ""
Write-Host "Or open in Visual Studio:" -ForegroundColor Yellow
Write-Host "  cmake -G `"Visual Studio 17 2022`" .."
Write-Host "  Then open GameEngine.sln"
