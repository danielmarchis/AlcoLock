// ============================================================
// AlcoLock v1.0 — Main Screen (Engine Locked)
// ============================================================
//
// Layout:
//   ┌─────────────────────────────────┐
//   │ [WiFi] [Cloud]     Date  Time   │  ← top bar
//   │                                 │
//   │          🔒 (large)             │
//   │      ENGINE LOCKED              │
//   │                                 │
//   │      [ START TEST ]             │
//   │                                 │
//   │   Driver: Daniel                │
//   └─────────────────────────────────┘
//
// ============================================================
#include "screens.h"
#include "../styles.h"
#include "../../config.h"

// Forward: state machine trigger
extern void sm_onStartTest();
extern const char* sm_getDriverName();

static void _start_test_cb(lv_event_t* e) {
    sm_onStartTest();
}

lv_obj_t* screen_main_create()
{
    lv_obj_t* scr = lv_obj_create(NULL);
    UIStyle::applyScreenBg(scr);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    // ── Top status bar ──────────────────────────────────────
    lv_obj_t* topbar = UIStyle::createTopBar(scr);

    // WiFi icon
    lv_obj_t* wifiIcon = lv_label_create(topbar);
    lv_label_set_text(wifiIcon, LV_SYMBOL_WIFI);
    lv_obj_set_style_text_color(wifiIcon, COLOR_TEXT_MUTED, 0);
    lv_obj_set_style_text_font(wifiIcon, FONT_NORMAL, 0);
    lv_obj_align(wifiIcon, LV_ALIGN_LEFT_MID, 0, 0);
    g_ui.topbar_wifi_icon = wifiIcon;

    // Cloud icon
    // TODO: insert cloud icon asset (using LVGL symbol for now)
    lv_obj_t* cloudIcon = lv_label_create(topbar);
    lv_label_set_text(cloudIcon, LV_SYMBOL_UPLOAD);
    lv_obj_set_style_text_color(cloudIcon, COLOR_TEXT_MUTED, 0);
    lv_obj_set_style_text_font(cloudIcon, FONT_NORMAL, 0);
    lv_obj_align(cloudIcon, LV_ALIGN_LEFT_MID, 24, 0);
    g_ui.topbar_cloud_icon = cloudIcon;

    // Time (right side)
    lv_obj_t* timeLabel = lv_label_create(topbar);
    lv_label_set_text(timeLabel, "12:00");
    lv_obj_set_style_text_color(timeLabel, COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(timeLabel, FONT_SMALL, 0);
    lv_obj_align(timeLabel, LV_ALIGN_RIGHT_MID, 0, 0);
    g_ui.topbar_time_label = timeLabel;

    // Date
    lv_obj_t* dateLabel = lv_label_create(topbar);
    lv_label_set_text(dateLabel, "2026-03-14");
    lv_obj_set_style_text_color(dateLabel, COLOR_TEXT_MUTED, 0);
    lv_obj_set_style_text_font(dateLabel, FONT_SMALL, 0);
    lv_obj_align(dateLabel, LV_ALIGN_RIGHT_MID, -50, 0);
    g_ui.topbar_date_label = dateLabel;

    // ── Lock icon (large) ───────────────────────────────────
    // TODO: insert high-res lock icon asset
    // Using LVGL built-in symbol scaled up
    lv_obj_t* lockIcon = lv_label_create(scr);
    lv_label_set_text(lockIcon, LV_SYMBOL_CLOSE);  // ✕ as placeholder
    lv_obj_set_style_text_font(lockIcon, FONT_HERO, 0);
    lv_obj_set_style_text_color(lockIcon, COLOR_LOCK_RED, 0);
    lv_obj_align(lockIcon, LV_ALIGN_CENTER, 0, -50);

    // Pulsing animation on lock icon
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, lockIcon);
    lv_anim_set_values(&a, LV_OPA_70, LV_OPA_COVER);
    lv_anim_set_time(&a, 1200);
    lv_anim_set_playback_time(&a, 1200);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_exec_cb(&a, [](void* obj, int32_t val) {
        lv_obj_set_style_opa((lv_obj_t*)obj, (lv_opa_t)val, 0);
    });
    lv_anim_start(&a);

    // ── ENGINE LOCKED text ──────────────────────────────────
    lv_obj_t* statusLabel = lv_label_create(scr);
    lv_label_set_text(statusLabel, "ENGINE LOCKED");
    lv_obj_set_style_text_font(statusLabel, FONT_XLARGE, 0);
    lv_obj_set_style_text_color(statusLabel, COLOR_LOCK_RED, 0);
    lv_obj_set_style_text_letter_space(statusLabel, 2, 0);
    lv_obj_align(statusLabel, LV_ALIGN_CENTER, 0, 10);

    // ── START TEST button ───────────────────────────────────
    lv_obj_t* btn = UIStyle::createButton(scr, "START TEST",
                                           COLOR_PRIMARY, 180, 48);
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 70);
    lv_obj_add_event_cb(btn, _start_test_cb, LV_EVENT_CLICKED, NULL);

    // ── Driver info ─────────────────────────────────────────
    lv_obj_t* driverLabel = lv_label_create(scr);
    char driverBuf[32];
    snprintf(driverBuf, sizeof(driverBuf), "Driver: %s", sm_getDriverName());
    lv_label_set_text(driverLabel, driverBuf);
    lv_obj_set_style_text_font(driverLabel, FONT_SMALL, 0);
    lv_obj_set_style_text_color(driverLabel, COLOR_TEXT_MUTED, 0);
    lv_obj_align(driverLabel, LV_ALIGN_BOTTOM_MID, 0, -16);

    return scr;
}
