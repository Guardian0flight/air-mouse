// Shared Shire-themed widgets used by every page.
#pragma once
#include <lvgl.h>

lv_obj_t *make_label(lv_obj_t *parent, lv_color_t color);

// Round green hobbit-hole door. With no caption it gets a brass knob in the middle.
lv_obj_t *make_round_door(lv_obj_t *parent, lv_coord_t size, const char *caption = nullptr);

// Oak-framed pill button (toggles and small controls).
lv_obj_t *make_oak_button(lv_obj_t *parent, lv_coord_t w, lv_coord_t h, const char *text,
                          lv_obj_t **label_out = nullptr);

void make_gold_rule(lv_obj_t *parent, lv_coord_t width, lv_coord_t y);

// Page title with a connection lamp to its left (lamp = false: no lamp, for panels that
// get deleted, since lamps are kept for set_title_lamps()).
lv_obj_t *make_page_title(lv_obj_t *parent, const char *text, lv_coord_t y, bool lamp = true);

// Recolors every lamp made by make_page_title.
void set_title_lamps(bool connected);

// Forget widgets kept for later updates (call before the screen is rebuilt).
void ui_widgets_reset();
