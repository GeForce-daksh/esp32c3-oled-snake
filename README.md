# esp32c3-oled-snake

I ported an older Arduino Snake game sketch over to an ESP32-C3 with a 128x64 OLED display and four push buttons. Most of the work was swapping out AVR-specific EEPROM calls for `Preferences` and fixing the SPI pin/header setup so it compiles cleanly on the C3.

## Wiring (SPI)
- OLED `VCC` -> `3V3`
- OLED `GND` -> `GND`
- OLED `SCK` -> `GPIO 4`
- OLED `MOSI` -> `GPIO 6`
- OLED `DC` -> `GPIO 5`
- OLED `CS` -> `GPIO 7`
- OLED `RST` -> `GPIO 10`
- Buttons (wired to `GND`, using `INPUT_PULLUP`): Up `GPIO 0`, Down `GPIO 1`, Left `GPIO 2`, Right `GPIO 3`

## What I changed
- Renamed the sketch to `esp32c3-oled-snake.ino` so Arduino IDE opens it directly.
- Replaced `EEPROM` high-score storage with `Preferences`.
- Updated `bitmaps.cpp` so it doesn't fail on `avr/pgmspace.h`.

## Notes
If your display is I2C or uses a different address (`0x3C` / `0x3D`), check the defines at the top of `esp32c3-oled-snake.ino`.
