#ifndef LOGGER_H
#define LOGGER_H

#include <Arduino.h>

enum LogLevel {
    LOG_INFO,
    LOG_WARN,
    LOG_ERROR
};

class Logger {
public:
    static void log(LogLevel level, const char* module, const char* message) {
        switch (level) {
            case LOG_INFO: Serial.print("[INFO] "); break;
            case LOG_WARN: Serial.print("[WARN] "); break;
            case LOG_ERROR: Serial.print("[ERROR] "); break;
        }
        Serial.print("["); Serial.print(module); Serial.print("] ");
        Serial.println(message);
    }

    static void log(LogLevel level, const char* module, String message) {
        log(level, module, message.c_str());
    }
};

#endif // LOGGER_H
