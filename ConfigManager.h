#ifndef CONFIG_MANAGER_H
#define CONFIG_MANAGER_H

#include <Preferences.h>
#include "Logger.h"

// Global configuration variables (stored in cents for precision)
int32_t initialFareCents = 10000;      // 100.00 currency units
int32_t additionalFareCents = 10000;   // 100.00 per km
int32_t waitingRateCents = 500;        // 5.00 per minute (waiting charge)
int timezoneOffsetMinutes = 330;       // UTC+5:30 (Sri Lanka)
bool is24HourFormat = true;             // Time format: true=24h, false=12h

class ConfigManager {
public:
    static Preferences prefs;

    static void setup() {
        prefs.begin("taximeter", false); // namespace, read-write mode
        
        // Load saved values, or use defaults if not found
        initialFareCents = prefs.getInt("initFare", 10000);
        additionalFareCents = prefs.getInt("addFare", 10000);
        waitingRateCents = prefs.getInt("waitRate", 500);
        timezoneOffsetMinutes = prefs.getInt("timezone", 330);
        is24HourFormat = prefs.getBool("24hour", true);
        
        Logger::log(LOG_INFO, "Config", "Loaded from NVS");
        Logger::log(LOG_INFO, "Config", ("Initial: " + String(initialFareCents / 100.0, 2)).c_str());
        Logger::log(LOG_INFO, "Config", ("Per KM: " + String(additionalFareCents / 100.0, 2)).c_str());
        Logger::log(LOG_INFO, "Config", ("Waiting: " + String(waitingRateCents / 100.0, 2) + "/min").c_str());
        Logger::log(LOG_INFO, "Config", ("TZ Offset: " + String(timezoneOffsetMinutes) + " min").c_str());
        Logger::log(LOG_INFO, "Config", (String("Time Format: ") + (is24HourFormat ? "24h" : "12h")).c_str());
    }

    static void save() {
        prefs.putInt("initFare", initialFareCents);
        prefs.putInt("addFare", additionalFareCents);
        prefs.putInt("waitRate", waitingRateCents);
        prefs.putInt("timezone", timezoneOffsetMinutes);
        prefs.putBool("24hour", is24HourFormat);
        
        Logger::log(LOG_INFO, "Config", "Saved to NVS");
    }
    
    // Helper to get fare in display format (e.g., 10050 -> "100.50")
    static String formatFare(int32_t cents) {
        int32_t whole = cents / 100;
        int32_t frac = cents % 100;
        if (frac < 0) frac = -frac;
        char buf[16];
        sprintf(buf, "%ld.%02ld", (long)whole, (long)frac);
        return String(buf);
    }
    
    // Helper to parse fare from string (e.g., "100.50" -> 10050)
    static int32_t parseFare(const String& str) {
        float f = str.toFloat();
        return (int32_t)(f * 100.0 + 0.5);
    }
};

// Define static member
Preferences ConfigManager::prefs;

#endif // CONFIG_MANAGER_H
