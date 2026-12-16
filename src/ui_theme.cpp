// =============================================================================
//  UI PALETTES - every colour on every screen, by job.
//
//  To change a colour, edit its 0xRRGGBB value (as on the web; any online "hex colour
//  picker" helps). Keep the order: each line is one field of UiPalette (ui_theme.h),
//  named in the /* */ comment. The panel shows 16-bit colour, so very close shades
//  can look the same.
//
//  To add your own palette: copy a block, rename it (e.g. PALETTE_RIVENDELL), add an
//  "extern const UiPalette PALETTE_RIVENDELL;" line in ui_theme.h, and pick it as
//  DAY_PALETTE or NIGHT_PALETTE in ui_config.h.
// =============================================================================
#include "ui_theme.h"

// ---------------------------------------------------------------- Shire (day)
const UiPalette PALETTE_SHIRE = {
  "Shire",
  // Screen background: a gentle top-to-bottom gradient
  /* bg_top           */ 0xEAF2D3,  // pale spring green
  /* bg_bottom        */ 0xCFE2A8,  // fresh leaf
  // Text
  /* title            */ 0x2A4A1B,  // page titles, Wi-Fi PIN, big labels
  /* text             */ 0x5C4326,  // normal text (bark brown)
  /* text_soft        */ 0x7A6440,  // hints, "OK" on the swipe pad
  /* text_warn        */ 0x8B2E1F,  // low-battery warning
  // Light controls: pill buttons, the swipe pad, Air while off
  /* panel            */ 0xCFE2A8,
  /* panel_pressed    */ 0xB3CE84,  // moss
  /* border           */ 0x5C4326,  // outlines of panels and doors
  // Strong controls: round doors, macro tiles, Air while on, page dots
  /* button           */ 0x3F6B2A,  // round-door green
  /* button_pressed   */ 0x2A4A1B,
  /* text_on_button   */ 0xEAF2D3,  // labels on strong buttons
  /* door_caption     */ 0xE4EAEC,  // "Left" / "Right" on the round doors
  // Accents
  /* active           */ 0x3E9A55,  // outline of things that are on or being touched
  /* accent           */ 0x8A979D,  // thin outlines, swipe-pad arrows, divider line
  /* prompt_bg        */ 0xEAF2D3,  // the "release to switch off" box
  // Leaf-brooch art (corners, door knobs, title lamp, divider)
  /* leaf             */ 0x6E9F3A,  // faint leaves in the corners
  /* leaf_deep        */ 0x4F7D2C,
  /* metal            */ 0xE4EAEC,  // brooch veins and bright rim (mithril)
  /* metal_dark       */ 0x8A979D,  // brooch outer rim and stem
  /* enamel           */ 0x1F6B3A,  // brooch enamel, shaded half
  /* enamel_light     */ 0x3E9A55,  // brooch enamel, lit half
  /* lamp_waiting     */ 0xB07A1E,  // title-lamp brooch while not connected (amber)
  /* lamp_waiting_lt  */ 0xE0A93A,
};

// ---------------------------------------------------------------- Mirkwood (night)
const UiPalette PALETTE_MIRKWOOD = {
  "Mirkwood",
  /* bg_top           */ 0x1B2D20,
  /* bg_bottom        */ 0x0C160F,
  /* title            */ 0xD2EBC3,
  /* text             */ 0xB9C9AE,
  /* text_soft        */ 0x83997A,
  /* text_warn        */ 0xFF8A65,
  /* panel            */ 0x23392B,
  /* panel_pressed    */ 0x30503B,
  /* border           */ 0x6A876E,
  /* button           */ 0x2E6B45,
  /* button_pressed   */ 0x1C4A2D,
  /* text_on_button   */ 0xE6F2DC,
  /* door_caption     */ 0xDDE6EA,
  /* active           */ 0x5FD08A,
  /* accent           */ 0x9FB2B8,
  /* prompt_bg        */ 0x1B2D20,
  /* leaf             */ 0x3C6E44,
  /* leaf_deep        */ 0x2C5634,
  /* metal            */ 0xDDE6EA,
  /* metal_dark       */ 0x8FA3AA,
  /* enamel           */ 0x1F7A45,
  /* enamel_light     */ 0x4CC47A,
  /* lamp_waiting     */ 0xB07A1E,
  /* lamp_waiting_lt  */ 0xE0A93A,
};

const UiPalette *ui_pal = &PALETTE_SHIRE;
