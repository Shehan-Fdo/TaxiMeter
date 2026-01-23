#ifndef TAXI_METER_H
#define TAXI_METER_H

#include "Config.h"
#include "RTCManager.h"
#include "GPSManager.h"
#include "DisplayMAX7219.h"
#include "DisplayTM1637.h"
#include "ButtonHandler.h"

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
    }

    static void update() {
        handleButtons();
        handleGPSandRTC();
        
        switch (currentState) {
            case STATE_IDLE:
                DisplayMAX7219::showNumber(0);
                break;
                
            case STATE_HIRED:
                calculateFare();
                handleDisplayToggle(); // MAX7219 Toggle
                break;
                
            case STATE_PAUSED:
                handleDisplayToggle(); // MAX7219 Toggle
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
    
    // Display toggle vars (MAX7219)
    static unsigned long displayToggleTimer;
    static bool showFareOnMAX;

    // Time/Date vars
    static unsigned long lastTimeUpdate;
    static bool colonState;

    static void handleButtons() {
        // Toggle Work Status
        if (ButtonHandler::isPressed(BUTTON_1_PIN)) {
            if (currentState == STATE_IDLE) {
                startTrip();
            } else if (currentState == STATE_HIRED) {
                stopTrip();
            }
            delay(200); 
        }
        
        // Pause
        if (ButtonHandler::isPressed(BUTTON_2_PIN)) {
            if (currentState == STATE_HIRED) {
                currentState = STATE_PAUSED;
            } else if (currentState == STATE_PAUSED) {
                currentState = STATE_HIRED;
            }
             delay(200);
        }

        // Toggle Time/Date (Button 3)
        if (ButtonHandler::isPressed(BUTTON_3_PIN)) {
            if (timeMode == SHOW_TIME) timeMode = SHOW_DATE;
            else timeMode = SHOW_TIME;
            delay(200);
        }
    }

    static void handleGPSandRTC() {
        // Sync RTC from GPS if GPS time is valid and updated
        if (GPSManager::gps.time.isValid() && GPSManager::gps.date.isValid() && GPSManager::gps.time.isUpdated()) {
            // Simple sync logic: Sync only if year > 2020 (valid date)
            if (GPSManager::gps.date.year() > 2020) {
                 // Check if we need to sync? 
                 // For now, let's blindly sync every time or check difference. 
                 // Updating RTC continuously over I2C might be slightly heavy but acceptable for 1Hz.
                 // Better: sync once every minute or so.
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
        // --- Display #1: Time / Date ---
        DateTime now = RTCManager::now();
        
        if (timeMode == SHOW_TIME) {
            // Blink colon every 500ms
            if (millis() - lastTimeUpdate > 500) {
                colonState = !colonState;
                lastTimeUpdate = millis();
            }
            DisplayTM1637::showTime(now.hour(), now.minute(), colonState);
        } else {
            DisplayTM1637::showDate(now.day(), now.month());
        }

        // --- Display #2: Speed ---
        int speed = (int)GPSManager::gps.speed.kmph();
        DisplayTM1637::showNumber2(speed);
    }

    static void startTrip() {
        currentState = STATE_HIRED;
        currentFare = initialFare; 
        totalDistance = 0.0;
        displayToggleTimer = millis();
        showFareOnMAX = true;
        
        if (GPSManager::gps.location.isValid()) {
            lastLat = GPSManager::gps.location.lat();
            lastLon = GPSManager::gps.location.lng();
        } else {
            lastLat = 0.0;
            lastLon = 0.0;
        }
    }

    static void stopTrip() {
        currentState = STATE_PAYMENT;
        delay(5000); 
        currentState = STATE_IDLE;
        currentFare = 0.0;
        totalDistance = 0.0;
        DisplayMAX7219::showNumber(0);
    }

    static void calculateFare() {
        if (GPSManager::gps.location.isValid()) {
            double currentLat = GPSManager::gps.location.lat();
            double currentLon = GPSManager::gps.location.lng();
            
            if (lastLat != 0.0 && lastLon != 0.0) {
                double dist = GPSManager::gps.distanceBetween(lastLat, lastLon, currentLat, currentLon);
                if (dist > 5.0) { 
                    totalDistance += (dist / 1000.0);
                    lastLat = currentLat;
                    lastLon = currentLon;
                    
                    if (totalDistance <= 1.0) {
                        currentFare = initialFare;
                    } else {
                        currentFare = initialFare + ((totalDistance - 1.0) * additionalFare);
                    }
                }
            } else {
                 lastLat = currentLat;
                 lastLon = currentLon;
            }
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
