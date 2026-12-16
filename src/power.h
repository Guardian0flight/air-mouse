// Power: screen dimming/sleep, battery level, PWR button (short = screen, hold = off).
#pragma once
#include <stdint.h>

void power_begin();
void power_loop();  // call every loop()

// Something happened (touch, button): keep the screen awake.
void power_activity();

// True while the backlight is off. The first touch then only wakes the screen.
bool power_screen_off();
// True while the screen is dimmed or off (nobody is looking closely).
bool power_screen_resting();
void power_wake();
void power_screen_sleep();

float battery_volts();  // averaged
int battery_percent();  // 0-100 from a LiPo discharge curve
bool battery_low();     // below 10 %
