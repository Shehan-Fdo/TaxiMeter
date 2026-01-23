#ifndef WEBSERVER_MANAGER_H
#define WEBSERVER_MANAGER_H

#include <WiFi.h>
#include <WebServer.h>
#include "Config.h"
#include "Logger.h"

// Define global fare variables here
float initialFare = 100.0;
float additionalFare = 100.0;

// Timezone offset in minutes from UTC. Default: LK (Sri Lanka) = UTC+5:30 = 330 minutes
int timezoneOffsetMinutes = 330;

// Virtual Button Flags (set by web, consumed by TaxiMeter)
volatile bool virtualButton[5] = {false, false, false, false, false};

class WebServerManager {
public:
    static void setup() {
        if (!WiFi.softAP(AP_SSID, AP_PASS)) {
            Logger::log(LOG_ERROR, "WiFi", "SoftAP Failed to start!");
            return;
        }
        
        Logger::log(LOG_INFO, "WiFi", "SoftAP Started. IP: " + WiFi.softAPIP().toString());
        
        server.on("/", handleRoot);
        server.on("/update", handleUpdate);
        server.on("/btn", handleButton);
        server.onNotFound([]() {
            server.send(404, "text/plain", "404: Not Found");
        });
        
        server.begin();
    }

    static void handleClient() {
        server.handleClient();
    }
    
    // Check if a virtual button was pressed and clear the flag
    static bool wasVirtualButtonPressed(int index) {
        if (index < 0 || index > 4) return false;
        if (virtualButton[index]) {
            virtualButton[index] = false;
            return true;
        }
        return false;
    }

private:
    static WebServer server;

    static void handleRoot() {
        String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width, initial-scale=1'>";
        html += "<style>";
        html += "body{font-family:sans-serif;padding:20px;max-width:400px;margin:auto;background:#1a1a2e;color:#eee}";
        html += "h2{color:#0f9b0f}";
        html += "input,select{width:100%;padding:10px;margin:10px 0;box-sizing:border-box;border-radius:5px;border:none;background:#16213e;color:#eee}";
        html += ".btn{width:100%;padding:15px;margin:5px 0;border:none;border-radius:8px;font-size:16px;cursor:pointer}";
        html += ".btn-primary{background:#007bff;color:white}";
        html += ".btn-action{background:#16213e;color:#00d9ff;border:1px solid #00d9ff}";
        html += ".btn-row{display:flex;gap:5px}";
        html += ".btn-row .btn{flex:1}";
        html += "</style></head><body>";
        
        html += "<h2>Taxi Configuration</h2>";
        html += "<form action='/update' method='POST'>";
        html += "1st KM Fare: <input type='number' name='init' step='0.1' min='0' value='" + String(initialFare) + "'>";
        html += "Next KM Rate: <input type='number' name='add' step='0.1' min='0' value='" + String(additionalFare) + "'>";
        
        // Timezone Dropdown
        html += "Timezone: <select name='tz'>";
        html += "<option value='330'" + String(timezoneOffsetMinutes == 330 ? " selected" : "") + ">LK (UTC+5:30)</option>";
        html += "<option value='0'" + String(timezoneOffsetMinutes == 0 ? " selected" : "") + ">UTC</option>";
        html += "<option value='60'" + String(timezoneOffsetMinutes == 60 ? " selected" : "") + ">UK (UTC+1)</option>";
        html += "<option value='-300'" + String(timezoneOffsetMinutes == -300 ? " selected" : "") + ">EST (UTC-5)</option>";
        html += "<option value='-480'" + String(timezoneOffsetMinutes == -480 ? " selected" : "") + ">PST (UTC-8)</option>";
        html += "<option value='540'" + String(timezoneOffsetMinutes == 540 ? " selected" : "") + ">JST (UTC+9)</option>";
        html += "<option value='345'" + String(timezoneOffsetMinutes == 345 ? " selected" : "") + ">NPT (UTC+5:45)</option>";
        html += "<option value='480'" + String(timezoneOffsetMinutes == 480 ? " selected" : "") + ">SGT (UTC+8)</option>";
        html += "</select>";
        
        html += "<button class='btn btn-primary' type='submit'>Save Settings</button>";
        html += "</form>";
        
        html += "<h2>Virtual Controls</h2>";
        html += "<div class='btn-row'><a href='/btn?b=1' class='btn btn-action'>1: Start/Stop</a><a href='/btn?b=2' class='btn btn-action'>2: Pause</a></div>";
        html += "<div class='btn-row'><a href='/btn?b=3' class='btn btn-action'>3: Time/Date</a><a href='/btn?b=4' class='btn btn-action'>4: Unused</a></div>";
        html += "<a href='/btn?b=5' class='btn btn-action'>5: Unused</a>";
        
        html += "</body></html>";
        
        server.send(200, "text/html", html);
    }

    static void handleUpdate() {
        if (server.hasArg("init")) {
            float val = server.arg("init").toFloat();
            if (val >= 0) {
                initialFare = val;
                Logger::log(LOG_INFO, "Config", "Updated Initial Fare: " + String(val));
            } else {
                Logger::log(LOG_WARN, "Config", "Rejected negative Initial Fare");
            }
        }
        if (server.hasArg("add")) {
             float val = server.arg("add").toFloat();
             if (val >= 0) {
                additionalFare = val;
                Logger::log(LOG_INFO, "Config", "Updated Added Fare: " + String(val));
             } else {
                Logger::log(LOG_WARN, "Config", "Rejected negative Added Fare");
             }
        }
        if (server.hasArg("tz")) {
            int val = server.arg("tz").toInt();
            timezoneOffsetMinutes = val;
            Logger::log(LOG_INFO, "Config", "Updated Timezone Offset: " + String(val) + " mins");
        }
        
        String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width, initial-scale=1'><meta http-equiv='refresh' content='1;url=/'></head><body style='background:#1a1a2e;color:#eee;font-family:sans-serif;text-align:center;padding-top:50px'><h2>Saved!</h2></body></html>";
        server.send(200, "text/html", html);
    }
    
    static void handleButton() {
        if (server.hasArg("b")) {
            int btnNum = server.arg("b").toInt();
            if (btnNum >= 1 && btnNum <= 5) {
                virtualButton[btnNum - 1] = true;
                Logger::log(LOG_INFO, "WebUI", "Virtual Button " + String(btnNum) + " Pressed");
            }
        }
        
        String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width, initial-scale=1'><meta http-equiv='refresh' content='0.5;url=/'></head><body style='background:#1a1a2e;color:#eee;font-family:sans-serif;text-align:center;padding-top:50px'><h2>Button Pressed!</h2></body></html>";
        server.send(200, "text/html", html);
    }
};

// Define static member
WebServer WebServerManager::server(80);

#endif // WEBSERVER_MANAGER_H
