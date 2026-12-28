@echo off
setlocal
chcp 65001 >nul
set "GameRoot=%~dp0Builds\UE-Shipping"
if exist "%GameRoot%\极速之境.exe" (
    start "" /D "%GameRoot%" "%GameRoot%\极速之境.exe"
    exit /b
)
if not exist "%GameRoot%\Windows\Shanghai.exe" (
    echo Win64 package not found. Run Tools\Release.ps1 first or use PlayUE.cmd in the development project.
    pause
    exit /b 1
)
start "" /D "%GameRoot%\Windows" "%GameRoot%\Windows\Shanghai.exe"
endlocal
