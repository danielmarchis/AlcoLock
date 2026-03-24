// ============================================================
// AlcoLock v1.0 — WiFi Manager
// ============================================================
#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include "config.h"

class WiFiManager {
public:
    void begin() {
        // WiFi.mode(WIFI_STA) already set in main.cpp for ESP-NOW
        WiFi.begin(WIFI_SSID, WIFI_PASS);
        Serial.printf("[WiFi] Connecting to %s\n", WIFI_SSID);
        _connected = false;
    }

    /// Non-blocking update — call from network task
    void update() {
        bool nowConnected = (WiFi.status() == WL_CONNECTED);
        if (nowConnected && !_connected) {
            Serial.printf("\n[WiFi] Connected! IP: %s\n",
                          WiFi.localIP().toString().c_str());
        }
        if (!nowConnected && _connected) {
            Serial.println("[WiFi] Disconnected. Reconnecting...");
            WiFi.reconnect();
        }
        _connected = nowConnected;
    }

    bool isConnected() const { return _connected; }

    /// Get RSSI for UI signal indicator
    int getRSSI() const { return WiFi.RSSI(); }

private:
    bool _connected = false;
};
