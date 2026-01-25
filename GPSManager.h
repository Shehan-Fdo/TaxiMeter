#ifndef GPS_MANAGER_H
#define GPS_MANAGER_H

#include <HardwareSerial.h>
#include <TinyGPS++.h>
#include "Config.h"
#include "Logger.h"

class GPSManager {
public:
    static HardwareSerial gpsSerial;
    static TinyGPSPlus gps;
    static unsigned long lastFixTime;
    static bool isConnected;

    static void setup() {
        gpsSerial.begin(9600, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
        lastFixTime = 0;
        isConnected = false;
        Logger::log(LOG_INFO, "GPS", "Initialized");
    }

    static void update() {
        while (gpsSerial.available() > 0) {
            if (gps.encode(gpsSerial.read())) {
                if (gps.location.isValid()) {
                    lastFixTime = millis();
                    if (!isConnected) {
                         isConnected = true;
                         Logger::log(LOG_INFO, "GPS", "Signal Locked");
                    }
                }
            }
        }
        
        // Timeout check (5 seconds without valid fix)
        if (isConnected && (millis() - lastFixTime > 5000)) {
            isConnected = false;
            Logger::log(LOG_WARN, "GPS", "Signal Lost");
        }
    }

    static bool hasFix() {
        return isConnected;
    }

    static void printDebug() {
        if (hasFix()) {
            Serial.print("[GPS] Lat: "); Serial.print(gps.location.lat(), 6);
            Serial.print(" | Lon: "); Serial.print(gps.location.lng(), 6);
            Serial.print(" | Speed: "); Serial.print(gps.speed.kmph());
            Serial.print(" | Sats: "); Serial.println(gps.satellites.value());
        } else {
            Serial.print("[GPS] Searching... (Sats: "); 
            Serial.print(gps.satellites.value());
            Serial.print(" | Age: ");
            Serial.print(millis() - lastFixTime);
            Serial.print("ms | Chars: ");
            Serial.println(gps.charsProcessed());
        }
    }
};

// Define static members
HardwareSerial GPSManager::gpsSerial(2); // Use Serial2
TinyGPSPlus GPSManager::gps;
unsigned long GPSManager::lastFixTime = 0;
bool GPSManager::isConnected = false;

#endif // GPS_MANAGER_H
