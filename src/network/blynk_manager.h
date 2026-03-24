// ============================================================
// AlcoLock v1.0 — Blynk Cloud Integration (Safe)
// ============================================================
#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

class BlynkManager {
public:
    void begin() {
        _enabled = true;
        _initDone = false;
        Serial.println("[Blynk] Will initialize after WiFi connects.");
    }

    void update() {
        if (!_enabled) return;
        if (WiFi.status() != WL_CONNECTED) {
            _initDone = false;
            _connected = false;
            return;
        }

        // Lazy init — only configure Blynk once WiFi is actually connected
        if (!_initDone) {
            Serial.println("[Blynk] WiFi connected — initializing Blynk...");
            Blynk.config(BLYNK_AUTH_TOKEN);
            Blynk.connect(5000);  // 5 second timeout
            _initDone = true;
            Serial.println("[Blynk] Config done, attempting connection...");
        }

        Blynk.run();
        bool now = Blynk.connected();
        if (now && !_connected) Serial.println("[Blynk] Connected!");
        if (!now && _connected) Serial.println("[Blynk] Disconnected.");
        _connected = now;
    }

    bool isConnected() const { return _connected; }

    void sendAlcoholLevel(float mgL) {
        if (_connected) Blynk.virtualWrite(VPIN_ALCOHOL_MGL, mgL);
    }
    void sendEngineState(bool locked) {
        if (_connected) Blynk.virtualWrite(VPIN_ENGINE_STATE, locked ? 0 : 1);
    }
    void sendEvent(const char* event, float alcoholMgL) {
        if (_connected) {
            char buf[128];
            snprintf(buf, sizeof(buf), "%s | %.3f mg/L", event, alcoholMgL);
            Blynk.virtualWrite(VPIN_EVENT_LOG, buf);
            Blynk.logEvent("alcohol_alert", buf);
        }
    }
    void sendDriverName(const char* name) {
        if (_connected) Blynk.virtualWrite(VPIN_DRIVER_NAME, name);
    }
    void sendRawADC(int adc) {
        if (_connected) Blynk.virtualWrite(VPIN_RAW_ADC, adc);
    }

private:
    bool _enabled = false;
    bool _initDone = false;
    bool _connected = false;
};
