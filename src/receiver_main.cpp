// ============================================================
// AlcoLock v1.0 — Engine ECU Simulator (ESP32 WROOM)
// ============================================================
//
// Receives WIRELESS commands from the main ESP32-S3 via
// ESP-NOW and controls a DC motor to simulate engine start/stop.
//
// This simulates a real car's ECU receiving lock/unlock
// commands from the AlcoLock device over a wireless link.
//
// ============================================================
//
// WIRING:
//
//   ESP32 WROOM          Component
//   ───────────────────────────────────────────
//   GPIO 25  ──────────→  MOSFET Gate (IRLZ44N)
//                           │
//                           │  MOSFET Source → GND
//                           │  MOSFET Drain  → Motor (-)
//                           │
//   5V      ──────────→  Motor (+)
//                        (through flyback diode!)
//
//   GPIO 2   ──────────→  Onboard LED (status)
//
//
// WIRING DIAGRAM:
//
//   [ESP32 WROOM]
//        │
//        │ GPIO 25
//        │
//        ▼
//   ┌─────────┐        ┌─────────┐
//   │ IRLZ44N │        │ DC Motor│
//   │ MOSFET  │        │  + | -  │
//   │         │        └──┬───┬──┘
//   │ G  D  S │           │   │
//   └─┬──┬──┬─┘           │   │
//     │  │  │             │   │
//     │  │  └── GND ──────┘   │  (Motor negative)
//     │  │                    │
//     │  └────────────────────┘  (Motor positive via Drain)
//     │
//     └── GPIO 25
//
//   5V ──────┬──→ Motor (+)
//            │
//            └──→ Flyback diode (1N4007) cathode
//                 Diode anode → Motor (-)
//
//   The flyback diode protects the MOSFET from back-EMF
//   when the motor stops. Wire it ACROSS the motor terminals:
//   Anode on Motor(-)/Drain, Cathode on Motor(+)/5V.
//
//   If you don't have an IRLZ44N MOSFET, you can use:
//   - Any logic-level N-channel MOSFET (IRL540, IRLZ34N)
//   - A relay module (connect GPIO 25 to relay IN)
//   - A TIP120 Darlington transistor (with 1kΩ base resistor)
//
//
// SETUP STEPS:
//   1. Flash this code to the ESP32 WROOM
//   2. Open Serial Monitor → note the MAC address printed
//   3. Copy that MAC to config.h → RECEIVER_MAC on the main ESP32-S3
//   4. Reflash the main ESP32-S3
//   5. Both boards will now communicate wirelessly
//
// ============================================================

#include <Arduino.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <WiFi.h>

// ── Pin definitions ─────────────────────────────────────────
#define PIN_MOTOR        25     // MOSFET gate → DC motor
#define PIN_STATUS_LED    2     // Onboard blue LED

// ── Command constants (must match main board) ───────────────
#define CMD_ENGINE_LOCK     0x00
#define CMD_ENGINE_UNLOCK   0x01
#define CMD_HEARTBEAT       0x02

// ── State ───────────────────────────────────────────────────
static volatile bool     g_engineRunning = false;
static volatile uint32_t g_lastHeartbeat = 0;
static volatile uint32_t g_cmdCount = 0;

// Heartbeat timeout: auto-lock if no heartbeat in 15 seconds
#define HEARTBEAT_TIMEOUT_MS  15000

// ── Motor control — simple on/off via digitalWrite ──────────
void motorOn() {
    digitalWrite(PIN_MOTOR, HIGH);
    Serial.println("[MOTOR] ON — Engine running");
    Serial.printf("[MOTOR] GPIO %d = HIGH (3.3V to gate)\n", PIN_MOTOR);
}

void motorOff() {
    digitalWrite(PIN_MOTOR, LOW);
    Serial.println("[MOTOR] OFF — Engine stopped");
}

// ── ESP-NOW receive callback ────────────────────────────────
void onDataRecv(const uint8_t* mac, const uint8_t* data, int len)
{
    if (len < 2) return;

    uint8_t cmd      = data[0];
    uint8_t checksum = data[1];

    // Validate checksum
    if (checksum != (cmd ^ 0xA5)) {
        Serial.printf("[RX] Bad checksum: cmd=0x%02X chk=0x%02X\n", cmd, checksum);
        return;
    }

    g_cmdCount++;
    g_lastHeartbeat = millis();

    // Print channel lock on first command
    if (g_cmdCount == 1) {
        uint8_t ch = 0;
        wifi_second_chan_t sc;
        esp_wifi_get_channel(&ch, &sc);
        Serial.printf("\n[ESPNOW] *** SENDER FOUND on channel %d! Locking channel. ***\n\n", ch);
    }

    switch (cmd) {

    case CMD_ENGINE_LOCK:
        if (g_engineRunning) {
            g_engineRunning = false;
            motorOff();
            digitalWrite(PIN_STATUS_LED, LOW);
        }
        Serial.printf("[RX] ENGINE_LOCK (cmd #%u)\n", g_cmdCount);
        break;

    case CMD_ENGINE_UNLOCK:
        if (!g_engineRunning) {
            g_engineRunning = true;
            motorOn();
            digitalWrite(PIN_STATUS_LED, HIGH);
        }
        Serial.printf("[RX] ENGINE_UNLOCK (cmd #%u)\n", g_cmdCount);
        break;

    case CMD_HEARTBEAT:
        // Just update timestamp (already done above)
        break;

    default:
        Serial.printf("[RX] Unknown command: 0x%02X\n", cmd);
        break;
    }
}

