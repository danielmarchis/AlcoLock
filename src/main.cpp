// ============================================================
// AlcoLock v1.0 — Full System (Manual Touch)
// ============================================================
// Display: LovyanGFX (NO touch in LGFX — proven working)
// Touch:   XPT2046 read via raw SPI (separate from LGFX)
// ============================================================

#include <Arduino.h>
#include <SPI.h>
#include <lvgl.h>
#define LGFX_USE_V1
#include <LovyanGFX.hpp>

#include "config.h"
#include "ui/styles.h"
#include "ui/screens/screens.h"
#include "sensors/mq3_sensor.h"
#include "system/buzzer.h"
#include "system/led.h"
#include "system/state_machine.h"
#include "engine_control/engine_comm.h"
#include "network/wifi_manager.h"
#include "network/blynk_manager.h"

#include "sensors/mq3_sensor.cpp"
#include "system/state_machine.cpp"
#include "engine_control/engine_comm.cpp"

// ════════════════════════════════════════════════════════════
// Display — EXACT same as working test, NO touch in LGFX
// ════════════════════════════════════════════════════════════
class LGFX_Test : public lgfx::LGFX_Device {
    lgfx::Panel_ST7789 _panel;
    lgfx::Bus_SPI      _bus;
public:
    LGFX_Test() {
        { auto cfg = _bus.config();
          cfg.spi_host = SPI2_HOST; cfg.spi_mode = 0;
          cfg.freq_write = 27000000; cfg.freq_read = 16000000;
          cfg.pin_mosi = PIN_TFT_MOSI; cfg.pin_miso = PIN_TFT_MISO;
          cfg.pin_sclk = PIN_TFT_SCLK; cfg.pin_dc = PIN_TFT_DC;
          _bus.config(cfg); _panel.setBus(&_bus); }
        { auto cfg = _panel.config();
          cfg.pin_cs = PIN_TFT_CS; cfg.pin_rst = PIN_TFT_RST; cfg.pin_busy = -1;
          cfg.memory_width = 240; cfg.memory_height = 320;
          cfg.panel_width = 240; cfg.panel_height = 320;
          cfg.offset_x = 0; cfg.offset_y = 0; cfg.offset_rotation = 0;
          cfg.readable = false; cfg.invert = false;
          cfg.rgb_order = false; cfg.dlen_16bit = false; cfg.bus_shared = false;
          _panel.config(cfg); }
        setPanel(&_panel);
    }
};

// ════════════════════════════════════════════════════════════
// XPT2046 Manual Touch Reader (raw SPI, no LGFX involvement)
// ════════════════════════════════════════════════════════════
// XPT2046 commands:
//   0xD0 = read X (12-bit)
//   0x90 = read Y (12-bit)
//   0xB0 = read Z1 (pressure)

static bool touch_read_raw(uint16_t* x, uint16_t* y) {
    // Deselect display CS first
    digitalWrite(PIN_TFT_CS, HIGH);

    // Select touch CS
    digitalWrite(PIN_TOUCH_CS, LOW);
    SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));

    // Read Z (pressure) to detect if touched
    SPI.transfer(0xB1);  // Z1
    uint16_t z1 = SPI.transfer16(0) >> 3;
    SPI.transfer(0xC1);  // Z2
    uint16_t z2 = SPI.transfer16(0) >> 3;

    int z = z1 + 4095 - z2;
    bool touched = (z > 400);  // Pressure threshold

    if (touched) {
        // Read X — average 3 samples
        uint32_t xSum = 0, ySum = 0;
        for (int i = 0; i < 3; i++) {
            SPI.transfer(0xD0);  // X command
            xSum += SPI.transfer16(0) >> 3;
            SPI.transfer(0x90);  // Y command
            ySum += SPI.transfer16(0) >> 3;
        }
        *x = xSum / 3;
        *y = ySum / 3;
    }

    // Power down XPT2046
    SPI.transfer(0x00);
    SPI.endTransaction();
    digitalWrite(PIN_TOUCH_CS, HIGH);

    return touched;
}

// Map raw touch coordinates to screen pixels
// Rotation=2: X normal, Y inverted
static bool touch_get_point(uint16_t* sx, uint16_t* sy) {
    uint16_t rx, ry;
    if (!touch_read_raw(&rx, &ry)) return false;

    int x = map(rx, 300, 3900, 0, 239);    // X normal
    int y = map(ry, 3900, 300, 0, 319);    // Y inverted for 180°

    if (x < 0) x = 0; if (x > 239) x = 239;
    if (y < 0) y = 0; if (y > 319) y = 319;

    *sx = (uint16_t)x;
    *sy = (uint16_t)y;
    return true;
}

