// Light/dark theme: which palette the screen uses, remembered across restarts.
#pragma once

void theme_begin();               // before ui_build(): picks the saved palette
bool theme_dark();
void theme_set_dark(bool dark);   // saves it; the screen redraws on the next theme_loop()
void theme_loop();                // call from loop(), outside LVGL event handlers
