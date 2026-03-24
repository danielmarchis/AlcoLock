// ============================================================
// AlcoLock v1.0 — Global Configuration
// ============================================================
// SETUP: Copy this file, fill in your credentials, and rename
// to config.h. Never commit real credentials to GitHub.
// ============================================================
#pragma once

#include <Arduino.h>

// ── Hardware Pin Assignments ────────────────────────────────
#define PIN_MQ3_ANALOG      4       // MQ3 sensor analog output
#define PIN_BUZZER           5       // Active buzzer
#define PIN_NEOPIXEL        48       // WS2812B NeoPixel (built-in on DevKit)

// ── Display Pins (ST7789 + XPT2046 shared SPI) ─────────────
#define PIN_TFT_MOSI        11
#define PIN_TFT_MISO         8
#define PIN_TFT_SCLK        12
#define PIN_TFT_CS           10
#define PIN_TFT_DC           13
#define PIN_TFT_RST          14
#define PIN_TFT_BL           46

#define PIN_TOUCH_CS         16
#define PIN_TOUCH_IRQ        17

// ── Display Dimensions ──────────────────────────────────────
#define SCREEN_WIDTH        240
#define SCREEN_HEIGHT       320

// ── WiFi / Blynk Credentials ───────────────────────────────
// ⚠️  CHANGE THESE to your own values!
#define WIFI_SSID            "YOUR_WIFI_SSID"
#define WIFI_PASS            "YOUR_WIFI_PASS"
#define BLYNK_TEMPLATE_ID    "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME  "AlcoLock"
#define BLYNK_AUTH_TOKEN     "YOUR_AUTH_TOKEN"

// ── Blynk Virtual Pins ─────────────────────────────────────
#define VPIN_ALCOHOL_MGL     V0
#define VPIN_ENGINE_STATE    V1
#define VPIN_EVENT_LOG       V2
#define VPIN_DRIVER_NAME     V3
#define VPIN_RAW_ADC         V4

// ── Alcohol Detection Thresholds ────────────────────────────
#define ALCOHOL_THRESHOLD_MGL   0.01f
#define BREATH_SPIKE_DELTA      60
#define BREATH_SLOPE_WINDOW_MS  300
#define BREATH_MIN_DURATION_MS  800
#define BREATH_SAMPLE_COUNT     20
#define SENSOR_CLEAN_TIME_MS    10000

// ── Calibration ─────────────────────────────────────────────
#define CALIBRATION_SAMPLES     50
#define CALIBRATION_DELAY_MS    100
#define MQ3_RL_KOHM            10.0f
#define MQ3_CLEAN_AIR_RATIO     3.6f
#define ADC_VREF               3.3f
#define ADC_RESOLUTION         4095.0f

// ── Safety Timers ───────────────────────────────────────────
#define PULLOVER_TIME_SEC       120
#define TEST_DURATION_SEC        5
#define BOOT_SPLASH_MS         2500
#define SCREEN_TRANSITION_MS    400

// ── ESP-NOW Wireless Engine Communication ───────────────────
// ⚠️  Flash the receiver first, copy its MAC here, then reflash main board.
#define RECEIVER_MAC  {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}

#define CMD_ENGINE_LOCK     0x00
#define CMD_ENGINE_UNLOCK   0x01
#define CMD_HEARTBEAT       0x02

// ── Driver Database ─────────────────────────────────────────
struct DriverEntry {
    const char* name;
    const char* pin;
};

const DriverEntry DRIVER_DB[] = {
    {"Driver 1",  "1234"},
    {"Driver 2",  "5678"},
};
const uint8_t DRIVER_COUNT = sizeof(DRIVER_DB) / sizeof(DRIVER_DB[0]);

// ── FreeRTOS Task Priorities ────────────────────────────────
#define TASK_PRIO_UI            2
#define TASK_PRIO_SENSOR        3
#define TASK_PRIO_NETWORK       1
#define TASK_PRIO_SAFETY        4

// ── System States ───────────────────────────────────────────
enum class SystemState : uint8_t {
    BOOT,
    LOGIN,
    MAIN_LOCKED,
    BREATH_TEST,
    RESULT_POSITIVE,
    RESULT_NEGATIVE,
    DRIVING,
    PULLOVER_WARNING,
    SENSOR_CLEANING,
};