// ════════════════════════════════════════════════════════════
// Globals
// ════════════════════════════════════════════════════════════
static LGFX_Test*         _tft = nullptr;
static lv_disp_draw_buf_t _drawBuf;
static lv_disp_drv_t      _dispDrv;
static lv_indev_drv_t     _touchDrv;

MQ3Sensor     g_sensor;
Buzzer        g_buzzer;
StatusLED     g_led;
EngineComm    g_engine;
WiFiManager   g_wifi;
BlynkManager  g_blynk;
StateMachine  g_sm(g_sensor, g_buzzer, g_led);

SemaphoreHandle_t g_lvglMutex = NULL;

// ── LVGL flush ──────────────────────────────────────────────
static void my_flush(lv_disp_drv_t* drv, const lv_area_t* area, lv_color_t* px) {
    uint32_t w = area->x2 - area->x1 + 1;
    uint32_t h = area->y2 - area->y1 + 1;
    _tft->startWrite();
    _tft->setAddrWindow(area->x1, area->y1, w, h);
    _tft->writePixels((uint16_t*)px, w * h);
    _tft->endWrite();
    lv_disp_flush_ready(drv);
}

// ── LVGL touch (uses manual XPT2046 reader) ─────────────────
static void my_touch(lv_indev_drv_t* drv, lv_indev_data_t* data) {
    uint16_t tx, ty;
    if (touch_get_point(&tx, &ty)) {
        data->state = LV_INDEV_STATE_PR;
        data->point.x = tx;
        data->point.y = ty;
    } else {
        data->state = LV_INDEV_STATE_REL;
    }
}

// ════════════════════════════════════════════════════════════
// Bridge functions (BEFORE screen includes)
// ════════════════════════════════════════════════════════════

// ALL engine + Blynk calls are QUEUED for the network task (Core 0).
// ESP-NOW and WiFi share the same radio — calling from Core 1 corrupts packets.
static volatile uint8_t _engineCmdQueue = 0xFF;  // 0xFF = no command
static volatile bool _blynkQueueEvent = false;
static volatile bool _blynkQueueState = false;
static volatile bool _blynkQueueDriver = false;
static volatile bool _blynkStateLocked = false;
static volatile float _blynkEventMg = 0;
static char _blynkEventStr[32] = "";
static char _blynkDriverStr[16] = "";

void engineLock() {
    _engineCmdQueue = CMD_ENGINE_LOCK;
    Serial.println("[Q] Engine LOCK queued");
}
void engineUnlock() {
    _engineCmdQueue = CMD_ENGINE_UNLOCK;
    Serial.println("[Q] Engine UNLOCK queued");
}

void blynkSendEvent(const char* ev, float mg) {
    strncpy(_blynkEventStr, ev, sizeof(_blynkEventStr)-1);
    _blynkEventMg = mg;
    _blynkQueueEvent = true;
}
void blynkUpdateState(bool locked) {
    _blynkStateLocked = locked;
    _blynkQueueState = true;
}
void blynkSendDriverName(const char* name) {
    strncpy(_blynkDriverStr, name, sizeof(_blynkDriverStr)-1);
    _blynkQueueDriver = true;
}

// Helper: clear all g_ui handles (old screen objects will be deleted)
static void _clearUIHandles() {
    g_ui.topbar_wifi_icon = nullptr;
    g_ui.topbar_cloud_icon = nullptr;
    g_ui.topbar_time_label = nullptr;
    g_ui.topbar_date_label = nullptr;
    g_ui.test_arc = nullptr;
    g_ui.test_progress_label = nullptr;
    g_ui.positive_timer_label = nullptr;
    g_ui.pullover_timer_label = nullptr;
    g_ui.pullover_arc = nullptr;
    g_ui.clean_bar = nullptr;
    g_ui.clean_label = nullptr;
    g_ui.login_pin_textarea = nullptr;
}

