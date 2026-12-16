// =============================================================================
//  UI COLOURS
//  The palettes themselves (Shire by day, Mirkwood by night, or your own) are in
//  ui_theme.cpp; which one shows when is set in ui_config.h. See docs/CUSTOMIZING.md.
//
//  UI code uses only the COLOR_... names below, never raw hex values, so every
//  colour follows the active palette.
// =============================================================================
#pragma once
#include <lvgl.h>
#include <stdint.h>

// One colour per job. Values are 0xRRGGBB.
struct UiPalette {
  const char *name;
  uint32_t bg_top;
  uint32_t bg_bottom;
  uint32_t title;
  uint32_t text;
  uint32_t text_soft;
  uint32_t text_warn;
  uint32_t panel;
  uint32_t panel_pressed;
  uint32_t border;
  uint32_t button;
  uint32_t button_pressed;
  uint32_t text_on_button;
  uint32_t door_caption;
  uint32_t active;
  uint32_t accent;
  uint32_t prompt_bg;
  uint32_t leaf;
  uint32_t leaf_deep;
  uint32_t metal;
  uint32_t metal_dark;
  uint32_t enamel;
  uint32_t enamel_light;
  uint32_t lamp_waiting;
  uint32_t lamp_waiting_lt;
};

extern const UiPalette PALETTE_SHIRE;     // light: spring green, bark brown, silver brooches
extern const UiPalette PALETTE_MIRKWOOD;  // dark: forest at night, moonlit silver

// The palette on screen now. Change it with ui_set_palette() (ui.h), which rebuilds
// the screen in the new colours.
extern const UiPalette *ui_pal;

#define COLOR_BG_TOP           lv_color_hex(ui_pal->bg_top)
#define COLOR_BG_BOTTOM        lv_color_hex(ui_pal->bg_bottom)
#define COLOR_TITLE            lv_color_hex(ui_pal->title)
#define COLOR_TEXT             lv_color_hex(ui_pal->text)
#define COLOR_TEXT_SOFT        lv_color_hex(ui_pal->text_soft)
#define COLOR_TEXT_WARN        lv_color_hex(ui_pal->text_warn)
#define COLOR_PANEL            lv_color_hex(ui_pal->panel)
#define COLOR_PANEL_PRESSED    lv_color_hex(ui_pal->panel_pressed)
#define COLOR_BORDER           lv_color_hex(ui_pal->border)
#define COLOR_BUTTON           lv_color_hex(ui_pal->button)
#define COLOR_BUTTON_PRESSED   lv_color_hex(ui_pal->button_pressed)
#define COLOR_TEXT_ON_BUTTON   lv_color_hex(ui_pal->text_on_button)
#define COLOR_DOOR_CAPTION     lv_color_hex(ui_pal->door_caption)
#define COLOR_ACTIVE           lv_color_hex(ui_pal->active)
#define COLOR_ACCENT           lv_color_hex(ui_pal->accent)
#define COLOR_PROMPT_BG        lv_color_hex(ui_pal->prompt_bg)
#define COLOR_LEAF             lv_color_hex(ui_pal->leaf)
#define COLOR_LEAF_DEEP        lv_color_hex(ui_pal->leaf_deep)
#define COLOR_METAL            lv_color_hex(ui_pal->metal)
#define COLOR_METAL_DARK       lv_color_hex(ui_pal->metal_dark)
#define COLOR_ENAMEL           lv_color_hex(ui_pal->enamel)
#define COLOR_ENAMEL_LIGHT     lv_color_hex(ui_pal->enamel_light)
#define COLOR_LAMP_WAITING     lv_color_hex(ui_pal->lamp_waiting)
#define COLOR_LAMP_WAITING_LT  lv_color_hex(ui_pal->lamp_waiting_lt)

#define UI_RGB(c) lv_color_hex(c)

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
