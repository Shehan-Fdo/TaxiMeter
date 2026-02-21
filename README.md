# ESP32 Taxi Meter - Project Manual

## 1. Project Overview
This project is a high-precision, robust Taxi Meter system built on the **ESP32-S3** microcontroller. It integrates GPS for real-time tracking, an RTC for accurate timekeeping, and multiple displays. It features a hardened software architecture with noise filtering, error recovery, and a real-time responsive web dashboard.

---

## 2. Hardware Architecture

### **Core Components**
- **ESP32-S3 Dev Module**: (N16R8) Dual-core processor handling logic and web communication.
- **NEO-8M GPS**: High-precision location and velocity data provider. Configured for **5 Hz** (200ms) update rate via UBX commands on startup.
- **DS1307 RTC**: Battery-backed real-time clock synced via GPS.
- **MAX7219 Segment Displays (x2)**:
  - **Display #1 (Fare)**: 8-Digit, shows Total Fare (Integer).
  - **Display #2 (Info)**: 8-Digit, shows Speed/Wait Time and Trip Distance.
- **TM1637 Display (x1)**:
  - **Display #3**: Shows **Time** (HH:MM) and **Date** (MMDD).
- **Buttons (x5)**: Tactile input for manual meter control.

### **Pin Assignments (ESP32-S3)**
| Component | Pin (GPIO) | Function |
|-----------|------------|----------|
| **I2C Bus** | 8 (SDA), 9 (SCL) | Connects to DS1307 RTC |
| **GPS** | 18 (RX), 17 (TX) | Serial connection to NEO-6M |
| **MAX7219 (Fare)** | 11 (DIN), 12 (CLK), 10 (CS) | **Separate Bus** for Fare |
| **MAX7219 (Info)** | 48 (DIN), 47 (CLK), 13 (CS) | **Separate Bus** for Speed/Dist |
| **TM1637** | 14 (CLK), 21 (DIO) | Time/Date Display |
| **Buttons** | 4, 5, 6, 7, 15 | Input buttons |
| **LED Red** | 41 | Hire status: ON when idle |
| **LED Green** | 40 | Hire status: ON when hired |
| **LED Blue** | 42 | GPS status: ON when GPS has fix |

---

## 3. Advanced Features & Logic

### **A. Refined Distance Calculation**
This meter uses **5 Hz (200ms) time-based sampling** with GPS quality filtering for accurate distance:
- **GPS Update Rate**: The NEO-8M is configured at startup via UBX commands to output at **5 Hz** (38400 baud). This gives 5 position updates per second.
- **Sampling**: Haversine distance calculated between consecutive GPS coordinates every **200ms**.
- **Quality Gate**: Only accepts GPS readings with **≥5 satellites** and **HDOP < 2.5** — unreliable points are discarded. Reference position is reset on quality failure to prevent gap-bridging errors.
- **Speed Threshold**: Ignores distance increments at speeds below **2 km/h** to prevent stationary GPS drift.
- **Noise Filtering**: Accepts movements between **0.5m and 50m** per 200ms sample; values outside this range are filtered as noise or glitches.
- **Debug Logging**: Skipped samples and fare updates log satellite count and HDOP to Serial Monitor for on-road tuning.

### **B. Fare Calculation**
- **1st KM**: Fixed rate (Default: 100).
- **Additional KM**: Per KM rate (Default: 100).
- **Configurable**: Both rates can be updated instantly via the web interface.

### **C. Real-Time Web Dashboard**
The system acts as a SoftAP Wi-Fi node providing a live dashboard at **192.168.4.1**:
- **No Refreshes**: Uses AJAX (JSON) to update data every second.
- **Live Monitoring**: View Latitude, Longitude, Speed, Satellite count, and Time.
- **Virtual Buttons**: Full remote control of all physical button functions.
- **Timezone & Format**: Choose timezones and toggle between **12/24 Hour** formats.
- **Persistence**: All settings (fares, timezone, format) are saved to **NVS (Non-Volatile Storage)** and persist after reboot.

### **D. Waiting Time Mode**
The meter handles stationary periods during a trip:
- **Auto-Detect**: Triggers when speed is < 5 km/h for more than 3 seconds.
- **Visual Feedback**: The left 4 digits of the **MAX7219 display** switch to show `MM.SS` waiting time.
- **Pricing**: Default LKR 5.00/min (pro-rated). Charges are added to the total fare in real-time.
- **Resume**: Automatically returns to speed display and distance-fare when moving >= 5.0 km/h.

### **D. System Hardening**
- **Soft RTC Fallback**: If the hardware RTC fails, the system automatically switches to a high-precision software timer.
- **Error Logging**: Detailed structured logs via Serial Monitor (INFO, WARN, ERROR).
- **GPS Recovery**: Automatically detects signal loss and pauses fare calculation to prevent errors.

---

## 4. User Guide

### **Operating Modes**
1. **IDLE**: Displays show 0. Time is displayed on TM1637.
2. **HIRED**: Fare calculates based on integrated speed.
3. **PAUSED**: Trip frozen (waiting). Distance counting stops.
4. **PAYMENT**: Final fare flashing for 5s before resetting.

### **Controls (Physical & Virtual)**
| Button | Function | Description |
|--------|----------|-------------|
| **1** | Start / Stop | Toggles between IDLE and HIRED/PAYMENT. |
| **2** | Pause | Pauses/Resumes distance calculation during a trip. |
| **3** | Time / Date | Toggles Display #2 between **Time** (HH:MM) and **Date** (MMDD). |

---

## 5. Setup & Running
1. **Libraries**: Install `RTClib`, `TinyGPS++`, and `TM1637Display`. `Preferences`, `WiFi`, `WebServer`, `Wire`, and `SPI` are built-in to the ESP32 Arduino core.
2. **Wi-Fi**: Connect to `TaxiMeter_Setup` (Password: `12345678`).
3. **Monitor**: Open Serial Monitor at **115200 baud** for live debug info.

## 6. How to Run
1. **Libraries**: Install `RTClib`, `TinyGPS++`, and `TM1637Display` in Arduino IDE. `Preferences`, `WiFi`, `WebServer`, `Wire`, and `SPI` are built-in to the ESP32 Arduino core.
2. **Hardware**: Wiring according to the table above.
3. **Upload**: Select ESP32 Dev Module and upload `MyProject.ino`.

## 7. Configuration & Persistence
- Connect to Wi-Fi `TaxiMeter_Setup` (Password: `12345678`).
- Go to `http://192.168.4.1`.
- Settings (Fare, Timezone) are now **saved to flash memory** and persist after reboot.