void ui_showBootScreen()              { _clearUIHandles(); lv_disp_load_scr(screen_boot_create()); }
void ui_showLoginScreen()             { _clearUIHandles(); lv_scr_load_anim(screen_login_create(), LV_SCR_LOAD_ANIM_MOVE_LEFT, 300, 0, true); }
void ui_showMainScreen()              { _clearUIHandles(); lv_scr_load_anim(screen_main_create(), LV_SCR_LOAD_ANIM_MOVE_LEFT, 300, 0, true); }
void ui_showBreathTestScreen()        { _clearUIHandles(); lv_scr_load_anim(screen_breathtest_create(), LV_SCR_LOAD_ANIM_MOVE_BOTTOM, 300, 0, true); }
void ui_showPositiveScreen(float mg)  { _clearUIHandles(); lv_scr_load_anim(screen_positive_create(mg), LV_SCR_LOAD_ANIM_FADE_ON, 300, 0, true); }
void ui_showNegativeScreen()          { _clearUIHandles(); lv_disp_load_scr(screen_negative_create()); }
void ui_showDrivingScreen()           { _clearUIHandles(); lv_disp_load_scr(screen_driving_create()); }
void ui_showPulloverScreen()          { _clearUIHandles(); lv_scr_load_anim(screen_pullover_create(), LV_SCR_LOAD_ANIM_FADE_ON, 300, 0, true); }
void ui_updatePulloverTimer(int sec) {
    if (g_ui.pullover_timer_label) { char b[8]; snprintf(b,8,"%02d:%02d",sec/60,sec%60); lv_label_set_text(g_ui.pullover_timer_label,b); }
    if (g_ui.pullover_arc) lv_arc_set_value(g_ui.pullover_arc, sec);
}
void ui_updateTestProgress(float p) {
    int pct = (int)(p*100); if(pct>100) pct=100;
    if (g_ui.test_arc) lv_arc_set_value(g_ui.test_arc, pct);
    if (g_ui.test_progress_label) { char b[8]; snprintf(b,8,"%d%%",pct); lv_label_set_text(g_ui.test_progress_label,b); }
}
void ui_showSensorCleaning(float p) {
    if (g_ui.pullover_timer_label) { char b[24]; snprintf(b,24,"Cleaning %d%%",(int)(p*100)); lv_label_set_text(g_ui.pullover_timer_label,b); }
}

void _onLoginAttempt(uint8_t driverIdx, const char* pin) {
    if (driverIdx >= DRIVER_COUNT) return;
    if (strcmp(pin, DRIVER_DB[driverIdx].pin) == 0) {
        Serial.printf("[LOGIN] OK — %s\n", DRIVER_DB[driverIdx].name);
        g_sm.onLoginSuccess(driverIdx);
    } else {
        Serial.println("[LOGIN] Wrong PIN!");
        if (g_ui.login_pin_textarea) {
            lv_textarea_set_text(g_ui.login_pin_textarea, "");
            // Shake animation
            lv_anim_t a;
            lv_anim_init(&a);
            lv_anim_set_var(&a, g_ui.login_pin_textarea);
            lv_anim_set_values(&a, -8, 8);
            lv_anim_set_time(&a, 60);
            lv_anim_set_playback_time(&a, 60);
            lv_anim_set_repeat_count(&a, 3);
            lv_anim_set_exec_cb(&a, [](void* obj, int32_t val) {
                lv_obj_set_x((lv_obj_t*)obj, (240 - 140) / 2 + val);
            });
            lv_anim_start(&a);
        }
    }
}
void sm_onStartTest()          { g_sm.onStartTest(); }
const char* sm_getDriverName() { return g_sm.getDriverName(); }
void sm_transitionToDriving() {
    Serial.println("[SM] → DRIVING via onDrivingReady()");
    g_sm.onDrivingReady();  // Proper state machine transition
}

// ── Screen includes ─────────────────────────────────────────
#include "ui/screens/boot_screen.cpp"
#include "ui/screens/login_screen.cpp"
#include "ui/screens/main_screen.cpp"
#include "ui/screens/breathtest_screen.cpp"
#include "ui/screens/positive_screen.cpp"
#include "ui/screens/negative_screen.cpp"
#include "ui/screens/driving_screen.cpp"
#include "ui/screens/pullover_screen.cpp"

