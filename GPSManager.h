#ifndef GPS_MANAGER_H
#define GPS_MANAGER_H

#include <HardwareSerial.h>
#include <TinyGPS++.h>
#include "Config.h"

class GPSManager {
public:
    static HardwareSerial gpsSerial;
    static TinyGPSPlus gps;

    static void setup() {
        gpsSerial.begin(9600, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
    }

    static void update() {
        while (gpsSerial.available() > 0) {
            gps.encode(gpsSerial.read());
        }
    }

    static void printDebug() {
        if (gps.location.isValid()) {
            Serial.print("Lat: "); Serial.print(gps.location.lat(), 6);
            Serial.print(" | Lon: "); Serial.print(gps.location.lng(), 6);
            Serial.print(" | Speed: "); Serial.print(gps.speed.kmph()); Serial.print(" km/h");
            Serial.print(" | Sats: "); Serial.println(gps.satellites.value());
        } else {
            Serial.print("GPS Searching... Sats: "); Serial.println(gps.satellites.value());
        }
    }
};

// Define static members
HardwareSerial GPSManager::gpsSerial(2); // Use Serial2
TinyGPSPlus GPSManager::gps;

#endif // GPS_MANAGER_H
