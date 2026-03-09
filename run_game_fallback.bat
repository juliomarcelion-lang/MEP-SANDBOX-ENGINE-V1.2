@echo off
setlocal EnableDelayedExpansion

set "ROOT=%~dp0"
set "MESA_ROOT=%ROOT%runtime\mesa"
set "MESA_DLL_DIR=%MESA_ROOT%\x64"

if not exist "%MESA_DLL_DIR%\opengl32.dll" (
  echo [ERROR] Could not find opengl32.dll under "%MESA_ROOT%".
  echo Run scripts\setup_mesa_fallback.ps1 first.
  exit /b 1
)

echo [INFO] Using Mesa fallback from: %MESA_DLL_DIR%
set "PATH=%MESA_DLL_DIR%;%PATH%"

set "APP=%ROOT%build\Release\GameApp.exe"
if not exist "%APP%" (
  echo [ERROR] Game executable not found at "%APP%".
  echo Build first with CMake Release.
  exit /b 1
)

"%APP%"
endlocal
