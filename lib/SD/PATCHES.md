# Patched copy of the Arduino core's SD library

- Source: `libraries/SD` from Arduino-ESP32 2.0.17 (PlatformIO package
  `framework-arduinoespressif32` 3.20017.241212+sha.dcc1105b), without the examples.
- Change: `src/sd_diskio.cpp` has the SPI write fix from
  [arduino-esp32 #12979](https://github.com/espressif/arduino-esp32/pull/12979)
  (commit c1edb834). Nothing else differs.
- PlatformIO uses this folder instead of the framework's copy because it is in `lib/`.
- Test: `test/test_sd_driver`.

Delete this folder once the project uses a core release that includes the fix.
