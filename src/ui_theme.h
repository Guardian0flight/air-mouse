// =============================================================================
//  UI COLOURS - change the look of every screen from this one file.
//
//  Quick start:
//    1. Pick a ready-made theme with UI_THEME below, or
//    2. Copy a theme block, give it a new number, and change its colours.
//  Colours are 0xRRGGBB hex, as on the web (any online "hex colour picker" helps).
//  The panel shows 16-bit colour, so very close shades can look the same.
//
//  Each colour is named for its JOB, not its hue, so you can recolour one thing
//  (say, the buttons) without touching anything else. See docs/CUSTOMIZING.md.
// =============================================================================
#pragma once
#include <lvgl.h>

#define UI_THEME_SHIRE    1   // pale spring green, bark brown, green doors, silver leaf brooches
#define UI_THEME_MIRKWOOD 2   // dark forest at night: deep greens, moonlit silver, bright emerald

#ifndef UI_THEME
#define UI_THEME UI_THEME_SHIRE   // <-- choose the theme here
#endif

#define UI_RGB(c) lv_color_hex(c)

#if UI_THEME == UI_THEME_SHIRE
// ------------------------------------------------------------- Shire (default)
// Screen background: a gentle top-to-bottom gradient
#define COLOR_BG_TOP          UI_RGB(0xEAF2D3)  // pale spring green
#define COLOR_BG_BOTTOM       UI_RGB(0xCFE2A8)  // fresh leaf
// Text
#define COLOR_TITLE           UI_RGB(0x2A4A1B)  // page titles, Wi-Fi PIN, big labels
#define COLOR_TEXT            UI_RGB(0x5C4326)  // normal text (bark brown)
#define COLOR_TEXT_SOFT       UI_RGB(0x7A6440)  // hints, "OK" on the swipe pad
#define COLOR_TEXT_WARN       UI_RGB(0x8B2E1F)  // low-battery warning
// Light controls: pill buttons, the swipe pad, Air while off
#define COLOR_PANEL           UI_RGB(0xCFE2A8)
#define COLOR_PANEL_PRESSED   UI_RGB(0xB3CE84)  // moss
#define COLOR_BORDER          UI_RGB(0x5C4326)  // outlines of panels and doors
// Strong controls: round doors, macro tiles, Air while on, page dots
#define COLOR_BUTTON          UI_RGB(0x3F6B2A)  // round-door green
#define COLOR_BUTTON_PRESSED  UI_RGB(0x2A4A1B)
#define COLOR_TEXT_ON_BUTTON  UI_RGB(0xEAF2D3)  // labels on strong buttons
#define COLOR_DOOR_CAPTION    UI_RGB(0xE4EAEC)  // "Left" / "Right" on the round doors
// Accents
#define COLOR_ACTIVE          UI_RGB(0x3E9A55)  // outline of things that are on or being touched
#define COLOR_ACCENT          UI_RGB(0x8A979D)  // thin outlines, swipe-pad arrows, divider line
#define COLOR_PROMPT_BG       UI_RGB(0xEAF2D3)  // the "release to switch off" box
// Leaf-brooch art (corners, door knobs, title lamp, divider)
#define COLOR_LEAF            UI_RGB(0x6E9F3A)  // faint leaves in the corners
#define COLOR_LEAF_DEEP       UI_RGB(0x4F7D2C)
#define COLOR_METAL           UI_RGB(0xE4EAEC)  // brooch veins and bright rim (mithril)
#define COLOR_METAL_DARK      UI_RGB(0x8A979D)  // brooch outer rim and stem
#define COLOR_ENAMEL          UI_RGB(0x1F6B3A)  // brooch enamel, shaded half
#define COLOR_ENAMEL_LIGHT    UI_RGB(0x3E9A55)  // brooch enamel, lit half
#define COLOR_LAMP_WAITING    UI_RGB(0xB07A1E)  // title-lamp brooch while not connected (amber)
#define COLOR_LAMP_WAITING_LT UI_RGB(0xE0A93A)

