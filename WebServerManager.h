#ifndef WEBSERVER_MANAGER_H
#define WEBSERVER_MANAGER_H

#include <WiFi.h>
#include <WebServer.h>
#include "Config.h"
#include "ConfigManager.h"
#include "Logger.h"
#include "GPSManager.h"
#include "RTCManager.h"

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
        server.on("/config", handleConfig);
        server.on("/update", HTTP_POST, handleUpdate);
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
        // Minimal, responsive embedded HTML
        String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Taxi Meter</title>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body { font-family: Arial, sans-serif; padding: 15px; max-width: 500px; margin: auto; background: #f5f5f5; }
        h3 { margin: 20px 0 10px; font-size: 16px; color: #333; border-bottom: 2px solid #333; padding-bottom: 5px; }
        .card { background: white; padding: 12px; margin-bottom: 15px; border-radius: 4px; box-shadow: 0 1px 3px rgba(0,0,0,0.1); }
        .row { display: flex; justify-content: space-between; padding: 8px 0; border-bottom: 1px solid #eee; }
        .row:last-child { border-bottom: none; }
        .label { color: #666; font-size: 14px; }
        .value { font-weight: bold; font-size: 14px; }
        input, select { width: 100%; padding: 10px; margin: 6px 0; border: 1px solid #ddd; border-radius: 4px; font-size: 14px; }
        label { display: block; margin-top: 10px; color: #666; font-size: 13px; }
        .btn { width: 100%; padding: 12px; margin: 5px 0; border: none; border-radius: 4px; font-size: 14px; cursor: pointer; font-weight: bold; }
        .btn-primary { background: #007bff; color: white; }
        .btn-primary:active { background: #0056b3; }
        .btn-action { background: #f8f9fa; border: 1px solid #ddd; color: #333; }
        .btn-action:active { background: #e9ecef; }
        .btn-row { display: flex; gap: 8px; }
        .btn-row .btn { flex: 1; }
    </style>
</head>
<body>
    <h3>System Status</h3>
    <div class="card">
        <div class="row"><span class="label">Time</span><span class="value" id="time">--:--:--</span></div>
        <div class="row"><span class="label">Date</span><span class="value" id="date">----/--/--</span></div>
        <div class="row"><span class="label">Satellites</span><span class="value" id="sats">-</span></div>
        <div class="row"><span class="label">Latitude</span><span class="value" id="lat">-</span></div>
        <div class="row"><span class="label">Longitude</span><span class="value" id="lon">-</span></div>
        <div class="row"><span class="label">Speed</span><span class="value" id="speed">- km/h</span></div>
    </div>

    <h3>Configuration</h3>
    <div class="card">
        <form action="/update" method="POST">
            <label>1st KM Fare</label>
            <input type="number" name="init" id="init" step="0.01" min="0">
            <label>Per KM Rate</label>
            <input type="number" name="add" id="add" step="0.01" min="0">
            <label>Waiting Rate (per min)</label>
            <input type="number" name="wait" id="wait" step="0.01" min="0">
            <label>Timezone</label>
            <select name="tz" id="tz">
                <option value="330">Sri Lanka (UTC+5:30)</option>
                <option value="0">UTC</option>
                <option value="60">UK (UTC+1)</option>
                <option value="-300">EST (UTC-5)</option>
                <option value="-480">PST (UTC-8)</option>
                <option value="540">JST (UTC+9)</option>
                <option value="345">NPT (UTC+5:45)</option>
                <option value="480">SGT (UTC+8)</option>
            </select>
            <label>Time Format</label>
            <select name="timeformat" id="timeformat">
                <option value="1">24 Hour</option>
                <option value="0">12 Hour</option>
            </select>
            <button class="btn btn-primary" type="submit">Save Settings</button>
        </form>
    </div>

    <h3>Virtual Controls</h3>
    <div class="card">
        <div class="btn-row">
            <button onclick="sendBtn(1)" class="btn btn-action">Start/Stop</button>
            <button onclick="sendBtn(2)" class="btn btn-action">Pause</button>
        </div>
        <div class="btn-row">
            <button onclick="sendBtn(3)" class="btn btn-action">Time/Date</button>
            <button onclick="sendBtn(4)" class="btn btn-action">Unused</button>
        </div>
        <button onclick="sendBtn(5)" class="btn btn-action">Unused</button>
    </div>

    <script>
        function updateData() {
            fetch('/data').then(r => r.json()).then(d => {
                document.getElementById('time').innerText = d.time;
                document.getElementById('date').innerText = d.date;
                document.getElementById('sats').innerText = d.sats;
                document.getElementById('lat').innerText = d.lat;
                document.getElementById('lon').innerText = d.lon;
                document.getElementById('speed').innerText = d.speed + ' km/h';
            }).catch(e => console.error(e));
        }
        function sendBtn(b) { fetch('/btn?b=' + b); }
        fetch('/config').then(r => r.json()).then(c => {
            document.getElementById('init').value = c.init;
            document.getElementById('add').value = c.add;
            document.getElementById('wait').value = c.wait;
            document.getElementById('tz').value = c.tz;
            document.getElementById('timeformat').value = c.timeformat;
        }).catch(e => console.error(e));
        setInterval(updateData, 1000);
        updateData();
    </script>
</body>
</html>
)rawliteral";
        
        server.send(200, "text/html", html);
    }

    static void handleData() {
        DateTime localNow = RTCManager::now() + TimeSpan((int32_t)timezoneOffsetMinutes * 60);
        
        // Pre-allocate a buffer large enough for the JSON (approx 150-200 bytes)
        char jsonBuffer[256]; 
        
        char timeStr[10];
        snprintf(timeStr, sizeof(timeStr), "%02d:%02d:%02d", localNow.hour(), localNow.minute(), localNow.second());
        
        char dateStr[12];
        snprintf(dateStr, sizeof(dateStr), "%04d-%02d-%02d", localNow.year(), localNow.month(), localNow.day());

        if (GPSManager::hasFix()) {
             // Use %.6f for lat/lon, %.1f for speed
             snprintf(jsonBuffer, sizeof(jsonBuffer), 
                "{\"time\":\"%s\",\"date\":\"%s\",\"sats\":%d,\"lat\":%.6f,\"lon\":%.6f,\"speed\":%.1f}",
                timeStr, dateStr, (int)GPSManager::gps.satellites.value(),
                GPSManager::gps.location.lat(), GPSManager::gps.location.lng(), GPSManager::gps.speed.kmph()
             );
        } else {
             snprintf(jsonBuffer, sizeof(jsonBuffer), 
                "{\"time\":\"%s\",\"date\":\"%s\",\"sats\":%d,\"lat\":\"No Fix\",\"lon\":\"No Fix\",\"speed\":0}",
                timeStr, dateStr, (int)GPSManager::gps.satellites.value()
             );
        }
        
        server.send(200, "application/json", jsonBuffer);
    }
    
    static void handleConfig() {
        // Return current configuration values using buffer to avoid fragmentation
        char jsonBuffer[256];
        
        // Format fares manually or helpers (ConfigManager returns String, we can assume valid floats)
        // Ideally ConfigManager::formatFare shouldn't return String either, but for now we convert inline
        // to avoid heavy + + + operations. Note: %.2f works if we passed floats, 
        // but here we have cents. 
        
        double initF = initialFareCents / 100.0;
        double addF = additionalFareCents / 100.0;
        double waitF = waitingRateCents / 100.0;
        
        snprintf(jsonBuffer, sizeof(jsonBuffer), 
            "{\"init\":%.2f,\"add\":%.2f,\"wait\":%.2f,\"tz\":%d,\"timeformat\":%d}",
            initF, addF, waitF, timezoneOffsetMinutes, is24HourFormat ? 1 : 0
        );
        
        server.send(200, "application/json", jsonBuffer);
    }

    static void handleUpdate() {
        if (server.hasArg("init")) {
            initialFareCents = ConfigManager::parseFare(server.arg("init"));
        }
        if (server.hasArg("add")) {
            additionalFareCents = ConfigManager::parseFare(server.arg("add"));
        }
        if (server.hasArg("wait")) {
            waitingRateCents = ConfigManager::parseFare(server.arg("wait"));
        }
        if (server.hasArg("tz")) {
            timezoneOffsetMinutes = server.arg("tz").toInt();
        }
        if (server.hasArg("timeformat")) {
            is24HourFormat = (server.arg("timeformat").toInt() == 1);
        }
        
        // Save to NVS
        ConfigManager::save();
        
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