// ── FreeRTOS tasks ──────────────────────────────────────────
void taskSensor(void*) {
    TickType_t w = xTaskGetTickCount();
    uint32_t printTimer = 0;
    for(;;) {
        g_sensor.update();
        g_buzzer.update();
        g_led.update();
        // Print sensor reading every 500ms for debugging
        if (++printTimer >= 25) {  // 25 × 20ms = 500ms
            printTimer = 0;
            Serial.printf("[MQ3] raw=%d filt=%d base=%d breath=%d alc=%.4f\n",
                g_sensor.getRawADC(), g_sensor.getFilteredADC(),
                g_sensor.getBaseline(), (int)g_sensor.getBreathState(),
                g_sensor.getAlcoholMgL());
        }
        vTaskDelayUntil(&w, pdMS_TO_TICKS(20));
    }
}
void taskSafety(void*) {
    TickType_t w = xTaskGetTickCount();
    for(;;) {
        if (xSemaphoreTake(g_lvglMutex, pdMS_TO_TICKS(50))) {
            g_sm.update();
            xSemaphoreGive(g_lvglMutex);
        }
        vTaskDelayUntil(&w, pdMS_TO_TICKS(50));
    }
}
void taskNetwork(void*) {
    TickType_t w = xTaskGetTickCount();
    uint32_t hb = 0;
    for(;;) {
        g_wifi.update();
        g_blynk.update();
        if (++hb >= 25) { g_engine.sendHeartbeat(); hb = 0; }

        // Process queued ENGINE commands (must be on Core 0 with ESP-NOW)
        uint8_t cmd = _engineCmdQueue;
        if (cmd != 0xFF) {
            _engineCmdQueue = 0xFF;
            if (cmd == CMD_ENGINE_LOCK) {
                Serial.println("[NET] Sending ENGINE_LOCK x3");
                g_engine.sendLock(); delay(30);
                g_engine.sendLock(); delay(30);
                g_engine.sendLock();
            } else if (cmd == CMD_ENGINE_UNLOCK) {
                Serial.println("[NET] Sending ENGINE_UNLOCK x3");
                g_engine.sendUnlock(); delay(30);
                g_engine.sendUnlock(); delay(30);
                g_engine.sendUnlock();
            }
        }

        // Process queued Blynk events
        if (_blynkQueueEvent) {
            _blynkQueueEvent = false;
            g_blynk.sendEvent(_blynkEventStr, _blynkEventMg);
            g_blynk.sendAlcoholLevel(_blynkEventMg);
        }
        if (_blynkQueueState) {
            _blynkQueueState = false;
            g_blynk.sendEngineState(_blynkStateLocked);
        }
        if (_blynkQueueDriver) {
            _blynkQueueDriver = false;
            g_blynk.sendDriverName(_blynkDriverStr);
        }

        // Send telemetry every 5 seconds
        static uint32_t lastTelemetry = 0;
        if (g_blynk.isConnected() && millis() - lastTelemetry > 5000) {
            lastTelemetry = millis();
            g_blynk.sendRawADC(g_sensor.getRawADC());
        }

        vTaskDelayUntil(&w, pdMS_TO_TICKS(200));  // 200ms for fast engine response
    }
}