#elif UI_THEME == UI_THEME_MIRKWOOD
// ------------------------------------------------------------- Mirkwood (dark)
#define COLOR_BG_TOP          UI_RGB(0x1B2D20)
#define COLOR_BG_BOTTOM       UI_RGB(0x0C160F)
#define COLOR_TITLE           UI_RGB(0xD2EBC3)
#define COLOR_TEXT            UI_RGB(0xB9C9AE)
#define COLOR_TEXT_SOFT       UI_RGB(0x83997A)
#define COLOR_TEXT_WARN       UI_RGB(0xFF8A65)
#define COLOR_PANEL           UI_RGB(0x23392B)
#define COLOR_PANEL_PRESSED   UI_RGB(0x30503B)
#define COLOR_BORDER          UI_RGB(0x6A876E)
#define COLOR_BUTTON          UI_RGB(0x2E6B45)
#define COLOR_BUTTON_PRESSED  UI_RGB(0x1C4A2D)
#define COLOR_TEXT_ON_BUTTON  UI_RGB(0xE6F2DC)
#define COLOR_DOOR_CAPTION    UI_RGB(0xDDE6EA)
#define COLOR_ACTIVE          UI_RGB(0x5FD08A)
#define COLOR_ACCENT          UI_RGB(0x9FB2B8)
#define COLOR_PROMPT_BG       UI_RGB(0x1B2D20)
#define COLOR_LEAF            UI_RGB(0x3C6E44)
#define COLOR_LEAF_DEEP       UI_RGB(0x2C5634)
#define COLOR_METAL           UI_RGB(0xDDE6EA)
#define COLOR_METAL_DARK      UI_RGB(0x8FA3AA)
#define COLOR_ENAMEL          UI_RGB(0x1F7A45)
#define COLOR_ENAMEL_LIGHT    UI_RGB(0x4CC47A)
#define COLOR_LAMP_WAITING    UI_RGB(0xB07A1E)
#define COLOR_LAMP_WAITING_LT UI_RGB(0xE0A93A)

#else
#error "Unknown UI_THEME: use one of the UI_THEME_... values in ui_theme.h"
#endif

// =============================================================================
//  Hobbit-door start-up / shut-down scene (hobbit_door.cpp). Same in every theme.
// =============================================================================
#define DOOR_SKY_TOP          UI_RGB(0xA9D1DE)
#define DOOR_SKY_BOTTOM       UI_RGB(0xEAF2D3)
#define DOOR_HILL_RIM         UI_RGB(0x4F7D2C)  // crest of the hill, grass tufts, bush tops
#define DOOR_HILL             UI_RGB(0x5E8F32)
#define DOOR_HILL_LIGHT       UI_RGB(0x6E9F3A)
#define DOOR_EARTH            UI_RGB(0x3F6424)  // dark ring of turf around the door, bushes
#define DOOR_PATH             UI_RGB(0xC9B48A)
#define DOOR_PATH_JOINTS      UI_RGB(0xA8936A)
#define DOOR_FLOWER_1         UI_RGB(0xF2D04B)
#define DOOR_FLOWER_2         UI_RGB(0xF6F1E4)
#define DOOR_FLOWER_3         UI_RGB(0xD98BA6)
#define DOOR_FLOWER_CENTRE    UI_RGB(0xE08A2E)
#define DOOR_STONE            UI_RGB(0x9C8E74)
#define DOOR_STONE_JOINTS     UI_RGB(0x766A55)
#define DOOR_FRAME            UI_RGB(0x5C4326)  // oak frame inside the stones
#define DOOR_HALL             UI_RGB(0x7A4A1E)  // dim edge of the lamplit hall
#define DOOR_GLOW_EDGE        UI_RGB(0xC47F25)  // lamplight, outer
#define DOOR_GLOW_CENTRE      UI_RGB(0xFDEBB5)  // lamplight, centre
#define DOOR_GREEN            UI_RGB(0x3F6B2A)  // the door itself
#define DOOR_GREEN_SHADE      UI_RGB(0x1E3512)  // the door as it turns away from the light
#define DOOR_GREEN_LIT        UI_RGB(0x4C8034)  // the lit half of the door
#define DOOR_GREEN_LIT_SHADE  UI_RGB(0x2A4A1B)
#define DOOR_PLANKS           UI_RGB(0x223D16)
#define DOOR_EDGE             UI_RGB(0x3B2A16)  // door thickness seen as it swings
#define DOOR_KNOB_SHADOW      UI_RGB(0x8C6B1F)
#define DOOR_KNOB             UI_RGB(0xD4AF37)  // brass
#define DOOR_KNOB_SHINE       UI_RGB(0xFFF2B8)
#define DOOR_CAPTION          UI_RGB(0xFFF8E1)  // text under the door
#define DOOR_CAPTION_SHADOW   UI_RGB(0x2A3A16)
