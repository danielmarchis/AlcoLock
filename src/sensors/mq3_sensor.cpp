// ============================================================
// AlcoLock v1.0 — MQ3 Sensor Processing Implementation
// ============================================================
#include "mq3_sensor.h"

// ────────────────────────────────────────────────────────────
// Constructor
// ────────────────────────────────────────────────────────────
MQ3Sensor::MQ3Sensor()
    : _rawADC(0), _filteredADC(0), _baseline(0), _Ro(1.0f),
      _ringIdx(0), _ringSum(0),
      _breathState(BreathState::IDLE), _testActive(false),
      _testStartMs(0), _spikeStartMs(0), _prevFilteredADC(0),
      _peakADC(0), _alcoholMgL(0.0f), _rsRoRatio(0.0f),
      _cleanStartMs(0),
      _cabinMonitor(false), _cabinAlert(false), _cabinSpikeThreshold(0)
{
    memset(_ringBuf, 0, sizeof(_ringBuf));
}

// ────────────────────────────────────────────────────────────
// Initialization — called once in setup()
// Performs baseline calibration in clean air (~5 seconds)
// ────────────────────────────────────────────────────────────
void MQ3Sensor::begin()
{
    pinMode(PIN_MQ3_ANALOG, INPUT);
    analogSetAttenuation(ADC_11db);   // Full 0–3.3 V range
    analogReadResolution(12);          // 12-bit ADC → 0–4095

    // ── Baseline calibration ────────────────────────────────
    // Read CALIBRATION_SAMPLES in clean air.
    // The sensor should have been powered for ≥2 min (preheat).
    uint32_t sum = 0;
    for (int i = 0; i < CALIBRATION_SAMPLES; i++) {
        sum += analogRead(PIN_MQ3_ANALOG);
        delay(CALIBRATION_DELAY_MS);
    }
    _baseline = (uint16_t)(sum / CALIBRATION_SAMPLES);

    // Compute Ro (clean-air resistance)
    // Voltage divider: Vout = Vcc * RL / (Rs + RL)
    // Rs = RL * (Vcc/Vout - 1)
    float Rs_clean = _adcToRs(_baseline);
    _Ro = Rs_clean / MQ3_CLEAN_AIR_RATIO;
    if (_Ro < 0.01f) _Ro = 0.01f;  // Safety clamp

    // Pre-fill ring buffer with baseline
    for (int i = 0; i < BREATH_SAMPLE_COUNT; i++) {
        _ringBuf[i] = _baseline;
    }
    _ringSum = (uint32_t)_baseline * BREATH_SAMPLE_COUNT;
    _filteredADC = _baseline;
    _prevFilteredADC = _baseline;

    // Cabin monitoring alert threshold = baseline + 2× spike delta
    _cabinSpikeThreshold = _baseline + (BREATH_SPIKE_DELTA * 2);

    Serial.printf("[MQ3] Calibration complete. Baseline=%u  Ro=%.2f kΩ\n",
                  _baseline, _Ro);
}

// ────────────────────────────────────────────────────────────
// Main update — call at ~50 Hz from FreeRTOS task
// ────────────────────────────────────────────────────────────
void MQ3Sensor::update()
{
    _readADC();
    _filteredADC = _computeMovingAvg();

    // ── Sensor cleaning cooldown ────────────────────────────
    if (_breathState == BreathState::CLEANING) {
        if (millis() - _cleanStartMs >= SENSOR_CLEAN_TIME_MS) {
            _breathState = BreathState::IDLE;
            Serial.println("[MQ3] Sensor cleaning complete.");
        }
        _prevFilteredADC = _filteredADC;
        return;  // Skip detection during cleaning
    }

    // ── Prompted breath test detection ──────────────────────
    if (_testActive && _breathState != BreathState::DONE) {
        _detectBreathEvent();

        // Test timeout — if no breath detected within window
        uint32_t elapsed = millis() - _testStartMs;
        if (elapsed > (TEST_DURATION_SEC * 1000 + 3000) &&
            _breathState != BreathState::SUSTAINED &&
            _breathState != BreathState::PEAK_HOLD &&
            _breathState != BreathState::DONE) {
            // No valid breath detected — treat as 0 mg/L
            _alcoholMgL = 0.0f;
            _breathState = BreathState::DONE;
            Serial.println("[MQ3] Test timeout — no breath detected.");
        }
    }

    // ── Cabin ambient monitoring ────────────────────────────
    if (_cabinMonitor && !_testActive &&
        _breathState == BreathState::IDLE) {
        if (_filteredADC > _cabinSpikeThreshold) {
            _cabinAlert = true;
            Serial.printf("[MQ3] CABIN ALERT! ADC=%u (threshold=%u)\n",
                          _filteredADC, _cabinSpikeThreshold);
        }
    }

    _prevFilteredADC = _filteredADC;
}

