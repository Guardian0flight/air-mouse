#include "leaf_art.h"
#include "ui_theme.h"
#include <math.h>
#include <esp_heap_caps.h>
#include <initializer_list>

static lv_obj_t *holder;  // hidden parent for the drawing canvases
static lv_obj_t *c_brooch, *c_small_on, *c_small_off, *c_knob, *c_filigree, *c_faint;

static const int BROOCH_W = 64, BROOCH_H = 34;
static const int SMALL_W = 22, SMALL_H = 12;
static const int KNOB_W = 26, KNOB_H = 14;
static const int FIL_W = 150, FIL_H = 16;
static const int FAINT = 64;

static lv_obj_t *make_canvas(int w, int h) {
  if (!holder) {
    holder = lv_obj_create(lv_layer_sys());
    lv_obj_add_flag(holder, LV_OBJ_FLAG_HIDDEN);
  }
  size_t bytes = LV_CANVAS_BUF_SIZE_TRUE_COLOR_ALPHA(w, h);
  void *buf = heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM);
  if (!buf) buf = malloc(bytes);
  lv_obj_t *c = lv_canvas_create(holder);
  lv_canvas_set_buffer(c, buf, w, h, LV_IMG_CF_TRUE_COLOR_ALPHA);
  lv_canvas_fill_bg(c, lv_color_black(), LV_OPA_TRANSP);
  return c;
}

static void line(lv_obj_t *c, float x0, float y0, float x1, float y1, lv_color_t col, int w,
                 lv_opa_t opa = LV_OPA_COVER) {
  lv_draw_line_dsc_t ld;
  lv_draw_line_dsc_init(&ld);
  ld.color = col;
  ld.width = w;
  ld.opa = opa;
  ld.round_start = ld.round_end = 1;
  lv_point_t p[2] = {{(lv_coord_t)lroundf(x0), (lv_coord_t)lroundf(y0)},
                     {(lv_coord_t)lroundf(x1), (lv_coord_t)lroundf(y1)}};
  lv_canvas_draw_line(c, p, 2, &ld);
}

// Leaf outline from base (bx,by) along angle a, as a polygon. side: +1 upper half only,
// -1 lower half only, 0 whole leaf. grow widens the outline (for the silver rim).
static void leaf_poly(lv_obj_t *c, float bx, float by, float a_deg, float len, float width,
                      float grow, int side, lv_color_t col, lv_opa_t opa = LV_OPA_COVER) {
  const int STEPS = 12;
  lv_point_t pts[STEPS * 2 + 2];
  int n = 0;
  float a = a_deg * (float)M_PI / 180.0f;
  float ax = cosf(a), ay = sinf(a), nx = -ay, ny = ax;
  auto half_at = [&](float t) {
    // Lórien-style leaf: broad near the base, long tapering tip
    return (sinf(powf(t, 0.75f) * (float)M_PI) * width / 2) + (t > 0.02f && t < 0.98f ? grow : 0);
  };
  auto pt = [&](float t, float sgn) {
    float l = t * (len + grow * 2) - grow;
    float h = half_at(t) * sgn;
    return lv_point_t{(lv_coord_t)lroundf(bx + ax * l + nx * h), (lv_coord_t)lroundf(by + ay * l + ny * h)};
  };
  if (side >= 0) {
    for (int i = 0; i <= STEPS; i++) pts[n++] = pt((float)i / STEPS, 1);
    if (side == 0) {
      for (int i = STEPS - 1; i > 0; i--) pts[n++] = pt((float)i / STEPS, -1);
    }
  } else {
    for (int i = 0; i <= STEPS; i++) pts[n++] = pt((float)i / STEPS, -1);
  }
  lv_draw_rect_dsc_t rd;
  lv_draw_rect_dsc_init(&rd);
  rd.bg_color = col;
  rd.bg_opa = opa;
  lv_canvas_draw_polygon(c, pts, n, &rd);
}