// ════════════════════════════════════════════════════════════
// SETUP
// ════════════════════════════════════════════════════════════
void setup()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n============================================");
    Serial.println("  AlcoLock v1.0 — Engine ECU Simulator");
    Serial.println("  Communication: ESP-NOW (wireless)");
    Serial.println("============================================\n");

    // ── Pin setup ───────────────────────────────────────────
    pinMode(PIN_MOTOR, OUTPUT);
    digitalWrite(PIN_MOTOR, LOW);  // Start OFF

    pinMode(PIN_STATUS_LED, OUTPUT);
    digitalWrite(PIN_STATUS_LED, LOW);

    Serial.println("[OK] Motor on GPIO 25 (simple digital output)");

    // ── WiFi in STA mode (required for ESP-NOW) ─────────────
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();

    Serial.println("\n╔══════════════════════════════════════════╗");
    Serial.printf(  "║  MAC Address: %s  ║\n", WiFi.macAddress().c_str());
    Serial.println(  "╚══════════════════════════════════════════╝");
    Serial.println("\n  ↑↑↑ COPY THIS MAC ADDRESS ↑↑↑");
    Serial.println("  Paste it into config.h → RECEIVER_MAC");
    Serial.println("  on the main ESP32-S3, then reflash it.\n");

    // ── Initialize ESP-NOW ──────────────────────────────────
    if (esp_now_init() != ESP_OK) {
        Serial.println("[ESPNOW] Init FAILED!");
        return;
    }

    esp_now_register_recv_cb(onDataRecv);
    g_lastHeartbeat = millis();

    // Start on channel 1 — will auto-scan if no commands received
    esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
    Serial.println("[OK] ESP-NOW initialized (will scan channels to find sender)");

    Serial.println("[OK] ESP-NOW initialized");
    Serial.println("[OK] Listening for wireless commands...\n");

    // Quick motor test — spin briefly to confirm wiring
    Serial.println("[TEST] Motor test — GPIO 25 HIGH for 2 seconds...");
    digitalWrite(PIN_MOTOR, HIGH);
    digitalWrite(PIN_STATUS_LED, HIGH);
    delay(2000);
    digitalWrite(PIN_MOTOR, LOW);
    digitalWrite(PIN_STATUS_LED, LOW);
    Serial.println("[TEST] Motor test complete. Did the motor spin?");
    Serial.println("[TEST] If NOT → check wiring: GPIO25 → 1k resistor → MOSFET gate");

    Serial.println("=== READY — Waiting for AlcoLock commands ===\n");
}

// ════════════════════════════════════════════════════════════
// LOOP
// ════════════════════════════════════════════════════════════
void loop()
{
    // ── Heartbeat watchdog ──────────────────────────────────
    // If the main board stops sending heartbeats (crashed, lost
    // signal, etc.), auto-lock the engine for safety.
    if (g_engineRunning &&
        (millis() - g_lastHeartbeat > HEARTBEAT_TIMEOUT_MS)) {
        Serial.println("\n[SAFETY] HEARTBEAT TIMEOUT — Auto-locking engine!");
        g_engineRunning = false;
        motorOff();
        digitalWrite(PIN_STATUS_LED, LOW);
    }

    // ── Status LED pattern when idle ────────────────────────
    // Slow breathe to show receiver is alive and waiting
    if (!g_engineRunning) {
        static uint32_t lastBlink = 0;
        static bool ledState = false;
        if (millis() - lastBlink > 2000) {
            lastBlink = millis();
            ledState = !ledState;
            digitalWrite(PIN_STATUS_LED, ledState);
        }
    }

    // ── Print status every 10 seconds ───────────────────────
    static uint32_t lastStatus = 0;
    if (millis() - lastStatus > 10000) {
        lastStatus = millis();
        Serial.printf("[STATUS] Engine=%s  Commands=%u  Heartbeat=%lus ago\n",
                      g_engineRunning ? "RUNNING" : "LOCKED",
                      g_cmdCount,
                      (millis() - g_lastHeartbeat) / 1000);
    }

    // ── Channel scanning — if no commands received yet ──────
    // Cycles through WiFi channels 1-13 every 3 seconds until
    // the sender is found. Once a command is received, stops scanning.
    static uint8_t scanChannel = 1;
    static uint32_t lastChannelSwitch = 0;
    if (g_cmdCount == 0 && millis() - lastChannelSwitch > 3000) {
        lastChannelSwitch = millis();
        scanChannel++;
        if (scanChannel > 13) scanChannel = 1;
        esp_wifi_set_channel(scanChannel, WIFI_SECOND_CHAN_NONE);
        Serial.printf("[SCAN] Trying channel %d...\n", scanChannel);
    }

    delay(100);
}
