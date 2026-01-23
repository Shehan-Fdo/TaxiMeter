#ifndef WEBSERVER_MANAGER_H
#define WEBSERVER_MANAGER_H

#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include "Config.h"
#include "Logger.h"
#include "GPSManager.h"
#include "RTCManager.h"

// Define global variables
float initialFare = 100.0;
float additionalFare = 100.0;
float waitingRatePerMin = 5.0; 
int timezoneOffsetMinutes = 330;
bool use12HourFormat = false;

// Shared variables for live waiting status
float liveWaitingCharges = 0.0;
uint32_t liveWaitingSeconds = 0;
bool liveIsWaiting = false;

// Virtual Button Flags
volatile bool virtualButton[5] = {false, false, false, false, false};

class WebServerManager {
public:
    static void setup() {
        loadSettings();

        if (!WiFi.softAP(AP_SSID, AP_PASS)) {
            Logger::log(LOG_ERROR, "WiFi", "SoftAP Failed to start!");
            return;
        }
        
        Logger::log(LOG_INFO, "WiFi", "SoftAP Started. IP: " + WiFi.softAPIP().toString());
        
        server.on("/", handleRoot);
        server.on("/data", handleData);
        server.on("/update", handleUpdate);
        server.on("/btn", handleButton);
        server.on("/log", handleLog);
        server.on("/logdata", handleLogData);
        server.onNotFound([]() {
            server.send(404, "text/plain", "404: Not Found");
        });
        
        server.begin();
    }

    static void handleClient() {
        server.handleClient();
    }
    
    static bool wasVirtualButtonPressed(int index) {
        if (index < 0 || index > 4) return false;
        if (virtualButton[index]) {
            virtualButton[index] = false;
            return true;
        }
        return false;
    }

    static void loadSettings() {
        preferences.begin("taxi", true);
        initialFare = preferences.getFloat("init", 100.0);
        additionalFare = preferences.getFloat("add", 100.0);
        waitingRatePerMin = preferences.getFloat("wait", 5.0);
        timezoneOffsetMinutes = preferences.getInt("tz", 330);
        use12HourFormat = preferences.getBool("12h", false);
        preferences.end();
    }

    static void saveSettings() {
        preferences.begin("taxi", false);
        preferences.putFloat("init", initialFare);
        preferences.putFloat("add", additionalFare);
        preferences.putFloat("wait", waitingRatePerMin);
        preferences.putInt("tz", timezoneOffsetMinutes);
        preferences.putBool("12h", use12HourFormat);
        preferences.end();
    }

private:
    static WebServer server;
    static Preferences preferences;

    static void handleRoot() {
        String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width, initial-scale=1'>";
        html += "<style>";
        html += "body{font-family:sans-serif;margin:auto;max-width:400px;padding:10px}";
        html += "section{border:1px solid #ccc;padding:10px;margin-bottom:10px}";
        html += ".btn{display:block;width:100%;padding:10px;margin:5px 0;text-align:center;border:1px solid #333;text-decoration:none;color:#000;box-sizing:border-box;cursor:pointer}";
        html += ".row{display:flex;gap:5px} .row .btn{flex:1}";
        html += "input,select{width:100%;margin:5px 0;box-sizing:border-box}";
        html += "span{float:right;font-weight:bold}";
        html += "</style></head><body>";
        
        html += "<h3>Status</h3><section>";
        html += "<p>Time: <span id='time'>-</span></p>";
        html += "<p>Date: <span id='date'>-</span></p>";
        html += "<p>Sats: <span id='sats'>-</span></p>";
        html += "<p>Speed: <span id='speed'>-</span></p>";
        html += "<p>Wait Time: <span id='wtime'>-</span></p>";
        html += "<p>Wait Fare: <span id='wfare'>-</span></p>";
        html += "</section>";

        html += "<h3>Config</h3><section>";
        html += "<form action='/update' method='POST'>";
        html += "1st KM: <input type='number' name='init' step='0.1' min='0' value='" + String(initialFare) + "'>";
        html += "Next KM: <input type='number' name='add' step='0.1' min='0' value='" + String(additionalFare) + "'>";
        html += "Wait/Min: <input type='number' name='wait' step='0.1' min='0' value='" + String(waitingRatePerMin) + "'>";
        html += "TZ: <select name='tz'>";
        html += "<option value='330'" + String(timezoneOffsetMinutes == 330 ? " selected" : "") + ">LK</option>";
        html += "<option value='0'" + String(timezoneOffsetMinutes == 0 ? " selected" : "") + ">UTC</option>";
        html += "</select>";
        html += "<label><input type='checkbox' name='h12'" + String(use12HourFormat ? " checked" : "") + " style='width:auto'> 12h Format</label>";
        html += "<button type='submit' class='btn'>SaveSettings</button>";
        html += "</form></section>";
        
        html += "<h3>Manual</h3>";
        html += "<div class='row'><button onclick='sendBtn(1)' class='btn'>B1</button><button onclick='sendBtn(2)' class='btn'>B2</button></div>";
        html += "<div class='row'><button onclick='sendBtn(3)' class='btn'>B3</button><button onclick='sendBtn(4)' class='btn'>B4</button></div>";
        html += "<button onclick='sendBtn(5)' class='btn'>B5</button>";
        
        html += "<a href='/log' class='btn' style='background:#eee'>View System Logs</a>";
        
        html += "<script>";
        html += "function updateData(){ fetch('/data').then(r=>r.json()).then(d=>{";
        html += "document.getElementById('time').innerText = d.time;";
        html += "document.getElementById('date').innerText = d.date;";
        html += "document.getElementById('sats').innerText = d.sats;";
        html += "document.getElementById('speed').innerText = d.speed + ' km/h';";
        html += "document.getElementById('wtime').innerText = d.wtime;";
        html += "document.getElementById('wfare').innerText = 'LKR ' + d.wfare;";
        html += "if(d.isWaiting) document.body.style.background = '#fff0f0'; else document.body.style.background = '#fff';";
        html += "});}";
        html += "function sendBtn(b){ fetch('/btn?b='+b); }";
        html += "setInterval(updateData, 1000); updateData();";
        html += "</script></body></html>";
        
        server.send(200, "text/html", html);
    }

