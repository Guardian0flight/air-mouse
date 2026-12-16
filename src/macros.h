// Macros: named lists of steps, saved as /macros.json on the board's flash.
//
// Each step is a short string:
//   "key:ctrl+alt+t"     key combo (modifiers: ctrl shift alt super)
//   "key:super"          modifier on its own
//   "media:vol_up"       media key (play_pause next prev stop vol_up vol_down mute
//                         fast_forward rewind)
//   "text:hello world"   types text (US keyboard layout)
//   "delay:300"          wait, in milliseconds
#pragma once
#include <Arduino.h>
#include <vector>

struct Macro {
  String name;
  std::vector<String> steps;
};

void macros_begin();  // mounts flash, loads macros (writes defaults on first boot)

int macros_count();
String macro_name(int index);
std::vector<Macro> macros_get_all();

// Replace every macro and save. Returns false if the list is invalid.
bool macros_set_all(const std::vector<Macro> &list, String *error = nullptr);
void macros_reset_defaults();

// JSON text of the whole list, in the same format as /macros.json.
String macros_to_json();
bool macros_from_json(const String &json, String *error = nullptr);

// A macro that is exactly one key or media step can be held like a real key.
bool macro_is_holdable(int index);
void macro_hold_press(int index);
void macro_hold_release(int index);

// Runs a macro in the background (doesn't block the screen).
void macro_run(int index);

// Checks one step string; returns an error message, or "" if it is valid.
String macro_check_step(const String &step);

// Bumped whenever the macro list changes, so the screen knows to rebuild.
uint32_t macros_version();
