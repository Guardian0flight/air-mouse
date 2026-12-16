// D-pad page: a swipe pad for arrows / OK, plus Back (Esc) and Menu buttons.
//   swipe        -> one arrow key in that direction
//   keep dragging-> another arrow for every STEP_PX moved (step through lists)
//   swipe + hold -> arrow repeats until you lift your finger
//   tap          -> Enter (OK)
#include "ui_pages.h"
#include "ui_theme.h"
#include "ui_config.h"
#include "ui_widgets.h"
#include "ble_hid.h"
#include "air_mouse.h"
#include <Arduino.h>
#include <stdlib.h>

// HID keyboard usage codes
static const uint8_t KEY_ENTER = 0x28;
static const uint8_t KEY_ESC = 0x29;
static const uint8_t KEY_RIGHT = 0x4F;
static const uint8_t KEY_LEFT = 0x50;
static const uint8_t KEY_DOWN = 0x51;
static const uint8_t KEY_UP = 0x52;
static const uint8_t KEY_MENU = 0x65;  // "Application" key: context menu

// Swipe tuning
static const int STEP_PX = 32;            // finger travel per arrow
static const int TAP_MAX_PX = 14;         // moved less than this = tap
static const uint32_t TAP_MAX_MS = 450;   // held longer than this = not a tap
static const uint32_t REPEAT_DELAY_MS = 450;
static const uint32_t REPEAT_EVERY_MS = 130;

static lv_obj_t *pad_label;
static lv_obj_t *pad;
static lv_timer_t *label_reset_timer;

static lv_point_t start_pt, anchor_pt;
static uint32_t press_ms, last_key_ms;
static uint8_t last_dir_key;  // 0 = no swipe yet in this touch
static int max_travel;
static bool repeating;  // finger is resting after a swipe and the arrow is auto-repeating

static const char *symbol_for(uint8_t key) {
  switch (key) {
    case KEY_UP: return LV_SYMBOL_UP;
    case KEY_DOWN: return LV_SYMBOL_DOWN;
    case KEY_LEFT: return LV_SYMBOL_LEFT;
    case KEY_RIGHT: return LV_SYMBOL_RIGHT;
    default: return LABEL_DPAD_CENTRE;
  }
}

static void reset_label(lv_timer_t *t) {
  lv_label_set_text(pad_label, LABEL_DPAD_CENTRE);
  lv_obj_set_style_text_color(pad_label, COLOR_TEXT_SOFT, 0);
  lv_timer_pause(t);
}

static void send(uint8_t key) {
  air_freeze(150);
  key_tap(0, key);
  last_key_ms = millis();
  Serial.printf("[pad] key 0x%02X\n", key);
  // Show what was sent in the middle of the pad for a moment
  lv_label_set_text(pad_label, symbol_for(key));
  lv_obj_set_style_text_color(pad_label, COLOR_TITLE, 0);
  lv_timer_reset(label_reset_timer);
  lv_timer_resume(label_reset_timer);
}

static void on_pad(lv_event_t *e) {
  lv_event_code_t code = lv_event_get_code(e);
  lv_indev_t *indev = lv_indev_get_act();
  if (!indev) return;
  lv_point_t p;
  lv_indev_get_point(indev, &p);

  if (code == LV_EVENT_PRESSED) {
    start_pt = anchor_pt = p;
    press_ms = millis();
    last_dir_key = 0;
    max_travel = 0;
    repeating = false;
  } else if (code == LV_EVENT_PRESSING) {
    int tx = abs(p.x - start_pt.x), ty = abs(p.y - start_pt.y);
    if (tx > max_travel) max_travel = tx;
    if (ty > max_travel) max_travel = ty;

    int dx = p.x - anchor_pt.x, dy = p.y - anchor_pt.y;
    if (abs(dx) >= STEP_PX || abs(dy) >= STEP_PX) {
      uint8_t key = abs(dx) > abs(dy) ? (dx > 0 ? KEY_RIGHT : KEY_LEFT)
                                      : (dy > 0 ? KEY_DOWN : KEY_UP);
      send(key);
      last_dir_key = key;
      anchor_pt = p;
      repeating = false;
    } else if (last_dir_key) {
      // Finger resting after a swipe: auto-repeat that direction
      uint32_t idle = millis() - last_key_ms;
      if (idle >= (repeating ? REPEAT_EVERY_MS : REPEAT_DELAY_MS)) {
        repeating = true;
        send(last_dir_key);
      }
    }
  } else if (code == LV_EVENT_RELEASED) {
    if (!last_dir_key && max_travel < TAP_MAX_PX && millis() - press_ms < TAP_MAX_MS) {
      send(KEY_ENTER);
    }
  }
}

