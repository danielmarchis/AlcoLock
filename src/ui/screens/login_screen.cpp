// ============================================================
// AlcoLock v1.0 — Login Screen
// ============================================================
//
// Layout:
//   ┌───────────────────────────────┐
//   │  Select Driver                │
//   │  ┌─────────┐ ┌─────────┐     │
//   │  │ Daniel  │ │ Lucian  │     │
//   │  └─────────┘ └─────────┘     │
//   │                               │
//   │  Enter PIN:  [____]           │
//   │  ┌───┬───┬───┐               │
//   │  │ 1 │ 2 │ 3 │               │
//   │  ├───┼───┼───┤               │
//   │  │ 4 │ 5 │ 6 │               │
//   │  ├───┼───┼───┤               │
//   │  │ 7 │ 8 │ 9 │               │
//   │  ├───┼───┼───┤               │
//   │  │ ⌫ │ 0 │ ✓ │               │
//   │  └───┴───┴───┘               │
//   └───────────────────────────────┘
//
// ============================================================
#include "screens.h"
#include "../styles.h"
#include "../../config.h"

UIHandles g_ui = {};

// Forward declaration — implemented in ui.cpp
extern void _onLoginAttempt(uint8_t driverIdx, const char* pin);

// ── Keypad button event handler ─────────────────────────────
static void _keypad_event_cb(lv_event_t* e)
{
    lv_obj_t* btn = lv_event_get_target(e);
    lv_obj_t* lbl = lv_obj_get_child(btn, 0);
    const char* txt = lv_label_get_text(lbl);

    if (g_ui.login_pin_textarea == NULL) return;

    if (strcmp(txt, LV_SYMBOL_BACKSPACE) == 0) {
        lv_textarea_del_char(g_ui.login_pin_textarea);
    }
    else if (strcmp(txt, LV_SYMBOL_OK) == 0) {
        // Submit PIN
        const char* pin = lv_textarea_get_text(g_ui.login_pin_textarea);
        _onLoginAttempt(g_ui.login_selected_driver, pin);
    }
    else {
        // Digit
        if (strlen(lv_textarea_get_text(g_ui.login_pin_textarea)) < 4) {
            lv_textarea_add_text(g_ui.login_pin_textarea, txt);
        }
    }
}

// ── Driver button event handler ─────────────────────────────
static lv_obj_t* _driverBtns[DRIVER_COUNT] = {};

static void _driver_select_cb(lv_event_t* e)
{
    lv_obj_t* btn = lv_event_get_target(e);

    for (uint8_t i = 0; i < DRIVER_COUNT; i++) {
        if (_driverBtns[i] == btn) {
            g_ui.login_selected_driver = i;
            // Highlight selected
            lv_obj_set_style_bg_color(btn, COLOR_PRIMARY, 0);
            lv_obj_set_style_border_color(btn, COLOR_PRIMARY, 0);
        } else {
            // Deselect others
            lv_obj_set_style_bg_color(_driverBtns[i], COLOR_BG_CARD, 0);
            lv_obj_set_style_border_color(_driverBtns[i], COLOR_BORDER, 0);
        }
    }
}

