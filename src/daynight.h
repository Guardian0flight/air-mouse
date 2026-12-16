// Day/night palette switching: keeps the time (board RTC + internet time over home
// Wi-Fi), works out sunrise and sunset, and shows the day or night palette.
#pragma once
#include <Arduino.h>
#include <time.h>

void daynight_begin();  // before ui_build(): reads the RTC and picks the starting palette
void daynight_loop();   // every loop(): switches palette when the sun rises or sets

bool clock_valid();                // false until the time is known
void clock_set(time_t utc);        // e.g. from the phone, when the remote doesn't know the time

// Location for sunrise/sunset, saved on the remote (set from the Workshop web page).
// Defaults come from ui_config.h until one is saved.
struct DayNightPlace {
  double lat, lon;
  String tz;     // POSIX TZ rule, e.g. "EST5EDT,M3.2.0,M11.1.0"
  String name;   // e.g. "Chicago" (just a label)
};
DayNightPlace daynight_place();
bool daynight_set_place(const DayNightPlace &p);  // false if the values are out of range
bool daynight_sun_today(time_t *rise, time_t *set);  // false while the time is unknown
bool daynight_is_night();
void clock_print_status();         // "clock" serial command
void daynight_force(int mode);     // "theme" serial command: 0 auto, 1 day, 2 night