// A full brooch: silver rim, two-tone enamel, silver midrib and side veins, curled stem.
static void draw_brooch(lv_obj_t *c, float bx, float by, float a_deg, float len, float width,
                        lv_color_t enamel_dark, lv_color_t enamel_light, bool veins, bool curl) {
  float a = a_deg * (float)M_PI / 180.0f;
  float ax = cosf(a), ay = sinf(a), nx = -ay, ny = ax;

  if (curl) {
    // Stem: a short silver stalk ending in a curl behind the base
    float sx = bx - ax * len * 0.16f, sy = by - ay * len * 0.16f;
    line(c, bx + ax * 2, by + ay * 2, sx, sy, COLOR_METAL_DARK, 3);
    lv_draw_arc_dsc_t ad;
    lv_draw_arc_dsc_init(&ad);
    ad.color = COLOR_METAL_DARK;
    ad.width = 2;
    float r = len * 0.09f + 1;
    float cx = sx - nx * r, cy = sy - ny * r;
    int start = (int)lroundf(a_deg) + 90;
    lv_canvas_draw_arc(c, (lv_coord_t)lroundf(cx), (lv_coord_t)lroundf(cy), (uint16_t)lroundf(r),
                       start, start + 270, &ad);
  }

  leaf_poly(c, bx, by, a_deg, len, width, 1.6f, 0, COLOR_METAL_DARK);  // rim
  leaf_poly(c, bx, by, a_deg, len, width, 0.6f, 0, COLOR_METAL);       // bright inner rim
  leaf_poly(c, bx, by, a_deg, len, width - 2.5f, -0.4f, -1, enamel_dark);
  leaf_poly(c, bx, by, a_deg, len, width - 2.5f, -0.4f, 1, enamel_light);

  if (veins) {
    line(c, bx + ax * 1, by + ay * 1, bx + ax * len * 0.92f, by + ay * len * 0.92f, COLOR_METAL, 1);
    for (int i = 1; i <= 4; i++) {
      float t = 0.14f + i * 0.15f;
      float px = bx + ax * len * t, py = by + ay * len * t;
      float reach = width * 0.36f * (1.0f - t * 0.55f);
      float fwd = len * 0.12f;
      for (int s = -1; s <= 1; s += 2) {
        line(c, px, py, px + ax * fwd + nx * reach * s, py + ay * fwd + ny * reach * s,
             COLOR_METAL, 1, LV_OPA_80);
      }
    }
  } else {
    line(c, bx + ax * 1, by + ay * 1, bx + ax * len * 0.85f, by + ay * len * 0.85f, COLOR_METAL, 1);
  }
}

static void clear(lv_obj_t *c) { lv_canvas_fill_bg(c, lv_color_black(), LV_OPA_TRANSP); }

// Canvases are made once; the art is redrawn whenever the palette changes.
static const UiPalette *drawn_with = nullptr;

