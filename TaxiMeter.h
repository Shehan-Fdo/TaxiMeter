#ifndef TAXI_METER_H
#define TAXI_METER_H

#include "Config.h"
#include "RTCManager.h"
#include "GPSManager.h"
#include "DisplayMAX7219.h"
#include "DisplayTM1637.h"
#include "ButtonHandler.h"
#include "WebServerManager.h"
#include "Logger.h"

enum MeterState {
    STATE_IDLE,
    STATE_HIRED,
    STATE_PAUSED,
    STATE_PAYMENT
};

enum TimeDisplayMode {
    SHOW_TIME,
    SHOW_DATE
};

class TaxiMeter {
public:
    static void setup() {
        currentState = STATE_IDLE;
        timeMode = SHOW_TIME;
        
        currentFare = 0.0;
        totalDistance = 0.0;
        
        lastLat = 0.0;
        lastLon = 0.0;
        
        displayToggleTimer = 0;
        showFareOnMAX = true;
        
        lastTimeUpdate = 0;
        colonState = false;

        DisplayMAX7219::showNumber(0);
        DisplayTM1637::showTime(0, 0, true);
        DisplayTM1637::showNumber2(0);
        
        Logger::log(LOG_INFO, "TaxiMeter", "System Ready");
    }

    static void update() {
        handleButtons();
        handleGPSandRTC(); // Now Safe
        
        switch (currentState) {
            case STATE_IDLE:
                DisplayMAX7219::showNumber(0);
                break;
                
            case STATE_HIRED:
                calculateFare();
                handleDisplayToggle(); 
                break;
                
            case STATE_PAUSED:
                handleDisplayToggle(); 
                break;
                
            case STATE_PAYMENT:
                DisplayMAX7219::showNumber((long)currentFare);
                break;
        }

        updateTM1637Displays();
    }

private:
    static MeterState currentState;
    static TimeDisplayMode timeMode;
    
    static double currentFare;
    static double totalDistance;
    static double lastLat;
    static double lastLon;
    
    static unsigned long displayToggleTimer;
    static bool showFareOnMAX;

    static unsigned long lastTimeUpdate;
    static bool colonState;

    static void handleButtons() {
        // Physical OR Virtual button press triggers action
        
        // Button 1: Start/Stop
        if (ButtonHandler::isPressedByPin(BUTTON_1_PIN) || WebServerManager::wasVirtualButtonPressed(0)) {
            if (currentState == STATE_IDLE) {
                startTrip();
            } else if (currentState == STATE_HIRED) {
                stopTrip();
            }
        }
        
        // Button 2: Pause/Resume
        if (ButtonHandler::isPressedByPin(BUTTON_2_PIN) || WebServerManager::wasVirtualButtonPressed(1)) {
            if (currentState == STATE_HIRED) {
                currentState = STATE_PAUSED;
                Logger::log(LOG_INFO, "Trip", "Paused");
            } else if (currentState == STATE_PAUSED) {
                currentState = STATE_HIRED;
                Logger::log(LOG_INFO, "Trip", "Resumed");
            }
        }

        // Button 3: Time/Date Toggle
        if (ButtonHandler::isPressedByPin(BUTTON_3_PIN) || WebServerManager::wasVirtualButtonPressed(2)) {
            if (timeMode == SHOW_TIME) timeMode = SHOW_DATE;
            else timeMode = SHOW_TIME;
        }
        
        // Button 4 and 5: Unused but check to clear flags if needed
        WebServerManager::wasVirtualButtonPressed(3);
        WebServerManager::wasVirtualButtonPressed(4);
    }

    static void handleGPSandRTC() {
        // Only sync if GPS has a real fix
        if (GPSManager::hasFix() && GPSManager::gps.time.isValid() && GPSManager::gps.date.isValid() && GPSManager::gps.time.isUpdated()) {
            if (GPSManager::gps.date.year() > 2020) {
                 static unsigned long lastSync = 0;
                 if (millis() - lastSync > 60000) {
                     RTCManager::adjust(DateTime(
                         GPSManager::gps.date.year(),
                         GPSManager::gps.date.month(),
                         GPSManager::gps.date.day(),
                         GPSManager::gps.time.hour(),
                         GPSManager::gps.time.minute(),
                         GPSManager::gps.time.second()
                     ));
                     lastSync = millis();
                 }
            }
        }
    }

