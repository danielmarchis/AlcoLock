// ============================================================
// AlcoLock v1.0 — MQ3 Alcohol Sensor Processing
// ============================================================
//
// ALGORITHM OVERVIEW
// ──────────────────
// The MQ3 sensor outputs a voltage proportional to alcohol
// concentration.  However, MQ3 has no way to know when the
// user is actually blowing — it just reads ambient air.
//
// Our detection pipeline:
//
// 1. BASELINE CALIBRATION (boot)
//    Read 50 samples in clean air → compute Ro (sensor
//    resistance in clean air).  All subsequent readings are
//    relative to this baseline.
//
// 2. MOVING AVERAGE FILTER
//    A ring-buffer of the last 20 ADC samples smooths out
//    high-frequency noise from the heater and ADC jitter.
//
// 3. BREATH EVENT DETECTION
//    We detect a "blow" by looking for:
//      a) A rapid positive slope (delta > BREATH_SPIKE_DELTA
//         within BREATH_SLOPE_WINDOW_MS).
//      b) The elevated reading persists for at least
//         BREATH_MIN_DURATION_MS (rules out transient spikes).
//      c) The peak reading is at least 2× the noise floor
//         above baseline.
//
// 4. PEAK-HOLD & ALCOHOL ESTIMATION
//    During a confirmed breath event, we track the peak ADC
//    value.  After the blow ends (slope returns to baseline),
//    we compute Rs from the peak voltage, then use the MQ3
//    sensitivity curve:
//
//        Rs / Ro  →  mg/L  (from datasheet log-log curve)
//
//    We approximate the curve with a power-law fit:
//
//        mg_per_L = 0.4091 * pow(Rs_Ro_ratio, -1.497)
//
//    This is derived from the MQ3 datasheet curve for
//    alcohol vapor at 20°C / 65% RH.
//
// 5. SENSOR CLEANING CYCLE
//    After each breath test, the sensor enters a 20-second
//    cooldown.  During this time the heater burns off residual
//    alcohol, and readings are ignored.
//
// ============================================================
#pragma once

#include <Arduino.h>
#include "config.h"

// ── Breath detection state ──────────────────────────────────
enum class BreathState : uint8_t {
    IDLE,           // Waiting for blow
    SLOPE_UP,       // Slope detected, tracking  (avoid 'RISING' — Arduino macro conflict)
    SUSTAINED,      // Blow confirmed (duration met)
    PEAK_HOLD,      // Capturing peak value
    DONE,           // Blow ended, result ready
    CLEANING,       // Post-test sensor cooldown
};

class MQ3Sensor {
public:
    MQ3Sensor();

    /// Call once in setup() — blocks for ~5 s during calibration
    void begin();

    /// Call from sensor FreeRTOS task at ~50 Hz
    void update();

    // ── Getters ─────────────────────────────────────────────
    uint16_t    getRawADC() const          { return _rawADC; }
    uint16_t    getFilteredADC() const     { return _filteredADC; }
    float       getAlcoholMgL() const      { return _alcoholMgL; }
    float       getRsRoRatio() const       { return _rsRoRatio; }
    uint16_t    getBaseline() const        { return _baseline; }
    BreathState getBreathState() const     { return _breathState; }
    bool        isBreathDetected() const   { return _breathState == BreathState::DONE; }
    bool        isCleaning() const         { return _breathState == BreathState::CLEANING; }
    bool        isAlcoholPositive() const  { return _alcoholMgL >= ALCOHOL_THRESHOLD_MGL; }

    /// Progress 0.0–1.0 during breath test & cleaning
    float       getTestProgress() const;
    float       getCleanProgress() const;

    /// Reset after reading result to allow next test
    void        resetBreathDetection();

    /// Start a prompted breath test (enables detection window)
    void        startBreathTest();

    /// Ambient monitoring mode (lower sensitivity, no prompt)
    void        enableCabinMonitoring(bool en) { _cabinMonitor = en; }
    bool        cabinAlcoholAlert() const      { return _cabinAlert; }
    void        clearCabinAlert()              { _cabinAlert = false; }

private:
    // ── ADC & filtering ─────────────────────────────────────
    uint16_t _rawADC;
    uint16_t _filteredADC;
    uint16_t _baseline;
    float    _Ro;                   // Sensor resistance in clean air

    uint16_t _ringBuf[BREATH_SAMPLE_COUNT];
    uint8_t  _ringIdx;
    uint32_t _ringSum;

    void     _readADC();
    uint16_t _computeMovingAvg();

    // ── Breath detection ────────────────────────────────────
    BreathState _breathState;
    bool        _testActive;         // Prompted test in progress
    uint32_t    _testStartMs;
    uint32_t    _spikeStartMs;
    uint16_t    _prevFilteredADC;
    uint16_t    _peakADC;

    void _detectBreathEvent();

    // ── Alcohol estimation ──────────────────────────────────
    float _alcoholMgL;
    float _rsRoRatio;

    float _adcToRs(uint16_t adc);
    float _rsRoToMgL(float ratio);

    // ── Sensor cleaning ─────────────────────────────────────
    uint32_t _cleanStartMs;

    // ── Cabin monitoring ────────────────────────────────────
    bool     _cabinMonitor;
    bool     _cabinAlert;
    uint16_t _cabinSpikeThreshold;
};
