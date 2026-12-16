#include "ui_widgets.h"
#include "ui_theme.h"
#include "leaf_art.h"

static const int MAX_LAMPS = 4;
static lv_obj_t *lamps[MAX_LAMPS];
static int lamp_count = 0;
static bool lamps_connected = false;

void ui_widgets_reset() { lamp_count = 0; }

lv_obj_t *make_label(lv_obj_t *parent, lv_color_t color) {
  lv_obj_t *l = lv_label_create(parent);
  lv_obj_set_style_text_color(l, color, 0);
  return l;
}

lv_obj_t *make_round_door(lv_obj_t *parent, lv_coord_t size, const char *caption) {
  lv_obj_t *door = lv_btn_create(parent);
  lv_obj_set_size(door, size, size);
  lv_obj_set_style_radius(door, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(door, COLOR_BUTTON, 0);
  lv_obj_set_style_bg_color(door, COLOR_BUTTON_PRESSED, LV_STATE_PRESSED);
  lv_obj_set_style_border_color(door, COLOR_BORDER, 0);
  lv_obj_set_style_border_width(door, 4, 0);
  lv_obj_set_style_outline_color(door, COLOR_ACCENT, 0);
  lv_obj_set_style_outline_width(door, 2, 0);
  lv_obj_set_style_outline_pad(door, 0, 0);
  lv_obj_set_style_shadow_width(door, 0, 0);
  lv_obj_set_style_transform_width(door, -3, LV_STATE_PRESSED);  // "pushed in"
  lv_obj_set_style_transform_height(door, -3, LV_STATE_PRESSED);

  if (caption) {
    lv_obj_t *l = make_label(door, COLOR_DOOR_CAPTION);
    lv_label_set_text(l, caption);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_20, 0);
    lv_obj_center(l);
  } else {
    // A leaf brooch pinned to the door, in place of a knob
    lv_obj_t *knob = lv_img_create(door);
    lv_img_set_src(knob, brooch_knob_src());
    lv_img_set_pivot(knob, 13, 7);
    lv_img_set_angle(knob, -450);
    lv_img_set_antialias(knob, true);
    lv_obj_clear_flag(knob, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_center(knob);
  }
  return door;
}

lv_obj_t *make_oak_button(lv_obj_t *parent, lv_coord_t w, lv_coord_t h, const char *text,
                          lv_obj_t **label_out) {
  lv_obj_t *b = lv_btn_create(parent);
  lv_obj_set_size(b, w, h);
  lv_obj_set_style_radius(b, h / 2, 0);
  lv_obj_set_style_bg_color(b, COLOR_PANEL, 0);
  lv_obj_set_style_bg_color(b, COLOR_PANEL_PRESSED, LV_STATE_PRESSED);
  lv_obj_set_style_border_color(b, COLOR_BORDER, 0);
  lv_obj_set_style_border_width(b, 2, 0);
  lv_obj_set_style_shadow_width(b, 0, 0);
  lv_obj_set_style_pad_all(b, 0, 0);
  lv_obj_t *l = make_label(b, COLOR_TEXT);
  lv_label_set_text(l, text);
  lv_obj_center(l);
  if (label_out) *label_out = l;
  return b;
}

void make_gold_rule(lv_obj_t *parent, lv_coord_t width, lv_coord_t y) {
  lv_obj_t *rule = lv_obj_create(parent);
  lv_obj_set_size(rule, width, 2);
  lv_obj_set_style_bg_color(rule, COLOR_ACCENT, 0);
  lv_obj_set_style_border_width(rule, 0, 0);
  lv_obj_set_style_radius(rule, 0, 0);
  lv_obj_align(rule, LV_ALIGN_TOP_MID, 0, y);
}

lv_obj_t *make_page_title(lv_obj_t *parent, const char *text, lv_coord_t y, bool with_lamp) {
  lv_obj_t *row = lv_obj_create(parent);
  lv_obj_remove_style_all(row);
  lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(row, 8, 0);
  lv_obj_align(row, LV_ALIGN_TOP_MID, 0, y);
  lv_obj_clear_flag(row, LV_OBJ_FLAG_CLICKABLE);

  // Connection lamp: a little leaf brooch, green when connected, amber when waiting
  if (with_lamp) {
    lv_obj_t *lamp = lv_img_create(row);
    lv_img_set_src(lamp, brooch_small_src(lamps_connected));
    lv_obj_clear_flag(lamp, LV_OBJ_FLAG_CLICKABLE);
    if (lamp_count < MAX_LAMPS) lamps[lamp_count++] = lamp;
  }

  lv_obj_t *t = make_label(row, COLOR_TITLE);
  lv_label_set_text(t, text);
  lv_obj_set_style_text_font(t, &lv_font_montserrat_28, 0);
  return row;
}

void set_title_lamps(bool connected) {
  lamps_connected = connected;
  for (int i = 0; i < lamp_count; i++) {
    lv_img_set_src(lamps[i], brooch_small_src(connected));
  }
}
