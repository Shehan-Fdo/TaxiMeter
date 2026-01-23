#ifndef WEBSERVER_MANAGER_H
#define WEBSERVER_MANAGER_H

#include <WiFi.h>
#include <WebServer.h>
#include "Config.h"
#include "Logger.h"

// Define global fare variables here
float initialFare = 100.0;
float additionalFare = 100.0;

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
        server.onNotFound([]() {
            server.send(404, "text/plain", "404: Not Found");
        });
        
        server.begin();
    }

    static void handleClient() {
        server.handleClient();
    }

private:
    static WebServer server;

    static void handleRoot() {
        String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width, initial-scale=1'>";
        html += "<style>body{font-family:sans-serif;padding:20px;max-width:400px;margin:auto} input{width:100%;padding:10px;margin:10px 0;box-sizing:border-box} button{width:100%;padding:10px;background:#007bff;color:white;border:none;border-radius:5px}</style>";
        html += "</head><body><h2>Taxi Configuration</h2>";
        html += "<form action='/update' method='POST'>";
        html += "1st KM Fare: <input type='number' name='init' step='0.1' min='0' value='" + String(initialFare) + "'>";
        html += "Next KM Rate: <input type='number' name='add' step='0.1' min='0' value='" + String(additionalFare) + "'>";
        html += "<button type='submit'>Save Settings</button>";
        html += "</form></body></html>";
        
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
        
        String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width, initial-scale=1'><meta http-equiv='refresh' content='2;url=/'></head><body><h2>Saved!</h2>Redirecting...</body></html>";
        server.send(200, "text/html", html);
    }
};

// Define static member
WebServer WebServerManager::server(80);

#endif // WEBSERVER_MANAGER_H
