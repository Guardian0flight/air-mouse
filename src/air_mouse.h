// Turns the motion sensor into pointer movement.
#pragma once
#include <stdint.h>

struct AirConfig {
  uint8_t speed;      // 1 (slow) .. 9 (fast)
  bool right_is_y;    // which board axis points "right" when held like a remote
  bool invert_x;
  bool invert_y;
};

// Starts the 200 Hz motion task. Call after imu_begin() and ble_hid_begin().
void air_begin();

void air_set_enabled(bool on);
bool air_enabled();
void air_toggle();

// Ignore motion for a short time, so pressing a switch doesn't jerk the pointer.
void air_freeze(uint32_t ms);

// True once the gyro drift has been measured (board held still ~1 s).
bool air_calibrated();

AirConfig air_get_config();
void air_set_config(const AirConfig &c);  // also saves to flash