// ────────────────────────────────────────────────────────────
// ADC reading with oversampling (4× for noise reduction)
// ────────────────────────────────────────────────────────────
void MQ3Sensor::_readADC()
{
    uint32_t sum = 0;
    for (int i = 0; i < 4; i++) {
        sum += analogRead(PIN_MQ3_ANALOG);
    }
    _rawADC = (uint16_t)(sum / 4);
}

// ────────────────────────────────────────────────────────────
// Moving average filter — ring buffer
// ────────────────────────────────────────────────────────────
uint16_t MQ3Sensor::_computeMovingAvg()
{
    _ringSum -= _ringBuf[_ringIdx];
    _ringBuf[_ringIdx] = _rawADC;
    _ringSum += _rawADC;
    _ringIdx = (_ringIdx + 1) % BREATH_SAMPLE_COUNT;
    return (uint16_t)(_ringSum / BREATH_SAMPLE_COUNT);
}

// ────────────────────────────────────────────────────────────
// Breath event detection state machine
//
// Flow:  IDLE → SLOPE_UP → SUSTAINED → PEAK_HOLD → DONE
//
// IDLE:      Watching for a rapid upward slope
// SLOPE_UP: Slope detected — waiting for duration confirmation
// SUSTAINED: Blow confirmed — now tracking the peak
// PEAK_HOLD: Slope levelling off / falling — capture peak
// DONE:      Result ready for the UI to consume
// ────────────────────────────────────────────────────────────
void MQ3Sensor::_detectBreathEvent()
{
    int16_t delta = (int16_t)_filteredADC - (int16_t)_prevFilteredADC;
    int16_t aboveBaseline = (int16_t)_filteredADC - (int16_t)_baseline;

    switch (_breathState) {

    case BreathState::IDLE:
        // Look for rapid positive slope above noise floor
        if (delta > (int16_t)(BREATH_SPIKE_DELTA / BREATH_SAMPLE_COUNT) &&
            aboveBaseline > (int16_t)(BREATH_SPIKE_DELTA / 2)) {
            _breathState = BreathState::SLOPE_UP;
            _spikeStartMs = millis();
            _peakADC = _filteredADC;
            Serial.printf("[MQ3] Rising edge detected. delta=%d\n", delta);
        }
        break;

    case BreathState::SLOPE_UP:
        // Track peak while rising
        if (_filteredADC > _peakADC) _peakADC = _filteredADC;

        // Check if sustained long enough
        if (millis() - _spikeStartMs >= BREATH_MIN_DURATION_MS) {
            if (aboveBaseline > (int16_t)BREATH_SPIKE_DELTA) {
                _breathState = BreathState::SUSTAINED;
                Serial.printf("[MQ3] Breath sustained. peak=%u\n", _peakADC);
            } else {
                // False alarm — transient spike
                _breathState = BreathState::IDLE;
                Serial.println("[MQ3] Spike too brief, resetting.");
            }
        }
        break;

    case BreathState::SUSTAINED:
        // Continue tracking peak
        if (_filteredADC > _peakADC) _peakADC = _filteredADC;

        // Detect when blow ends (slope turns negative or flattens)
        if (delta < -(int16_t)(BREATH_SPIKE_DELTA / BREATH_SAMPLE_COUNT) ||
            (millis() - _spikeStartMs > 4000)) {
            _breathState = BreathState::PEAK_HOLD;
        }
        break;

    case BreathState::PEAK_HOLD: {
        // Compute alcohol from peak reading
        float Rs = _adcToRs(_peakADC);
        _rsRoRatio = Rs / _Ro;
        _alcoholMgL = _rsRoToMgL(_rsRoRatio);

        // Clamp to reasonable range
        if (_alcoholMgL < 0.0f) _alcoholMgL = 0.0f;
        if (_alcoholMgL > 5.0f) _alcoholMgL = 5.0f;

        _breathState = BreathState::DONE;
        Serial.printf("[MQ3] RESULT: peak=%u  Rs/Ro=%.3f  mg/L=%.4f  %s\n",
                      _peakADC, _rsRoRatio, _alcoholMgL,
                      isAlcoholPositive() ? "POSITIVE" : "NEGATIVE");
        break;
    }

    default:
        break;
    }
}

