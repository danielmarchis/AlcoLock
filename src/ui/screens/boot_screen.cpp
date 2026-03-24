// ============================================================
// AlcoLock v1.0 — Boot Splash Screen
// ============================================================
//
// Design: Clean dark screen with centered logo + product name
// Similar to a modern BIOS/laptop boot splash.
//
// ============================================================
#include "screens.h"
#include "../styles.h"

lv_obj_t* screen_boot_create()
{
    lv_obj_t* scr = lv_obj_create(NULL);
    UIStyle::applyScreenBg(scr);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    // ── Logo placeholder ────────────────────────────────────
    // TODO: insert logo asset (e.g., 64×64 PNG of a shield/lock icon)
    // For now, we create a symbolic lock shape using LVGL

    // Shield outline using an arc
    lv_obj_t* shield = lv_arc_create(scr);
    lv_obj_set_size(shield, 80, 80);
    lv_arc_set_rotation(shield, 180);
    lv_arc_set_bg_angles(shield, 0, 180);
    lv_arc_set_value(shield, 100);
    lv_obj_set_style_arc_color(shield, COLOR_PRIMARY, LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(shield, 4, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(shield, lv_color_hex(0x21262D), LV_PART_MAIN);
    lv_obj_set_style_arc_width(shield, 0, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(shield, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(shield, 0, 0);
    lv_obj_clear_flag(shield, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_align(shield, LV_ALIGN_CENTER, 0, -50);

    // Lock body (small rectangle below arc)
    lv_obj_t* lockBody = lv_obj_create(scr);
    lv_obj_set_size(lockBody, 50, 36);
    lv_obj_set_style_bg_color(lockBody, COLOR_PRIMARY, 0);
    lv_obj_set_style_bg_opa(lockBody, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(lockBody, 6, 0);
    lv_obj_set_style_border_width(lockBody, 0, 0);
    lv_obj_clear_flag(lockBody, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(lockBody, LV_ALIGN_CENTER, 0, -20);

    // ── Product name ────────────────────────────────────────
    lv_obj_t* title = lv_label_create(scr);
    lv_label_set_text(title, "ALCOLOCK");
    lv_obj_set_style_text_font(title, FONT_TITLE, 0);
    lv_obj_set_style_text_color(title, COLOR_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_letter_space(title, 6, 0);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, 30);

    // ── Version ─────────────────────────────────────────────
    lv_obj_t* ver = lv_label_create(scr);
    lv_label_set_text(ver, "v1.0");
    lv_obj_set_style_text_font(ver, FONT_NORMAL, 0);
    lv_obj_set_style_text_color(ver, COLOR_TEXT_SECONDARY, 0);
    lv_obj_align(ver, LV_ALIGN_CENTER, 0, 60);

    // ── Loading spinner ─────────────────────────────────────
    lv_obj_t* spinner = lv_spinner_create(scr, 1200, 60);
    lv_obj_set_size(spinner, 32, 32);
    lv_obj_set_style_arc_color(spinner, COLOR_PRIMARY, LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(spinner, 3, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(spinner, COLOR_TEXT_MUTED, LV_PART_MAIN);
    lv_obj_set_style_arc_width(spinner, 3, LV_PART_MAIN);
    lv_obj_align(spinner, LV_ALIGN_CENTER, 0, 100);

    // ── Initializing text ───────────────────────────────────
    lv_obj_t* initText = lv_label_create(scr);
    lv_label_set_text(initText, "Initializing system...");
    lv_obj_set_style_text_font(initText, FONT_SMALL, 0);
    lv_obj_set_style_text_color(initText, COLOR_TEXT_MUTED, 0);
    lv_obj_align(initText, LV_ALIGN_CENTER, 0, 130);

    // Title is immediately visible (no fade delay — important for boot)
    // The spinner already provides visual activity indication.

    return scr;
}