static void build() {
  if (!c_brooch) {
    c_brooch = make_canvas(BROOCH_W, BROOCH_H);
    c_small_on = make_canvas(SMALL_W, SMALL_H);
    c_small_off = make_canvas(SMALL_W, SMALL_H);
    c_knob = make_canvas(KNOB_W, KNOB_H);
    c_filigree = make_canvas(FIL_W, FIL_H);
    c_faint = make_canvas(FAINT, FAINT);
  }
  if (drawn_with == ui_pal) return;
  drawn_with = ui_pal;
  for (lv_obj_t *c : {c_brooch, c_small_on, c_small_off, c_knob, c_filigree, c_faint}) clear(c);
  lv_color_t em_d = COLOR_ENAMEL, em_l = COLOR_ENAMEL_LIGHT;

  draw_brooch(c_brooch, 12, BROOCH_H / 2.0f, 0, 49, 22, em_d, em_l, true, true);

  draw_brooch(c_small_on, 2, SMALL_H / 2.0f, 0, 18, 9, em_d, em_l, false, false);
  draw_brooch(c_small_off, 2, SMALL_H / 2.0f, 0, 18, 9, COLOR_LAMP_WAITING,
              COLOR_LAMP_WAITING_LT, false, false);

  draw_brooch(c_knob, 2, KNOB_H / 2.0f, 0, 22, 11, em_d, em_l, false, false);

  // Filigree: two fine silver strands that taper out from a central brooch
  float mid = FIL_W / 2.0f, cy = FIL_H / 2.0f;
  for (int s = -1; s <= 1; s += 2) {
    lv_point_t wave[14];
    for (int i = 0; i < 14; i++) {
      float x = mid + s * (12 + i * 4.6f);
      wave[i] = {(lv_coord_t)lroundf(x), (lv_coord_t)lroundf(cy + sinf(i * 0.9f) * 2.2f)};
    }
    lv_draw_line_dsc_t ld;
    lv_draw_line_dsc_init(&ld);
    ld.color = COLOR_METAL_DARK;
    ld.width = 1;
    lv_canvas_draw_line(c_filigree, wave, 14, &ld);
    line(c_filigree, mid + s * 12, cy, mid + s * 70, cy, COLOR_METAL_DARK, 1, LV_OPA_50);
    // small silver tendril leaves along the strands
    for (int k = 0; k < 3; k++) {
      float x = mid + s * (26 + k * 16);
      leaf_poly(c_filigree, x, cy, s > 0 ? -40 : -140, 7, 4, 0, 0, COLOR_METAL_DARK);
    }
  }
  draw_brooch(c_filigree, mid - 10, cy, 0, 20, 10, em_d, em_l, false, false);

  // Faint leaf cluster for the bottom corners (no silver: kept quiet behind controls)
  leaf_poly(c_faint, 2, 2, 20, 34, 13, 0, 0, COLOR_LEAF);
  leaf_poly(c_faint, 2, 2, 70, 34, 13, 0, 0, COLOR_LEAF);
  leaf_poly(c_faint, 2, 2, 45, 44, 15, 0, 0, COLOR_LEAF_DEEP);
}

const void *brooch_src() { build(); return lv_canvas_get_img(c_brooch); }
const void *brooch_small_src(bool connected) {
  build();
  return lv_canvas_get_img(connected ? c_small_on : c_small_off);
}
const void *brooch_knob_src() { build(); return lv_canvas_get_img(c_knob); }
const void *filigree_src() { build(); return lv_canvas_get_img(c_filigree); }

static lv_obj_t *add_img(lv_obj_t *page, const void *src, int w, int h, int16_t angle,
                         uint16_t zoom, lv_align_t align, lv_coord_t dx, lv_coord_t dy, lv_opa_t opa) {
  lv_obj_t *img = lv_img_create(page);
  lv_img_set_src(img, src);
  lv_img_set_pivot(img, w / 2, h / 2);
  lv_img_set_angle(img, angle);
  lv_img_set_zoom(img, zoom);
  lv_img_set_antialias(img, true);
  lv_obj_set_style_img_opa(img, opa, 0);
  lv_obj_align(img, align, dx, dy);
  lv_obj_clear_flag(img, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_move_background(img);
  return img;
}

void add_corner_sprigs(lv_obj_t *page) {
  build();
  // Soft leaves tucked into the top corners, behind the titles
  add_img(page, lv_canvas_get_img(c_faint), FAINT, FAINT, 0, 256, LV_ALIGN_TOP_LEFT, 0, 0, LV_OPA_50);
  add_img(page, lv_canvas_get_img(c_faint), FAINT, FAINT, 900, 256, LV_ALIGN_TOP_RIGHT, 0, 0, LV_OPA_50);
  // A pair of leaf brooches pinned along the bottom edge, pointing in at the page dots
  add_img(page, brooch_src(), BROOCH_W, BROOCH_H, 0, 170, LV_ALIGN_BOTTOM_MID, -66, 2, LV_OPA_COVER);
  add_img(page, brooch_src(), BROOCH_W, BROOCH_H, 1800, 170, LV_ALIGN_BOTTOM_MID, 66, 2, LV_OPA_COVER);
}
