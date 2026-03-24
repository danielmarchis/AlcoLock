// ============================================================
// AlcoLock v1.0 — State Machine Implementation
// ============================================================
#include "state_machine.h"

StateMachine::StateMachine(MQ3Sensor& sensor, Buzzer& buzzer, StatusLED& led)
    : _sensor(sensor), _buzzer(buzzer), _led(led),
      _state(SystemState::BOOT), _driverIndex(0),
      _pulloverStartMs(0), _retestPending(false)
{}

void StateMachine::begin()
{
    _transitionTo(SystemState::BOOT);
}

// ────────────────────────────────────────────────────────────
// Main state update — call at ~20 Hz from safety task
// ────────────────────────────────────────────────────────────
void StateMachine::update()
{
    switch (_state) {

    // ── BOOT: wait for splash timeout ───────────────────────
    case SystemState::BOOT:
        // Transition handled by timer in UI / main
        break;

    // ── LOGIN: waiting for user authentication ──────────────
    case SystemState::LOGIN:
        break;

    // ── MAIN LOCKED: engine locked, waiting for test ────────
    case SystemState::MAIN_LOCKED:
        break;

    // ── BREATH TEST: sensor is sampling ─────────────────────
    case SystemState::BREATH_TEST: {
        float progress = _sensor.getTestProgress();
        ui_updateTestProgress(progress);

        if (_sensor.isBreathDetected()) {
            // Result is ready
            if (_sensor.isAlcoholPositive()) {
                _transitionTo(SystemState::RESULT_POSITIVE);
            } else {
                _transitionTo(SystemState::RESULT_NEGATIVE);
            }
        }
        break;
    }

    // ── POSITIVE: alcohol detected ──────────────────────────
    case SystemState::RESULT_POSITIVE:
        // After displaying result, move to pullover
        // (transition happens immediately — UI shows result
        //  with animation, then pullover timer kicks in)
        _transitionTo(SystemState::PULLOVER_WARNING);
        break;

    // ── NEGATIVE: all clear ─────────────────────────────────
    case SystemState::RESULT_NEGATIVE:
        // UI shows unlock animation, then transitions
        // Handled by UI animation complete callback
        break;

    // ── DRIVING: engine unlocked, cabin monitoring ──────────
    case SystemState::DRIVING:
        if (_sensor.cabinAlcoholAlert()) {
            _sensor.clearCabinAlert();
            Serial.println("[SM] Cabin alcohol alert during driving!");
            blynkSendEvent("CABIN_ALCOHOL_ALERT", 0.0f);
            _transitionTo(SystemState::PULLOVER_WARNING);
        }
        break;

    // ── PULLOVER WARNING: countdown active ──────────────────
    case SystemState::PULLOVER_WARNING: {
        int secsLeft = getPulloverSecondsLeft();
        ui_updatePulloverTimer(secsLeft);

        if (secsLeft <= 0) {
            // Timer expired → lock engine & request retest
            engineLock();
            _buzzer.beepWarning();
            _sensor.resetBreathDetection();  // Start cleaning

            _retestPending = true;
            _transitionTo(SystemState::SENSOR_CLEANING);
        }
        break;
    }

    // ── SENSOR CLEANING: waiting for sensor to clear ────────
    case SystemState::SENSOR_CLEANING: {
        float cleanProg = _sensor.getCleanProgress();
        ui_showSensorCleaning(cleanProg);

        if (!_sensor.isCleaning()) {
            // Cleaning done
            if (_retestPending) {
                _retestPending = false;
                _transitionTo(SystemState::MAIN_LOCKED);
            } else {
                _transitionTo(SystemState::MAIN_LOCKED);
            }
        }
        break;
    }

    } // end switch
}

// ────────────────────────────────────────────────────────────
// State transitions — orchestrate hardware + UI
// ────────────────────────────────────────────────────────────
void StateMachine::_transitionTo(SystemState newState)
{
    SystemState oldState = _state;
    _state = newState;

    Serial.printf("[SM] Transition: %d → %d\n", (int)oldState, (int)newState);

    switch (newState) {

    case SystemState::BOOT:
        _led.setWhite();
        ui_showBootScreen();
        break;

    case SystemState::LOGIN:
        _led.setBlue();
        _buzzer.off();
        engineLock();
        ui_showLoginScreen();
        break;

    case SystemState::MAIN_LOCKED:
        _led.setRed();
        _buzzer.off();
        engineLock();
        blynkUpdateState(true);
        ui_showMainScreen();
        break;

    case SystemState::BREATH_TEST:
        _led.flashBlue();
        _buzzer.beepShort();
        _sensor.startBreathTest();
        ui_showBreathTestScreen();
        break;

    case SystemState::RESULT_POSITIVE:
        _led.flashRed();
        _buzzer.beepWarning();
        engineLock();
        blynkSendEvent("ALCOHOL_DETECTED", _sensor.getAlcoholMgL());
        blynkUpdateState(true);
        ui_showPositiveScreen(_sensor.getAlcoholMgL());
        break;

    case SystemState::RESULT_NEGATIVE:
        _led.setGreen();
        _buzzer.beepShort();
        engineUnlock();  // Queued → network task sends 3x
        blynkUpdateState(false);
        blynkSendEvent("TEST_NEGATIVE", 0.0f);
        _sensor.resetBreathDetection();
        ui_showNegativeScreen();
        break;

    case SystemState::DRIVING:
        _led.setGreen();
        _buzzer.off();
        engineUnlock();  // Redundant unlock for safety
        _sensor.enableCabinMonitoring(true);
        ui_showDrivingScreen();
        break;

    case SystemState::PULLOVER_WARNING:
        _led.flashRed(500);
        _buzzer.beepWarning();
        _pulloverStartMs = millis();
        _sensor.enableCabinMonitoring(false);
        blynkSendEvent("PULLOVER_WARNING", 0.0f);
        ui_showPulloverScreen();
        break;

    case SystemState::SENSOR_CLEANING:
        _led.setBlue();
        _buzzer.off();
        break;
    }
}

// ────────────────────────────────────────────────────────────
// External triggers
// ────────────────────────────────────────────────────────────
void StateMachine::onLoginSuccess(uint8_t driverIndex)
{
    _driverIndex = driverIndex;
    blynkSendDriverName(DRIVER_DB[driverIndex].name);
    _transitionTo(SystemState::MAIN_LOCKED);
}

void StateMachine::onStartTest()
{
    if (_state == SystemState::MAIN_LOCKED) {
        _transitionTo(SystemState::BREATH_TEST);
    }
}

void StateMachine::onLogout()
{
    engineLock();
    _sensor.enableCabinMonitoring(false);
    _transitionTo(SystemState::LOGIN);
}

void StateMachine::onDrivingReady()
{
    if (_state == SystemState::RESULT_NEGATIVE) {
        _transitionTo(SystemState::DRIVING);
    }
}

const char* StateMachine::getDriverName() const
{
    if (_driverIndex < DRIVER_COUNT)
        return DRIVER_DB[_driverIndex].name;
    return "Unknown";
}

int StateMachine::getPulloverSecondsLeft() const
{
    if (_state != SystemState::PULLOVER_WARNING) return 0;
    int elapsed = (int)((millis() - _pulloverStartMs) / 1000);
    int left = PULLOVER_TIME_SEC - elapsed;
    return (left < 0) ? 0 : left;
}
