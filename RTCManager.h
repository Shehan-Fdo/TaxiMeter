#ifndef RTC_MANAGER_H
#define RTC_MANAGER_H

#include <Wire.h>
#include <RTClib.h>
#include "Config.h"

class RTCManager {
public:
    static RTC_DS1307 rtc;

    static void setup() {
        Wire.begin(RTC_SDA_PIN, RTC_SCL_PIN);
        if (!rtc.begin()) {
            Serial.println("Couldn't find RTC");
        }
        if (!rtc.isrunning()) {
            Serial.println("RTC is NOT running!");
            rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
        }
    }

    static void update() {
        // Periodic tasks if needed
    }

    static DateTime now() {
        return rtc.now();
    }
    
    static void adjust(DateTime dt) {
        rtc.adjust(dt);
    }
};

// Define static member
RTC_DS1307 RTCManager::rtc;

#endif // RTC_MANAGER_H
