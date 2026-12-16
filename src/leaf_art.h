// Elven leaf-brooch drawings for the Shire theme: green enamel leaves with silver veins,
// a silver rim and a curled stem. Drawn once at start-up and shared by all pages.
#pragma once
#include <lvgl.h>

// Large brooch (64 x 34), pointing right; rotate it with lv_img_set_angle.
const void *brooch_src();

// Small brooch (22 x 12) for the connection lamp: green enamel, or amber while waiting.
const void *brooch_small_src(bool connected);

// Brooch for a round door's knob (26 x 14).
const void *brooch_knob_src();

// Silver filigree divider with a small brooch in the middle (150 x 16).
const void *filigree_src();

// Adds brooches to the top corners of a page and faint leaves to the bottom corners.
void add_corner_sprigs(lv_obj_t *page);
