// Macro page: a grid of green door tiles, one per macro.
// Single key / media macros act like real keys (hold Vol + to keep raising volume);
// longer macros run once per tap.
#include "ui_pages.h"
#include "ui_theme.h"
#include "ui_config.h"
#include "ui_widgets.h"
#include "macros.h"
#include "air_mouse.h"

static lv_obj_t *grid;
static uint32_t built_version = 0;

static void on_tile(lv_event_t *e) {
  int index = (int)(intptr_t)lv_event_get_user_data(e);
  lv_event_code_t code = lv_event_get_code(e);
  bool hold = macro_is_holdable(index);
  if (code == LV_EVENT_PRESSED) {
    air_freeze(150);
    if (hold) macro_hold_press(index);
  } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
    if (hold) macro_hold_release(index);
  } else if (code == LV_EVENT_CLICKED) {
    if (!hold) macro_run(index);
  }
}

static lv_obj_t *make_tile(lv_obj_t *parent, const String &name, int index) {
  lv_obj_t *t = lv_btn_create(parent);
  lv_obj_set_size(t, 68, 58);
  lv_obj_set_style_radius(t, 16, 0);
  lv_obj_set_style_bg_color(t, COLOR_BUTTON, 0);
  lv_obj_set_style_bg_color(t, COLOR_BUTTON_PRESSED, LV_STATE_PRESSED);
  lv_obj_set_style_border_color(t, COLOR_BORDER, 0);
  lv_obj_set_style_border_width(t, 3, 0);
  lv_obj_set_style_outline_color(t, COLOR_ACCENT, 0);
  lv_obj_set_style_outline_width(t, 1, 0);
  lv_obj_set_style_outline_pad(t, 0, 0);
  lv_obj_set_style_shadow_width(t, 0, 0);
  lv_obj_set_style_pad_all(t, 4, 0);
  lv_obj_set_style_transform_width(t, -2, LV_STATE_PRESSED);
  lv_obj_set_style_transform_height(t, -2, LV_STATE_PRESSED);
  // Vertical drags scroll the grid; horizontal drags on a tile do nothing
  lv_obj_clear_flag(t, LV_OBJ_FLAG_SCROLL_CHAIN_HOR);
  lv_obj_add_event_cb(t, on_tile, LV_EVENT_ALL, (void *)(intptr_t)index);

  lv_obj_t *l = make_label(t, COLOR_TEXT_ON_BUTTON);
  lv_label_set_text(l, name.c_str());
  lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(l, lv_pct(100));
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_center(l);
  return t;
}

static void rebuild() {
  lv_obj_clean(grid);
  std::vector<Macro> list = macros_get_all();
  for (size_t i = 0; i < list.size(); i++) make_tile(grid, list[i].name, i);
  if (list.empty()) {
    lv_obj_t *l = make_label(grid, COLOR_TEXT_SOFT);
    lv_label_set_text(l, TEXT_NO_MACROS);
  }
  built_version = macros_version();
}

void page_macros_build(lv_obj_t *page) {
  make_page_title(page, TITLE_MACROS, 6);

  grid = lv_obj_create(page);
  lv_obj_remove_style_all(grid);
  lv_obj_set_size(grid, 228, 214);
  lv_obj_align(grid, LV_ALIGN_TOP_MID, 0, 44);
  lv_obj_set_style_pad_all(grid, 4, 0);
  lv_obj_set_style_pad_row(grid, 6, 0);
  lv_obj_set_style_pad_column(grid, 6, 0);
  lv_obj_set_flex_flow(grid, LV_FLEX_FLOW_ROW_WRAP);
  lv_obj_set_flex_align(grid, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  lv_obj_set_scroll_dir(grid, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(grid, LV_SCROLLBAR_MODE_ACTIVE);
  rebuild();
}

void page_macros_poll() {
  if (grid && built_version != macros_version()) rebuild();
}
