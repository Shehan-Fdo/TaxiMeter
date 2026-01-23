#ifndef RTC_MANAGER_H
#define RTC_MANAGER_H

#include <Wire.h>
#include <RTClib.h>
#include "Config.h"
#include "Logger.h"

class RTCManager {
public:
    static RTC_DS1307 rtc;
    static bool isOperational;
    static unsigned long lastCheck;
    static DateTime lastValidTime;
    static unsigned long lastValidMillis;

    static void setup() {
        Wire.begin(RTC_SDA_PIN, RTC_SCL_PIN);
        
        // I2C Scan for diagnosis
        Serial.println("Scanning I2C bus...");
        int nDevices = 0;
        for(byte address = 1; address < 127; address++ ) {
            Wire.beginTransmission(address);
            if (Wire.endTransmission() == 0) {
                Serial.print("I2C device found at address 0x");
                if (address < 16) Serial.print("0");
                Serial.println(address, HEX);
                nDevices++;
            }
        }
        
        if (nDevices == 0) {
            Logger::log(LOG_ERROR, "RTC", "I2C Bus failure. No devices found.");
            isOperational = false;
        } else {
            if (!rtc.begin()) {
                Logger::log(LOG_ERROR, "RTC", "RTC failed to initialize");
                isOperational = false;
            } else {
                isOperational = true;
                if (!rtc.isrunning()) {
                    Logger::log(LOG_WARN, "RTC", "RTC lost power, resetting time");
                    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
                }
                lastValidTime = rtc.now();
                lastValidMillis = millis();
                Logger::log(LOG_INFO, "RTC", "RTC Initialized Successfully");
            }
        }
        
        // Initialize fallback if RTC failed
        if (!isOperational) {
             lastValidTime = DateTime(F(__DATE__), F(__TIME__));
             lastValidMillis = millis();
        }
    }

    static DateTime now() {
        if (isOperational) {
            // Check connection periodically? Or assume it works to avoid slow I2C timeouts?
            // Let's rely on the library. If I2C hangs, Wire usually causes a crash on ESP32 without proper timeout config.
            // For now, try to read.
            DateTime t = rtc.now();
            if (t.year() > 2000) { // Valid year check
                lastValidTime = t;
                lastValidMillis = millis();
                return t;
            } else {
                Logger::log(LOG_WARN, "RTC", "Read invalid time");
                isOperational = false; // Mark failing
            }
        }
        
        // Fallback: Estimate time based on last valid + millis
        unsigned long diff = (millis() - lastValidMillis) / 1000;
        return lastValidTime + TimeSpan(diff);
    }
    
    static void adjust(DateTime dt) {
        if (isOperational) {
            rtc.adjust(dt);
            lastValidTime = dt;
            lastValidMillis = millis();
            Logger::log(LOG_INFO, "RTC", "Time Adjusted");
        } else {
            // Try to revive and Scan
            Serial.println("[RTC] Attempting to revive... Scanning bus:");
            int found = 0;
            for(byte address = 1; address < 127; address++ ) {
                Wire.beginTransmission(address);
                if (Wire.endTransmission() == 0) {
                    Serial.print(" -> Found device at 0x"); Serial.println(address, HEX);
                    found++;
                }
            }
            if(found == 0) Serial.println(" -> NO DEVICES FOUND ON I2C BUS!");

            if (rtc.begin()) {
                isOperational = true;
                rtc.adjust(dt);
                Logger::log(LOG_INFO, "RTC", "RTC Revived & Adjusted");
            } else {
                // Just update soft time
                lastValidTime = dt;
                lastValidMillis = millis();
                Logger::log(LOG_WARN, "RTC", "Adjusted Soft-Time (RTC Hardware not responding)");
            }
        }
    }
};

// Define static members
RTC_DS1307 RTCManager::rtc;
bool RTCManager::isOperational = false;
unsigned long RTCManager::lastCheck = 0;
DateTime RTCManager::lastValidTime;
unsigned long RTCManager::lastValidMillis = 0;

#endif // RTC_MANAGER_H
