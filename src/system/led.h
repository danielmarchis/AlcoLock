// ============================================================
// AlcoLock v1.0 — WS2812B NeoPixel Status LED Driver
// ============================================================
//
// Uses the ESP32-S3 built-in NeoPixel on GPIO 48.
// Driven via neopixelWrite() from the Arduino-ESP32 core.
//
// ============================================================
#pragma once

#include <Arduino.h>
#include "config.h"

class StatusLED {
public:
    void begin() {
        pinMode(PIN_NEOPIXEL, OUTPUT);
        off();
    }

    void off() {
        _setColor(0, 0, 0);
        _flashing = false;
    }

    void setRed()    { _flashing = false; _setColor(255, 0, 0); }
    void setGreen()  { _flashing = false; _setColor(0, 255, 0); }
    void setBlue()   { _flashing = false; _setColor(0, 0, 255); }
    void setWhite()  { _flashing = false; _setColor(180, 180, 180); }
    void setYellow() { _flashing = false; _setColor(255, 180, 0); }

    /// Start flashing red at given interval
    void flashRed(uint32_t intervalMs = 300) {
        _flashing = true;
        _flashInterval = intervalMs;
        _flashR = 255; _flashG = 0; _flashB = 0;
    }

    /// Start flashing blue (sampling indicator)
    void flashBlue(uint32_t intervalMs = 200) {
        _flashing = true;
        _flashInterval = intervalMs;
        _flashR = 0; _flashG = 0; _flashB = 255;
    }

    /// Call from loop/task — drives non-blocking flash patterns
    void update() {
        if (!_flashing) return;
        uint32_t now = millis();
        if (now - _lastToggle >= _flashInterval) {
            _lastToggle = now;
            _flashState = !_flashState;
            if (_flashState) {
                _setColor(_flashR, _flashG, _flashB);
            } else {
                _setColor(0, 0, 0);
            }
        }
    }

private:
    void _setColor(uint8_t r, uint8_t g, uint8_t b) {
        neopixelWrite(PIN_NEOPIXEL, r, g, b);
    }

    bool     _flashing = false;
    uint32_t _flashInterval = 300;
    uint32_t _lastToggle = 0;
    bool     _flashState = false;
    uint8_t  _flashR = 0, _flashG = 0, _flashB = 0;
};
