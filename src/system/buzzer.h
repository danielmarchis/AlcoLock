// ============================================================
// AlcoLock v1.0 — Buzzer Driver
// ============================================================
#pragma once

#include <Arduino.h>
#include "config.h"

class Buzzer {
public:
    void begin() {
        pinMode(PIN_BUZZER, OUTPUT);
        digitalWrite(PIN_BUZZER, LOW);
    }

    /// Single short beep (non-blocking pattern start)
    void beepShort() { _pattern = PATTERN_SHORT; _step = 0; _lastMs = millis(); _active = true; }

    /// Rapid warning beeps
    void beepWarning() { _pattern = PATTERN_WARNING; _step = 0; _lastMs = millis(); _active = true; }

    /// Continuous alarm
    void alarmOn() { digitalWrite(PIN_BUZZER, HIGH); _active = false; }

    /// Stop all sound
    void off() { digitalWrite(PIN_BUZZER, LOW); _active = false; }

    /// Call from loop/task — drives non-blocking patterns
    void update() {
        if (!_active) return;
        uint32_t now = millis();

        switch (_pattern) {
        case PATTERN_SHORT:
            // 100ms on, then off
            if (_step == 0) { digitalWrite(PIN_BUZZER, HIGH); _step = 1; _lastMs = now; }
            else if (now - _lastMs >= 100) { off(); }
            break;

        case PATTERN_WARNING:
            // 150ms on / 100ms off, repeat 5×
            if (_step >= 10) { off(); break; }
            if (_step % 2 == 0) {
                digitalWrite(PIN_BUZZER, HIGH);
                if (now - _lastMs >= 150) { _step++; _lastMs = now; }
            } else {
                digitalWrite(PIN_BUZZER, LOW);
                if (now - _lastMs >= 100) { _step++; _lastMs = now; }
            }
            break;
        }
    }

private:
    enum Pattern { PATTERN_SHORT, PATTERN_WARNING };
    Pattern  _pattern = PATTERN_SHORT;
    uint8_t  _step = 0;
    uint32_t _lastMs = 0;
    bool     _active = false;
};
