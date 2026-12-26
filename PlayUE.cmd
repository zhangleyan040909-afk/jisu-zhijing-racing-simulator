@echo off
setlocal
pwsh.exe -NoProfile -File "%~dp0Tools\PlayEditor.ps1"
if errorlevel 1 (
    pause
    exit /b 1
)
endlocal
