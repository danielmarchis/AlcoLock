// ============================================================
// AlcoLock v1.0 — Screen Declarations
// ============================================================
#pragma once

#include <lvgl.h>

// ── Screen creation functions ───────────────────────────────
// Each creates an lv_obj_t* screen and populates it.
// Screens are loaded via lv_scr_load_anim().

lv_obj_t* screen_boot_create();
lv_obj_t* screen_login_create();
lv_obj_t* screen_main_create();
lv_obj_t* screen_breathtest_create();
lv_obj_t* screen_positive_create(float alcoholMgL);
lv_obj_t* screen_negative_create();
lv_obj_t* screen_driving_create();
lv_obj_t* screen_pullover_create();

// ── Dynamic UI update handles ───────────────────────────────
// These are set by screen creation functions and accessed by
// the state machine for real-time updates.

struct UIHandles {
    // Top bar elements (shared across screens)
    lv_obj_t* topbar_wifi_icon;
    lv_obj_t* topbar_cloud_icon;
    lv_obj_t* topbar_time_label;
    lv_obj_t* topbar_date_label;

    // Breath test screen
    lv_obj_t* test_arc;
    lv_obj_t* test_progress_label;

    // Positive screen
    lv_obj_t* positive_timer_label;

    // Pullover screen
    lv_obj_t* pullover_timer_label;
    lv_obj_t* pullover_arc;

    // Sensor cleaning
    lv_obj_t* clean_bar;
    lv_obj_t* clean_label;

    // Login screen
    lv_obj_t* login_pin_textarea;
    uint8_t   login_selected_driver;
};

extern UIHandles g_ui;
