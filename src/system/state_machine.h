// ============================================================
// AlcoLock v1.0 — System State Machine
// ============================================================
#pragma once

#include "config.h"
#include "../sensors/mq3_sensor.h"
#include "buzzer.h"
#include "led.h"

/// Forward declarations (UI callbacks)
extern void ui_showBootScreen();
extern void ui_showLoginScreen();
extern void ui_showMainScreen();
extern void ui_showBreathTestScreen();
extern void ui_showPositiveScreen(float alcoholMgL);
extern void ui_showNegativeScreen();
extern void ui_showDrivingScreen();
extern void ui_showPulloverScreen();
extern void ui_updatePulloverTimer(int secondsLeft);
extern void ui_updateTestProgress(float progress);
extern void ui_showSensorCleaning(float progress);

/// Forward declarations (engine control)
extern void engineLock();
extern void engineUnlock();

/// Forward declarations (Blynk)
extern void blynkSendEvent(const char* event, float alcoholMgL);
extern void blynkUpdateState(bool engineLocked);
extern void blynkSendDriverName(const char* name);

class StateMachine {
public:
    StateMachine(MQ3Sensor& sensor, Buzzer& buzzer, StatusLED& led);

    void begin();
    void update();   // Call at ~20 Hz

    // ── External triggers from UI ───────────────────────────
    void onLoginSuccess(uint8_t driverIndex);
    void onStartTest();
    void onLogout();
    void onDrivingReady();  // Called when negative screen timer fires

    SystemState getState() const { return _state; }
    const char* getDriverName() const;
    int getPulloverSecondsLeft() const;

private:
    void _transitionTo(SystemState newState);

    MQ3Sensor& _sensor;
    Buzzer&    _buzzer;
    StatusLED& _led;

    SystemState _state;
    uint8_t     _driverIndex;

    // Pullover timer
    uint32_t _pulloverStartMs;
    bool     _retestPending;
};
