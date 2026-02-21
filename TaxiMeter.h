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
        
        waitingStartTime = 0;

        // Initialize LED pins
        pinMode(LED_RED_PIN, OUTPUT);
        pinMode(LED_GREEN_PIN, OUTPUT);
        pinMode(LED_BLUE_PIN, OUTPUT);
        
        // Initial LED states: Red ON (no hire), Green OFF, Blue OFF (no GPS)
        digitalWrite(LED_RED_PIN, HIGH);
        digitalWrite(LED_GREEN_PIN, LOW);
        digitalWrite(LED_BLUE_PIN, LOW);

        DisplayMAX7219::showSplitSpeedDist(0, 0.0);
        DisplayTM1637::showTime(0, 0, true);
        
        Logger::log(LOG_INFO, "TaxiMeter", "System Ready");
    }

    static void update() {
        handleButtons();
        handleGPSandRTC(); 
        
        switch (currentState) {
            case STATE_IDLE:
                // Idle logic (no heavy updates needed here usually)
                break;
                
            case STATE_HIRED:
                calculateFare();
                break;
                
            case STATE_PAUSED:
                // Auto-resume if moving
                if (GPSManager::hasFix() && GPSManager::gps.speed.kmph() >= 5.0) {
                     currentState = STATE_HIRED;
                     Logger::log(LOG_INFO, "Trip", "Auto-Resumed (Movement Detected)");
                }
                break;
                
            case STATE_PAYMENT:
                // Payment state logic
                break;
        }

        // Update LED status indicators (can remain fast/instant)
        updateLEDs();
        
        // Throttled Display Updates (500ms) to prevent bus freeze and visual flicker
        static unsigned long lastDisplayUpdate = 0;
        if (millis() - lastDisplayUpdate > 500) {
            // Update MAX7219 #1 (Fare)
            DisplayMAX7219::showFare(currentFare / 100);

            // Update TM1637 (Time/Date)
            updateTM1637Displays();
            
            // Update MAX7219 (Speed/Dist/Wait)
            switch (currentState) {
                case STATE_IDLE:
                    {
                        int idleSpeed = 0;
                        if (GPSManager::hasFix()) {
                            idleSpeed = (int)GPSManager::gps.speed.kmph();
                        }
                        DisplayMAX7219::showSplitSpeedDist(idleSpeed, 0.0);
                    }
                    break;
                case STATE_HIRED:
                case STATE_PAUSED:
                     updateMAXDisplay();
                     break;
                case STATE_PAYMENT:
                     DisplayMAX7219::showSplitSpeedDist(0, totalDistance);
                     break;
            }
            
            lastDisplayUpdate = millis();
        }
    }

