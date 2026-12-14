@echo off
rem Jasper Lights updater for Windows, made by make_update.sh. Writes the firmware in
rem files\ to the M5 with Espressif's standalone esptool.exe. Settings are kept.
setlocal
title Jasper Lights updater
cd /d "%~dp0files"

echo.
echo   Jasper Lights updater  (version @VERSION@)
echo   ==========================================
echo.
echo   1. Plug the M5 into this laptop with its USB-C cable.
echo   2. Press any key here to start.
echo.
pause >nul

rem Find the M5's USB serial port (a CH9102 USB chip, usually shown by Windows as
rem "USB Serial Device" or "USB-SERIAL CH9102"). If none is found, esptool tries every port.
set PORT=
for /f "usebackq delims=" %%P in (`powershell -NoProfile -Command "$p = Get-CimInstance Win32_PnPEntity | Where-Object { $_.Name -match '\(COM\d+\)' -and $_.Name -match 'CH9102|CH343|CH340|USB.SERIAL|USB Serial' } | Select-Object -First 1; if ($p) { [regex]::Match($p.Name, 'COM\d+').Value }"`) do set PORT=%%P

set PORTARG=
if defined PORT (
  echo   Found the M5 on %PORT%.
  set PORTARG=--port %PORT%
) else (
  echo   Looking for the M5 on every port...
)
echo   Updating. This takes about a minute: don't unplug the M5.
echo.

set FILES=0x1000 bootloader.bin 0x8000 partitions.bin 0xe000 boot_app0.bin 0x10000 jasper_lights.bin
set OPTS=--chip esp32 %PORTARG% --before default_reset --after hard_reset write_flash -z --flash_mode keep --flash_freq keep --flash_size keep

esptool.exe --baud 1500000 %OPTS% %FILES%
if not errorlevel 1 goto done

echo.
echo   That didn't work. Trying again, more slowly...
echo.
esptool.exe --baud 115200 %OPTS% %FILES%
if not errorlevel 1 goto done

echo.
echo   ==========================================
echo   The update didn't work. Things to try:
echo    - Unplug the M5, plug it back in, and run this again.
echo    - Use a different USB cable: some cables only charge and carry no data.
echo    - Close anything else that might be using the M5 (like the Arduino IDE).
echo    - If Windows has no driver for the M5's USB chip (CH9102), see README.txt.
echo   ==========================================
echo.
pause
exit /b 1

:done
echo.
echo   ==========================================
echo   Done! Jasper Lights @VERSION@ is installed.
echo   The M5 restarts by itself. You can unplug it.
echo   ==========================================
echo.
pause
exit /b 0
