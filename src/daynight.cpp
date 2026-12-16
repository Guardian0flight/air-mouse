#include "daynight.h"
#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include <sys/time.h>
#include <Preferences.h>
#include "board_pins.h"
#include "i2c_bus.h"
#include "power.h"
#include "ui.h"
#include "ui_config.h"
#include "web_config.h"

static const time_t VALID_AFTER = 1735689600;  // 2025-01-01: anything earlier means "not set"
static int s_force = 0;                         // 0 auto, 1 day, 2 night
static bool s_rtc_ok = false;                   // RTC answered on the bus
static bool s_rtc_written = false;              // RTC holds the internet time
static bool s_decided = false;                  // palette has been chosen from the real time
static DayNightPlace s_place = {LATITUDE, LONGITUDE, TIME_ZONE, ""};

DayNightPlace daynight_place() { return s_place; }

static void load_place() {
  Preferences p;
  if (!p.begin("daynight", true)) return;  // nothing saved yet: ui_config.h defaults
  if (p.isKey("lat")) {
    s_place.lat = p.getDouble("lat", LATITUDE);
    s_place.lon = p.getDouble("lon", LONGITUDE);
    s_place.tz = p.getString("tz", TIME_ZONE);
    s_place.name = p.getString("name", "");
  }
  p.end();
}

static void apply_tz() {
  setenv("TZ", s_place.tz.c_str(), 1);
  tzset();
}

bool daynight_set_place(const DayNightPlace &np) {
  if (!(np.lat >= -90 && np.lat <= 90 && np.lon >= -180 && np.lon <= 180)) return false;
  if (np.tz.length() < 3 || np.tz.length() > 47 || np.name.length() > 40) return false;
  for (char c : np.tz) {
    if (!(isalnum((unsigned char)c) || strchr("<>+-,./:", c))) return false;
  }
  s_place = np;
  Preferences p;
  p.begin("daynight", false);
  p.putDouble("lat", np.lat);
  p.putDouble("lon", np.lon);
  p.putString("tz", np.tz);
  p.putString("name", np.name);
  p.end();
  apply_tz();
  Serial.printf("[clock] location set: %s (%.2f, %.2f), TZ %s\n", np.name.c_str(), np.lat, np.lon, np.tz.c_str());
  return true;
}

void clock_set(time_t utc) {
  if (utc < VALID_AFTER) return;
  long off = (long)(utc - time(nullptr));
  if (clock_valid() && labs(off) < 120) return;  // already right
  struct timeval tv = {utc, 0};
  settimeofday(&tv, nullptr);
  s_rtc_written = false;  // daynight_loop() saves it to the RTC
  Serial.println("[clock] time set from the phone");
}

bool clock_valid() { return time(nullptr) > VALID_AFTER; }

// ---------------- PCF85063 real-time clock (keeps UTC) ----------------
static uint8_t bcd(uint8_t v) { return (v / 10) << 4 | (v % 10); }
static uint8_t unbcd(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }

static bool rtc_read(time_t *out) {
  uint8_t r[7];
  {
    I2CLock lock;
    Wire.beginTransmission(PCF85063_ADDR);
    Wire.write(0x04);  // seconds register onwards
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom((int)PCF85063_ADDR, 7) != 7) return false;
    for (int i = 0; i < 7; i++) r[i] = Wire.read();
  }
  s_rtc_ok = true;
  if (r[0] & 0x80) return false;  // oscillator stopped: the clock lost power, time is junk
  struct tm t = {};
  t.tm_sec = unbcd(r[0] & 0x7F);
  t.tm_min = unbcd(r[1] & 0x7F);
  t.tm_hour = unbcd(r[2] & 0x3F);
  t.tm_mday = unbcd(r[3] & 0x3F);
  t.tm_mon = unbcd(r[5] & 0x1F) - 1;
  t.tm_year = unbcd(r[6]) + 100;
  // timegm() without changing TZ: mktime() in UTC terms
  time_t days = 0;
  for (int y = 1970; y < t.tm_year + 1900; y++) days += (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0)) ? 366 : 365;
  static const int cum[] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
  int y = t.tm_year + 1900;
  days += cum[t.tm_mon] + t.tm_mday - 1 + ((t.tm_mon > 1 && y % 4 == 0 && (y % 100 != 0 || y % 400 == 0)) ? 1 : 0);
  *out = days * 86400 + t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec;
  return *out > VALID_AFTER;
}

static bool rtc_write(time_t now) {
  struct tm t;
  gmtime_r(&now, &t);
  I2CLock lock;
  Wire.beginTransmission(PCF85063_ADDR);
  Wire.write(0x04);
  Wire.write(bcd(t.tm_sec));  // also clears the "oscillator stopped" flag
  Wire.write(bcd(t.tm_min));
  Wire.write(bcd(t.tm_hour));
  Wire.write(bcd(t.tm_mday));
  Wire.write(t.tm_wday);
  Wire.write(bcd(t.tm_mon + 1));
  Wire.write(bcd(t.tm_year - 100));
  return Wire.endTransmission() == 0;
}

