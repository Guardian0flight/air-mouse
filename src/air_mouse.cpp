#include "air_mouse.h"
#include "imu.h"
#include "ble_hid.h"
#include <Arduino.h>
#include <Preferences.h>
#include <math.h>

// ---- Tuning ----
static const float SAMPLE_HZ = 200.0f;
static const uint32_t SEND_EVERY_MS = 10;  // pointer report rate (100 Hz)
static const float DEADZONE_DPS = 2.5f;    // ignore hand tremor below this
static const float SMOOTHING = 0.15f;      // 0..1, lower = smoother (filters ~8-12 Hz hand shake)
static const float GAIN_SLOW = 6.0f;       // pixels per degree when moving slowly
static const float GAIN_FAST = 18.0f;      // pixels per degree on quick flicks
static const float FAST_DPS = 120.0f;      // speed where GAIN_FAST is reached
static const float STILL_DPS = 3.0f;       // "not moving" threshold for drift calibration
static const int STILL_SAMPLES = 200;      // ~1 s of stillness to (re)measure drift

static volatile bool s_enabled = false;
static volatile bool s_calibrated = false;
static volatile uint32_t s_freeze_until = 0;
static AirConfig s_cfg = {5, false, false, false};
static Preferences prefs;

struct Vec3 {
  float x, y, z;
};
static inline float dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline float norm(const Vec3 &a) { return sqrtf(dot(a, a)); }
static inline Vec3 scale(const Vec3 &a, float k) { return {a.x * k, a.y * k, a.z * k}; }
static inline Vec3 sub(const Vec3 &a, const Vec3 &b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }

static float speed_multiplier() {
  // speed 1..9 -> 0.4x .. 2.5x (5 = 1x)
  static const float table[10] = {1, 0.4f, 0.55f, 0.7f, 0.85f, 1.0f, 1.25f, 1.6f, 2.0f, 2.5f};
  uint8_t s = s_cfg.speed < 1 ? 1 : (s_cfg.speed > 9 ? 9 : s_cfg.speed);
  return table[s];
}

static float apply_gain(float rate_dps) {
  float a = fabsf(rate_dps);
  if (a < DEADZONE_DPS) return 0;
  a -= DEADZONE_DPS;
  float t = a / FAST_DPS;
  if (t > 1) t = 1;
  float gain = GAIN_SLOW + (GAIN_FAST - GAIN_SLOW) * t;
  float px_per_s = a * gain * speed_multiplier();
  return rate_dps < 0 ? -px_per_s : px_per_s;
}

