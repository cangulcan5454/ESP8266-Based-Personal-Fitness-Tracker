# ESP8266-Based Personal Fitness Tracker

An ESP8266-based personal fitness tracker with an OLED interface, rotary encoder controls, EEPROM storage, and Google Sheets synchronization.

The project was developed to track personal fitness progress, including body measurements and exercise weights, using a compact physical device.

## Project Overview

This device allows users to record and store fitness data through a simple menu-based interface. Users can navigate between exercise categories, update their values, and synchronize their records with Google Sheets over Wi-Fi.

### Device Preview

<p align="center">
  <img src="images/fitness-tracker.jpg" width="450" alt="Fitness Tracker Device">
</p>

*Personal fitness tracker built with a Wemos D1 (ESP8266).*

### OLED Interface

<p align="center">
  <img src="images/oled-interface.jpg" width="350" alt="OLED Interface">
</p>

*OLED display showing the device menu.*

## Features

- OLED-based user interface (128x64 SSD1306)
- Rotary encoder navigation
- Physical button controls
- Multiple user profiles
- Exercise and body measurement tracking
- EEPROM-based data persistence
- Wi-Fi configuration using WiFiManager
- Google Sheets synchronization
- Automatic display sleep after inactivity
- Wi-Fi power management to reduce power consumption

## Hardware Components

| Component       | Description                 |
| --------------- | --------------------------- |
| Microcontroller | Wemos D1 / ESP8266          |
| Display         | 0.96" SSD1306 OLED (128x64) |
| Input           | Rotary encoder              |
| Controls        | 4 push buttons              |
| Storage         | Internal EEPROM             |
| Connectivity    | Wi-Fi                       |

## Technologies Used

- C++ / Arduino Framework
- ESP8266
- Adafruit GFX
- Adafruit SSD1306
- EEPROM
- WiFiManager
- ArduinoJson
- Google Apps Script
- Google Sheets

## System Architecture

The system follows this data flow:

```text
Rotary Encoder / Push Buttons
             |
             v
       ESP8266 Firmware
             |
       +-----+------+
       |            |
       v            v
   OLED Display   EEPROM
                    |
                    v
                 Wi-Fi
                    |
                    v
            Google Apps Script
                    |
                    v
              Google Sheets
```

## How It Works

1. The user selects a profile using the device controls.
2. The user navigates through body measurement and exercise categories.
3. The selected value can be increased or decreased using the rotary encoder.
4. Values are saved to the ESP8266's EEPROM.
5. The user can initiate synchronization by holding the rotary encoder button.
6. The device connects to Wi-Fi and sends the stored records to Google Sheets through Google Apps Script.

## Installation and Setup

### 1. Clone the Repository

```bash
git clone https://github.com/cangulcan5454/ESP8266-Based-Personal-Fitness-Tracker.git
```

### 2. Configure Arduino IDE

Install the ESP8266 board package and the required libraries:

- Adafruit GFX Library
- Adafruit SSD1306
- WiFiManager
- ArduinoJson

### 3. Configure Google Apps Script

1. Create a Google Spreadsheet.
2. Open Google Apps Script.
3. Copy the contents of `google-apps-script/Code.gs`.
4. Deploy the script as a Web App.
5. Copy the deployment URL.

### 4. Configure Firmware

Copy `firmware/FitnessTracker/config.example.h` and rename the copy to `config.h`.

Add your Google Apps Script deployment URL:

```cpp
#pragma once

#define GOOGLE_SCRIPT_URL "YOUR_GOOGLE_APPS_SCRIPT_URL"
```

The actual `config.h` file is excluded from Git to avoid publishing personal configuration.

### 5. Upload Firmware

Open `firmware/FitnessTracker/FitnessTracker.ino` in Arduino IDE, select the appropriate ESP8266 board and port, then upload the firmware.

## Wiring

See [Wiring Diagram](docs/wiring.md) for component connections and GPIO assignments.

## Project Structure

```text
ESP8266-Based-Personal-Fitness-Tracker/
│
├── firmware/
│   └── FitnessTracker/
│       ├── FitnessTracker.ino
│       └── config.example.h
│
├── google-apps-script/
│   └── Code.gs
│
├── docs/
│   ├── wiring.md
│   └── wiring.svg
│
├── images/
│   ├── fitness-tracker.jpg
│   └── oled-interface.jpg
│
├── .gitignore
└── README.md
```

## Limitations

- The firmware currently uses predefined user profiles and exercise categories.
- Google Sheets synchronization requires an internet connection.
- The project is designed around the specified ESP8266 board and hardware configuration.

## Future Improvements

- More flexible user and exercise configuration
- Improved synchronization error handling
- Enhanced power management
- Additional data visualization and progress tracking
