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

// Tiles whose macro is a single key or media key are "holdable": the key stays down
// while the finger does (hold Vol + to keep turning it up). The key goes down only
// once the finger has rested HOLD_DELAY_MS within HOLD_SLOP_PX of where it landed, so
// swiping or dragging across the tiles never sends one; a quicker tap still sends one
// keypress. A tap counts only if the finger lifts on the same tile.
// Once LVGL starts a scroll it stops telling the tile anything, so a timer watches the
// finger and lets go of the key the moment a swipe takes over.
static const uint32_t HOLD_DELAY_MS = 120;
static const int HOLD_SLOP_PX = 8;
static lv_point_t s_hold_at;
static lv_obj_t *s_hold_tile;
static int s_hold_index;
static enum { HOLD_IDLE, HOLD_WAITING, HOLD_DOWN } s_hold;
static uint32_t s_hold_since;
static lv_timer_t *s_hold_timer;

static void hold_end() {
  if (s_hold == HOLD_DOWN) macro_hold_release(s_hold_index);
  s_hold = HOLD_IDLE;
  s_hold_tile = nullptr;
  if (s_hold_timer) {
    lv_timer_del(s_hold_timer);
    s_hold_timer = nullptr;
  }
}

static void hold_watch(lv_timer_t *t) {
  lv_indev_t *indev = lv_indev_get_next(nullptr);
  bool still = indev && indev->proc.state == LV_INDEV_STATE_PRESSED &&
               indev->proc.types.pointer.act_obj == s_hold_tile && !lv_indev_get_scroll_obj(indev);
  if (!still) {
    hold_end();
    return;
  }
  lv_point_t p;
  lv_indev_get_point(indev, &p);
  bool moved = abs(p.x - s_hold_at.x) > HOLD_SLOP_PX || abs(p.y - s_hold_at.y) > HOLD_SLOP_PX;
  if (s_hold == HOLD_WAITING && moved) {
    hold_end();  // a drag, not a press
  } else if (s_hold == HOLD_WAITING && millis() - s_hold_since >= HOLD_DELAY_MS) {
    s_hold = HOLD_DOWN;
    macro_hold_press(s_hold_index);
  }
}

static void on_tile(lv_event_t *e) {
  int index = (int)(intptr_t)lv_event_get_user_data(e);
  lv_event_code_t code = lv_event_get_code(e);
  bool hold = macro_is_holdable(index);
  if (code == LV_EVENT_PRESSED) {
    air_freeze(150);
    if (!hold) return;
    hold_end();
    s_hold_tile = lv_event_get_target(e);
    s_hold_index = index;
    s_hold = HOLD_WAITING;
    s_hold_since = millis();
    lv_indev_get_point(lv_indev_get_act(), &s_hold_at);
    s_hold_timer = lv_timer_create(hold_watch, 15, nullptr);
  } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
    // A quick tap is still HOLD_WAITING here, and CLICKED (which follows) sends it
    if (hold && s_hold == HOLD_DOWN) hold_end();
  } else if (code == LV_EVENT_CLICKED) {
    lv_point_t p;
    lv_indev_get_point(lv_indev_get_act(), &p);
    if (!_lv_area_is_point_on(&lv_event_get_target(e)->coords, &p, 0)) {
      hold_end();  // lifted somewhere else: a drag, not a tap
      return;
    }
    if (!hold) macro_run(index);
    else if (s_hold == HOLD_WAITING) {
      hold_end();
      macro_run(index);
    }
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
  // Up/down drags scroll the grid; sideways swipes turn the page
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
  hold_end();  // its tile is about to go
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
  hold_end();  // the screen is being rebuilt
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
