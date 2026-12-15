# Test 005 — Serial Emotion Control

## Status
**Passed** — confirmed by the project owner in Wokwi.

## Purpose
Add manual Serial Monitor commands to the QUBI Face Engine while preserving the automatic emotion sequence.

## Simulation setup
- Simulator: Wokwi
- Board: ESP32-C3 DevKitM-1 (simulation)
- Display: SSD1306 128×64 (simulation)
- I2C SDA: GPIO 4
- I2C SCL: GPIO 5
- Serial baud rate: 115200
- Serial line ending: Newline

## Libraries
- Adafruit GFX Library
- Adafruit SSD1306

## Commands
- `neutral`
- `happy`
- `angry`
- `sad`
- `surprised`
- `suspicious`
- `sleepy`
- `love`
- `confused`
- `auto` — resume the automatic emotion sequence

## Test result
The owner confirmed that commands entered in the Wokwi Serial Monitor caused QUBI to display the requested emotion.

## Hardware validation note
This is a simulation-tested milestone only. The physical ESP32-C3-MINI-1 and 1.03-inch SH1106 OLED have not yet been validated by this test. The Wokwi SSD1306 result does not establish SH1106 compatibility.

## Source
The complete firmware for this test is in [`sketch.ino`](./sketch.ino).
