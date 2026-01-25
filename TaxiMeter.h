#ifndef TAXI_METER_H
#define TAXI_METER_H

#include "Config.h"
#include "ConfigManager.h"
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
        
        currentFare = 0; // Cents
        totalDistance = 0.0;
        
        displayToggleTimer = 0;
        showFareOnMAX = true;
        
        lastTimeUpdate = 0;
        colonState = false;

        accumulatedWaitingSeconds = 0;
        currentSessionStart = 0;
        isWaiting = false;
        waitingStartTime = 0;

        DisplayMAX7219::showNumber(0);
        DisplayTM1637::showTime(0, 0, true);
        DisplayTM1637::showNumber2(0);
        
        Logger::log(LOG_INFO, "TaxiMeter", "System Ready");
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
                handleDisplayToggle(); 
                break;
                
            case STATE_PAUSED:
                handleDisplayToggle(); 
                break;
                
            case STATE_PAYMENT:
                DisplayMAX7219::showFareCents(currentFare);
                break;
        }

        updateTM1637Displays();
    }

private:
    static MeterState currentState;
    static TimeDisplayMode timeMode;
    
    static int32_t currentFare;   // Fare in cents (e.g., 10050 = 100.50)
    static double totalDistance;
    static double lastLat;
    static double lastLon;
    
    // Waiting time tracking
    static unsigned long waitingStartTime;  // When current waiting session started
    static unsigned long accumulatedWaitingSeconds; // Total waiting time for the trip
    static unsigned long currentSessionStart; // Start of current waiting session
    static bool isWaiting;                   // Currently in waiting mode
    
    static unsigned long displayToggleTimer;
    static bool showFareOnMAX;

    static unsigned long lastTimeUpdate;
    static bool colonState;

    static void handleButtons() {
        if (ButtonHandler::isPressedByPin(BUTTON_1_PIN) || WebServerManager::wasVirtualButtonPressed(0)) {
            if (currentState == STATE_IDLE) {
                startTrip();
            } else if (currentState == STATE_HIRED) {
                stopTrip();
            }
        }
        
        if (ButtonHandler::isPressedByPin(BUTTON_2_PIN) || WebServerManager::wasVirtualButtonPressed(1)) {
            if (currentState == STATE_HIRED) {
                // If we are waiting, commit the waiting time before pausing
                if (isWaiting) {
                    if (currentSessionStart > 0) {
                        accumulatedWaitingSeconds += (millis() - currentSessionStart) / 1000;
                    }
                    isWaiting = false;
                    currentSessionStart = 0;
                    waitingStartTime = 0;
                    Logger::log(LOG_INFO, "Waiting", "Paused with Trip");
                }
                
                currentState = STATE_PAUSED;
                Logger::log(LOG_INFO, "Trip", "Paused");
            } else if (currentState == STATE_PAUSED) {
                currentState = STATE_HIRED;
                Logger::log(LOG_INFO, "Trip", "Resumed");
            }
        }

        if (ButtonHandler::isPressedByPin(BUTTON_3_PIN) || WebServerManager::wasVirtualButtonPressed(2)) {
            if (timeMode == SHOW_TIME) timeMode = SHOW_DATE;
            else timeMode = SHOW_TIME;
        }
    }

    static void handleGPSandRTC() {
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
            
            int displayHour = localNow.hour();
            if (!is24HourFormat) {
                // Convert to 12-hour format
                if (displayHour == 0) {
                    displayHour = 12; // Midnight
                } else if (displayHour > 12) {
                    displayHour -= 12; // PM hours
                }
                // Note: We don't show AM/PM indicator on 4-digit display
            }
            
            DisplayTM1637::showTime(displayHour, localNow.minute(), colonState);
        } else {
            DisplayTM1637::showDate(localNow.month(), localNow.day());
        }

        // Speed only valid if GPS fixed
        // Display #2: Show Waiting Time if waiting, else Speed
        if (isWaiting) {
            unsigned long displaySeconds = accumulatedWaitingSeconds;
            if (currentSessionStart > 0) {
                displaySeconds += (millis() - currentSessionStart) / 1000;
            }
            DisplayTM1637::showWaitingTime(displaySeconds);
        } else {
            int speed = 0;
            if (GPSManager::hasFix()) {
                speed = (int)GPSManager::gps.speed.kmph();
            }
            DisplayTM1637::showNumber2(speed);
        }
    }

    static void startTrip() {
        Logger::log(LOG_INFO, "Trip", "Started");
        currentState = STATE_HIRED;
        currentFare = initialFareCents; 
        totalDistance = 0.0;
        accumulatedWaitingSeconds = 0;
        currentSessionStart = 0;
        isWaiting = false;
        waitingStartTime = 0;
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
        currentFare = 0;
        totalDistance = 0.0;
        // Reset waiting mode variables
        accumulatedWaitingSeconds = 0;
        currentSessionStart = 0;
        isWaiting = false;
        waitingStartTime = 0;
        DisplayMAX7219::showNumber(0);
    }

    static void calculateFare() {
        // Guard: Need Fix
        if (!GPSManager::hasFix()) {
            return;
        }

        double currentLat = GPSManager::gps.location.lat();
        double currentLon = GPSManager::gps.location.lng();
        int currentSpeed = (int)GPSManager::gps.speed.kmph();
        
        // Waiting Time Logic (trigger at <5 km/h due to GPS inaccuracy)
        // Waiting Time Logic (trigger at <5 km/h due to GPS inaccuracy)
        bool isMoving = (currentSpeed >= 5);

        if (!isMoving) {
            // Ensure we are in a valid state to wait (must be HIRED)
            if (currentState == STATE_HIRED) {
                if (!isWaiting) {
                    if (waitingStartTime == 0) {
                        // First time speed hit threshold, start the detection timer
                        waitingStartTime = millis();
                    } else {
                        // Check if we've been below threshold for > 3 seconds
                        if ((millis() - waitingStartTime) > 3000) {
                            isWaiting = true;
                            currentSessionStart = millis();
                            waitingStartTime = 0; // Reset start time once waiting begins
                            Logger::log(LOG_INFO, "Waiting", "Started");
                        }
                    }
                }
                // If already waiting, we just stay waiting.
            }
        } else {
            // Speed >= 5, exit waiting mode IMMEDIATELY
            waitingStartTime = 0; // Reset detection timer if we moved
            
            if (isWaiting) {
                // Add this session's time to the accumulated total
                if (currentSessionStart > 0) {
                   unsigned long sessionDuration = (millis() - currentSessionStart) / 1000;
                   accumulatedWaitingSeconds += sessionDuration;
                }
                isWaiting = false;
                currentSessionStart = 0;
                Logger::log(LOG_INFO, "Waiting", "Ended. Speed > 5km/h.");
            }
        }
        
        // Calculate waiting fare (cents per minute, pro-rated)
        int32_t waitingFare = 0;
        unsigned long totalWaitingSeconds = accumulatedWaitingSeconds;
        if (isWaiting && currentSessionStart > 0) {
            // Add ongoing session time
            totalWaitingSeconds += (millis() - currentSessionStart) / 1000;
        }
        if (totalWaitingSeconds > 0) {
            waitingFare = (totalWaitingSeconds * waitingRateCents) / 60;
        }
        
        // Distance Fare Calculation
        int32_t distanceFare = initialFareCents;
        
        // Guard: Invalid zeroes
        if (currentLat == 0.0 && currentLon == 0.0) {
            currentFare = distanceFare + waitingFare;
            return;
        }
        
        if (lastLat != 0.0 && lastLon != 0.0 && currentSpeed >= 5) {
            double dist = GPSManager::gps.distanceBetween(lastLat, lastLon, currentLat, currentLon);
            
            // Filter noise
            // Filter noise
            if (dist > 5.0 && dist < 100.0) { 
                totalDistance += (dist / 1000.0);
                lastLat = currentLat;
                lastLon = currentLon;
                
                if (totalDistance <= 1.0) {
                    distanceFare = initialFareCents;
                } else {
                    // Calculate distance beyond the first KM
                    double billedDistance = totalDistance - 1.0;
                    
                    // Quantize to 10-meter steps (0.01 km)
                    // Floor division: we only charge for COMPLETED 10m chunks
                    long steps = (long)(billedDistance / 0.01);
                    
                    // Calculate cost per 10m step
                    // additionalFareCents is cost per 1000m. Cost per 10m is (rate / 100).
                    int32_t costPerStep = additionalFareCents / 100;
                    
                    distanceFare = initialFareCents + (steps * costPerStep);

                    // Debug Log every 10 waiting/distance updates roughly
                     static unsigned long lastLog = 0;
                     if (millis() - lastLog > 5000) {
                        Logger::log(LOG_INFO, "Fare", "Dist: " + String(totalDistance, 3) + " Steps: " + String(steps) + " Fare: " + String(distanceFare));
                        lastLog = millis();
                     }
                }
            }
        } else {
            lastLat = currentLat;
            lastLon = currentLon;
        }
        
        // Total fare = distance + waiting
        currentFare = distanceFare + waitingFare;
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
        
        if (!showFareOnMAX) DisplayMAX7219::showFareCents(currentFare);
        else DisplayMAX7219::showDistance(totalDistance);
        
        for (int i = 0; i <= 8; i++) {
            DisplayMAX7219::setIntensity(i);
            delay(30);
        }
    }

    static void updateMAXDisplay() {
        if (showFareOnMAX) DisplayMAX7219::showFareCents(currentFare);
        else DisplayMAX7219::showDistance(totalDistance);
    }
};

// Static member definitions
MeterState TaxiMeter::currentState = STATE_IDLE;
TimeDisplayMode TaxiMeter::timeMode = SHOW_TIME;
int32_t TaxiMeter::currentFare = 0;
double TaxiMeter::totalDistance = 0.0;
double TaxiMeter::lastLat = 0.0;
double TaxiMeter::lastLon = 0.0;
unsigned long TaxiMeter::waitingStartTime = 0;
unsigned long TaxiMeter::accumulatedWaitingSeconds = 0;
unsigned long TaxiMeter::currentSessionStart = 0;
bool TaxiMeter::isWaiting = false;
unsigned long TaxiMeter::displayToggleTimer = 0;
bool TaxiMeter::showFareOnMAX = true;
unsigned long TaxiMeter::lastTimeUpdate = 0;
bool TaxiMeter::colonState = false;

#endif // TAXI_METER_H
