Jasper Lights update (version @VERSION@)
=========================================

Nothing to install. To update the lights:

1. Unzip this folder (right-click the zip > Extract All). It won't run from
   inside the zip.
2. Plug the M5 into the laptop with its USB-C cable.
3. Double-click "Update Jasper Lights.bat".
4. Press a key when it asks, and wait about a minute until it says Done.

Brightness, speed, mode and the LED map are kept.

If Windows warns about the file
-------------------------------
Windows may show "Windows protected your PC" because the file came from the
internet. Click "More info", then "Run anyway". The updater uses esptool.exe,
Espressif's official tool for programming their chips (the M5's ESP32).

If it can't find the M5
-----------------------
- Try another USB cable: some only charge.
- Unplug the M5 and plug it back in, then run the updater again.
- Windows 10 and 11 normally recognise the M5's USB chip (a WCH CH9102) by
  themselves. If yours doesn't (Device Manager shows an unknown device when the
  M5 is plugged in), install WCH's driver, CH343SER, from
  https://www.wch-ic.com/downloads/CH343SER_EXE.html and run the updater again.
