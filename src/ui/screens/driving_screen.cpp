// ============================================================
// AlcoLock v1.0 — Driving Screen
// ============================================================
//
// Minimal, non-distracting display for while driving.
// Shows status + cabin monitoring active indicator.
//
// ============================================================
#include "screens.h"
#include "../styles.h"

lv_obj_t* screen_driving_create()
{
    lv_obj_t* scr = lv_obj_create(NULL);
    UIStyle::applyScreenBg(scr);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    // ── Top status bar ──────────────────────────────────────
    lv_obj_t* topbar = UIStyle::createTopBar(scr);

    lv_obj_t* wifiIcon = lv_label_create(topbar);
    lv_label_set_text(wifiIcon, LV_SYMBOL_WIFI);
    lv_obj_set_style_text_color(wifiIcon, COLOR_TEXT_MUTED, 0);
    lv_obj_set_style_text_font(wifiIcon, FONT_NORMAL, 0);
    lv_obj_align(wifiIcon, LV_ALIGN_LEFT_MID, 0, 0);
    g_ui.topbar_wifi_icon = wifiIcon;

    lv_obj_t* cloudIcon = lv_label_create(topbar);
    lv_label_set_text(cloudIcon, LV_SYMBOL_UPLOAD);
    lv_obj_set_style_text_color(cloudIcon, COLOR_TEXT_MUTED, 0);
    lv_obj_set_style_text_font(cloudIcon, FONT_NORMAL, 0);
    lv_obj_align(cloudIcon, LV_ALIGN_LEFT_MID, 24, 0);
    g_ui.topbar_cloud_icon = cloudIcon;

    lv_obj_t* timeLabel = lv_label_create(topbar);
    lv_label_set_text(timeLabel, "--:--");
    lv_obj_set_style_text_color(timeLabel, COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(timeLabel, FONT_SMALL, 0);
    lv_obj_align(timeLabel, LV_ALIGN_RIGHT_MID, 0, 0);
    g_ui.topbar_time_label = timeLabel;

    lv_obj_t* dateLabel = lv_label_create(topbar);
    lv_label_set_text(dateLabel, "");
    lv_obj_set_style_text_color(dateLabel, COLOR_TEXT_MUTED, 0);
    lv_obj_set_style_text_font(dateLabel, FONT_SMALL, 0);
    lv_obj_align(dateLabel, LV_ALIGN_RIGHT_MID, -50, 0);
    g_ui.topbar_date_label = dateLabel;

    // ── Large green status indicator ────────────────────────
    lv_obj_t* statusDot = lv_obj_create(scr);
    lv_obj_set_size(statusDot, 80, 80);
    lv_obj_set_style_bg_color(statusDot, COLOR_SUCCESS, 0);
    lv_obj_set_style_bg_opa(statusDot, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(statusDot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(statusDot, 0, 0);
    lv_obj_align(statusDot, LV_ALIGN_CENTER, 0, -40);
    lv_obj_clear_flag(statusDot, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    // Checkmark inside dot
    lv_obj_t* check = lv_label_create(statusDot);
    lv_label_set_text(check, LV_SYMBOL_OK);
    lv_obj_set_style_text_font(check, FONT_XXLARGE, 0);
    lv_obj_set_style_text_color(check, COLOR_TEXT_PRIMARY, 0);
    lv_obj_center(check);

    // No animations — they cause stack overflow during screen transitions

    // ── DRIVING label ───────────────────────────────────────
    lv_obj_t* label = lv_label_create(scr);
    lv_label_set_text(label, "DRIVING");
    lv_obj_set_style_text_font(label, FONT_XLARGE, 0);
    lv_obj_set_style_text_color(label, COLOR_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_letter_space(label, 3, 0);
    lv_obj_align(label, LV_ALIGN_CENTER, 0, 30);

    // ── Cabin monitoring badge ──────────────────────────────
    lv_obj_t* badge = UIStyle::createCard(scr, 200, 44);
    lv_obj_align(badge, LV_ALIGN_CENTER, 0, 80);
    lv_obj_set_style_bg_color(badge, lv_color_hex(0x0D2818), 0);  // Dark green tint
    lv_obj_set_style_border_color(badge, COLOR_SUCCESS, 0);

    // Small green dot
    lv_obj_t* monDot = lv_obj_create(badge);
    lv_obj_set_size(monDot, 8, 8);
    lv_obj_set_style_bg_color(monDot, COLOR_SUCCESS, 0);
    lv_obj_set_style_radius(monDot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(monDot, 0, 0);
    lv_obj_align(monDot, LV_ALIGN_LEFT_MID, 4, 0);
    lv_obj_clear_flag(monDot, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* monLabel = lv_label_create(badge);
    lv_label_set_text(monLabel, "Cabin monitoring active");
    lv_obj_set_style_text_font(monLabel, FONT_SMALL, 0);
    lv_obj_set_style_text_color(monLabel, COLOR_SUCCESS, 0);
    lv_obj_align(monLabel, LV_ALIGN_LEFT_MID, 18, 0);

    return scr;
}
