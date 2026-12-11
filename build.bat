@echo off
setlocal
cd /d "%~dp0"

where cmake >nul 2>nul
if errorlevel 1 (
  echo [ERROR] CMake nicht gefunden. Installiere CMake und Visual Studio 2022 (Desktopentwicklung mit C++).
  pause
  exit /b 1
)

if not exist build (
  cmake -S . -B build -G "Visual Studio 17 2022" -A x64
  if errorlevel 1 (
    echo [ERROR] CMake-Konfiguration fehlgeschlagen.
    pause
    exit /b 1
  )
)

cmake --build build --config Release
if errorlevel 1 (
  echo [ERROR] Build fehlgeschlagen.
  pause
  exit /b 1
)

echo.
echo [OK] Fertig: build\Release\fortnite_esp.exe
pause