    static void updateTM1637Displays() {
        // Safe RTC read (stores UTC from GPS sync)
        DateTime utcNow = RTCManager::now();
        
        // Apply timezone offset
        DateTime localNow = utcNow + TimeSpan((int32_t)timezoneOffsetMinutes * 60);
        
        if (timeMode == SHOW_TIME) {
            if (millis() - lastTimeUpdate > 500) {
                colonState = !colonState;
                lastTimeUpdate = millis();
            }
            DisplayTM1637::showTime(localNow.hour(), localNow.minute(), colonState);
        } else {
            DisplayTM1637::showDate(localNow.month(), localNow.day());
        }

        // Speed only valid if GPS fixed
        int speed = 0;
        if (GPSManager::hasFix()) {
            speed = (int)GPSManager::gps.speed.kmph();
        }
        DisplayTM1637::showNumber2(speed);
    }

    static void startTrip() {
        Logger::log(LOG_INFO, "Trip", "Started");
        currentState = STATE_HIRED;
        currentFare = initialFare; 
        totalDistance = 0.0;
        displayToggleTimer = millis();
        showFareOnMAX = true;
        
        if (GPSManager::hasFix()) {
            lastLat = GPSManager::gps.location.lat();
            lastLon = GPSManager::gps.location.lng();
        } else {
            lastLat = 0.0;
            lastLon = 0.0;
            Logger::log(LOG_WARN, "Trip", "Started without GPS Fix!");
        }
    }

    static void stopTrip() {
        Logger::log(LOG_INFO, "Trip", "Stopped. Final Fare: " + String(currentFare));
        currentState = STATE_PAYMENT;
        delay(5000); 
        currentState = STATE_IDLE;
        currentFare = 0.0;
        totalDistance = 0.0;
        DisplayMAX7219::showNumber(0);
    }

    static void calculateFare() {
        // Guard: Need Fix
        if (!GPSManager::hasFix()) {
            // Option: Blink error or just don't increment?
            // For now, doing nothing.
            return;
        }

        double currentLat = GPSManager::gps.location.lat();
        double currentLon = GPSManager::gps.location.lng();
        
        // Guard: Invalid zeroes
        if (currentLat == 0.0 && currentLon == 0.0) return;
        
        if (lastLat != 0.0 && lastLon != 0.0) {
            double dist = GPSManager::gps.distanceBetween(lastLat, lastLon, currentLat, currentLon);
            
            // Filter noise: jumps > 100m in one cycle (approx 50ms) are impossible unless supersonic
            // Also ignore tiny jitter < 5m
            if (dist > 5.0 && dist < 100.0) { 
                totalDistance += (dist / 1000.0);
                lastLat = currentLat;
                lastLon = currentLon;
                
                if (totalDistance <= 1.0) {
                    currentFare = initialFare;
                } else {
                    currentFare = initialFare + ((totalDistance - 1.0) * additionalFare);
                }
            } else {
                // If jump is too large, reset anchor to current? No, that counts huge jump. 
                // Just ignore it, likely glitch.
                // But update 'last' if we trust it? No, keep anchor.
            }
        } else {
                lastLat = currentLat;
                lastLon = currentLon;
        }
    }

    static void handleDisplayToggle() {
        if (millis() - displayToggleTimer > 10000) {
            performTransition();
            showFareOnMAX = !showFareOnMAX;
            displayToggleTimer = millis();
        }
        updateMAXDisplay();
    }

    static void performTransition() {
        for (int i = 8; i >= 0; i--) {
            DisplayMAX7219::setIntensity(i);
            delay(30);
        }
        DisplayMAX7219::clear();
        delay(100); 
        
        if (!showFareOnMAX) DisplayMAX7219::showNumber((long)currentFare);
        else DisplayMAX7219::showDistance(totalDistance);
        
        for (int i = 0; i <= 8; i++) {
            DisplayMAX7219::setIntensity(i);
            delay(30);
        }
    }

    static void updateMAXDisplay() {
        if (showFareOnMAX) DisplayMAX7219::showNumber((long)currentFare);
        else DisplayMAX7219::showDistance(totalDistance);
    }
};

// Static member definitions
MeterState TaxiMeter::currentState = STATE_IDLE;
TimeDisplayMode TaxiMeter::timeMode = SHOW_TIME;
double TaxiMeter::currentFare = 0.0;
double TaxiMeter::totalDistance = 0.0;
double TaxiMeter::lastLat = 0.0;
double TaxiMeter::lastLon = 0.0;
unsigned long TaxiMeter::displayToggleTimer = 0;
bool TaxiMeter::showFareOnMAX = true;
unsigned long TaxiMeter::lastTimeUpdate = 0;
bool TaxiMeter::colonState = false;

#endif // TAXI_METER_H
