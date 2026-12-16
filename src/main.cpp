// Air Mouse - Step 8: power saving (screen sleep, PWR button, battery curve).
#include <Arduino.h>
#include <Wire.h>
#include "board_pins.h"
#include "i2c_bus.h"
#include "display.h"
#include "imu.h"
#include "ble_hid.h"
#include "air_mouse.h"
#include "buttons.h"
#include "macros.h"
#include "web_config.h"
#include "power.h"
#include "hobbit_door.h"
#include "ui.h"
#include "ui_config.h"
#include "daynight.h"

// Firmware version: release builds set it from the Git tag (-DFW_VERSION=\"v1.0.0\").
#ifndef FW_VERSION
#define FW_VERSION "dev"
#endif

static bool imu_ok = false;

static void update_status() {
  bool conn = ble_hid_connected();
  ui_set_connected(conn);
  ui_poll();
  ui_set_air(air_enabled(), air_calibrated());

  static uint32_t last_bat = 0;
  if (last_bat == 0 || millis() - last_bat > 5000) {
    last_bat = millis();
    int p = battery_percent();
    ui_set_battery(p, battery_low());
    ble_hid_set_battery(p);
  }

  static uint32_t last_log = 0;
  if (millis() - last_log > 5000) {
    last_log = millis();
    Serial.printf("[status] ble=%s touch=%s imu=%s air=%s calibrated=%s bat=%.2fV (%d%%) screen=%s\n",
                  conn ? "connected" : "advertising", touch_ok() ? "ok" : "MISSING",
                  imu_ok ? "ok" : "MISSING", air_enabled() ? "on" : "off",
                  air_calibrated() ? "yes" : "no", battery_volts(), battery_percent(),
                  power_screen_off() ? "off" : "on");
  }
}

// Serial commands, e.g. "speed 6", "swap", "invx", "invy", "air", "cfg", "btn",
// "macros", "run 3", "macros reset".
static void poll_serial() {
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') {
      if (line.length() < 40) line += c;
      continue;
    }
    line.trim();
    if (line.length() == 0) continue;
    AirConfig cfg = air_get_config();
    if (line.startsWith("speed ")) {
      cfg.speed = line.substring(6).toInt();
      air_set_config(cfg);
      ui_refresh_speed();
    } else if (line == "swap") {
      cfg.right_is_y = !cfg.right_is_y;
      air_set_config(cfg);
    } else if (line == "invx") {
      cfg.invert_x = !cfg.invert_x;
      air_set_config(cfg);
    } else if (line == "invy") {
      cfg.invert_y = !cfg.invert_y;
      air_set_config(cfg);
    } else if (line == "air") {
      air_toggle();
    } else if (line == "macros") {
      Serial.println(macros_to_json());
    } else if (line == "macros reset") {
      macros_reset_defaults();
      Serial.println("[macros] reset to defaults");
    } else if (line.startsWith("run ")) {
      int n = line.substring(4).toInt();
      if (n >= 1 && n <= macros_count()) macro_run(n - 1);
      else Serial.println("[macros] no such macro");
    } else if (line == "wifi on" || line == "wifi off") {
      web_set_enabled(line == "wifi on");
    } else if (line == "shot") {
      ui_screenshot();
    } else if (line.startsWith("page ")) {
      ui_show_page(line.substring(5).toInt());
    } else if (line == "version") {
      Serial.printf("[main] %s firmware %s\n", DEVICE_NAME, FW_VERSION);
    } else if (line == "clock") {
      clock_print_status();
    } else if (line.startsWith("theme ")) {  // theme day | night | auto
      String m = line.substring(6);
      daynight_force(m == "day" ? 1 : m == "night" ? 2 : 0);
    } else if (line == "intro") {
      door_intro_play();
    } else if (line == "outro") {
      door_outro_play();
      display_set_brightness(SCREEN_BRIGHTNESS);
    } else if (line.startsWith("doorf ")) {  // doorf i|o <ms>: show one animation frame
      door_debug_frame(line.charAt(6) == 'o', line.substring(8).toInt());
    } else if (line == "doorclear") {
      door_debug_clear();
    } else if (line == "wrapl") {
      ui_wrap(-1);
    } else if (line == "wrapr") {
      ui_wrap(1);
    } else if (line == "btn") {
      buttons_print_state();
    } else if (line == "cfg") {
      Serial.printf("[cfg] speed=%d right_is_y=%d invert_x=%d invert_y=%d\n", cfg.speed,
                    cfg.right_is_y, cfg.invert_x, cfg.invert_y);
    } else {
      Serial.println("commands: speed <1-9> | swap | invx | invy | air | cfg | btn | macros | run <n> | macros reset | wifi on|off | page <0-3> | shot");
    }
    line = "";
  }
}

void setup() {
  // Keep the board powered when running from battery
  pinMode(SYS_EN, OUTPUT);
  digitalWrite(SYS_EN, HIGH);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  Serial.begin(115200);
  delay(300);
  Serial.printf("\n=== %s firmware %s ===\n", DEVICE_NAME, FW_VERSION);

  i2c_mutex();  // create the bus lock before any task uses I2C
  Wire.begin(I2C_SDA, I2C_SCL, 400000);
  analogReadResolution(12);

  if (!display_begin()) Serial.println("[main] display init failed");
  power_begin();
  display_set_brightness(0);  // the door animation fades the screen up
  imu_ok = imu_begin();
  ble_hid_begin(DEVICE_NAME);
  if (imu_ok) air_begin();
  macros_begin();
  web_begin();
  daynight_begin();  // picks the day or night palette before the screen is built
  ui_build();
  buttons_begin();
  door_intro_play();
  power_activity();
}

void loop() {
  static uint32_t last = 0;
  if (millis() - last > 100) {
    last = millis();
    update_status();
  }
  buttons_poll();
  poll_serial();
  web_loop();
  daynight_loop();
  power_loop();
  display_loop();
  delay(5);
}
