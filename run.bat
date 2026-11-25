@echo off
cd /d "%~dp0"
if exist "fps shooting.exe" (
    start "" "fps shooting.exe"
) else if exist "build\fps shooting.exe" (
    start "" "build\fps shooting.exe"
) else (
    echo [ERROR] Game executable not found. Please run build.bat first!
    pause
)
