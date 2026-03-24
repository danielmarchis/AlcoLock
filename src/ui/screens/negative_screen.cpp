// ============================================================
// AlcoLock v1.0 — Negative Result Screen (All Clear)
// ============================================================
#include "screens.h"
#include "../styles.h"

// Use a global flag instead of calling transition from LVGL timer
// The main loop() checks this flag safely
static volatile bool _needDrivingTransition = false;

static void _timer_cb(lv_timer_t* timer) {
    lv_timer_del(timer);
    _needDrivingTransition = true;
}

// Called from loop() in main.cpp
bool negative_screen_needs_transition() {
    if (_needDrivingTransition) {
        _needDrivingTransition = false;
        return true;
    }
    return false;
}

lv_obj_t* screen_negative_create()
{
    lv_obj_t* scr = lv_obj_create(NULL);
    UIStyle::applyScreenBg(scr);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    _needDrivingTransition = false;

    // ── Green glow circle ───────────────────────────────────
    lv_obj_t* glow = lv_obj_create(scr);
    lv_obj_set_size(glow, 100, 100);
    lv_obj_set_style_bg_color(glow, COLOR_SUCCESS, 0);
    lv_obj_set_style_bg_opa(glow, LV_OPA_20, 0);
    lv_obj_set_style_radius(glow, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(glow, 0, 0);
    lv_obj_align(glow, LV_ALIGN_CENTER, 0, -60);
    lv_obj_clear_flag(glow, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    // ── Unlock icon ─────────────────────────────────────────
    lv_obj_t* unlockIcon = lv_label_create(scr);
    lv_label_set_text(unlockIcon, LV_SYMBOL_OK);
    lv_obj_set_style_text_font(unlockIcon, FONT_HERO, 0);
    lv_obj_set_style_text_color(unlockIcon, COLOR_UNLOCK_GREEN, 0);
    lv_obj_align(unlockIcon, LV_ALIGN_CENTER, 0, -60);

    // ── ENGINE UNLOCKED text ────────────────────────────────
    lv_obj_t* title = lv_label_create(scr);
    lv_label_set_text(title, "ENGINE UNLOCKED");
    lv_obj_set_style_text_font(title, FONT_LARGE, 0);
    lv_obj_set_style_text_color(title, COLOR_UNLOCK_GREEN, 0);
    lv_obj_set_style_text_letter_space(title, 1, 0);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, 10);

    // ── Have a nice trip! ───────────────────────────────────
    lv_obj_t* subtitle = lv_label_create(scr);
    lv_label_set_text(subtitle, "Have a nice trip!");
    lv_obj_set_style_text_font(subtitle, FONT_NORMAL, 0);
    lv_obj_set_style_text_color(subtitle, COLOR_TEXT_SECONDARY, 0);
    lv_obj_align(subtitle, LV_ALIGN_CENTER, 0, 40);

    // ── Transition to driving in 3 seconds (via flag) ───────
    lv_timer_create(_timer_cb, 3000, NULL);

    return scr;
}
