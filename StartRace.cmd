@echo off
setlocal
set "Game=%~dp0Builds\UE-Shipping\Windows\Shanghai.exe"
if not exist "%Game%" (
    echo Win64 package not found. Run Tools\Release.ps1 first or use PlayUE.cmd in the development project.
    pause
    exit /b 1
)
start "" /D "%~dp0Builds\UE-Shipping\Windows" "%Game%" -windowed -ResX=1920 -ResY=1080
endlocal
