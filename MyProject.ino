#include "TaxiMeter.h"
#include "WebServerManager.h"
#include "Logger.h"

// Define static members for Logger/LogRedirector
String LogRedirector::logBuffer[MAX_LOG_LINES];
int LogRedirector::logIndex = 0;
int LogRedirector::logCount = 0;
LogRedirector AppLog(Serial);

void setup() {
    Serial.begin(115200);
    
    RTCManager::setup();
    GPSManager::setup();
    DisplayMAX7219::setup();
    DisplayTM1637::setup();
    ButtonHandler::setup();
    TaxiMeter::setup();
    WebServerManager::setup();
    
    Serial.println("Taxi Meter Initialized");
}

void loop() {
    GPSManager::update();
    TaxiMeter::update();
    WebServerManager::handleClient();
    
    static unsigned long lastDebug = 0;
    if (millis() - lastDebug > 2000) {
        GPSManager::printDebug();
        lastDebug = millis();
    }
    
    delay(50);
}
