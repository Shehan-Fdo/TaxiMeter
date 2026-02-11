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
    static unsigned long charsReceived;

    static void setup() {
        // ESP32-S3: Configure Serial2 with explicit pins
        // NEO-8M uses 9600 baud by default
        gpsSerial.begin(9600, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
        
        lastFixTime = 0;
        isConnected = false;
        charsReceived = 0;
        
        Serial.println("[GPS] Initialized");
        Serial.print("[GPS] RX Pin: "); Serial.print(GPS_RX_PIN);
        Serial.print(" | TX Pin: "); Serial.println(GPS_TX_PIN);
        Serial.println("[GPS] Waiting for NMEA data...");
    }

    static void update() {
        while (gpsSerial.available() > 0) {
            char c = gpsSerial.read();
            charsReceived++;
            
            // DEBUG: Print first 200 characters received to verify GPS data
            static bool rawPrintDone = false;
            if (!rawPrintDone && charsReceived <= 200) {
                Serial.print(c);
                if (charsReceived == 200) {
                    Serial.println("\n[GPS] --- End of raw sample ---");
                    rawPrintDone = true;
                }
            }
            
            if (gps.encode(c)) {
                // Check for valid fix using multiple indicators
                bool hasValidLocation = gps.location.isValid() && gps.location.age() < 2000;
                bool hasSatellites = gps.satellites.value() >= 3;
                
                if (hasValidLocation || hasSatellites) {
                    lastFixTime = millis();
                    if (!isConnected) {
                         isConnected = true;
                         Serial.println("[GPS] Signal Locked!");
                    }
                }
            }
            yield();
        }
        
        // Timeout check (10 seconds without valid fix)
        if (isConnected && (millis() - lastFixTime > 10000)) {
            isConnected = false;
            Serial.println("[GPS] Signal Lost");
        }
    }

    static bool hasFix() {
        return isConnected;
    }

    static void printDebug() {
        Serial.print("[GPS] CharsRcvd: ");
        Serial.print(charsReceived);
        Serial.print(" | Parsed: ");
        Serial.print(gps.charsProcessed());
        Serial.print(" | Sats: ");
        Serial.print(gps.satellites.value());
        Serial.print(" | Fix: ");
        Serial.print(isConnected ? "YES" : "NO");
        
        if (gps.location.isValid()) {
            Serial.print(" | Lat: ");
            Serial.print(gps.location.lat(), 6);
            Serial.print(" | Lon: ");
            Serial.print(gps.location.lng(), 6);
        }
        Serial.println();
    }
};

// Define static members
HardwareSerial GPSManager::gpsSerial(2); // Use Serial2 for GPS
TinyGPSPlus GPSManager::gps;
unsigned long GPSManager::lastFixTime = 0;
bool GPSManager::isConnected = false;
unsigned long GPSManager::charsReceived = 0;

#endif // GPS_MANAGER_H


