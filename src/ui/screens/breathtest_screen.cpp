// ============================================================
// AlcoLock v1.0 — Breath Test Screen
// ============================================================
//
// Centered circular arc progress indicator that fills as the
// user blows into the sensor.  "Blow into sensor" prompt.
//
// ============================================================
#include "screens.h"
#include "../styles.h"

lv_obj_t* screen_breathtest_create()
{
    lv_obj_t* scr = lv_obj_create(NULL);
    UIStyle::applyScreenBg(scr);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    // ── Title ───────────────────────────────────────────────
    lv_obj_t* title = lv_label_create(scr);
    lv_label_set_text(title, "BREATH TEST");
    lv_obj_set_style_text_font(title, FONT_LARGE, 0);
    lv_obj_set_style_text_color(title, COLOR_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_letter_space(title, 2, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    // ── Circular progress arc ───────────────────────────────
    lv_obj_t* arc = lv_arc_create(scr);
    lv_obj_set_size(arc, 160, 160);
    lv_arc_set_rotation(arc, 270);
    lv_arc_set_bg_angles(arc, 0, 360);
    lv_arc_set_range(arc, 0, 100);
    lv_arc_set_value(arc, 0);

    // Style: background track
    lv_obj_set_style_arc_color(arc, COLOR_BG_CARD, LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc, 10, LV_PART_MAIN);

    // Style: progress indicator
    lv_obj_set_style_arc_color(arc, COLOR_PRIMARY, LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(arc, 10, LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(arc, true, LV_PART_INDICATOR);

    // Hide knob
    lv_obj_set_style_bg_opa(arc, LV_OPA_TRANSP, LV_PART_KNOB);
    lv_obj_set_style_pad_all(arc, 0, LV_PART_KNOB);

    lv_obj_clear_flag(arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_align(arc, LV_ALIGN_CENTER, 0, -10);
    g_ui.test_arc = arc;

    // ── Percentage label inside arc ─────────────────────────
    lv_obj_t* pctLabel = lv_label_create(scr);
    lv_label_set_text(pctLabel, "0%");
    lv_obj_set_style_text_font(pctLabel, FONT_XXLARGE, 0);
    lv_obj_set_style_text_color(pctLabel, COLOR_TEXT_PRIMARY, 0);
    lv_obj_align(pctLabel, LV_ALIGN_CENTER, 0, -14);
    g_ui.test_progress_label = pctLabel;

    // ── Prompt text ─────────────────────────────────────────
    lv_obj_t* prompt = lv_label_create(scr);
    lv_label_set_text(prompt, "Blow into sensor");
    lv_obj_set_style_text_font(prompt, FONT_MEDIUM, 0);
    lv_obj_set_style_text_color(prompt, COLOR_TEXT_SECONDARY, 0);
    lv_obj_align(prompt, LV_ALIGN_CENTER, 0, 85);

    // Blinking prompt animation
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, prompt);
    lv_anim_set_values(&a, LV_OPA_30, LV_OPA_COVER);
    lv_anim_set_time(&a, 700);
    lv_anim_set_playback_time(&a, 700);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_exec_cb(&a, [](void* obj, int32_t val) {
        lv_obj_set_style_opa((lv_obj_t*)obj, (lv_opa_t)val, 0);
    });
    lv_anim_start(&a);

    // ── Sampling indicator dots ─────────────────────────────
    lv_obj_t* dots = lv_label_create(scr);
    lv_label_set_text(dots, "● ● ●");
    lv_obj_set_style_text_font(dots, FONT_SMALL, 0);
    lv_obj_set_style_text_color(dots, COLOR_PRIMARY, 0);
    lv_obj_align(dots, LV_ALIGN_CENTER, 0, 110);

    return scr;
}