    static void handleData() {
        DateTime localNow = RTCManager::now() + TimeSpan((int32_t)timezoneOffsetMinutes * 60);
        int h = localNow.hour();
        String ampm = "";
        if (use12HourFormat) { ampm = (h >= 12) ? " PM" : " AM"; h = h % 12; if (h == 0) h = 12; }
        char timeStr[25], dateStr[20];
        sprintf(timeStr, "%02d:%02d:%02d%s", h, localNow.minute(), localNow.second(), ampm.c_str());
        sprintf(dateStr, "%04d-%02d-%02d", localNow.year(), localNow.month(), localNow.day());
        String json = "{\"time\":\"" + String(timeStr) + "\",\"date\":\"" + String(dateStr) + "\",\"sats\":" + String(GPSManager::gps.satellites.value());
        if (GPSManager::hasFix()) {
            json += ",\"lat\":" + String(GPSManager::gps.location.lat(), 6) + ",\"lon\":" + String(GPSManager::gps.location.lng(), 6) + ",\"speed\":" + String(GPSManager::gps.speed.kmph(), 1);
        } else { json += ",\"lat\":\"-\",\"lon\":\"-\",\"speed\":0"; }
        json += ",\"isWaiting\":" + String(liveIsWaiting ? "true" : "false");
        
        uint32_t mins = liveWaitingSeconds / 60;
        uint32_t secs = liveWaitingSeconds % 60;
        char wTimeStr[10];
        sprintf(wTimeStr, "%02d:%02d", mins, secs);
        json += ",\"wtime\":\"" + String(wTimeStr) + "\",\"wfare\":" + String(liveWaitingCharges, 2);
        
        json += "}";
        server.send(200, "application/json", json);
    }

    static void handleUpdate() {
        if (server.hasArg("init")) initialFare = server.arg("init").toFloat();
        if (server.hasArg("add")) additionalFare = server.arg("add").toFloat();
        if (server.hasArg("wait")) waitingRatePerMin = server.arg("wait").toFloat();
        if (server.hasArg("tz")) timezoneOffsetMinutes = server.arg("tz").toInt();
        use12HourFormat = server.hasArg("h12");
        saveSettings();
        server.sendHeader("Location", "/");
        server.send(303, "text/plain", "OK");
    }
    
    static void handleButton() {
        if (server.hasArg("b")) {
            int b = server.arg("b").toInt();
            if (b >= 1 && b <= 5) virtualButton[b - 1] = true;
        }
        server.send(200, "text/plain", "OK");
    }

    static void handleLog() {
        String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width, initial-scale=1'>";
        html += "<style>body{font-family:monospace;background:#000;color:#0f0;padding:10px;white-space:pre-wrap;font-size:12px;margin:0}";
        html += "header{background:#222;padding:5px;position:sticky;top:0;border-bottom:1px solid #444;display:flex;justify-content:space-between;align-items:center}";
        html += "a{color:#fff;text-decoration:none;border:1px solid #fff;padding:2px 8px;font-size:10px}</style></head><body>";
        html += "<header><span>LIVE LOGS</span><a href='/'>BACK</a></header>";
        html += "<div id='logcont' style='padding:10px'>Loading logs...</div>";
        html += "<script>";
        html += "function updateLog(){ fetch('/logdata').then(r=>r.text()).then(t=>{";
        html += "const c = document.getElementById('logcont');";
        html += "const shouldScroll = (window.innerHeight + window.scrollY) >= document.body.offsetHeight - 50;";
        html += "c.innerText = t;";
        html += "if(shouldScroll) window.scrollTo(0, document.body.scrollHeight);";
        html += "});}";
        html += "setInterval(updateLog, 1000); updateLog();";
        html += "</script></body></html>";
        server.send(200, "text/html", html);
    }

    static void handleLogData() {
        server.send(200, "text/plain", Logger::getFullLog());
    }
};

WebServer WebServerManager::server(80);
Preferences WebServerManager::preferences;

#endif
