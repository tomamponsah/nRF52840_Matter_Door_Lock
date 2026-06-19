@echo off
setlocal enabledelayedexpansion
title XIAO nRF52840 - Deploy Matter firmware

rem ===========================================================================
rem  deploy.bat - flash zephyr.uf2 onto the XIAO nRF52840 over USB-C.
rem
rem  Usage: build the project, then run this script and double-tap the XIAO
rem  reset button when prompted. It waits for the UF2 bootloader drive to
rem  appear, copies the firmware onto it, and the board reboots into the app.
rem ===========================================================================

set "SCRIPT_DIR=%~dp0"
set "UF2=%SCRIPT_DIR%build\nRF52840_Matter_Door_Lock\zephyr\zephyr.uf2"

rem ---- Locate the firmware (.uf2), with a fallback search under build\ -------
if not exist "%UF2%" (
    set "UF2="
    for /f "delims=" %%F in ('dir /b /s /o-d "%SCRIPT_DIR%build\zephyr.uf2" 2^>nul') do (
        if not defined UF2 set "UF2=%%F"
    )
)

if not defined UF2 goto :nofw
if not exist "%UF2%" goto :nofw

echo Firmware : "%UF2%"
echo.
echo Put the XIAO into bootloader mode:  DOUBLE-TAP the reset button now.
echo (A drive containing INFO_UF2.TXT / CURRENT.UF2 will appear.)
echo.
echo Waiting for the bootloader drive (60s)...

rem ---- Wait for a UF2 bootloader drive (identified by INFO_UF2.TXT) ----------
set /a tries=0
:wait
set "DRV="
for %%D in (D E F G H I J K L M N O P Q R S T U V W X Y Z) do (
    if exist "%%D:\INFO_UF2.TXT" set "DRV=%%D:"
)
if not defined DRV (
    set /a tries+=1
    if !tries! geq 60 goto :nodrive
    timeout /t 1 /nobreak >nul
    goto wait
)

echo Found bootloader on drive %DRV%
echo Flashing...
copy /y "%UF2%" "%DRV%\firmware.uf2" >nul 2>&1

echo.
echo [OK] Firmware sent. The XIAO programs itself and reboots into the app -
echo      the %DRV% drive disappearing is normal.
echo.
echo Tip: open the serial terminal (115200) to watch it boot / commission.
echo.
pause
exit /b 0

:nofw
echo [ERROR] Could not find zephyr.uf2 under "%SCRIPT_DIR%build\".
echo         Build the project first, then run this again.
echo.
pause
exit /b 1

:nodrive
echo [ERROR] No UF2 bootloader drive found after 60 seconds.
echo         - Did you DOUBLE-tap the reset button?
echo         - Is the USB-C cable a DATA cable (not charge-only)?
echo.
pause
exit /b 1