static void air_task(void *) {
  Vec3 bias = {0, 0, 0};
  Vec3 grav = {0, 0, 0};
  Vec3 still_sum = {0, 0, 0};
  int still_count = 0;
  bool have_grav = false;
  float acc_x = 0, acc_y = 0;  // sub-pixel remainders
  float yaw_f = 0, pitch_f = 0;  // smoothed rates
  uint32_t last_send = millis();
  const float dt = 1.0f / SAMPLE_HZ;

  TickType_t wake = xTaskGetTickCount();
  for (;;) {
    vTaskDelayUntil(&wake, pdMS_TO_TICKS(5));
    ImuSample s;
    if (!imu_read(s)) continue;
    Vec3 gyro = {s.gx, s.gy, s.gz};
    Vec3 acc = {s.ax, s.ay, s.az};

    // Smoothed gravity direction (what "up" is right now)
    if (!have_grav) {
      grav = acc;
      have_grav = true;
    } else {
      grav = {grav.x + 0.03f * (acc.x - grav.x), grav.y + 0.03f * (acc.y - grav.y),
              grav.z + 0.03f * (acc.z - grav.z)};
    }

    // Gyro drift: whenever the board sits still for ~1 s, re-measure it
    Vec3 raw_motion = sub(gyro, bias);
    bool still = fabsf(raw_motion.x) < STILL_DPS && fabsf(raw_motion.y) < STILL_DPS &&
                 fabsf(raw_motion.z) < STILL_DPS;
    if (!s_calibrated) still = norm(gyro) < 8.0f;  // first time: bias may be large
    if (still) {
      still_sum = {still_sum.x + gyro.x, still_sum.y + gyro.y, still_sum.z + gyro.z};
      if (++still_count >= STILL_SAMPLES) {
        Vec3 avg = scale(still_sum, 1.0f / still_count);
        bias = s_calibrated ? Vec3{bias.x * 0.5f + avg.x * 0.5f, bias.y * 0.5f + avg.y * 0.5f,
                                   bias.z * 0.5f + avg.z * 0.5f}
                            : avg;
        if (!s_calibrated) {
          Serial.printf("[air] calibrated, drift %.2f %.2f %.2f dps\n", bias.x, bias.y, bias.z);
        }
        s_calibrated = true;
        still_sum = {0, 0, 0};
        still_count = 0;
      }
    } else {
      still_sum = {0, 0, 0};
      still_count = 0;
    }

    if (!s_enabled || !s_calibrated || !ble_hid_connected()) {
      acc_x = acc_y = 0;
      yaw_f = pitch_f = 0;
      last_send = millis();
      continue;
    }

    // Briefly frozen (e.g. a click switch was just pressed): drop the motion
    if ((int32_t)(millis() - s_freeze_until) < 0) {
      acc_x = acc_y = 0;
      yaw_f = pitch_f = 0;
      continue;
    }

    // Turning left/right = rotation around "up"; tilting = rotation around the
    // board's horizontal "right" axis. Using gravity keeps this correct even
    // when the remote is held at an angle.
    Vec3 w = sub(gyro, bias);
    float gn = norm(grav);
    if (gn < 0.3f) continue;
    Vec3 up = scale(grav, 1.0f / gn);
    Vec3 axis = s_cfg.right_is_y ? Vec3{0, 1, 0} : Vec3{1, 0, 0};
    Vec3 right = sub(axis, scale(up, dot(axis, up)));
    float rn = norm(right);
    if (rn < 0.2f) continue;  // pointing straight up/down: no sensible horizon
    right = scale(right, 1.0f / rn);

    float yaw_rate = dot(w, up);       // + = turning left (counter-clockwise from above)
    float pitch_rate = dot(w, right);  // + = nose tilting up

    yaw_f += SMOOTHING * (yaw_rate - yaw_f);
    pitch_f += SMOOTHING * (pitch_rate - pitch_f);

    float vx = -apply_gain(yaw_f);
    float vy = -apply_gain(pitch_f);
    if (s_cfg.invert_x) vx = -vx;
    if (s_cfg.invert_y) vy = -vy;
    acc_x += vx * dt;
    acc_y += vy * dt;

    uint32_t now = millis();
    if (now - last_send >= SEND_EVERY_MS) {
      last_send = now;
      int dx = (int)acc_x, dy = (int)acc_y;
      if (dx || dy) {
        acc_x -= dx;
        acc_y -= dy;
        mouse_move(dx, dy);
      }
    }
  }
}

void air_begin() {
  prefs.begin("airmouse", false);
  s_cfg.speed = prefs.getUChar("speed", 5);
  s_cfg.right_is_y = prefs.getBool("right_y", false);
  s_cfg.invert_x = prefs.getBool("inv_x", false);
  s_cfg.invert_y = prefs.getBool("inv_y", false);
  Serial.printf("[air] speed=%d right_is_y=%d invert_x=%d invert_y=%d\n", s_cfg.speed,
                s_cfg.right_is_y, s_cfg.invert_x, s_cfg.invert_y);
  xTaskCreatePinnedToCore(air_task, "air", 4096, nullptr, 5, nullptr, 1);
}

void air_set_enabled(bool on) {
  s_enabled = on;
  Serial.printf("[air] %s\n", on ? "ON" : "OFF");
}
bool air_enabled() { return s_enabled; }
void air_toggle() { air_set_enabled(!s_enabled); }
bool air_calibrated() { return s_calibrated; }
void air_freeze(uint32_t ms) { s_freeze_until = millis() + ms; }

AirConfig air_get_config() { return s_cfg; }

void air_set_config(const AirConfig &c) {
  s_cfg = c;
  if (s_cfg.speed < 1) s_cfg.speed = 1;
  if (s_cfg.speed > 9) s_cfg.speed = 9;
  prefs.putUChar("speed", s_cfg.speed);
  prefs.putBool("right_y", s_cfg.right_is_y);
  prefs.putBool("inv_x", s_cfg.invert_x);
  prefs.putBool("inv_y", s_cfg.invert_y);
  Serial.printf("[air] saved speed=%d right_is_y=%d invert_x=%d invert_y=%d\n", s_cfg.speed,
                s_cfg.right_is_y, s_cfg.invert_x, s_cfg.invert_y);
}
