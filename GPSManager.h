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
        // NEO-8M: Start at default 9600 baud, then reconfigure to 38400 + 5 Hz
        gpsSerial.begin(9600, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
        delay(100);

        // --- Step 1: Tell Neo-8M to switch its UART1 to 38400 baud ---
        // UBX-CFG-PRT: portID=1 (UART1), baudRate=38400, inProtoMask=0x07, outProtoMask=0x03
        static const uint8_t ubxSetBaud[] = {
            0xB5, 0x62,             // UBX sync chars
            0x06, 0x00,             // Class: CFG, ID: PRT
            0x14, 0x00,             // Payload length: 20
            0x01,                   // portID: UART1
            0x00,                   // reserved
            0x00, 0x00,             // txReady
            0xD0, 0x08, 0x00, 0x00, // mode: 8N1
            0x00, 0x96, 0x00, 0x00, // baudRate: 38400 (0x9600)
            0x07, 0x00,             // inProtoMask: UBX+NMEA+RTCM
            0x03, 0x00,             // outProtoMask: UBX+NMEA
            0x00, 0x00,             // flags
            0x00, 0x00,             // reserved
            0x93, 0x90              // checksum (pre-calculated)
        };
        gpsSerial.write(ubxSetBaud, sizeof(ubxSetBaud));
        gpsSerial.flush();
        delay(100);

        // --- Step 2: Reconnect at 38400 baud ---
        gpsSerial.end();
        delay(50);
        gpsSerial.begin(38400, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
        delay(100);
        Serial.println("[GPS] Set to 38400 baud");

        // --- Step 3: Set measurement rate to 200ms (5 Hz) ---
        // UBX-CFG-RATE: measRate=200ms, navRate=1, timeRef=1 (GPS time)
        static const uint8_t ubxSetRate[] = {
            0xB5, 0x62,             // UBX sync chars
            0x06, 0x08,             // Class: CFG, ID: RATE
            0x06, 0x00,             // Payload length: 6
            0xC8, 0x00,             // measRate: 200ms (0x00C8)
            0x01, 0x00,             // navRate: 1
            0x01, 0x00,             // timeRef: GPS time
            0xDE, 0x6A              // checksum (pre-calculated)
        };
        gpsSerial.write(ubxSetRate, sizeof(ubxSetRate));
        gpsSerial.flush();
        delay(100);
        Serial.println("[GPS] Configured for 5Hz update rate");

        lastFixTime = 0;
        isConnected = false;
        charsReceived = 0;

        Serial.println("[GPS] Initialized (NEO-8M)");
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
                bool hasSatellites = gps.satellites.value() >= 4;
                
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

    // --- GPS Quality Accessors ---

    static int getSatelliteCount() {
        return gps.satellites.value();
    }

    static float getHDOP() {
        return gps.hdop.hdop();
    }

    // High-quality fix: enough satellites + good precision + fresh data
    // Used as the quality gate for distance measurement
    static bool isHighQualityFix() {
        return hasFix()
            && gps.location.isValid()
            && gps.location.age() < 2000
            && gps.satellites.value() >= 5
            && gps.hdop.hdop() > 0.0    // HDOP 0.0 means not yet parsed
            && gps.hdop.hdop() < 2.5;
    }

    static void printDebug() {
        Serial.print("[GPS] CharsRcvd: ");
        Serial.print(charsReceived);
        Serial.print(" | Parsed: ");
        Serial.print(gps.charsProcessed());
        Serial.print(" | Sats: ");
        Serial.print(gps.satellites.value());
        Serial.print(" | HDOP: ");
        Serial.print(gps.hdop.hdop(), 1);
        Serial.print(" | Fix: ");
        Serial.print(isConnected ? "YES" : "NO");
        Serial.print(" | Quality: ");
        Serial.print(isHighQualityFix() ? "HIGH" : "LOW");
        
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