// ════════════════════════════════════════════════════════════
void setup()
{
    Serial.begin(115200);
    delay(3000);
    Serial.println("\n=== AlcoLock v1.0 ===\n");

    g_lvglMutex = xSemaphoreCreateMutex();
    g_buzzer.begin();
    g_led.begin();
    g_led.setWhite();

    // Touch CS pin — set HIGH (deselected) before display init
    pinMode(PIN_TOUCH_CS, OUTPUT);
    digitalWrite(PIN_TOUCH_CS, HIGH);
    // Touch IRQ pin — input with pullup
    pinMode(PIN_TOUCH_IRQ, INPUT_PULLUP);
    Serial.println("[OK] Peripherals + touch pins configured");

    // Display
    _tft = new LGFX_Test();
    _tft->init();
    _tft->setRotation(2);       // 180° rotation
    _tft->setBrightness(255);

    // Initialize SPI for touch (same bus/pins as display)
    SPI.begin(PIN_TFT_SCLK, PIN_TFT_MISO, PIN_TFT_MOSI);
    Serial.println("[OK] SPI initialized for touch");
    _tft->fillScreen(TFT_RED);
    delay(300);
    _tft->fillScreen(TFT_BLACK);
    _tft->setTextColor(TFT_WHITE);
    _tft->setTextSize(2);
    _tft->setCursor(10, 140);
    _tft->print("Full System!");
    Serial.println("[OK] Display");
    delay(500);

    // LVGL
    lv_init();
    Serial.printf("[OK] PSRAM: %u KB\n", heap_caps_get_free_size(MALLOC_CAP_SPIRAM)/1024);

    const uint32_t bufSz = 240 * 40;
    lv_color_t* b1 = (lv_color_t*)heap_caps_malloc(bufSz*sizeof(lv_color_t), MALLOC_CAP_SPIRAM);
    if (b1) { lv_disp_draw_buf_init(&_drawBuf, b1, NULL, bufSz); }
    else    { static lv_color_t fb[240*20]; lv_disp_draw_buf_init(&_drawBuf, fb, NULL, 240*20); }

    lv_disp_drv_init(&_dispDrv);
    _dispDrv.hor_res=240; _dispDrv.ver_res=320;
    _dispDrv.flush_cb=my_flush; _dispDrv.draw_buf=&_drawBuf;
    lv_disp_drv_register(&_dispDrv);

    // Touch input — manual XPT2046 via SPI
    lv_indev_drv_init(&_touchDrv);
    _touchDrv.type = LV_INDEV_TYPE_POINTER;
    _touchDrv.read_cb = my_touch;
    lv_indev_drv_register(&_touchDrv);
    Serial.println("[OK] LVGL + manual touch");

    // Boot screen
    g_sm.begin();
    for(int i=0;i<200;i++){ lv_tick_inc(5); lv_timer_handler(); delay(5); }
    Serial.println("[OK] Boot screen");

    // WiFi STA mode (required for ESP-NOW even without WiFi credentials)
    WiFi.mode(WIFI_STA);
    if (strcmp(WIFI_SSID, "YOUR_WIFI_SSID") != 0) {
        g_wifi.begin();
        g_blynk.begin();
        Serial.println("[OK] WiFi + Blynk");
    } else {
        Serial.println("[SKIP] WiFi — set credentials in config.h");
    }

    // Engine comm (ESP-NOW wireless — must be after WiFi.mode)
    g_engine.begin();

    // NTP — Romania timezone with automatic DST handling
    // EET-2EEST = Eastern European Time, UTC+2, DST name EEST
    // M3.5.0/3 = DST starts last Sunday of March at 03:00
    // M10.5.0/4 = DST ends last Sunday of October at 04:00
    configTzTime("EET-2EEST,M3.5.0/3,M10.5.0/4", "pool.ntp.org", "time.nist.gov");
    Serial.println("[OK] NTP configured (Romania EET/EEST)");

    // MQ3
    Serial.println("[..] MQ3 calibrating...");
    g_sensor.begin();
    Serial.println("[OK] MQ3");

    for(int i=0;i<50;i++){ lv_tick_inc(5); lv_timer_handler(); delay(5); }

    // Boot → Login transition timer
    xTimerStart(xTimerCreate("bt", pdMS_TO_TICKS(BOOT_SPLASH_MS),
        pdFALSE, NULL, [](TimerHandle_t t) {
            if (xSemaphoreTake(g_lvglMutex, pdMS_TO_TICKS(100))) {
                g_sm.onLogout();  // → LOGIN state
                xSemaphoreGive(g_lvglMutex);
            }
            xTimerDelete(t, 0);
        }), 0);

    // FreeRTOS tasks
    xTaskCreatePinnedToCore(taskSensor,  "Sen", 4096,  NULL, TASK_PRIO_SENSOR,  NULL, 1);
    xTaskCreatePinnedToCore(taskSafety,  "Saf", 12288, NULL, TASK_PRIO_SAFETY,  NULL, 1);
    xTaskCreatePinnedToCore(taskNetwork, "Net", 16384, NULL, TASK_PRIO_NETWORK, NULL, 0);

    g_led.setGreen();
    Serial.println("\n=== AlcoLock v1.0 READY ===\n");
}

// ════════════════════════════════════════════════════════════
// TEST MODE — Serial commands for testing without alcohol
// ════════════════════════════════════════════════════════════
// Send these via Serial Monitor:
//   POSITIVE  → Force alcohol-positive result
//   NEGATIVE  → Force alcohol-negative result  
//   CABIN     → Trigger cabin alcohol alert while driving
//   STATUS    → Print sensor readings and system state
//
// Physical test (recommended for demo):
//   Rub hand sanitizer on hands → cup hands around MQ3 → blow
//   The ethanol vapors trigger a real sensor response.
// ════════════════════════════════════════════════════════════

