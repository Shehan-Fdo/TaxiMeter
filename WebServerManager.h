#ifndef WEBSERVER_MANAGER_H
#define WEBSERVER_MANAGER_H

#include <WiFi.h>
#include <WebServer.h>
#include "Config.h"
#include "Logger.h"
#include "GPSManager.h"
#include "RTCManager.h"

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
        server.on("/data", handleData);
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
        html += "h2{color:#0f9b0f;border-bottom:1px solid #333;padding-bottom:5px}";
        html += "input,select{width:100%;padding:10px;margin:10px 0;box-sizing:border-box;border-radius:5px;border:none;background:#16213e;color:#eee}";
        html += ".btn{width:100%;padding:15px;margin:5px 0;border:none;border-radius:8px;font-size:16px;cursor:pointer;text-decoration:none;display:block;text-align:center}";
        html += ".btn-primary{background:#007bff;color:white}";
        html += ".btn-action{background:#16213e;color:#00d9ff;border:1px solid #00d9ff}";
        html += ".btn-row{display:flex;gap:5px}";
        html += ".btn-row .btn{flex:1}";
        html += ".status-card{background:#16213e;padding:15px;border-radius:10px;margin-bottom:20px;border-left:4px solid #0f9b0f}";
        html += "p{margin:5px 0;font-size:14px;color:#bbb} span{color:#eee;font-weight:bold;float:right}";
        html += "</style></head><body>";
        
        // Live Status Section
        html += "<h2>System Status</h2>";
        html += "<div class='status-card'>";
        html += "<p>Local Time: <span id='time'>-</span></p>";
        html += "<p>Date: <span id='date'>-</span></p>";
        html += "<p>Satellites: <span id='sats'>-</span></p>";
        html += "<p>Latitude: <span id='lat'>-</span></p>";
        html += "<p>Longitude: <span id='lon'>-</span></p>";
        html += "<p>Speed: <span id='speed'>-</span></p>";
        html += "</div>";

        // Configuration Section
        html += "<h2>Taxi Configuration</h2>";
        html += "<form action='/update' method='POST'>";
        html += "1st KM Fare: <input type='number' name='init' step='0.1' min='0' value='" + String(initialFare) + "'>";
        html += "Next KM Rate: <input type='number' name='add' step='0.1' min='0' value='" + String(additionalFare) + "'>";
        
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
        
        // Virtual Controls Section
        html += "<h2>Virtual Controls</h2>";
        html += "<div class='btn-row'><a onclick='sendBtn(1)' class='btn btn-action'>1: Start/Stop</a><a onclick='sendBtn(2)' class='btn btn-action'>2: Pause</a></div>";
        html += "<div class='btn-row'><a onclick='sendBtn(3)' class='btn btn-action'>3: Time/Date</a><a onclick='sendBtn(4)' class='btn btn-action'>4: Unused</a></div>";
        html += "<a onclick='sendBtn(5)' class='btn btn-action'>5: Unused</a>";
        
        // AJAX Script
        html += "<script>";
        html += "function updateData(){";
        html += " fetch('/data').then(r=>r.json()).then(d=>{";
        html += "  document.getElementById('time').innerText = d.time;";
        html += "  document.getElementById('date').innerText = d.date;";
        html += "  document.getElementById('sats').innerText = d.sats;";
        html += "  document.getElementById('lat').innerText = d.lat;";
        html += "  document.getElementById('lon').innerText = d.lon;";
        html += "  document.getElementById('speed').innerText = d.speed + ' km/h';";
        html += " }).catch(e=>console.error(e));";
        html += "}";
        html += "function sendBtn(b){ fetch('/btn?b='+b); }";
        html += "setInterval(updateData, 1000); updateData();";
        html += "</script>";
        
        html += "</body></html>";
        
        server.send(200, "text/html", html);
    }

    static void handleData() {
        DateTime localNow = RTCManager::now() + TimeSpan((int32_t)timezoneOffsetMinutes * 60);
        char timeStr[20], dateStr[20];
        sprintf(timeStr, "%02d:%02d:%02d", localNow.hour(), localNow.minute(), localNow.second());
        sprintf(dateStr, "%04d-%02d-%02d", localNow.year(), localNow.month(), localNow.day());

        String json = "{";
        json += "\"time\":\"" + String(timeStr) + "\",";
        json += "\"date\":\"" + String(dateStr) + "\",";
        json += "\"sats\":" + String(GPSManager::gps.satellites.value()) + ",";
        
        if (GPSManager::hasFix()) {
            json += "\"lat\":" + String(GPSManager::gps.location.lat(), 6) + ",";
            json += "\"lon\":" + String(GPSManager::gps.location.lng(), 6) + ",";
            json += "\"speed\":" + String(GPSManager::gps.speed.kmph(), 1);
        } else {
            json += "\"lat\":\"No Fix\",\"lon\":\"No Fix\",\"speed\":0";
        }
        json += "}";
        
        server.send(200, "application/json", json);
    }

    static void handleUpdate() {
        if (server.hasArg("init")) initialFare = server.arg("init").toFloat();
        if (server.hasArg("add")) additionalFare = server.arg("add").toFloat();
        if (server.hasArg("tz")) timezoneOffsetMinutes = server.arg("tz").toInt();
        
        server.sendHeader("Location", "/");
        server.send(303, "text/plain", "OK");
    }
    
    static void handleButton() {
        if (server.hasArg("b")) {
            int btnNum = server.arg("b").toInt();
            if (btnNum >= 1 && btnNum <= 5) {
                virtualButton[btnNum - 1] = true;
                Logger::log(LOG_INFO, "WebUI", "Virtual Button " + String(btnNum));
            }
        }
        server.send(200, "text/plain", "OK");
    }
};

// Define static member
WebServer WebServerManager::server(80);

#endif // WEBSERVER_MANAGER_H
