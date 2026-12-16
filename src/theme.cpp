// Light/dark theme. The screen is rebuilt from loop() rather than straight from the
// button's event, because rebuilding deletes the very button being pressed.
#include "theme.h"
#include <Arduino.h>
#include <Preferences.h>
#include "ui.h"
#include "ui_config.h"

static bool s_dark = START_DARK;
static bool s_pending = false;

static const UiPalette *palette_for(bool dark) { return dark ? &DARK_PALETTE : &LIGHT_PALETTE; }

void theme_begin() {
  Preferences p;
  if (p.begin("ui", true)) {
    s_dark = p.getBool("dark", START_DARK);
    p.end();
  }
  ui_pal = palette_for(s_dark);
  Serial.printf("[ui] theme: %s (%s)\n", s_dark ? "dark" : "light", ui_pal->name);
}

bool theme_dark() { return s_dark; }

void theme_set_dark(bool dark) {
  if (dark == s_dark) return;
  s_dark = dark;
  s_pending = true;
  Preferences p;
  p.begin("ui", false);
  p.putBool("dark", dark);
  p.end();
}

void theme_loop() {
  if (s_pending && ui_set_palette(palette_for(s_dark))) s_pending = false;  // false: retry
}