// ────────────────────────────────────────────────────────────
// Convert ADC reading to sensor resistance (Rs) in kΩ
//
//   Vout = ADC * Vref / 4095
//   Rs = RL * (Vref / Vout - 1)
// ────────────────────────────────────────────────────────────
float MQ3Sensor::_adcToRs(uint16_t adc)
{
    if (adc == 0) adc = 1;  // Prevent division by zero
    float voltage = (float)adc * ADC_VREF / ADC_RESOLUTION;
    float Rs = MQ3_RL_KOHM * (ADC_VREF / voltage - 1.0f);
    return Rs;
}

// ────────────────────────────────────────────────────────────
// Convert Rs/Ro ratio to alcohol concentration (mg/L)
//
// Approximation of MQ3 sensitivity curve (log-log):
//
//   log(mg/L) = a * log(Rs/Ro) + b
//
// From datasheet curve fitting:
//   a = -1.497
//   b = log10(0.4091)
//
// So:  mg/L = 0.4091 * (Rs/Ro)^(-1.497)
//
// This is valid for Rs/Ro in range [0.1, 10] approximately.
//
// NOTE: When Rs/Ro is high (close to clean air ratio),
// alcohol concentration is very low → approaches 0.
// When Rs drops (more alcohol), Rs/Ro decreases.
// ────────────────────────────────────────────────────────────
float MQ3Sensor::_rsRoToMgL(float ratio)
{
    if (ratio <= 0.0f) return 5.0f;  // Saturated sensor
    if (ratio >= MQ3_CLEAN_AIR_RATIO) return 0.0f;  // Clean air

    // Power-law approximation from MQ3 datasheet
    float mgL = 0.4091f * powf(ratio, -1.497f);

    // Below the clean-air ratio but very close → negligible
    if (ratio > (MQ3_CLEAN_AIR_RATIO * 0.85f)) {
        // Scale down to avoid false positives near baseline
        float fade = (MQ3_CLEAN_AIR_RATIO - ratio) /
                     (MQ3_CLEAN_AIR_RATIO * 0.15f);
        mgL *= fade;
    }

    return mgL;
}

// ────────────────────────────────────────────────────────────
// Progress indicators
// ────────────────────────────────────────────────────────────
float MQ3Sensor::getTestProgress() const
{
    if (!_testActive) return 0.0f;
    uint32_t elapsed = millis() - _testStartMs;
    float progress = (float)elapsed / (float)(TEST_DURATION_SEC * 1000);
    return (progress > 1.0f) ? 1.0f : progress;
}

float MQ3Sensor::getCleanProgress() const
{
    if (_breathState != BreathState::CLEANING) return 1.0f;
    uint32_t elapsed = millis() - _cleanStartMs;
    float progress = (float)elapsed / (float)SENSOR_CLEAN_TIME_MS;
    return (progress > 1.0f) ? 1.0f : progress;
}

// ────────────────────────────────────────────────────────────
// Start a prompted breath test
// ────────────────────────────────────────────────────────────
void MQ3Sensor::startBreathTest()
{
    _testActive = true;
    _testStartMs = millis();
    _breathState = BreathState::IDLE;
    _peakADC = 0;
    _alcoholMgL = 0.0f;
    _rsRoRatio = 0.0f;
    Serial.println("[MQ3] Breath test started.");
}

// ────────────────────────────────────────────────────────────
// Reset after result is consumed → enter cleaning cycle
// ────────────────────────────────────────────────────────────
void MQ3Sensor::resetBreathDetection()
{
    _testActive = false;
    _breathState = BreathState::CLEANING;
    _cleanStartMs = millis();
    _peakADC = 0;
    _alcoholMgL = 0.0f;
    Serial.println("[MQ3] Entering sensor cleaning cycle...");
}
