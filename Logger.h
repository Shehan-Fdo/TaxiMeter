#ifndef LOGGER_H
#define LOGGER_H

#include <Arduino.h>

#define MAX_LOG_LINES 50

class LogRedirector : public Print {
public:
    size_t write(uint8_t c) override {
        // Echo to actual hardware Serial
        hardwareSerial.write(c);

        if (c == '\n') {
            flushBuffer();
        } else if (c != '\r') {
            if (currentLine.length() < 120) {
                currentLine += (char)c;
            }
        }
        return 1;
    }

    void flushBuffer() {
        if (currentLine.length() > 0) {
            pushToLogs(currentLine);
            currentLine = "";
        }
    }

    void pushToLogs(String line) {
        logBuffer[logIndex] = line;
        logIndex = (logIndex + 1) % MAX_LOG_LINES;
        if (logCount < MAX_LOG_LINES) logCount++;
    }

    String getFullLog() {
        String out = "";
        int start = (logCount == MAX_LOG_LINES) ? logIndex : 0;
        for (int i = 0; i < logCount; i++) {
            int idx = (start + i) % MAX_LOG_LINES;
            out += logBuffer[idx] + "\n";
        }
        return out;
    }

    Stream& hardwareSerial;
    static String logBuffer[MAX_LOG_LINES];
    static int logIndex;
    static int logCount;
    String currentLine = "";

    LogRedirector(Stream& s) : hardwareSerial(s) {}
};

// Global instance 
extern LogRedirector AppLog;

// --- THE TRICK ---
// This redefines 'Serial' to 'AppLog' for the entire project
#ifndef PROJECT_LOGGER_CPP
#define Serial AppLog
#endif

// Legacy Logger utility
enum LogLevel { LOG_INFO, LOG_WARN, LOG_ERROR };
class Logger {
public:
    static void log(LogLevel level, const char* module, const char* message) {
        switch (level) {
            case LOG_INFO: AppLog.print("[INFO] "); break;
            case LOG_WARN: AppLog.print("[WARN] "); break;
            case LOG_ERROR: AppLog.print("[ERROR] "); break;
        }
        AppLog.print("["); AppLog.print(module); AppLog.print("] ");
        AppLog.println(message);
    }
    static void log(LogLevel level, const char* module, String message) {
        log(level, module, message.c_str());
    }
    static String getFullLog() { return AppLog.getFullLog(); }
};

#endif // LOGGER_H
