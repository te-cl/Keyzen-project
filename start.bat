@echo off
setlocal
cd /d "%~dp0"

if exist "%~dp0dist\Keyzen\Keyzen.exe" (
    start "" "%~dp0dist\Keyzen\Keyzen.exe"
    exit /b 0
)

if exist "%~dp0Keyzen.exe" (
    start "" "%~dp0Keyzen.exe"
    exit /b 0
)

echo Keyzen.exe not found.
echo Put Keyzen.exe and the data folder next to this file,
echo or run build.bat first.
pause
exit /b 1
