#pragma once
#include <lvgl.h>
#include "ui_theme.h"

// Builds the main remote screen (Shire theme).
void ui_build();

// Refresh status; call a few times a second. Cheap when nothing changed.
void ui_set_connected(bool connected);
void ui_set_battery(int percent, bool low);
void ui_set_air(bool on, bool calibrated);
void ui_refresh_speed();

// Call a few times a second: picks up changes such as edited macros.
void ui_poll();

// Redraws the whole screen in another palette, staying on the same page. Returns false
// (try again shortly) if a page slide is under way.
bool ui_set_palette(const UiPalette *pal);

// Jump to a page (0 = Mouse). Used by the "page" serial command.
void ui_show_page(int index);
int ui_current_page();

// Sends the current screen over USB serial as hex RGB565 ("shot" command).
void ui_screenshot();

// Wrap-around as if swiped past an end page (dir -1: last -> first, +1: first -> last).
void ui_wrap(int dir);