lv_obj_t* screen_login_create()
{
    lv_obj_t* scr = lv_obj_create(NULL);
    UIStyle::applyScreenBg(scr);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    // ── Header ──────────────────────────────────────────────
    lv_obj_t* header = lv_label_create(scr);
    lv_label_set_text(header, "DRIVER LOGIN");
    lv_obj_set_style_text_font(header, FONT_LARGE, 0);
    lv_obj_set_style_text_color(header, COLOR_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_letter_space(header, 2, 0);
    lv_obj_align(header, LV_ALIGN_TOP_MID, 0, 12);

    // ── Driver selection row ────────────────────────────────
    lv_obj_t* driverRow = lv_obj_create(scr);
    lv_obj_set_size(driverRow, 220, 52);
    lv_obj_set_style_bg_opa(driverRow, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(driverRow, 0, 0);
    lv_obj_set_style_pad_all(driverRow, 0, 0);
    lv_obj_set_flex_flow(driverRow, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(driverRow, LV_FLEX_ALIGN_SPACE_EVENLY,
                          LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_align(driverRow, LV_ALIGN_TOP_MID, 0, 38);
    lv_obj_clear_flag(driverRow, LV_OBJ_FLAG_SCROLLABLE);

    for (uint8_t i = 0; i < DRIVER_COUNT; i++) {
        lv_obj_t* btn = lv_btn_create(driverRow);
        lv_obj_set_size(btn, 100, 42);
        lv_obj_set_style_radius(btn, 8, 0);
        lv_obj_set_style_shadow_width(btn, 0, 0);
        lv_obj_set_style_border_width(btn, 1, 0);
        lv_obj_set_style_border_color(btn, COLOR_BORDER, 0);

        if (i == 0) {
            lv_obj_set_style_bg_color(btn, COLOR_PRIMARY, 0);
            lv_obj_set_style_border_color(btn, COLOR_PRIMARY, 0);
        } else {
            lv_obj_set_style_bg_color(btn, COLOR_BG_CARD, 0);
        }

        // TODO: insert driver icon asset above name
        lv_obj_t* lbl = lv_label_create(btn);
        lv_label_set_text(lbl, DRIVER_DB[i].name);
        lv_obj_set_style_text_font(lbl, FONT_NORMAL, 0);
        lv_obj_set_style_text_color(lbl, COLOR_TEXT_PRIMARY, 0);
        lv_obj_center(lbl);

        lv_obj_add_event_cb(btn, _driver_select_cb, LV_EVENT_CLICKED, NULL);
        _driverBtns[i] = btn;
    }

    g_ui.login_selected_driver = 0;

    // ── PIN label ───────────────────────────────────────────
    lv_obj_t* pinLabel = lv_label_create(scr);
    lv_label_set_text(pinLabel, "Enter PIN:");
    lv_obj_set_style_text_font(pinLabel, FONT_NORMAL, 0);
    lv_obj_set_style_text_color(pinLabel, COLOR_TEXT_SECONDARY, 0);
    lv_obj_align(pinLabel, LV_ALIGN_TOP_MID, 0, 94);

    // ── PIN textarea (password dots) ────────────────────────
    lv_obj_t* ta = lv_textarea_create(scr);
    lv_textarea_set_max_length(ta, 4);
    lv_textarea_set_password_mode(ta, true);
    lv_textarea_set_one_line(ta, true);
    lv_textarea_set_text(ta, "");
    lv_obj_set_size(ta, 140, 38);
    lv_obj_set_style_bg_color(ta, COLOR_BG_CARD, 0);
    lv_obj_set_style_border_color(ta, COLOR_BORDER, 0);
    lv_obj_set_style_border_width(ta, 1, 0);
    lv_obj_set_style_radius(ta, 8, 0);
    lv_obj_set_style_text_font(ta, FONT_XLARGE, 0);
    lv_obj_set_style_text_color(ta, COLOR_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_align(ta, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_letter_space(ta, 12, 0);
    lv_obj_align(ta, LV_ALIGN_TOP_MID, 0, 114);
    g_ui.login_pin_textarea = ta;

    // ── Numeric keypad ──────────────────────────────────────
    const char* keys[] = {
        "1", "2", "3",
        "4", "5", "6",
        "7", "8", "9",
        LV_SYMBOL_BACKSPACE, "0", LV_SYMBOL_OK
    };

    lv_obj_t* keypad = lv_obj_create(scr);
    lv_obj_set_size(keypad, 210, 180);
    lv_obj_set_style_bg_opa(keypad, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(keypad, 0, 0);
    lv_obj_set_style_pad_all(keypad, 4, 0);
    lv_obj_set_style_pad_gap(keypad, 6, 0);
    lv_obj_set_flex_flow(keypad, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(keypad, LV_FLEX_ALIGN_SPACE_EVENLY,
                          LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_align(keypad, LV_ALIGN_TOP_MID, 0, 158);
    lv_obj_clear_flag(keypad, LV_OBJ_FLAG_SCROLLABLE);

    for (int i = 0; i < 12; i++) {
        lv_obj_t* btn = lv_btn_create(keypad);
        lv_obj_set_size(btn, 60, 38);
        lv_obj_set_style_radius(btn, 8, 0);
        lv_obj_set_style_shadow_width(btn, 0, 0);
        lv_obj_set_style_border_width(btn, 0, 0);

        // Color the OK button green, backspace red, digits neutral
        if (i == 11) {
            lv_obj_set_style_bg_color(btn, COLOR_SUCCESS, 0);
        } else if (i == 9) {
            lv_obj_set_style_bg_color(btn, COLOR_DANGER, 0);
        } else {
            lv_obj_set_style_bg_color(btn, COLOR_KEYPAD_BG, 0);
        }
        lv_obj_set_style_bg_color(btn, COLOR_KEYPAD_PRESS, LV_STATE_PRESSED);

        lv_obj_t* lbl = lv_label_create(btn);
        lv_label_set_text(lbl, keys[i]);
        lv_obj_set_style_text_font(lbl, FONT_LARGE, 0);
        lv_obj_set_style_text_color(lbl, COLOR_TEXT_PRIMARY, 0);
        lv_obj_center(lbl);

        lv_obj_add_event_cb(btn, _keypad_event_cb, LV_EVENT_CLICKED, NULL);
    }

    return scr;
}
