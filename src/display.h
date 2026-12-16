#pragma once
#include <lvgl.h>

// Starts the LCD, backlight, touch controller and LVGL.
bool display_begin();

// Call often from loop(); runs LVGL timers and redraws.
void display_loop();

// Sends a block of RGB565 pixels straight to the panel, bypassing LVGL (animations).
void display_push(int x, int y, int w, int h, const uint16_t *pixels);

// 0-255
void display_set_brightness(uint8_t level);

// True when the touch controller answered on I2C at startup.
bool touch_ok();

// Last raw touch point (for diagnostics).
bool touch_last(int16_t &x, int16_t &y);
