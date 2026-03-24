// ============================================================
// AlcoLock v1.0 — UI Theme & Styles
// ============================================================
//
// Color palette inspired by automotive dashboards:
//   Dark background with high-contrast accents.
//
// ============================================================
#pragma once

#include <lvgl.h>

// ── Color Palette ───────────────────────────────────────────
#define COLOR_BG_DARK        lv_color_hex(0x0D1117)   // Deep dark blue-black
#define COLOR_BG_CARD        lv_color_hex(0x161B22)   // Slightly lighter card bg
#define COLOR_BG_TOPBAR      lv_color_hex(0x0D1117)   // Top bar background
#define COLOR_PRIMARY        lv_color_hex(0x58A6FF)   // Blue accent
#define COLOR_SUCCESS        lv_color_hex(0x3FB950)   // Green
#define COLOR_DANGER         lv_color_hex(0xF85149)   // Red
#define COLOR_WARNING        lv_color_hex(0xD29922)   // Amber/Yellow
#define COLOR_TEXT_PRIMARY   lv_color_hex(0xF0F6FC)   // White text
#define COLOR_TEXT_SECONDARY lv_color_hex(0x8B949E)   // Muted text
#define COLOR_TEXT_MUTED     lv_color_hex(0x484F58)   // Very muted
#define COLOR_BORDER         lv_color_hex(0x30363D)   // Subtle border
#define COLOR_LOCK_RED       lv_color_hex(0xDA3633)   // Lock icon red
#define COLOR_UNLOCK_GREEN   lv_color_hex(0x2EA043)   // Unlock icon green
#define COLOR_KEYPAD_BG      lv_color_hex(0x21262D)   // Keypad button bg
#define COLOR_KEYPAD_PRESS   lv_color_hex(0x30363D)   // Keypad pressed

// ── Typography Helpers ──────────────────────────────────────
#define FONT_SMALL           &lv_font_montserrat_12
#define FONT_NORMAL          &lv_font_montserrat_14
#define FONT_MEDIUM          &lv_font_montserrat_16
#define FONT_LARGE           &lv_font_montserrat_20
#define FONT_XLARGE          &lv_font_montserrat_24
#define FONT_XXLARGE         &lv_font_montserrat_28
#define FONT_TITLE           &lv_font_montserrat_36
#define FONT_HERO            &lv_font_montserrat_48

// ── Shared Style Initializers ───────────────────────────────
namespace UIStyle {

    /// Apply dark background to a screen
    inline void applyScreenBg(lv_obj_t* scr) {
        lv_obj_set_style_bg_color(scr, COLOR_BG_DARK, 0);
        lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    }

    /// Card-style container
    inline lv_obj_t* createCard(lv_obj_t* parent, lv_coord_t w, lv_coord_t h) {
        lv_obj_t* card = lv_obj_create(parent);
        lv_obj_set_size(card, w, h);
        lv_obj_set_style_bg_color(card, COLOR_BG_CARD, 0);
        lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(card, COLOR_BORDER, 0);
        lv_obj_set_style_border_width(card, 1, 0);
        lv_obj_set_style_radius(card, 12, 0);
        lv_obj_set_style_pad_all(card, 12, 0);
        lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
        return card;
    }

    /// Primary action button
    inline lv_obj_t* createButton(lv_obj_t* parent, const char* text,
                                   lv_color_t color, lv_coord_t w, lv_coord_t h) {
        lv_obj_t* btn = lv_btn_create(parent);
        lv_obj_set_size(btn, w, h);
        lv_obj_set_style_bg_color(btn, color, 0);
        lv_obj_set_style_bg_color(btn, lv_color_darken(color, 40), LV_STATE_PRESSED);
        lv_obj_set_style_radius(btn, 8, 0);
        lv_obj_set_style_shadow_width(btn, 0, 0);
        lv_obj_set_style_border_width(btn, 0, 0);

        lv_obj_t* lbl = lv_label_create(btn);
        lv_label_set_text(lbl, text);
        lv_obj_set_style_text_font(lbl, FONT_MEDIUM, 0);
        lv_obj_set_style_text_color(lbl, COLOR_TEXT_PRIMARY, 0);
        lv_obj_center(lbl);

        return btn;
    }

    /// Top status bar
    inline lv_obj_t* createTopBar(lv_obj_t* parent) {
        lv_obj_t* bar = lv_obj_create(parent);
        lv_obj_set_size(bar, 240, 32);
        lv_obj_set_style_bg_color(bar, COLOR_BG_TOPBAR, 0);
        lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(bar, 0, 0);
        lv_obj_set_style_radius(bar, 0, 0);
        lv_obj_set_style_pad_hor(bar, 8, 0);
        lv_obj_set_style_pad_ver(bar, 4, 0);
        lv_obj_align(bar, LV_ALIGN_TOP_MID, 0, 0);
        lv_obj_clear_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
        return bar;
    }
}
