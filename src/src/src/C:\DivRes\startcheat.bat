@echo off
setlocal EnableDelayedExpansion
title startcheat
color 0A

rem ================= EDIT THESE =================
set "GAME_DIR=C:\Program Files\Ubisoft\Ubisoft Game Launcher\games\The Division Resurgence"
set "GAME_EXE=DivisionResurgence-Win64-Shipping.exe"
set "USE_LAUNCHER=0"
set "LAUNCHER=C:\Program Files (x86)\Ubisoft\Ubisoft Game Launcher\UbisoftConnect.exe"
set "LAUNCH_WAIT=120"
set "LOAD_WAIT=35"
rem ==============================================

set "CHEAT_DIR=%~dp0"
set "CHEAT_EXE=DivResOverlay.exe"
set "LOG=%~dp0startcheat.log"

echo [%DATE% %TIME%] start >> "%LOG%"

if not exist "%CHEAT_DIR%%CHEAT_EXE%" (
    echo [!] %CHEAT_EXE% not found in %CHEAT_DIR%
    echo     Put startcheat.bat in the same folder as the exe.
    goto :fail
)
if not exist "%CHEAT_DIR%DivResOverlay.ini" (
    echo [!] DivResOverlay.ini missing - overlay will load defaults.
)

rem --- already running? ---
tasklist /fi "IMAGENAME eq %GAME_EXE%" 2>nul | find /i "%GAME_EXE%" >nul
if not errorlevel 1 (
    echo [=] Game already running, skipping launch.
    goto :cheat
)

rem --- launch ---
if "%USE_LAUNCHER%"=="1" (
    echo [>] Starting Ubisoft Connect...
    if not exist "%LAUNCHER%" ( echo [!] Launcher path wrong. & goto :fail )
    start "" "%LAUNCHER%"
    echo [.] Waiting %LAUNCH_WAIT%s for the game process...
    call :waitproc %LAUNCH_WAIT%
) else (
    echo [>] Starting game directly...
    if not exist "%GAME_DIR%\%GAME_EXE%" (
        echo [!] Not found: %GAME_DIR%\%GAME_EXE%
        echo     Fix GAME_DIR or set USE_LAUNCHER=1
        goto :fail
    )
    start "" /D "%GAME_DIR%" "%GAME_EXE%"
    echo [.] Waiting %LAUNCH_WAIT%s for the game process...
    call :waitproc %LAUNCH_WAIT%
)
if "!FOUND!"=="0" (
    echo [!] Game process never appeared. Check GAME_EXE / GAME_DIR.
    goto :fail
)
echo [=] Game process up.

echo [.] Waiting %LOAD_WAIT%s for the world to load...
timeout /t %LOAD_WAIT% /nobreak >nul

:cheat
cd /d "%CHEAT_DIR%"
echo [>] Starting overlay from %CD%
start "" "%CHEAT_EXE%"

timeout /t 3 /nobreak >nul
tasklist /fi "IMAGENAME eq %CHEAT_EXE%" 2>nul | find /i "%CHEAT_EXE%" >nul
if errorlevel 1 (
    echo [!] Overlay exited immediately. Run it manually to read the error.
    echo     Common: missing d3d11 / libstdc++-6.dll in this folder.
    goto :fail
)

echo.
echo [+] Overlay running. Alt-tab to the game, press INSERT.
echo [%DATE% %TIME%] ok >> "%LOG%"
timeout /t 5 /nobreak >nul
exit /b 0

:waitproc
set "FOUND=0"
set /a _i=0
:waitloop
tasklist /fi "IMAGENAME eq %GAME_EXE%" 2>nul | find /i "%GAME_EXE%" >nul
if not errorlevel 1 ( set "FOUND=1" & exit /b 0 )
set /a _i+=2
if !_i! geq %~1 exit /b 0
timeout /t 2 /nobreak >nul
goto :waitloop

:fail
echo [%DATE% %TIME%] fail >> "%LOG%"
echo.
pause
exit /b 1
