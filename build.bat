@echo off
setlocal
cd /d "%~dp0"

echo ==========================================
echo       FPS SHOOTER - BUILDING GAME
echo ==========================================

:: Add MSYS2 / MinGW to PATH if present
if exist "C:\msys64\ucrt64\bin" (
    set "PATH=C:\msys64\ucrt64\bin;C:\msys64\usr\bin;%PATH%"
) else if exist "C:\msys64\mingw64\bin" (
    set "PATH=C:\msys64\mingw64\bin;C:\msys64\usr\bin;%PATH%"
)

:: Run CMake build
cmake --build build
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Build failed!
    exit /b %ERRORLEVEL%
)

:: Copy single-file standalone executable to root folder
copy /Y "build\fps shooting.exe" "fps shooting.exe" >nul
echo.
echo ==========================================
echo [SUCCESS] Game built successfully!
echo Executable ready: "fps shooting.exe"
echo You can run "run.bat" or double-click "fps shooting.exe"
echo ==========================================
endlocal
