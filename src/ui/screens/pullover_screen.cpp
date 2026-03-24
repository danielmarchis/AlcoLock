// ============================================================
// AlcoLock v1.0 — Pullover Warning Screen
// ============================================================
//
// Urgent warning design with large countdown timer.
// Circular arc drains as time runs out.
//
// ============================================================
#include "screens.h"
#include "../styles.h"
#include "../../config.h"

lv_obj_t* screen_pullover_create()
{
    lv_obj_t* scr = lv_obj_create(NULL);

    // Dark red-tinted background for urgency
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x1A0505), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    // ── Flashing red border ─────────────────────────────────
    lv_obj_t* border = lv_obj_create(scr);
    lv_obj_set_size(border, 240, 320);
    lv_obj_set_style_bg_opa(border, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_color(border, COLOR_DANGER, 0);
    lv_obj_set_style_border_width(border, 3, 0);
    lv_obj_set_style_radius(border, 0, 0);
    lv_obj_align(border, LV_ALIGN_CENTER, 0, 0);
    lv_obj_clear_flag(border, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    lv_anim_t bAnim;
    lv_anim_init(&bAnim);
    lv_anim_set_var(&bAnim, border);
    lv_anim_set_values(&bAnim, LV_OPA_20, LV_OPA_COVER);
    lv_anim_set_time(&bAnim, 400);
    lv_anim_set_playback_time(&bAnim, 400);
    lv_anim_set_repeat_count(&bAnim, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_exec_cb(&bAnim, [](void* obj, int32_t val) {
        lv_obj_set_style_border_opa((lv_obj_t*)obj, (lv_opa_t)val, 0);
    });
    lv_anim_start(&bAnim);

    // ── Warning icon ────────────────────────────────────────
    lv_obj_t* warnIcon = lv_label_create(scr);
    lv_label_set_text(warnIcon, LV_SYMBOL_WARNING);
    lv_obj_set_style_text_font(warnIcon, FONT_TITLE, 0);
    lv_obj_set_style_text_color(warnIcon, COLOR_WARNING, 0);
    lv_obj_align(warnIcon, LV_ALIGN_TOP_MID, 0, 20);

    // ── PULL OVER text ──────────────────────────────────────
    lv_obj_t* title = lv_label_create(scr);
    lv_label_set_text(title, "PULL OVER SAFELY");
    lv_obj_set_style_text_font(title, FONT_LARGE, 0);
    lv_obj_set_style_text_color(title, COLOR_DANGER, 0);
    lv_obj_set_style_text_letter_space(title, 1, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 60);

    // ── Countdown arc ───────────────────────────────────────
    lv_obj_t* arc = lv_arc_create(scr);
    lv_obj_set_size(arc, 140, 140);
    lv_arc_set_rotation(arc, 270);
    lv_arc_set_bg_angles(arc, 0, 360);
    lv_arc_set_range(arc, 0, PULLOVER_TIME_SEC);
    lv_arc_set_value(arc, PULLOVER_TIME_SEC);

    lv_obj_set_style_arc_color(arc, lv_color_hex(0x2D0A0A), LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc, 8, LV_PART_MAIN);
    lv_obj_set_style_arc_color(arc, COLOR_DANGER, LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(arc, 8, LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(arc, true, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(arc, LV_OPA_TRANSP, LV_PART_KNOB);
    lv_obj_set_style_pad_all(arc, 0, LV_PART_KNOB);
    lv_obj_clear_flag(arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_align(arc, LV_ALIGN_CENTER, 0, 10);
    g_ui.pullover_arc = arc;

    // ── Timer label inside arc ──────────────────────────────
    lv_obj_t* timerLabel = lv_label_create(scr);
    lv_label_set_text(timerLabel, "02:00");
    lv_obj_set_style_text_font(timerLabel, FONT_XXLARGE, 0);
    lv_obj_set_style_text_color(timerLabel, COLOR_TEXT_PRIMARY, 0);
    lv_obj_align(timerLabel, LV_ALIGN_CENTER, 0, 6);
    g_ui.pullover_timer_label = timerLabel;

    // ── Instruction text ────────────────────────────────────
    lv_obj_t* instr = lv_label_create(scr);
    lv_label_set_text(instr, "Engine will lock when\ntimer expires");
    lv_obj_set_style_text_font(instr, FONT_SMALL, 0);
    lv_obj_set_style_text_color(instr, COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_align(instr, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(instr, LV_ALIGN_BOTTOM_MID, 0, -30);

    return scr;
}