static void processSerialCommand() {
    if (!Serial.available()) return;
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();

    if (cmd == "POSITIVE") {
        Serial.println("[TEST] Forcing POSITIVE result");
        if (xSemaphoreTake(g_lvglMutex, pdMS_TO_TICKS(100))) {
            ui_showPositiveScreen(0.35f);  // Fake 0.35 mg/L
            g_sm.onStartTest();  // Will be overridden visually
            xSemaphoreGive(g_lvglMutex);
        }
    }
    else if (cmd == "NEGATIVE") {
        Serial.println("[TEST] Forcing NEGATIVE result");
        if (xSemaphoreTake(g_lvglMutex, pdMS_TO_TICKS(100))) {
            ui_showNegativeScreen();
            xSemaphoreGive(g_lvglMutex);
        }
    }
    else if (cmd == "CABIN") {
        Serial.println("[TEST] Forcing cabin alcohol alert");
        if (xSemaphoreTake(g_lvglMutex, pdMS_TO_TICKS(100))) {
            ui_showPulloverScreen();
            xSemaphoreGive(g_lvglMutex);
        }
    }
    else if (cmd == "STATUS") {
        Serial.println("\n=== SYSTEM STATUS ===");
        Serial.printf("  State:      %d\n", (int)g_sm.getState());
        Serial.printf("  MQ3 raw:    %d\n", g_sensor.getRawADC());
        Serial.printf("  MQ3 filt:   %d\n", g_sensor.getFilteredADC());
        Serial.printf("  Baseline:   %d\n", g_sensor.getBaseline());
        Serial.printf("  Alcohol:    %.4f mg/L\n", g_sensor.getAlcoholMgL());
        Serial.printf("  WiFi:       %s\n", g_wifi.isConnected() ? "YES" : "NO");
        Serial.printf("  Blynk:      %s\n", g_blynk.isConnected() ? "YES" : "NO");
        Serial.printf("  Free heap:  %u\n", ESP.getFreeHeap());
        Serial.printf("  Free PSRAM: %u\n", heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
        Serial.println("====================\n");
    }
    else if (cmd.length() > 0) {
        Serial.println("[CMD] Unknown. Use: POSITIVE, NEGATIVE, CABIN, STATUS");
    }
}

void loop()
{
    if (xSemaphoreTake(g_lvglMutex, pdMS_TO_TICKS(50))) {
        lv_tick_inc(5);
        lv_timer_handler();
        xSemaphoreGive(g_lvglMutex);
    }
    delay(5);

    // Process serial test commands
    processSerialCommand();

    // Check if negative screen wants to transition to driving
    if (negative_screen_needs_transition()) {
        if (xSemaphoreTake(g_lvglMutex, pdMS_TO_TICKS(100))) {
            Serial.println("[AUTO] Negative → Driving screen");
            sm_transitionToDriving();
            xSemaphoreGive(g_lvglMutex);
        }
    }

    // Update top bar every second (safe — handles are NULL'd on screen change)
    static uint32_t lastTopBar = 0;
    if (millis() - lastTopBar > 1000) {
        lastTopBar = millis();
        if (xSemaphoreTake(g_lvglMutex, pdMS_TO_TICKS(20))) {
            if (g_ui.topbar_wifi_icon)
                lv_obj_set_style_text_color(g_ui.topbar_wifi_icon,
                    g_wifi.isConnected() ? COLOR_SUCCESS : COLOR_TEXT_MUTED, 0);
            if (g_ui.topbar_cloud_icon)
                lv_obj_set_style_text_color(g_ui.topbar_cloud_icon,
                    g_blynk.isConnected() ? COLOR_SUCCESS : COLOR_TEXT_MUTED, 0);
            struct tm timeinfo;
            if (getLocalTime(&timeinfo, 0)) {
                if (g_ui.topbar_time_label) {
                    char tb[8]; strftime(tb, sizeof(tb), "%H:%M", &timeinfo);
                    lv_label_set_text(g_ui.topbar_time_label, tb);
                }
                if (g_ui.topbar_date_label) {
                    char db[12]; strftime(db, sizeof(db), "%Y-%m-%d", &timeinfo);
                    lv_label_set_text(g_ui.topbar_date_label, db);
                }
            }
            xSemaphoreGive(g_lvglMutex);
        }
    }
}
