#include "TaxiMeter.h"
#include "WebServerManager.h"
#include "Logger.h"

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
    RTCManager::update();
    TaxiMeter::update();
    WebServerManager::handleClient();
    
    static unsigned long lastDebug = 0;
    if (millis() - lastDebug > 2000) {
        GPSManager::printDebug();
        lastDebug = millis();
    }
    
    delay(50);
}
