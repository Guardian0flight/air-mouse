// =============================================================================
//  UI SETTINGS - names, words and timings you can change without touching code.
//  Colours live in ui_theme.h. Step-by-step guide: docs/CUSTOMIZING.md.
//  After editing, rebuild and flash:  ~/.platformio/penv/bin/pio run -t upload
// =============================================================================
#pragma once

// ---- Day and night colours --------------------------------------------------
// The screen uses DAY_PALETTE between sunrise and sunset and NIGHT_PALETTE after dark.
// Palettes are defined in ui_theme.cpp. To always use one, set AUTO_DAY_NIGHT to 0
// (then DAY_PALETTE is used), or set both to the same palette.
#define AUTO_DAY_NIGHT     1
#define DAY_PALETTE        PALETTE_SHIRE
#define NIGHT_PALETTE      PALETTE_MIRKWOOD
// Where you are, roughly (decimal degrees; north and east are positive). Only used to
// work out sunrise and sunset; 50 miles off moves them by only a few minutes.
// These and TIME_ZONE are only the defaults: once a location is saved from the
// Workshop web page ("Day and night"), the remote uses that instead.
#define LATITUDE           37.0
#define LONGITUDE          -83.5               // middle of the US Eastern time zone
// Your time zone as a POSIX TZ rule (only for the times shown in the serial log).
// US: Eastern "EST5EDT,M3.2.0,M11.1.0", Central "CST6CDT,M3.2.0,M11.1.0",
//     Mountain "MST7MDT,M3.2.0,M11.1.0", Arizona "MST7", Pacific "PST8PDT,M3.2.0,M11.1.0"
// UK "GMT0BST,M3.5.0/1,M10.5.0", Central Europe "CET-1CEST,M3.5.0,M10.5.0/3"
#define TIME_ZONE          "EST5EDT,M3.2.0,M11.1.0"
// The time comes from the board's clock chip, or, if that lost it, from the internet:
// the remote joins your saved home Wi-Fi (set up on the Workshop page) for a few
// seconds after switching on. Without saved Wi-Fi it stays on DAY_PALETTE.

// ---- Names ------------------------------------------------------------------
// The name your computer shows when it finds the remote over Bluetooth.
// Note: if you rename it after pairing, remove and re-pair it on the computer.
#define DEVICE_NAME        "Shire Air Mouse"
#define DEVICE_MAKER       "Shire Workshop"     // "manufacturer" in Bluetooth details

// ---- Start-up and shut-down animation (the hobbit door) ---------------------
#define SHOW_INTRO         1                    // 1 = play on start-up, 0 = skip it
#define SHOW_OUTRO         1                    // 1 = play when switching off, 0 = skip it
#define INTRO_CAPTION      "Shire Air Mouse"    // under the door as it opens (short: ~16 letters fit)
#define OUTRO_CAPTION      "Farewell!"          // under the door as it closes

// ---- Page titles and button labels ------------------------------------------
// Keep them short: titles ~12 letters, button labels ~6.
#define TITLE_MOUSE        "Air Mouse"
#define TITLE_DPAD         "D-pad"
#define TITLE_MACROS       "Macros"
#define TITLE_WORKSHOP     "Workshop"
#define LABEL_LEFT_CLICK   "Left"
#define LABEL_RIGHT_CLICK  "Right"
#define LABEL_DPAD_CENTRE  "OK"                 // middle of the swipe pad (also sends Enter)
#define LABEL_DPAD_BACK    "Back"               // sends Esc
#define LABEL_DPAD_MENU    "Menu"               // sends the context-menu key
#define TEXT_CONNECTED     "Connected"
#define TEXT_WAITING       "Waiting to pair"
#define TEXT_NO_MACROS     "No macros yet"

// ---- Screen brightness and sleep --------------------------------------------
#define SCREEN_BRIGHTNESS  200                  // 0-255 normal brightness
#define SCREEN_DIM_LEVEL   35                   // 0-255 brightness once dimmed
#define SCREEN_DIM_AFTER_S 30                   // seconds without a touch before dimming
#define SCREEN_OFF_AFTER_S 90                   // seconds without a touch before the screen turns off

// ---- Feel ---------------------------------------------------------------------
#define PAGE_WRAP_SLIDE_MS 280                  // slide time when swiping past the last page
