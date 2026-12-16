// Day/night palette switching: keeps the time (board RTC + internet time over home
// Wi-Fi), works out sunrise and sunset, and shows the day or night palette.
#pragma once
#include <time.h>

void daynight_begin();  // before ui_build(): reads the RTC and picks the starting palette
void daynight_loop();   // every loop(): switches palette when the sun rises or sets

bool clock_valid();                // false until the time is known
void clock_print_status();         // "clock" serial command
void daynight_force(int mode);     // "theme" serial command: 0 auto, 1 day, 2 night
