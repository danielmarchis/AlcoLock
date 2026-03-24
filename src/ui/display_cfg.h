// ============================================================
// AlcoLock v1.0 — LovyanGFX Display Configuration
// ============================================================
#pragma once

#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include "config.h"

class LGFX : public lgfx::LGFX_Device {
    lgfx::Panel_ST7789  _panel;
    lgfx::Bus_SPI       _bus;
    lgfx::Touch_XPT2046 _touch;

public:
    LGFX() {
        // ── SPI bus ─────────────────────────────────────────
        {
            auto cfg = _bus.config();
            cfg.spi_host   = SPI2_HOST;
            cfg.spi_mode   = 0;
            cfg.freq_write = 27000000;
            cfg.freq_read  = 16000000;
            cfg.pin_mosi   = PIN_TFT_MOSI;
            cfg.pin_miso   = PIN_TFT_MISO;
            cfg.pin_sclk   = PIN_TFT_SCLK;
            cfg.pin_dc     = PIN_TFT_DC;
            _bus.config(cfg);
            _panel.setBus(&_bus);
        }

        // ── Panel (ST7789) ──────────────────────────────────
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
            cfg.bus_shared     = true;     // Shared SPI with touch
            _panel.config(cfg);
        }

        // ── Touch (XPT2046) ─────────────────────────────────
        {
            auto cfg = _touch.config();
            cfg.spi_host   = SPI2_HOST;
            cfg.freq       = 1000000;
            cfg.pin_cs     = PIN_TOUCH_CS;
            cfg.pin_int    = PIN_TOUCH_IRQ;
            cfg.bus_shared = true;
            cfg.offset_rotation = 0;
            cfg.x_min = 300;
            cfg.x_max = 3900;
            cfg.y_min = 300;
            cfg.y_max = 3900;
            _touch.config(cfg);
            _panel.setTouch(&_touch);
        }

        setPanel(&_panel);
    }
};
