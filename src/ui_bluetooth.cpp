// Bluetooth panel. Everything that changes the panel's own widgets (a refresh, closing)
// happens in bt_panel_poll(), never inside a widget's event, which may not delete itself.
#include "ui_bluetooth.h"
#include <Arduino.h>
#include "ui_theme.h"
#include "ui_config.h"
#include "ui_widgets.h"
#include "leaf_art.h"
#include "ble_hid.h"

static const uint32_t FORGET_HOLD_MS = 1500;  // hold a computer this long to forget it
static const int MAX_ROWS = 4;

static lv_obj_t *panel, *status, *list, *hint, *pair_lbl;
static uint32_t shown_version;
static int shown_secs = -1;
static bool close_requested;
static uint32_t press_ms;
static bool long_pressed, forgot;

static void request_refresh() { shown_version = 0; }

// The status can take one line or several: the list and hint follow it down
static void relayout() {
  lv_obj_update_layout(panel);
  lv_obj_align_to(list, status, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
  lv_obj_update_layout(panel);
  lv_obj_align_to(hint, list, LV_ALIGN_OUT_BOTTOM_MID, 0, 0);
}

static void on_row(lv_event_t *e) {
  uint8_t num = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
  lv_event_code_t code = lv_event_get_code(e);
  lv_obj_t *row = lv_event_get_target(e);
  if (code == LV_EVENT_PRESSED) {
    press_ms = millis();
    long_pressed = forgot = false;
  } else if (code == LV_EVENT_LONG_PRESSED) {
    long_pressed = true;
    lv_obj_t *l = lv_obj_get_child(row, 0);
    lv_label_set_text(l, "Keep holding to forget");
    lv_obj_set_style_text_color(l, COLOR_TEXT_WARN, 0);
  } else if (code == LV_EVENT_LONG_PRESSED_REPEAT) {
    if (!forgot && millis() - press_ms >= FORGET_HOLD_MS) {
      forgot = true;
      bt_forget(num);
      // The rest of this touch is ignored: the rows move up, and lifting the finger
      // mustn't count as a tap on the computer that slides in under it
      lv_indev_wait_release(lv_indev_get_act());
    }
  } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
    if (long_pressed) request_refresh();  // put the name back (or drop the row)
  } else if (code == LV_EVENT_CLICKED) {
    if (!long_pressed) bt_select(num);
  }
}

static void on_pair(lv_event_t *e) {
  if (bt_pair_seconds_left()) bt_pair_cancel();
  else bt_pair_start();
}

static void on_done(lv_event_t *e) { close_requested = true; }

static void refresh() {
  shown_version = bt_version();
  int secs = shown_secs = bt_pair_seconds_left();
  BtComputer pcs[MAX_ROWS];
  int n = bt_list(pcs, MAX_ROWS);

  if (secs) {
    lv_label_set_text_fmt(status, "Pairing mode: %d s\n\nOn the new computer, add\na Bluetooth device and pick\n\"%s\".", secs, DEVICE_NAME);
  } else if (bt_active()) {
    lv_label_set_text_fmt(status, "Connected: %s %d", LABEL_COMPUTER, bt_active());
  } else if (bt_selected()) {
    lv_label_set_text_fmt(status, "Waiting for %s %d...", LABEL_COMPUTER, bt_selected());
  } else {
    lv_label_set_text(status, n ? "Any paired computer can connect" : "No computers paired yet");
  }
  lv_label_set_text(pair_lbl, secs ? "Cancel" : LABEL_PAIR_NEW);

  lv_obj_clean(list);
  for (int i = 0; i < n && !secs; i++) {
    const BtComputer &c = pcs[i];
    lv_obj_t *l;
    lv_obj_t *row = make_oak_button(list, 196, 32, "", &l);
    lv_label_set_text_fmt(l, "%s %d%s", LABEL_COMPUTER, c.number,
                          c.active ? "  -  in use" : c.selected ? "  -  waiting" : "");
    if (c.selected) {
      lv_obj_set_style_bg_color(row, COLOR_BUTTON, 0);
      lv_obj_set_style_bg_color(row, COLOR_BUTTON_PRESSED, LV_STATE_PRESSED);
      lv_obj_set_style_border_color(row, COLOR_ACTIVE, 0);
      lv_obj_set_style_text_color(l, COLOR_TEXT_ON_BUTTON, 0);
    }
    lv_obj_add_event_cb(row, on_row, LV_EVENT_ALL, (void *)(uintptr_t)c.number);
  }
  if (n && !secs) {
    lv_label_set_text(hint, "Tap to switch. Hold to forget.");
    lv_obj_clear_flag(hint, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(hint, LV_OBJ_FLAG_HIDDEN);
  }
}

void bt_panel_open() {
  if (panel) return;
  close_requested = false;
  panel = lv_obj_create(lv_scr_act());  // on the screen (not the top layer) so "shot" sees it
  lv_obj_remove_style_all(panel);
  lv_obj_set_size(panel, LV_HOR_RES, LV_VER_RES);
  lv_obj_set_style_bg_opa(panel, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(panel, COLOR_BG_TOP, 0);
  lv_obj_set_style_bg_grad_color(panel, COLOR_BG_BOTTOM, 0);
  lv_obj_set_style_bg_grad_dir(panel, LV_GRAD_DIR_VER, 0);
  lv_obj_clear_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
  add_corner_sprigs(panel);
  make_page_title(panel, TITLE_BLUETOOTH, 6, false);

  status = make_label(panel, COLOR_TEXT);
  lv_obj_set_width(status, 220);
  lv_label_set_long_mode(status, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_align(status, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(status, LV_ALIGN_TOP_MID, 0, 42);

  list = lv_obj_create(panel);
  lv_obj_remove_style_all(list);
  lv_obj_set_size(list, 220, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(list, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_row(list, 6, 0);
  lv_obj_set_style_pad_bottom(list, 6, 0);
  lv_obj_clear_flag(list, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_clear_flag(list, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_align(list, LV_ALIGN_TOP_MID, 0, 66);

  hint = make_label(panel, COLOR_TEXT_SOFT);
  lv_obj_align_to(hint, list, LV_ALIGN_OUT_BOTTOM_MID, 0, 0);

  lv_obj_t *pair = make_oak_button(panel, 104, 30, "", &pair_lbl);
  lv_obj_align(pair, LV_ALIGN_TOP_MID, -50, 218);
  lv_obj_add_event_cb(pair, on_pair, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *done = make_oak_button(panel, 80, 30, LABEL_DONE);
  lv_obj_align(done, LV_ALIGN_TOP_MID, 56, 218);
  lv_obj_add_event_cb(done, on_done, LV_EVENT_CLICKED, nullptr);

  refresh();
  relayout();
  Serial.println("[ui] Bluetooth panel open");
}

void bt_panel_close() {
  if (!panel) return;
  lv_obj_del(panel);
  panel = nullptr;
  shown_secs = -1;
  Serial.println("[ui] Bluetooth panel closed");
}

bool bt_panel_is_open() { return panel != nullptr; }

void bt_panel_poll() {
  if (!panel) return;
  if (close_requested) {
    bt_pair_cancel();  // leaving the panel ends pairing mode
    bt_panel_close();
    return;
  }
  lv_indev_t *indev = lv_indev_get_next(nullptr);
  if (indev && indev->proc.state == LV_INDEV_STATE_PRESSED) return;  // never move rows under a finger
  if (shown_version != bt_version() || shown_secs != bt_pair_seconds_left()) {
    refresh();
    relayout();
  }
}
