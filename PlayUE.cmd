@echo off
setlocal
set "UERoot=E:\EpicGames\UE_5.9"
set "UE-LocalDataCachePath=%~dp0.local\DDC"
if not exist "%UERoot%\Engine\Binaries\Win64\UnrealEditor.exe" (
    echo Unreal Engine 5.9 is required at %UERoot%.
    pause
    exit /b 1
)
if not exist "%~dp0Binaries\Win64\UnrealEditor-Shanghai.dll" (
    call "%UERoot%\Engine\Build\BatchFiles\Build.bat" ShanghaiEditor Win64 Development "-Project=%~dp0Shanghai.uproject" -WaitMutex -MaxParallelActions=1
    if errorlevel 1 (
        pause
        exit /b 1
    )
)
start "" "%UERoot%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0Shanghai.uproject" -game -windowed -ResX=1280 -ResY=720 -nosplash -nop4 -corelimit=4
endlocal
