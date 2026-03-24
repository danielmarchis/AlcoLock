// ============================================================
// AlcoLock — DIAGNOSTIC FIRMWARE
// ============================================================
// Tests each hardware component one by one.
// No LVGL, no FreeRTOS, no complexity.
// Just raw LovyanGFX + GPIO.
//
// Check Serial Monitor at 115200 baud.
// If you see nothing in Serial but NeoPixel blinks → USB CDC issue.
// ============================================================

#include <Arduino.h>

// ── Pin definitions (matching your wiring) ──────────────────
#define PIN_NEOPIXEL     48
#define PIN_BUZZER        5
#define PIN_MQ3           4

// Display SPI
#define PIN_TFT_MOSI     11
#define PIN_TFT_MISO      8
#define PIN_TFT_SCLK     12
#define PIN_TFT_CS        10
#define PIN_TFT_DC        13
#define PIN_TFT_RST       14
#define PIN_TFT_BL        46

// Touch
#define PIN_TOUCH_CS      16
#define PIN_TOUCH_IRQ     17

// ── LovyanGFX config ────────────────────────────────────────
#define LGFX_USE_V1
#include <LovyanGFX.hpp>

class LGFX_Diag : public lgfx::LGFX_Device {
    lgfx::Panel_ST7789  _panel;
    lgfx::Bus_SPI       _bus;

public:
    LGFX_Diag() {
        {
            auto cfg = _bus.config();
            cfg.spi_host   = SPI2_HOST;
            cfg.spi_mode   = 0;
            cfg.freq_write = 27000000;   // Conservative speed
            cfg.freq_read  = 16000000;
            cfg.pin_mosi   = PIN_TFT_MOSI;
            cfg.pin_miso   = PIN_TFT_MISO;
            cfg.pin_sclk   = PIN_TFT_SCLK;
            cfg.pin_dc     = PIN_TFT_DC;
            _bus.config(cfg);
            _panel.setBus(&_bus);
        }
        {
            auto cfg = _panel.config();
            cfg.pin_cs     = PIN_TFT_CS;
            cfg.pin_rst    = PIN_TFT_RST;
            cfg.pin_busy   = -1;
            cfg.memory_width   = 240;
            cfg.memory_height  = 320;
            cfg.panel_width    = 240;
            cfg.panel_height   = 320;
            cfg.offset_x       = 0;
            cfg.offset_y       = 0;
            cfg.offset_rotation = 0;
            cfg.readable       = false;
            cfg.invert         = false;
            cfg.rgb_order      = false;
            cfg.dlen_16bit     = false;
            cfg.bus_shared     = false;  // NO touch for this test
            _panel.config(cfg);
        }
        setPanel(&_panel);
    }
};

static LGFX_Diag tft;