static void on_key_button(lv_event_t *e) {
  uint8_t key = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
  lv_event_code_t code = lv_event_get_code(e);
  if (code == LV_EVENT_PRESSED) {
    air_freeze(150);
    key_press(0, key);
  } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
    key_release_all();
  }
}

static void make_key_button(lv_obj_t *page, const char *text, lv_align_t align, lv_coord_t x,
                            uint8_t key) {
  lv_obj_t *b = make_oak_button(page, 58, 30, text);
  lv_obj_align(b, align, x, -22);
  lv_obj_add_event_cb(b, on_key_button, LV_EVENT_ALL, (void *)(uintptr_t)key);
  lv_obj_clear_flag(b, LV_OBJ_FLAG_SCROLL_CHAIN);
}

static void edge_hint(lv_obj_t *parent, const char *symbol, lv_align_t align, lv_coord_t x,
                      lv_coord_t y) {
  lv_obj_t *l = make_label(parent, COLOR_ACCENT);
  lv_label_set_text(l, symbol);
  lv_obj_align(l, align, x, y);
}

void page_dpad_build(lv_obj_t *page) {
  make_page_title(page, TITLE_DPAD, 6);

  // The swipe pad: parchment panel in an oak frame. It owns its touches, so
  // swiping on it never switches pages.
  pad = lv_obj_create(page);
  lv_obj_set_size(pad, 204, 174);
  lv_obj_align(pad, LV_ALIGN_TOP_MID, 0, 46);
  lv_obj_set_style_bg_color(pad, COLOR_PANEL, 0);
  lv_obj_set_style_border_color(pad, COLOR_BORDER, 0);
  lv_obj_set_style_border_color(pad, COLOR_ACTIVE, LV_STATE_PRESSED);
  lv_obj_set_style_border_width(pad, 3, 0);
  lv_obj_set_style_radius(pad, 24, 0);
  lv_obj_set_style_pad_all(pad, 0, 0);
  lv_obj_clear_flag(pad, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_clear_flag(pad, LV_OBJ_FLAG_SCROLL_CHAIN);
  lv_obj_add_flag(pad, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(pad, on_pad, LV_EVENT_ALL, nullptr);

  edge_hint(pad, LV_SYMBOL_UP, LV_ALIGN_TOP_MID, 0, 8);
  edge_hint(pad, LV_SYMBOL_DOWN, LV_ALIGN_BOTTOM_MID, 0, -8);
  edge_hint(pad, LV_SYMBOL_LEFT, LV_ALIGN_LEFT_MID, 10, 0);
  edge_hint(pad, LV_SYMBOL_RIGHT, LV_ALIGN_RIGHT_MID, -10, 0);

  pad_label = make_label(pad, COLOR_TEXT_SOFT);
  lv_label_set_text(pad_label, LABEL_DPAD_CENTRE);
  lv_obj_set_style_text_font(pad_label, &lv_font_montserrat_28, 0);
  lv_obj_center(pad_label);

  if (label_reset_timer) lv_timer_del(label_reset_timer);  // from an earlier build of the screen
  label_reset_timer = lv_timer_create(reset_label, 220, nullptr);
  lv_timer_pause(label_reset_timer);

  make_key_button(page, LABEL_DPAD_BACK, LV_ALIGN_BOTTOM_LEFT, 18, KEY_ESC);
  make_key_button(page, LABEL_DPAD_MENU, LV_ALIGN_BOTTOM_RIGHT, -18, KEY_MENU);
}
