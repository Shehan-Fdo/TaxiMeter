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
        
        displayToggleTimer = 0;
        showFareOnMAX = true;
        
        lastTimeUpdate = 0;
        colonState = false;

        // Reset speed filtering
        for (int i = 0; i < 5; i++) speedBuffer[i] = 0.0;
        speedBufferIndex = 0;
        lastDistanceUpdate = 0;
        
        // Reset waiting variables
        waitingSeconds = 0;
        waitingCharges = 0.0;
        stopStartTime = 0;
        isWaiting = false;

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
    
    static unsigned long displayToggleTimer;
    static bool showFareOnMAX;

    static unsigned long lastTimeUpdate;
    static bool colonState;

    // Speed filtering and integration
    static float speedBuffer[5];
    static int speedBufferIndex;
    static unsigned long lastDistanceUpdate;

    // Waiting variables
    static uint32_t waitingSeconds;
    static float waitingCharges;
    static unsigned long stopStartTime;
    static bool isWaiting;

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
                currentState = STATE_PAUSED;
                lastDistanceUpdate = 0;
                Logger::log(LOG_INFO, "Trip", "Paused");
            } else if (currentState == STATE_PAUSED) {
                currentState = STATE_HIRED;
                lastDistanceUpdate = millis();
                Logger::log(LOG_INFO, "Trip", "Resumed");
            }
        }

        if (ButtonHandler::isPressedByPin(BUTTON_3_PIN) || WebServerManager::wasVirtualButtonPressed(2)) {
            if (timeMode == SHOW_TIME) timeMode = SHOW_DATE;
            else timeMode = SHOW_TIME;
        }
        
        WebServerManager::wasVirtualButtonPressed(3);
        WebServerManager::wasVirtualButtonPressed(4);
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
        DateTime utcNow = RTCManager::now();
        DateTime localNow = utcNow + TimeSpan((int32_t)timezoneOffsetMinutes * 60);
        
        if (timeMode == SHOW_TIME) {
            if (millis() - lastTimeUpdate > 500) {
                colonState = !colonState;
                lastTimeUpdate = millis();
            }
            
            int displayHour = localNow.hour();
            if (use12HourFormat) {
                displayHour = displayHour % 12;
                if (displayHour == 0) displayHour = 12;
            }
            
            DisplayTM1637::showTime(displayHour, localNow.minute(), colonState);
        } else {
            DisplayTM1637::showDate(localNow.month(), localNow.day());
        }

        // Display #2: Speed or Waiting Time
        if (isWaiting && currentState == STATE_HIRED) {
            int mins = waitingSeconds / 60;
            int secs = waitingSeconds % 60;
            // Format MM:SS
            DisplayTM1637::showTime(mins, secs, true); 
        } else {
            float avgSpeed = 0;
            for(int i=0; i<5; i++) avgSpeed += speedBuffer[i];
            avgSpeed /= 5.0;
            DisplayTM1637::showNumber2((int)avgSpeed);
        }
    }

    static void startTrip() {
        Logger::log(LOG_INFO, "Trip", "Started");
        currentState = STATE_HIRED;
        currentFare = initialFare; 
        totalDistance = 0.0;
        waitingSeconds = 0;
        waitingCharges = 0.0;
        stopStartTime = 0;
        isWaiting = false;
        displayToggleTimer = millis();
        showFareOnMAX = true;
        
        for (int i = 0; i < 5; i++) speedBuffer[i] = 0.0;
        speedBufferIndex = 0;
        lastDistanceUpdate = millis();
    }

    static void stopTrip() {
        Logger::log(LOG_INFO, "Trip", "Stopped. Final Fare: " + String(currentFare));
        currentState = STATE_PAYMENT;
        delay(5000); 
        currentState = STATE_IDLE;
        currentFare = 0.0;
        totalDistance = 0.0;
        waitingSeconds = 0;
        waitingCharges = 0.0;
        isWaiting = false;
        lastDistanceUpdate = 0;
        DisplayMAX7219::showNumber(0);
    }

    static void calculateFare() {
        if (!GPSManager::hasFix()) {
            lastDistanceUpdate = 0;
            return;
        }

        float rawSpeed = (float)GPSManager::gps.speed.kmph();
        unsigned long now = millis();
        
        speedBuffer[speedBufferIndex] = rawSpeed;
        speedBufferIndex = (speedBufferIndex + 1) % 5;
        float avgSpeed = 0.0;
        for (int i = 0; i < 5; i++) avgSpeed += speedBuffer[i];
        avgSpeed /= 5.0f;

        if (lastDistanceUpdate > 0) {
            unsigned long deltaT = now - lastDistanceUpdate;
            if (deltaT > 2000) deltaT = 2000;

            if (avgSpeed < 3.0f) {
                if (stopStartTime == 0) stopStartTime = now;
                
                if (now - stopStartTime > 3000) {
                    if (!isWaiting) {
                        isWaiting = true;
                        Logger::log(LOG_INFO, "Trip", "Waiting Time Started");
                    }
                    
                    float deltaWaitMinutes = (float)deltaT / 60000.0f;
                    waitingCharges += (deltaWaitMinutes * waitingRatePerMin);
                    
                    static unsigned long subSeconds = 0;
                    subSeconds += deltaT;
                    if (subSeconds >= 1000) {
                        waitingSeconds += (subSeconds / 1000);
                        subSeconds %= 1000;
                    }
                }
            } else {
                stopStartTime = 0;
                isWaiting = false;
                
                double deltaDist = (double)avgSpeed * ((double)deltaT / 3600000.0);
                totalDistance += deltaDist;
            }
            
            lastDistanceUpdate = now;
        } else {
            lastDistanceUpdate = now;
        }

        double baseFare = (double)initialFare;
        double distanceFare = (totalDistance > 1.0) ? (totalDistance - 1.0) * (double)additionalFare : 0;
        currentFare = baseFare + distanceFare + (double)waitingCharges;

        liveWaitingSeconds = waitingSeconds;
        liveWaitingCharges = waitingCharges;
        liveIsWaiting = isWaiting;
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
unsigned long TaxiMeter::displayToggleTimer = 0;
bool TaxiMeter::showFareOnMAX = true;
unsigned long TaxiMeter::lastTimeUpdate = 0;
bool TaxiMeter::colonState = false;

float TaxiMeter::speedBuffer[5];
int TaxiMeter::speedBufferIndex = 0;
unsigned long TaxiMeter::lastDistanceUpdate = 0;

uint32_t TaxiMeter::waitingSeconds = 0;
float TaxiMeter::waitingCharges = 0.0;
unsigned long TaxiMeter::stopStartTime = 0;
bool TaxiMeter::isWaiting = false;

#endif // TAXI_METER_H
