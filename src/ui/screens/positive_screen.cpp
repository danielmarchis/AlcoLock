// ============================================================
// AlcoLock v1.0 — Positive Result Screen (Alcohol Detected)
// ============================================================
//
// Emergency / warning visual style.
// Flashing red border, warning triangle, countdown to pullover.
//
// ============================================================
#include "screens.h"
#include "../styles.h"
#include <stdio.h>

lv_obj_t* screen_positive_create(float alcoholMgL)
{
    lv_obj_t* scr = lv_obj_create(NULL);
    UIStyle::applyScreenBg(scr);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    // ── Flashing red border overlay ─────────────────────────
    lv_obj_t* border = lv_obj_create(scr);
    lv_obj_set_size(border, 240, 320);
    lv_obj_set_style_bg_opa(border, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_color(border, COLOR_DANGER, 0);
    lv_obj_set_style_border_width(border, 4, 0);
    lv_obj_set_style_radius(border, 0, 0);
    lv_obj_align(border, LV_ALIGN_CENTER, 0, 0);
    lv_obj_clear_flag(border, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    // Flash animation on border
    lv_anim_t borderAnim;
    lv_anim_init(&borderAnim);
    lv_anim_set_var(&borderAnim, border);
    lv_anim_set_values(&borderAnim, LV_OPA_20, LV_OPA_COVER);
    lv_anim_set_time(&borderAnim, 500);
    lv_anim_set_playback_time(&borderAnim, 500);
    lv_anim_set_repeat_count(&borderAnim, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_exec_cb(&borderAnim, [](void* obj, int32_t val) {
        lv_obj_set_style_border_opa((lv_obj_t*)obj, (lv_opa_t)val, 0);
    });
    lv_anim_start(&borderAnim);

    // ── Warning triangle icon ───────────────────────────────
    // TODO: insert warning triangle icon asset
    lv_obj_t* warnIcon = lv_label_create(scr);
    lv_label_set_text(warnIcon, LV_SYMBOL_WARNING);
    lv_obj_set_style_text_font(warnIcon, FONT_HERO, 0);
    lv_obj_set_style_text_color(warnIcon, COLOR_DANGER, 0);
    lv_obj_align(warnIcon, LV_ALIGN_CENTER, 0, -80);

    // ── ALCOHOL DETECTED ────────────────────────────────────
    lv_obj_t* title = lv_label_create(scr);
    lv_label_set_text(title, "ALCOHOL DETECTED");
    lv_obj_set_style_text_font(title, FONT_LARGE, 0);
    lv_obj_set_style_text_color(title, COLOR_DANGER, 0);
    lv_obj_set_style_text_letter_space(title, 1, 0);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -30);

    // ── Alcohol reading ─────────────────────────────────────
    char readingBuf[32];
    snprintf(readingBuf, sizeof(readingBuf), "%.3f mg/L", alcoholMgL);
    lv_obj_t* reading = lv_label_create(scr);
    lv_label_set_text(reading, readingBuf);
    lv_obj_set_style_text_font(reading, FONT_XXLARGE, 0);
    lv_obj_set_style_text_color(reading, COLOR_WARNING, 0);
    lv_obj_align(reading, LV_ALIGN_CENTER, 0, 5);

    // ── Evidence sent notice ────────────────────────────────
    lv_obj_t* notice = lv_label_create(scr);
    lv_label_set_text(notice, "Test evidence sent to dispatch");
    lv_obj_set_style_text_font(notice, FONT_SMALL, 0);
    lv_obj_set_style_text_color(notice, COLOR_TEXT_MUTED, 0);
    lv_obj_align(notice, LV_ALIGN_CENTER, 0, 40);

    // ── Divider line ────────────────────────────────────────
    static lv_point_t linePoints[] = { {40, 0}, {200, 0} };
    lv_obj_t* line = lv_line_create(scr);
    lv_line_set_points(line, linePoints, 2);
    lv_obj_set_style_line_color(line, COLOR_BORDER, 0);
    lv_obj_set_style_line_width(line, 1, 0);
    lv_obj_align(line, LV_ALIGN_CENTER, 0, 60);

    // ── Pull over timer ─────────────────────────────────────
    lv_obj_t* timerCaption = lv_label_create(scr);
    lv_label_set_text(timerCaption, "Time to pull over:");
    lv_obj_set_style_text_font(timerCaption, FONT_NORMAL, 0);
    lv_obj_set_style_text_color(timerCaption, COLOR_TEXT_SECONDARY, 0);
    lv_obj_align(timerCaption, LV_ALIGN_CENTER, 0, 78);

    lv_obj_t* timerLabel = lv_label_create(scr);
    lv_label_set_text(timerLabel, "02:00");
    lv_obj_set_style_text_font(timerLabel, FONT_TITLE, 0);
    lv_obj_set_style_text_color(timerLabel, COLOR_TEXT_PRIMARY, 0);
    lv_obj_align(timerLabel, LV_ALIGN_CENTER, 0, 110);
    g_ui.positive_timer_label = timerLabel;

    return scr;
}
