# Test 006 — QUBI Action Command System

**Status:** Passed — confirmed by the project owner in Wokwi.

## Purpose
Extend the QUBI OLED face engine with serial-controlled actions while preserving the existing emotion system.

## Simulation setup
- Simulator: Wokwi
- Board: ESP32-C3 DevKitM-1 (simulation)
- Display: SSD1306 128×64 OLED (simulation)
- I2C SDA: GPIO 4
- I2C SCL: GPIO 5
- Serial Monitor: 115200 baud, Newline
- Libraries: Adafruit GFX Library; Adafruit SSD1306

## Commands
### Emotions
`neutral`, `happy`, `angry`, `sad`, `surprised`, `suspicious`, `sleepy`, `love`, `confused`

### Actions
- `dance` — happy expression with animated movement and bounce.
- `sleep` — sleepy expression with gentle breathing movement.
- `wake` — returns to neutral expression.
- `look_left` / `look_right` — locks gaze in the selected direction.
- `blink` — triggers a manual blink.
- `auto` — resumes the automatic emotion sequence.

## Test result
The owner confirmed that all tested commands and actions work in Wokwi. Marked Passed for simulation testing.

## Hardware validation limitation
This result applies only to the Wokwi simulation using the SSD1306 display. The target ESP32-C3-MINI-1 hardware and 1.03-inch SH1106 OLED have not yet been physically validated. SSD1306 simulation success does not establish SH1106 compatibility.

## Next milestone
Test 007 — Cute Audio & Sound Effects. Audio hardware must be selected before implementation.