// ---------------- Sunrise / sunset ----------------
// The standard sunrise equation (en.wikipedia.org/wiki/Sunrise_equation), using the
// solar noon nearest to `now`, so "before sunrise or after sunset" means night.
static void sun_times(time_t now, time_t *rise, time_t *set) {
  const double RAD = M_PI / 180;
  double jd = now / 86400.0 + 2440587.5;
  double n = round(jd - 2451545.0 + s_place.lon / 360.0);  // day of the nearest solar noon
  double js = n - s_place.lon / 360.0;
  double m = fmod(357.5291 + 0.98560028 * js, 360);
  double c = 1.9148 * sin(m * RAD) + 0.02 * sin(2 * m * RAD) + 0.0003 * sin(3 * m * RAD);
  double lam = fmod(m + c + 180 + 102.9372, 360);
  double transit = 2451545.0 + js + 0.0053 * sin(m * RAD) - 0.0069 * sin(2 * lam * RAD);
  double sin_d = sin(lam * RAD) * sin(23.4397 * RAD);
  double cos_d = cos(asin(sin_d));
  double cos_w = (sin(-0.833 * RAD) - sin(s_place.lat * RAD) * sin_d) / (cos(s_place.lat * RAD) * cos_d);
  if (cos_w < -1) cos_w = -1;  // midnight sun
  if (cos_w > 1) cos_w = 1;    // polar night
  double w = acos(cos_w) / RAD / 360.0;
  *rise = (time_t)(((transit - w) - 2440587.5) * 86400.0);
  *set = (time_t)(((transit + w) - 2440587.5) * 86400.0);
}

static bool is_night() {
  if (s_force) return s_force == 2;
  time_t now = time(nullptr), rise, set;
  sun_times(now, &rise, &set);
  return now < rise || now >= set;
}

bool daynight_is_night() { return clock_valid() && is_night(); }

bool daynight_sun_today(time_t *rise, time_t *set) {
  if (!clock_valid()) return false;
  sun_times(time(nullptr), rise, set);
  return true;
}

static const UiPalette *wanted() {
  if (!AUTO_DAY_NIGHT && !s_force) return &DAY_PALETTE;
  if (!clock_valid() && !s_force) return &DAY_PALETTE;  // time not known yet
  return is_night() ? &NIGHT_PALETTE : &DAY_PALETTE;
}

// ---------------- Public ----------------
void daynight_begin() {
  load_place();
  apply_tz();
  time_t t;
  if (rtc_read(&t)) {
    struct timeval tv = {t, 0};
    settimeofday(&tv, nullptr);
    s_rtc_written = true;  // already holds good time
    Serial.println("[clock] time from the board's clock");
  } else {
    Serial.printf("[clock] board clock %s; getting the time over Wi-Fi\n", s_rtc_ok ? "not set" : "not found");
  }
  if (AUTO_DAY_NIGHT) {
    if (!clock_valid()) web_time_sync();  // brief, in the background
    else s_decided = true;
  }
  ui_pal = wanted();
  clock_print_status();
}

void daynight_loop() {
  static uint32_t last = 0;
  if (millis() - last < 2000) return;
  last = millis();

  if (clock_valid() && !s_rtc_written && s_rtc_ok) {  // fresh internet time: keep it in the RTC
    s_rtc_written = rtc_write(time(nullptr));
    Serial.printf("[clock] internet time saved to the board's clock: %s\n", s_rtc_written ? "ok" : "failed");
    clock_print_status();
  }

  const UiPalette *want = wanted();
  if (want == ui_pal) {
    if (clock_valid()) s_decided = true;
    return;
  }
  // The first real decision after start-up happens right away; later changes wait
  // until the screen is dimmed or off, so the screen never changes under your thumb.
  bool now_ok = !s_decided || s_force || power_screen_resting();
  if (now_ok && ui_set_palette(want)) s_decided = clock_valid();
}

void daynight_force(int mode) {
  s_force = mode;
  if (ui_set_palette(wanted())) Serial.printf("[clock] theme: %s\n", mode == 0 ? "auto" : mode == 1 ? "day" : "night");
}

void clock_print_status() {
  if (!clock_valid()) {
    Serial.printf("[clock] time unknown; palette %s\n", ui_pal->name);
    return;
  }
  time_t now = time(nullptr), rise, set;
  sun_times(now, &rise, &set);
  struct tm a, b, c;
  localtime_r(&now, &a);
  localtime_r(&rise, &b);
  localtime_r(&set, &c);
  Serial.printf("[clock] %04d-%02d-%02d %02d:%02d %s | sunrise %02d:%02d, sunset %02d:%02d | %s, palette %s%s\n",
                a.tm_year + 1900, a.tm_mon + 1, a.tm_mday, a.tm_hour, a.tm_min, a.tm_isdst ? "DST" : "std",
                b.tm_hour, b.tm_min, c.tm_hour, c.tm_min, is_night() ? "night" : "day", ui_pal->name,
                s_force ? " (forced)" : "");
}
