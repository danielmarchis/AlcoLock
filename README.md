# AlcoLock v1.0

**Alcohol-detection engine interlock system for commercial vehicle fleets**

An embedded system that prevents drunk driving by requiring a breath test before engine start, with continuous cabin air monitoring while driving. Built as a competition project at [UTCN](https://www.utcluj.ro/) (Technical University of Cluj-Napoca, Faculty of Electronics, Telecommunications and Information Technology).

![License](https://img.shields.io/badge/license-MIT-green)
![Platform](https://img.shields.io/badge/platform-ESP32--S3-blue)
![Framework](https://img.shields.io/badge/framework-Arduino%20%2B%20FreeRTOS-orange)

<!-- Add your demo photo here -->
<!-- ![AlcoLock Prototype](media/photos/prototype_front.jpg) -->

---

## How it works

1. **Driver logs in** with PIN authentication on the touchscreen
2. **Breath test** — the driver blows into the MQ-3 alcohol sensor
3. **Engine unlocks** wirelessly via ESP-NOW if the test is negative
4. **Cabin monitoring** — continuous air sampling while driving detects open containers or rising alcohol levels
5. **Safe pullover** — if alcohol is detected mid-drive, a 2-minute countdown allows the driver to pull over before the engine locks

The system communicates wirelessly with an engine ECU simulator (ESP32 WROOM + DC motor), simulating how a real AlcoLock device would interface with a vehicle's engine control unit.

## Demo

<!-- Replace with your actual video/gif -->
<!-- ![Demo Video](media/videos/demo.gif) -->

*Photos and demo videos of the working prototype are in the [`media/`](media/) folder.*

## System architecture

```
┌──────────────────────────────────────────────────────────────────┐
│                    MAIN UNIT (ESP32-S3 N16R8)                    │
│                                                                  │
│  ┌─────────┐  ┌───────────┐  ┌──────────┐  ┌────────────────┐  │
│  │  LVGL   │  │   MQ-3    │  │  Buzzer  │  │   NeoPixel     │  │
│  │  UI     │  │  Sensor   │  │  Alert   │  │   Status LED   │  │
│  │ (Touch) │  │ Pipeline  │  │          │  │                │  │
│  └────┬────┘  └─────┬─────┘  └────┬─────┘  └───────┬────────┘  │
│       │             │              │                │            │
│  ┌────┴─────────────┴──────────────┴────────────────┴─────────┐ │
│  │              FreeRTOS STATE MACHINE                         │ │
│  │   BOOT → LOGIN → LOCKED → TEST → RESULT → DRIVING/ALERT   │ │
│  └──────────────────┬─────────────────────────┬───────────────┘ │
│                     │                         │                  │
│  ┌──────────────────┴───┐   ┌─────────────────┴──────────────┐  │
│  │   ESP-NOW Wireless   │   │   WiFi + Blynk IoT Cloud      │  │
│  │   Engine Control     │   │   Fleet Monitoring & Alerts    │  │
│  └──────────┬───────────┘   └────────────────────────────────┘  │
└─────────────┼────────────────────────────────────────────────────┘
              │  2.4 GHz (no router needed)
              ▼
┌─────────────────────────────────┐
│  ENGINE ECU SIMULATOR           │
│  (ESP32 WROOM)                  │
│                                 │
│  IRLZ44N MOSFET → DC Motor     │
│  Heartbeat watchdog (15s)       │
│  Auto-lock on signal loss       │
└─────────────────────────────────┘
```

## Features

**Alcohol detection**
- MQ-3 gas sensor with signal processing pipeline: baseline calibration, 20-sample moving average, slope-based breath event detection, Rs/Ro ratio computation, power-law BAC estimation
- Configurable legal threshold (default 0.01 mg/L)
- Sensor cleaning cycle between tests

**Touchscreen UI**
- 2.8" TFT (ST7789, 240x320) with XPT2046 resistive touch
- 8 screens: boot, login, main locked, breath test, positive result, negative result, driving, pullover warning
- Dark automotive theme with LVGL 8.x
- Manual XPT2046 SPI touch driver (separate from display SPI to avoid init crashes)

**Wireless engine control**
- ESP-NOW peer-to-peer (no WiFi router needed, sub-1ms latency)
- Auto channel scanning on receiver — finds sender automatically
- Triple-send for reliability, heartbeat watchdog with 15-second timeout
- Engine auto-locks if the main unit loses signal

**IoT cloud monitoring**
- Blynk IoT dashboard: live alcohol readings, engine state, driver name, event log
- Deferred Blynk calls via message queue (thread-safe, prevents Core 0/1 radio collision)
- NTP time sync with automatic Romania DST handling

**Real-time operating system**
- FreeRTOS dual-core: sensor sampling (50 Hz, Core 1), safety state machine (20 Hz, Core 1), network/engine (5 Hz, Core 0), LVGL rendering (Core 1 main loop)
- Mutex-protected LVGL access across tasks
- Priority-based preemptive scheduling (safety task = highest priority)

**Safety logic**
- PIN-authenticated driver login (configurable driver database)
- 2-minute pullover timer when cabin alcohol detected mid-drive
- Engine heartbeat watchdog (ECU auto-locks on signal loss)
- Sensor cleaning cycle prevents false positives from residual vapors

## Hardware

### Bill of materials

| Component | Specification | Qty |
|-----------|--------------|-----|
| ESP32-S3 DevKitC-1 | N16R8 (16MB flash, 8MB PSRAM) | 1 |
| ESP32 WROOM DevKit | 4MB flash | 1 |
| TFT Display | 2.8" ST7789 240x320 with XPT2046 touch (TPM408-2.8) | 1 |
| MQ-3 Alcohol Sensor | Analog output, 5V heater | 1 |
| IRLZ44N | Logic-level N-channel MOSFET | 1 |
| DC Motor | 5V, simulates engine | 1 |
| 1N4007 | Flyback diode | 1 |
| 10kΩ Resistor | MOSFET gate pull-down | 1 |
| Active Buzzer | 3.3V | 1 |
| Breadboard + jumper wires | | — |
| 5V Power Supply | For motor (external, shared GND with ESP32) | 1 |

### Pin mapping (ESP32-S3)

| Function | GPIO |
|----------|------|
| TFT MOSI | 11 |
| TFT MISO | 8 |
| TFT SCLK | 12 |
| TFT CS | 10 |
| TFT DC | 13 |
| TFT RST | 14 |
| TFT Backlight | 46 |
| Touch CS | 16 |
| Touch IRQ | 17 |
| MQ-3 Analog | 4 |
| Buzzer | 5 |
| NeoPixel (built-in) | 48 |

### Motor circuit (ESP32 WROOM)

```
ESP32 GPIO 25 ──────────────── IRLZ44N Gate (pin 1)
                          │
                        10kΩ
                          │
                         GND ── IRLZ44N Source (pin 3)

External 5V ──── Motor (+)
                  Motor (-) ── IRLZ44N Drain (pin 2)
                     │
               1N4007 diode (stripe toward 5V)
                     │
                  Motor (+)
```

### KiCad files

Schematic and PCB design files are in the [`hardware/kicad/`](hardware/kicad/) folder (work in progress).

## Software

### Project structure

```
alcolock/
├── platformio.ini              # Build configuration (3 environments)
├── partitions_16mb.csv         # Custom partition table (6.5MB app)
├── src/
│   ├── main.cpp                # Unity build — all code compiled from here
│   ├── config.h                # Pin defs, credentials, thresholds (gitignored)
│   ├── config.h.template       # Template — copy and fill in your values
│   ├── receiver_main.cpp       # Engine ECU simulator firmware
│   ├── diagnostic.cpp          # Hardware test firmware
│   ├── sensors/
│   │   ├── mq3_sensor.h        # Alcohol sensor driver
│   │   └── mq3_sensor.cpp      # Signal processing pipeline
│   ├── system/
│   │   ├── state_machine.h     # FSM states and transitions
│   │   ├── state_machine.cpp   # Safety logic implementation
│   │   ├── buzzer.h            # Audio alert driver
│   │   └── led.h               # NeoPixel status driver
│   ├── engine_control/
│   │   ├── engine_comm.h       # ESP-NOW communication
│   │   └── engine_comm.cpp     # Wireless packet framing
│   ├── network/
│   │   ├── wifi_manager.h      # WiFi connection handling
│   │   └── blynk_manager.h     # Blynk IoT integration
│   └── ui/
│       ├── styles.h            # UI theme (colors, fonts)
│       ├── display_cfg.h       # LovyanGFX display config
│       └── screens/
│           ├── screens.h       # Screen declarations + UI handles
│           ├── boot_screen.cpp
│           ├── login_screen.cpp
│           ├── main_screen.cpp
│           ├── breathtest_screen.cpp
│           ├── positive_screen.cpp
│           ├── negative_screen.cpp
│           ├── driving_screen.cpp
│           └── pullover_screen.cpp
├── receiver/
│   └── receiver.ino            # Same as receiver_main.cpp (Arduino IDE compat)
├── hardware/
│   └── kicad/                  # Schematic + PCB files
├── media/
│   ├── photos/                 # Prototype photos
│   └── videos/                 # Demo videos
└── docs/                       # Additional documentation
```

### Build environments

| Environment | Board | Purpose |
|------------|-------|---------|
| `esp32s3` | ESP32-S3 DevKitC-1 | Main AlcoLock unit |
| `receiver` | ESP32 Dev Module | Engine ECU simulator |
| `diagnostic` | ESP32-S3 DevKitC-1 | Hardware test mode |

### Tech stack

- **MCU**: ESP32-S3 N16R8 (dual-core Xtensa LX7, 240 MHz)
- **Language**: C/C++ (Arduino framework)
- **RTOS**: FreeRTOS (built into ESP-IDF)
- **UI**: LVGL 8.x + LovyanGFX
- **Wireless**: ESP-NOW (engine control), WiFi (cloud)
- **Cloud**: Blynk IoT
- **Build system**: PlatformIO
- **PCB design**: KiCad (in progress)

## Getting started

### Prerequisites

- [PlatformIO](https://platformio.org/) (VS Code extension or CLI)
- ESP32-S3 DevKitC-1 (N16R8)
- ESP32 WROOM DevKit
- Components listed in the BOM above

### Setup

1. **Clone the repository**
   ```bash
   git clone https://github.com/YOUR_USERNAME/alcolock.git
   cd alcolock
   ```

2. **Create your config file**
   ```bash
   cp src/config.h.template src/config.h
   ```
   Edit `src/config.h` with your WiFi credentials, Blynk tokens, and driver PINs.

3. **Flash the receiver (ESP32 WROOM)**
   ```bash
   pio run -e receiver -t upload
   ```
   Open Serial Monitor and copy the MAC address printed on boot.

4. **Set the receiver MAC**

   Paste the MAC into `src/config.h`:
   ```c
   #define RECEIVER_MAC  {0xXX, 0xXX, 0xXX, 0xXX, 0xXX, 0xXX}
   ```

5. **Flash the main unit (ESP32-S3)**
   ```bash
   pio run -e esp32s3 -t erase    # First time only — writes partition table
   pio run -e esp32s3 -t upload
   ```

6. **Test**
   - The boot screen appears, followed by the login screen
   - Enter a driver PIN to log in
   - Press "Start Test" and blow toward the MQ-3 sensor
   - Use hand sanitizer on hands + blow for a realistic alcohol test

### Serial commands (debug)

Open Serial Monitor at 115200 baud:

| Command | Action |
|---------|--------|
| `POSITIVE` | Force alcohol-positive result |
| `NEGATIVE` | Force alcohol-negative result |
| `CABIN` | Trigger cabin alcohol alert |
| `STATUS` | Print full system diagnostics |

### Testing without alcohol

- **Hand sanitizer**: rub on hands, cup around MQ-3, blow through — the ethanol vapor triggers a real detection
- **Rubbing alcohol**: drops on cotton pad near sensor
- **Mouthwash**: gargle and blow toward sensor
- **Serial commands**: use `POSITIVE`/`NEGATIVE` for instant results

## Alcohol detection algorithm

```
Raw ADC → Moving Average (20 samples) → Breath Event FSM → Rs/Ro Ratio → BAC Estimation
```

1. **Baseline calibration**: 50 samples at boot → compute Ro (Rs_clean / 3.6)
2. **Moving average**: 20-sample ring buffer at 50 Hz
3. **Breath detection FSM**: IDLE → RISING → SUSTAINED → PEAK_HOLD → DONE
4. **Spike threshold**: 60 ADC counts above baseline, sustained ≥ 800ms
5. **Conversion**: `mg/L = 0.4091 × (Rs/Ro)^(-1.497)` (MQ-3 power-law curve)
6. **Decision**: ≥ 0.01 mg/L = positive

## Screen flow

```
BOOT → LOGIN → MAIN_LOCKED → BREATH_TEST → POSITIVE → SENSOR_CLEANING → MAIN_LOCKED
                                          → NEGATIVE → DRIVING (cabin monitor)
                                                         → PULLOVER_WARNING → ENGINE_LOCK
```

## Blynk IoT dashboard

Set up a Blynk template with these virtual pins:

| Pin | Type | Description |
|-----|------|-------------|
| V0 | Float | Alcohol level (mg/L) |
| V1 | Integer | Engine state (0=locked, 1=unlocked) |
| V2 | String | Event log |
| V3 | String | Driver name |
| V4 | Integer | Raw MQ-3 ADC reading |

## Lessons learned

Building this project involved solving several non-obvious embedded systems challenges:

- **Static constructor crashes on ESP32-S3**: LovyanGFX and Blynk create static objects that initialize before `setup()`, crashing the SPI bus. Solved with heap allocation inside `setup()`.
- **Partition table overflow**: 8 LVGL font sizes + WiFi + Blynk exceeded the default 1.2MB app partition. Custom 16MB partition table with 6.5MB app space.
- **Cross-core radio collision**: ESP-NOW and Blynk share the WiFi radio. Calling `esp_now_send()` from Core 1 while `Blynk.run()` is on Core 0 corrupts packets. Solved with a message queue — all radio operations execute on Core 0.
- **LVGL dangling pointers**: Screen transitions delete old screens, but global UI handles still point to freed objects. Solved with `_clearUIHandles()` that NULLs all pointers before each screen change.
- **XPT2046 touch crashes display**: Adding touch to the LovyanGFX config pulled in ~200KB of code that overflowed the partition. Solved with a manual 50-line SPI touch reader.

## Author

**Daniel Marchis**
- 2nd year Electronics Engineering student, ETTI UTCN
- Instructor at Robotelier (UTCN student robotics club)
- [LinkedIn](https://www.linkedin.com/in/YOUR_LINKEDIN/)
- [GitHub](https://github.com/YOUR_USERNAME/)

## License

This project is licensed under the MIT License — see [LICENSE](LICENSE) for details.

## Acknowledgments

- Faculty of Electronics, Telecommunications and Information Technology, UTCN
- Robotelier student robotics club
- LVGL, LovyanGFX, and Blynk open-source communities
