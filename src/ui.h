#pragma once
#include <lvgl.h>

// Builds the main remote screen (Shire theme).
void ui_build();

// Refresh status; call a few times a second. Cheap when nothing changed.
void ui_set_connected(bool connected);
void ui_set_battery(int percent, bool low);
void ui_set_air(bool on, bool calibrated);
void ui_refresh_speed();

// Call a few times a second: picks up changes such as edited macros.
void ui_poll();

// Jump to a page (0 = Mouse). Used by the "page" serial command.
void ui_show_page(int index);

// Sends the current screen over USB serial as hex RGB565 ("shot" command).
void ui_screenshot();

// Wrap-around as if swiped past an end page (dir -1: last -> first, +1: first -> last).
void ui_wrap(int dir);
