# Wiring Diagram

This document describes the hardware connections used by the ESP8266-Based Personal Fitness Tracker.

## Wiring Overview

![ESP8266 Fitness Tracker Wiring Diagram](wiring.svg)

## Components

- Wemos D1 (ESP8266)
- SSD1306 OLED Display (128x64)
- Rotary Encoder
- 4 Push Buttons

## OLED Display Connections

The OLED display communicates with the ESP8266 using I2C.

| OLED Pin | Wemos D1 Pin | ESP8266 GPIO |
|---|---|---|
| VCC | 3V3 | — |
| GND | GND | — |
| SDA | D2 | GPIO4 |
| SCL | D1 | GPIO5 |

I2C address: `0x3C`

The firmware initializes I2C using:

```cpp
Wire.begin(4, 5);
```

## Rotary Encoder Connections

| Encoder Pin | Wemos D1 Pin | ESP8266 GPIO |
|---|---|---|
| CLK | D5 | GPIO14 |
| DT | D6 | GPIO12 |
| SW | D7 | GPIO13 |
| GND | GND | — |

## Push Button Connections

Each button connects its assigned GPIO pin to GND when pressed.

The firmware uses `INPUT_PULLUP` for button inputs.

| Button Function | Wemos D1 Pin | ESP8266 GPIO |
|---|---|---|
| Select / Enter / Save | D3 | GPIO0 |
| Menu Back | TX | GPIO1 |
| Previous / Back | D4 | GPIO2 |
| Next | RX | GPIO3 |

## Important Notes

- Use 3.3V logic levels with ESP8266 GPIO pins.
- GPIO0 (D3) and GPIO2 (D4) are boot configuration pins. External circuits must not interfere with their required startup levels.
- GPIO1 (TX) and GPIO3 (RX) are UART pins. Using them for buttons may interfere with serial communication and firmware uploading.
- All components must share a common GND.
- Verify the physical wiring and exact board variant before powering the device.