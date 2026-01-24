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
    static void log(LogLevel level, const String& tag, const String& msg) {
        String levelStr;
        switch(level) {
            case LOG_INFO: levelStr = "[INFO]"; break;
            case LOG_WARN: levelStr = "[WARN]"; break;
            case LOG_ERROR: levelStr = "[ERROR]"; break;
            default: levelStr = "[DEBUG]"; break;
        }
        
        Serial.print(levelStr);
        Serial.print(" [");
        Serial.print(tag);
        Serial.print("] : ");
        Serial.println(msg);
    }
};

#endif // LOGGER_H
