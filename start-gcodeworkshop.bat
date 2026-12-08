@echo off
setlocal

set "APP=%~dp0build\bin\gcodeworkshop.exe"
set "QT_BIN=C:\msys64\ucrt64\bin"

if not exist "%APP%" (
    echo Application not found: "%APP%"
    echo Build the project first, then run this launcher again.
    pause
    exit /b 1
)

if not exist "%QT_BIN%\Qt6Core.dll" (
    echo Qt runtime not found in "%QT_BIN%".
    echo Install the MSYS2 UCRT64 Qt packages or update QT_BIN in this launcher.
    pause
    exit /b 1
)

set "PATH=%QT_BIN%;%PATH%"
start "" /D "%~dp0build\bin" "%APP%" %*
if errorlevel 1 (
    echo Failed to start GCodeWorkShop.
    pause
    exit /b 1
)

exit /b 0
