@echo off
setlocal
cd /d "%~dp0"
if not exist "build\Release\fortnite_esp.exe" (
  echo [ERROR] EXE fehlt. Bitte zuerst build.bat ausfuehren.
  pause
  exit /b 1
)
echo Starte Fortnite ESP...
start "" "%~dp0build\Release\fortnite_esp.exe"