// ════════════════════════════════════════════════════════════
void setup()
{
    // ── Step 0: Wait for USB CDC to enumerate ───────────────
    Serial.begin(115200);
    delay(3000);   // USB CDC needs time!

    Serial.println();
    Serial.println("========================================");
    Serial.println("  AlcoLock DIAGNOSTIC v1.0");
    Serial.println("========================================");
    Serial.println();

    // ── Step 1: NeoPixel test ───────────────────────────────
    Serial.println("[TEST 1] NeoPixel on GPIO 48...");
    pinMode(PIN_NEOPIXEL, OUTPUT);
    neopixelWrite(PIN_NEOPIXEL, 0, 0, 255);  // BLUE
    Serial.println("  → Set to BLUE. Do you see a blue LED?");
    delay(1000);

    neopixelWrite(PIN_NEOPIXEL, 255, 0, 0);  // RED
    Serial.println("  → Set to RED.");
    delay(1000);

    neopixelWrite(PIN_NEOPIXEL, 0, 255, 0);  // GREEN
    Serial.println("  → Set to GREEN.");
    delay(1000);

    neopixelWrite(PIN_NEOPIXEL, 0, 0, 0);    // OFF
    Serial.println("  → NeoPixel OFF. Test complete.");
    Serial.println();

    // ── Step 2: Buzzer test ─────────────────────────────────
    Serial.println("[TEST 2] Buzzer on GPIO 5...");
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, HIGH);
    delay(100);
    digitalWrite(PIN_BUZZER, LOW);
    Serial.println("  → Short beep. Did you hear it?");
    Serial.println();

    // ── Step 3: MQ3 ADC test ────────────────────────────────
    Serial.println("[TEST 3] MQ3 on GPIO 4 (ADC)...");
    pinMode(PIN_MQ3, INPUT);
    analogSetAttenuation(ADC_11db);
    analogReadResolution(12);
    int adc = analogRead(PIN_MQ3);
    Serial.printf("  → Raw ADC reading: %d (should be 0-4095)\n", adc);
    Serial.println();

    // ── Step 4: PSRAM test ──────────────────────────────────
    Serial.println("[TEST 4] PSRAM...");
    uint32_t psramFree = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    uint32_t psramTotal = heap_caps_get_total_size(MALLOC_CAP_SPIRAM);
    Serial.printf("  → Total: %u bytes, Free: %u bytes\n", psramTotal, psramFree);
    if (psramTotal == 0) {
        Serial.println("  → WARNING: PSRAM NOT detected! Check board config.");
    } else {
        // Try to allocate from PSRAM
        void* testAlloc = heap_caps_malloc(1024, MALLOC_CAP_SPIRAM);
        if (testAlloc) {
            Serial.println("  → PSRAM alloc test: OK");
            free(testAlloc);
        } else {
            Serial.println("  → PSRAM alloc test: FAILED");
        }
    }
    Serial.println();

    // ── Step 5: Display test ────────────────────────────────
    Serial.println("[TEST 5] ST7789 Display...");
    Serial.println("  → Initializing LovyanGFX...");

    tft.init();
    tft.setRotation(0);
    Serial.println("  → tft.init() done.");

    // Backlight ON
    pinMode(PIN_TFT_BL, OUTPUT);
    digitalWrite(PIN_TFT_BL, HIGH);
    Serial.println("  → Backlight ON.");

    // Fill entire screen RED
    Serial.println("  → Filling screen RED...");
    tft.fillScreen(TFT_RED);
    delay(1000);

    // Fill entire screen GREEN
    Serial.println("  → Filling screen GREEN...");
    tft.fillScreen(TFT_GREEN);
    delay(1000);

    // Fill entire screen BLUE
    Serial.println("  → Filling screen BLUE...");
    tft.fillScreen(TFT_BLUE);
    delay(1000);

    // Draw text
    Serial.println("  → Drawing text...");
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setTextSize(2);
    tft.setCursor(10, 20);
    tft.println("DIAGNOSTIC OK!");
    tft.setTextSize(1);
    tft.println();
    tft.printf("PSRAM: %u KB\n", psramTotal / 1024);
    tft.printf("MQ3 ADC: %d\n", adc);
    tft.println();
    tft.println("If you see this text,");
    tft.println("display SPI is working!");
    tft.println();
    tft.println("Now testing colors...");

    Serial.println("  → Display test complete!");
    Serial.println();

    // ── Step 6: Color bars ──────────────────────────────────
    Serial.println("[TEST 6] Color bars...");
    int barH = 40;
    int y = 160;
    tft.fillRect(0, y, 240, barH, TFT_RED);     y += barH;
    tft.fillRect(0, y, 240, barH, TFT_GREEN);   y += barH;
    tft.fillRect(0, y, 240, barH, TFT_BLUE);    y += barH;
    tft.fillRect(0, y, 240, barH, TFT_YELLOW);
    Serial.println("  → Color bars drawn. Check for correct colors:");
    Serial.println("    Top:    RED");
    Serial.println("    2nd:    GREEN");
    Serial.println("    3rd:    BLUE");
    Serial.println("    Bottom: YELLOW");
    Serial.println("  → If colors are swapped, rgb_order needs toggling.");
    Serial.println();

    // ── Summary ─────────────────────────────────────────────
    Serial.println("========================================");
    Serial.println("  DIAGNOSTICS COMPLETE");
    Serial.println("========================================");
    Serial.println("Check each test above for PASS/FAIL.");
    Serial.println();

    neopixelWrite(PIN_NEOPIXEL, 0, 255, 0);  // Green = done
}

void loop()
{
    // Blink NeoPixel slowly to show board is alive
    static uint32_t lastBlink = 0;
    static bool on = true;

    if (millis() - lastBlink > 1000) {
        lastBlink = millis();
        on = !on;
        neopixelWrite(PIN_NEOPIXEL, 0, on ? 100 : 0, 0);
    }

    // Continuously print MQ3 reading
    static uint32_t lastADC = 0;
    if (millis() - lastADC > 2000) {
        lastADC = millis();
        Serial.printf("[LIVE] MQ3 ADC: %d\n", analogRead(PIN_MQ3));
    }
}
