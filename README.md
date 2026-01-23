# ESP32 Taxi Meter - Project Manual

## 1. Project Overview
This project is a fully functional Taxi Meter system built on the **ESP32** microcontroller. It integrates GPS for distance tracking, an RTC for accurate timekeeping, and multiple displays to show Fare, Distance, Speed, Time, and Date. It also includes a Wi-Fi-based configuration page to adjust fare rates.

---

## 2. Hardware Architecture

### **Core Components**
- **ESP32 Dev Module**: The brain of the system.
- **NEO-6M GPS**: Provides location, speed, and acts as a time source for the RTC.
- **DS1307 RTC**: Keeps track of time and date even when power is lost.
- **MAX7219 Dot Matrix/Segment Display**: 8-Digit display used for the main **Fare** and **Trip Distance**.
- **TM1637 Displays (x2)**:
  - **Display #1**: Shows Time / Date.
  - **Display #2**: Shows Speed.
- **Buttons (x5)**: Input controls for the system.

### **Pin Assignments**
All pins are defined in `Config.h`.

| Component | Pin (GPIO) | Function |
|-----------|------------|----------|
| **I2C Bus** | 21 (SDA), 22 (SCL) | Connects to DS1307 RTC |
| **GPS** | 16 (RX), 17 (TX) | Serial connection to NEO-6M |
| **MAX7219** | 23 (DIN), 5 (CS), 18 (CLK) | SPI bus for 8-digit display |
| **TM1637 #1** | 25 (CLK), 26 (DIO) | Time/Date Display |
| **TM1637 #2** | 27 (CLK), 14 (DIO) | Speed Display |
| **Buttons** | 32, 33, 34, 35, 39 | Input buttons (Note: 34, 35, 39 are Input ONLY) |

---

## 3. Software Architecture
The code is modularized to keep logic separate and maintainable.

### **File Structure**
- `MyProject.ino`: The main setup and loop. It initializes all managers and keeps them updated.
- `Config.h`: Central configuration file. Stores pin definitions, Wi-Fi credentials, and fare constants.
- `TaxiMeter.h`: **The Core Logic**. Handles the state machine (Idle, Hired, Paused), calculates fares, and orchestrates what shows on the displays.
- `RTCManager.h`: Wrapper for the DS1307 RTC. Handles time syncing.
- `GPSManager.h`: Wrapper for the GPS module. Parses NMEA data into usable location/speed/time.
- `DisplayMAX7219.h`: **Custom SPI Driver**. Controls the 8-digit display. Custom-written to avoid library conflicts on ESP32.
- `DisplayTM1637.h`: Wrapper for the two 4-digit displays. Handles formatting (colons for time, dots for date).
- `ButtonHandler.h`: Simple class to check if buttons are pressed.
- `WebServerManager.h`: Creates a SoftAP Wi-Fi network to allow fare configuration via a phone/laptop.

---

## 4. Features & Functionality

### **A. Operating Modes**
The meter has 4 states (handled in `TaxiMeter.h`):
1. **IDLE**: The taxi is free. Displays show 0. Time is displayed.
2. **HIRED**: Trip started. Fare is calculated based on distance.
3. **PAUSED**: Trip paused (e.g., waiting). Distance recording stops.
4. **PAYMENT**: Trip ended. Final fare is displayed for 5 seconds before resetting.

### **B. Fare Calculation**
Logic in `TaxiMeter::calculateFare()`:
- **First 1 KM**: Fixed Base Fare (Configurable, Default 100).
- **After 1 KM**: Rate per KM (Configurable, Default 100/km).
- Distance is calculated using the Haversine formula between GPS points.

### **C. Display Logic**
- **MAX7219 (8-Digit)**:
  - While HIRED/PAUSED: Toggles every **10 seconds** between **Current Fare** and **Total Distance** (km).
  - Uses a smooth **Fade Out / Fade In** effect during the transition.
- **TM1637 #1**:
  - Shows **Current Time** (HH:MM) with a blinking colon.
  - Can be toggled to show **Date** (DD.MM) via Button 3.
- **TM1637 #2**:
  - Continuously shows the current **Speed** in km/h from GPS.

### **D. Time Sync**
The system automatically synchronizes the RTC Time with GPS Time once every minute (logic in `TaxiMeter::handleGPSandRTC`), ensuring the clock is always accurate as long as there is satellite reception.

### **E. Wi-Fi Configuration**
- **Network Name**: `TaxiMeter_Setup`
- **Password**: `12345678`
- **Address**: `192.168.4.1`
- **Usage**: Connect with a phone, open the browser, and you can update the "1st KM Fare" and "Next KM Rate" instantly.

---

## 5. User Guide (Buttons)

| Button | Function | Description |
|--------|----------|-------------|
| **Button 1** | Start / Stop | **Idle -> Hired**: Starts the meter.<br>**Hired -> Low Payment**: Stops the trip. |
| **Button 2** | Pause | Toggle between **Hired** and **Paused**. Pausing stops distance counting. |
| **Button 3** | Time / Date | Toggle Display #1 between **Time** (HH:MM) and **Date** (DD.MM). |
| **Button 4** | (Unused) | Available for future features. |
| **Button 5** | (Unused) | Available for future features. |

---

## 6. How to Run
1. **Libraries**: Install `RTClib`, `TinyGPS++`, and `TM1637Display` in Arduino IDE. `Preferences` is built-in.
2. **Hardware**: Wiring according to the table above.
3. **Upload**: Select ESP32 Dev Module and upload `MyProject.ino`.

## 7. Configuration & Persistence
- Connect to Wi-Fi `TaxiMeter_Setup` (Password: `12345678`).
- Go to `http://192.168.4.1`.
- Settings (Fare, Timezone) are now **saved to flash memory** and persist after reboot.
