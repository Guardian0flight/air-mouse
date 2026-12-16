#include "buttons.h"
#include "board_pins.h"
#include "ble_hid.h"
#include "air_mouse.h"
#include "power.h"
#include <Arduino.h>

// Switches connect the pin to GND, so pressed = LOW (internal pull-ups).
static const uint32_t DEBOUNCE_MS = 15;

enum Action { ACT_LEFT, ACT_RIGHT, ACT_AIR };

struct Button {
  const char *name;
  uint8_t pin;
  Action action;
  bool pressed;        // debounced state
  bool raw_last;
  uint32_t raw_changed;
};

static Button buttons[] = {
  {"left", BTN_LEFT, ACT_LEFT, false, false, 0},
  {"right", BTN_RIGHT, ACT_RIGHT, false, false, 0},
  {"air", BTN_AIR, ACT_AIR, false, false, 0},
  {"boot", BOOT_BTN, ACT_AIR, false, false, 0},
};

static void on_change(Button &b) {
  Serial.printf("[btn] %s %s\n", b.name, b.pressed ? "down" : "up");
  power_activity();
  switch (b.action) {
    case ACT_LEFT:
    case ACT_RIGHT: {
      uint8_t mb = b.action == ACT_LEFT ? MOUSE_LEFT : MOUSE_RIGHT;
      // Pressing a switch nudges the remote; hold the pointer still for a moment
      air_freeze(150);
      if (b.pressed) mouse_press(mb);
      else mouse_release(mb);
      break;
    }
    case ACT_AIR:
      if (b.pressed) air_toggle();
      break;
  }
}

void buttons_begin() {
  for (auto &b : buttons) {
    pinMode(b.pin, INPUT_PULLUP);
  }
  delay(5);
  for (auto &b : buttons) {
    b.raw_last = digitalRead(b.pin) == LOW;
    b.pressed = b.raw_last;  // don't fire for a switch already held at boot
    b.raw_changed = millis();
  }
  buttons_print_state();
}

void buttons_poll() {
  uint32_t now = millis();
  for (auto &b : buttons) {
    bool raw = digitalRead(b.pin) == LOW;
    if (raw != b.raw_last) {
      b.raw_last = raw;
      b.raw_changed = now;
    } else if (raw != b.pressed && now - b.raw_changed >= DEBOUNCE_MS) {
      b.pressed = raw;
      on_change(b);
    }
  }
}

void buttons_print_state() {
  Serial.print("[btn] state:");
  for (auto &b : buttons) {
    Serial.printf(" %s(GPIO%d)=%s", b.name, b.pin, digitalRead(b.pin) == LOW ? "PRESSED" : "up");
  }
  Serial.println();
}