private:
    static MeterState currentState;
    static TimeDisplayMode timeMode;
    
    static int32_t currentFare;   // Fare in cents (e.g., 10050 = 100.50)
    static double totalDistance;
    static double lastLat;
    static double lastLon;
    
    // Distance sampling (200ms interval / 5 Hz to match Neo-8M update rate)
    static unsigned long lastDistanceUpdate;  // Timestamp of last 200ms sample
    static double lastQualityLat;             // Last accepted high-quality position
    static double lastQualityLon;
    
    // Waiting time tracking
    static unsigned long waitingStartTime;  // When current waiting session started
    static unsigned long accumulatedWaitingSeconds; // Total waiting time for the trip
    static unsigned long currentSessionStart; // Start of current waiting session
    static bool isWaiting;                   // Currently in waiting mode
    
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
        // Display 2: Time / Date
        // Safe RTC read (stores UTC from GPS sync)
        DateTime utcNow = RTCManager::now();
        DateTime localNow = utcNow + TimeSpan((int32_t)timezoneOffsetMinutes * 60);
        
        if (timeMode == SHOW_TIME) {
            if (millis() - lastTimeUpdate > 500) {
                colonState = !colonState;
                lastTimeUpdate = millis();
            }
            int displayHour = localNow.hour();
            if (!is24HourFormat) {
                if (displayHour == 0) displayHour = 12;
                else if (displayHour > 12) displayHour -= 12;
            }
            DisplayTM1637::showTime(displayHour, localNow.minute(), colonState);
        } else {
            DisplayTM1637::showDate(localNow.month(), localNow.day());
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
        lastDistanceUpdate = millis();
        
        if (GPSManager::isHighQualityFix()) {
            lastLat = GPSManager::gps.location.lat();
            lastLon = GPSManager::gps.location.lng();
            lastQualityLat = lastLat;
            lastQualityLon = lastLon;
            Logger::log(LOG_INFO, "Trip", "Started with high-quality GPS fix");
        } else if (GPSManager::hasFix()) {
            lastLat = GPSManager::gps.location.lat();
            lastLon = GPSManager::gps.location.lng();
            lastQualityLat = lastLat;
            lastQualityLon = lastLon;
            Logger::log(LOG_WARN, "Trip", "Started with low-quality GPS fix");
        } else {
            lastLat = 0.0;
            lastLon = 0.0;
            lastQualityLat = 0.0;
            lastQualityLon = 0.0;
            Logger::log(LOG_WARN, "Trip", "Started without GPS Fix!");
        }
    }

    static void stopTrip() {
        Logger::log(LOG_INFO, "Trip", "Stopped. Final Fare: " + String(currentFare));
        currentState = STATE_PAYMENT;
        
        // Blink the displays for 5 seconds (10 cycles of 500ms)
        int32_t savedFare = currentFare;
        double savedDistance = totalDistance;
        
        for (int i = 0; i < 10; i++) {
            if (i % 2 == 0) {
                // Show fare and distance
                DisplayMAX7219::showFare(savedFare / 100);
                DisplayMAX7219::showSplitSpeedDist(0, savedDistance);
            } else {
                // Blank displays (MAX7219 only)
                DisplayMAX7219::clear(); // MAX7219 fare and info display
            }
            
            // Keep TM1637 running (solid time)
            updateTM1637Displays();
            
            delay(500);
        }
        
        // Final display of fare before reset
        DisplayMAX7219::showFare(savedFare / 100);
        DisplayMAX7219::showSplitSpeedDist(0, savedDistance);
        
        currentState = STATE_IDLE;
        currentFare = 0;
        totalDistance = 0.0;
        // Reset waiting mode variables
        accumulatedWaitingSeconds = 0;
        currentSessionStart = 0;
        isWaiting = false;
        waitingStartTime = 0;
        DisplayMAX7219::showFare(0); // Clear fare display
        DisplayMAX7219::showSplitSpeedDist(0, 0.0); // Clear speed/dist display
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
        
        // --- 200ms Time-Based Distance Sampling (5 Hz, matches Neo-8M update rate) ---
        if (millis() - lastDistanceUpdate >= 200) {
            lastDistanceUpdate = millis();
            
            // Quality gate: only accept high-quality GPS readings
            if (GPSManager::isHighQualityFix()) {
                if (lastQualityLat != 0.0 && lastQualityLon != 0.0 && currentSpeed >= 2) {
                    double dist = GPSManager::gps.distanceBetween(
                        lastQualityLat, lastQualityLon, currentLat, currentLon);
                    
                    // Filter: accept 0.5m–50m per 200ms sample
                    // At 5Hz: 50m/0.2s = 250 km/h max (well above any taxi speed)
                    // At 5Hz: 0.5m/0.2s = 9 km/h min movement captured
                    if (dist >= 0.5 && dist < 50.0) {
                        totalDistance += (dist / 1000.0);
                    }
                    
                    // Always update reference position when moving with quality fix
                    lastQualityLat = currentLat;
                    lastQualityLon = currentLon;
                } else if (currentSpeed >= 2) {
                    // Initialize reference position if not yet set
                    if (lastQualityLat == 0.0 && lastQualityLon == 0.0) {
                        lastQualityLat = currentLat;
                        lastQualityLon = currentLon;
                    }
                }
            } else {
                // Quality gate failed: reset reference position so we don't bridge
                // a large gap when quality recovers (prevents jump-accumulation)
                lastQualityLat = 0.0;
                lastQualityLon = 0.0;

                // Debug: log skipped samples (throttled to avoid spam)
                static unsigned long lastSkipLog = 0;
                if (millis() - lastSkipLog > 5000) {
                    Logger::log(LOG_WARN, "GPS", "Skipped sample: Sats=" 
                        + String(GPSManager::getSatelliteCount()) 
                        + " HDOP=" + String(GPSManager::getHDOP(), 1));
                    lastSkipLog = millis();
                }
            }
            
            // Keep lastLat/lastLon updated for speed reference (used by waiting logic)
            lastLat = currentLat;
            lastLon = currentLon;
        }

        // Calculate Fare based on Total Distance (Always)
        if (totalDistance <= 1.0) {
            distanceFare = initialFareCents;
        } else {
            // Calculate distance beyond the first KM
            double billedDistance = totalDistance - 1.0;
            
            // Quantize to 10-meter steps (0.01 km)
            long steps = (long)(billedDistance / 0.01);
            
            // Calculate cost per 10m step
            int32_t costPerStep = additionalFareCents / 100;
            
            distanceFare = initialFareCents + (steps * costPerStep);

            // Debug log every 5 seconds
             static unsigned long lastLog = 0;
             if (millis() - lastLog > 5000) {
                Logger::log(LOG_INFO, "Fare", "Dist: " + String(totalDistance, 3) 
                    + " Steps: " + String(steps) + " Fare: " + String(distanceFare)
                    + " Sats: " + String(GPSManager::getSatelliteCount())
                    + " HDOP: " + String(GPSManager::getHDOP(), 1));
                lastLog = millis();
             }
        }
        
        // Total fare = distance + waiting
        currentFare = distanceFare + waitingFare;
    }

    static void updateMAXDisplay() {
        // MAX7219 Display: Speed/Wait + Distance
        if (currentState == STATE_PAUSED) {
            DisplayMAX7219::showPaused(totalDistance);
        }
        else if (isWaiting) {
            unsigned long displaySeconds = accumulatedWaitingSeconds;
            if (currentSessionStart > 0) {
                displaySeconds += (millis() - currentSessionStart) / 1000;
            }
            // Format to HH:MM (User Requested)
            int hh = displaySeconds / 3600;
            int mm = (displaySeconds % 3600) / 60;
            DisplayMAX7219::showSplitWaitDist(hh, mm, totalDistance);
        } else {
            int speed = 0;
            if (GPSManager::hasFix()) {
                speed = (int)GPSManager::gps.speed.kmph();
            }
            DisplayMAX7219::showSplitSpeedDist(speed, totalDistance);
        }
    }
    
    static void updateLEDs() {
        // Red/Green LEDs: Hire status
        // Green ON + Red OFF = Hired (active trip)
        // Red ON + Green OFF = Not hired (idle)
        if (currentState == STATE_HIRED || currentState == STATE_PAUSED) {
            digitalWrite(LED_GREEN_PIN, HIGH);
            digitalWrite(LED_RED_PIN, LOW);
        } else {
            digitalWrite(LED_GREEN_PIN, LOW);
            digitalWrite(LED_RED_PIN, HIGH);
        }
        
        // Blue LED: GPS signal status
        if (GPSManager::hasFix()) {
            digitalWrite(LED_BLUE_PIN, HIGH);
        } else {
            digitalWrite(LED_BLUE_PIN, LOW);
        }
    }
};

// Static member definitions
MeterState TaxiMeter::currentState = STATE_IDLE;
TimeDisplayMode TaxiMeter::timeMode = SHOW_TIME;
int32_t TaxiMeter::currentFare = 0;
double TaxiMeter::totalDistance = 0.0;
double TaxiMeter::lastLat = 0.0;
double TaxiMeter::lastLon = 0.0;
unsigned long TaxiMeter::lastDistanceUpdate = 0;
double TaxiMeter::lastQualityLat = 0.0;
double TaxiMeter::lastQualityLon = 0.0;
unsigned long TaxiMeter::waitingStartTime = 0;
unsigned long TaxiMeter::accumulatedWaitingSeconds = 0;
unsigned long TaxiMeter::currentSessionStart = 0;
bool TaxiMeter::isWaiting = false;
unsigned long TaxiMeter::lastTimeUpdate = 0;
bool TaxiMeter::colonState = false;

#endif // TAXI_METER_H
