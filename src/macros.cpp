#include "macros.h"
#include "ble_hid.h"
#include <ArduinoJson.h>
#include <LittleFS.h>

static const char *MACRO_FILE = "/macros.json";
static const int MAX_MACROS = 24;
static const int MAX_STEPS = 32;
static const int MAX_NAME = 16;

static std::vector<Macro> s_macros;
static SemaphoreHandle_t s_mutex;
static QueueHandle_t s_queue;
static volatile uint32_t s_version = 1;

struct Lock {
  Lock() { xSemaphoreTake(s_mutex, portMAX_DELAY); }
  ~Lock() { xSemaphoreGive(s_mutex); }
};

// ---------------- Defaults (Linux HTPC) ----------------
static std::vector<Macro> default_macros() {
  return {
    {"Play", {"media:play_pause"}},
    {"Mute", {"media:mute"}},
    {"Vol -", {"media:vol_down"}},
    {"Vol +", {"media:vol_up"}},
    {"Prev", {"media:prev"}},
    {"Next", {"media:next"}},
    {"Full screen", {"key:f"}},
    {"Home", {"key:super"}},
    {"Close", {"key:alt+f4"}},
  };
}

// ---------------- Key tables ----------------
struct NamedCode {
  const char *name;
  uint16_t code;
};

static const NamedCode KEY_NAMES[] = {
  {"enter", 0x28}, {"return", 0x28}, {"esc", 0x29}, {"escape", 0x29}, {"backspace", 0x2A},
  {"tab", 0x2B}, {"space", 0x2C}, {"minus", 0x2D}, {"equal", 0x2E}, {"capslock", 0x39},
  {"f1", 0x3A}, {"f2", 0x3B}, {"f3", 0x3C}, {"f4", 0x3D}, {"f5", 0x3E}, {"f6", 0x3F},
  {"f7", 0x40}, {"f8", 0x41}, {"f9", 0x42}, {"f10", 0x43}, {"f11", 0x44}, {"f12", 0x45},
  {"printscreen", 0x46}, {"scrolllock", 0x47}, {"pause", 0x48}, {"insert", 0x49},
  {"home", 0x4A}, {"pageup", 0x4B}, {"delete", 0x4C}, {"del", 0x4C}, {"end", 0x4D},
  {"pagedown", 0x4E}, {"right", 0x4F}, {"left", 0x50}, {"down", 0x51}, {"up", 0x52},
  {"menu", 0x65}, {"comma", 0x36}, {"period", 0x37}, {"slash", 0x38},
};

static const NamedCode MEDIA_NAMES[] = {
  {"play_pause", 0xCD}, {"play", 0xCD}, {"pause", 0xCD}, {"next", 0xB5}, {"prev", 0xB6},
  {"previous", 0xB6}, {"stop", 0xB7}, {"fast_forward", 0xB3}, {"rewind", 0xB4},
  {"vol_up", 0xE9}, {"vol_down", 0xEA}, {"mute", 0xE2},
};

static const uint8_t MOD_CTRL = 0x01, MOD_SHIFT = 0x02, MOD_ALT = 0x04, MOD_SUPER = 0x08;

// US layout: printable ASCII -> keycode (+ shift)
static bool ascii_to_key(char c, uint8_t &key, bool &shift) {
  shift = false;
  if (c >= 'a' && c <= 'z') { key = 0x04 + (c - 'a'); return true; }
  if (c >= 'A' && c <= 'Z') { key = 0x04 + (c - 'A'); shift = true; return true; }
  if (c >= '1' && c <= '9') { key = 0x1E + (c - '1'); return true; }
  if (c == '0') { key = 0x27; return true; }
  static const char *shifted_digits = "!@#$%^&*()";
  const char *d = strchr(shifted_digits, c);
  if (d && c) { key = 0x1E + (d - shifted_digits); shift = true; return true; }
  static const char plain[] = " \n\t-=[]\\;'`,./";
  static const uint8_t plain_codes[] = {0x2C, 0x28, 0x2B, 0x2D, 0x2E, 0x2F, 0x30, 0x31,
                                        0x33, 0x34, 0x35, 0x36, 0x37, 0x38};
  static const char shifted[] = "_+{}|:\"~<>?";
  static const uint8_t shifted_codes[] = {0x2D, 0x2E, 0x2F, 0x30, 0x31, 0x33, 0x34, 0x35,
                                          0x36, 0x37, 0x38};
  const char *p = strchr(plain, c);
  if (p && c) { key = plain_codes[p - plain]; return true; }
  p = strchr(shifted, c);
  if (p && c) { key = shifted_codes[p - shifted]; shift = true; return true; }
  return false;
}

static bool lookup(const NamedCode *table, size_t n, const String &name, uint16_t &code) {
  for (size_t i = 0; i < n; i++) {
    if (name.equalsIgnoreCase(table[i].name)) {
      code = table[i].code;
      return true;
    }
  }
  return false;
}

// "ctrl+alt+t" -> modifiers + key. Key may be 0 for a modifier on its own.
static bool parse_combo(const String &combo, uint8_t &mods, uint8_t &key, String *error) {
  mods = 0;
  key = 0;
  int start = 0;
  String s = combo;
  s.trim();
  if (s.length() == 0) { if (error) *error = "empty key"; return false; }
  while (start <= (int)s.length()) {
    int plus = s.indexOf('+', start);
    // allow "ctrl++" meaning the + key
    if (plus == start && plus == (int)s.length() - 1) plus = -1;
    String part = plus < 0 ? s.substring(start) : s.substring(start, plus);
    part.trim();
    String lower = part;
    lower.toLowerCase();
    if (lower == "ctrl" || lower == "control") mods |= MOD_CTRL;
    else if (lower == "shift") mods |= MOD_SHIFT;
    else if (lower == "alt") mods |= MOD_ALT;
    else if (lower == "super" || lower == "win" || lower == "meta" || lower == "gui") mods |= MOD_SUPER;
    else {
      if (key) { if (error) *error = "only one non-modifier key allowed: " + part; return false; }
      uint16_t code;
      bool shift;
      if (lookup(KEY_NAMES, sizeof(KEY_NAMES) / sizeof(KEY_NAMES[0]), lower, code)) {
        key = code;
      } else if (part.length() == 1 && ascii_to_key(lower[0], key, shift)) {
        if (shift) mods |= MOD_SHIFT;
      } else {
        if (error) *error = "unknown key: " + part;
        return false;
      }
    }
    if (plus < 0) break;
    start = plus + 1;
  }
  if (!mods && !key) { if (error) *error = "empty key"; return false; }
  return true;
}

String macro_check_step(const String &step) {
  int colon = step.indexOf(':');
  if (colon < 0) return "step needs a type, e.g. key:, media:, text:, delay:";
  String type = step.substring(0, colon);
  String arg = step.substring(colon + 1);
  type.toLowerCase();
  if (type == "key") {
    uint8_t m, k;
    String err;
    return parse_combo(arg, m, k, &err) ? "" : err;
  }
  if (type == "media") {
    uint16_t code;
    String a = arg;
    a.trim();
    return lookup(MEDIA_NAMES, sizeof(MEDIA_NAMES) / sizeof(MEDIA_NAMES[0]), a, code)
               ? ""
               : "unknown media key: " + arg;
  }
  if (type == "text") {
    for (size_t i = 0; i < arg.length(); i++) {
      uint8_t k;
      bool sh;
      if (!ascii_to_key(arg[i], k, sh)) return String("can't type character: ") + arg[i];
    }
    return "";
  }
  if (type == "delay") {
    long ms = arg.toInt();
    return (ms > 0 && ms <= 10000) ? "" : "delay must be 1-10000 ms";
  }
  return "unknown step type: " + type;
}

static void run_step(const String &step) {
  int colon = step.indexOf(':');
  if (colon < 0) return;
  String type = step.substring(0, colon);
  String arg = step.substring(colon + 1);
  type.toLowerCase();
  if (type == "key") {
    uint8_t m, k;
    if (parse_combo(arg, m, k, nullptr)) key_tap(m, k);
  } else if (type == "media") {
    uint16_t code;
    arg.trim();
    if (lookup(MEDIA_NAMES, sizeof(MEDIA_NAMES) / sizeof(MEDIA_NAMES[0]), arg, code)) media_tap(code);
  } else if (type == "text") {
    for (size_t i = 0; i < arg.length(); i++) {
      uint8_t k;
      bool sh;
      if (ascii_to_key(arg[i], k, sh)) {
        key_tap(sh ? MOD_SHIFT : 0, k);
        delay(5);
      }
    }
  } else if (type == "delay") {
    delay(arg.toInt());
  }
  delay(15);  // small gap so the PC sees separate key presses
}

// ---------------- Storage ----------------
static bool validate(const std::vector<Macro> &list, String *error) {
  if (list.size() > MAX_MACROS) {
    if (error) *error = "at most " + String(MAX_MACROS) + " macros";
    return false;
  }
  for (size_t i = 0; i < list.size(); i++) {
    const Macro &m = list[i];
    String where = "macro " + String(i + 1);
    if (m.name.length() == 0 || m.name.length() > MAX_NAME) {
      if (error) *error = where + ": name must be 1-" + String(MAX_NAME) + " characters";
      return false;
    }
    if (m.steps.empty() || m.steps.size() > MAX_STEPS) {
      if (error) *error = where + " (" + m.name + "): needs 1-" + String(MAX_STEPS) + " steps";
      return false;
    }
    for (const String &st : m.steps) {
      String err = macro_check_step(st);
      if (err.length()) {
        if (error) *error = where + " (" + m.name + "): " + err;
        return false;
      }
    }
  }
  return true;
}

static String to_json(const std::vector<Macro> &list) {
  JsonDocument doc;
  JsonArray arr = doc["macros"].to<JsonArray>();
  for (const Macro &m : list) {
    JsonObject o = arr.add<JsonObject>();
    o["name"] = m.name;
    JsonArray steps = o["do"].to<JsonArray>();
    for (const String &st : m.steps) steps.add(st);
  }
  String out;
  serializeJsonPretty(doc, out);
  return out;
}

static bool parse_json(const String &json, std::vector<Macro> &out, String *error) {
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, json);
  if (err) {
    if (error) *error = String("bad JSON: ") + err.c_str();
    return false;
  }
  JsonArray arr = doc["macros"].as<JsonArray>();
  if (arr.isNull()) {
    if (error) *error = "missing \"macros\" list";
    return false;
  }
  out.clear();
  for (JsonObject o : arr) {
    Macro m;
    m.name = o["name"] | "";
    for (JsonVariant v : o["do"].as<JsonArray>()) m.steps.push_back(v.as<String>());
    out.push_back(m);
  }
  return validate(out, error);
}

static void save_locked() {
  File f = LittleFS.open(MACRO_FILE, "w");
  if (!f) {
    Serial.println("[macros] could not write file");
    return;
  }
  f.print(to_json(s_macros));
  f.close();
}

// ---------------- Runner task ----------------
static void runner_task(void *) {
  int index;
  for (;;) {
    if (xQueueReceive(s_queue, &index, portMAX_DELAY) != pdTRUE) continue;
    Macro m;
    {
      Lock lock;
      if (index < 0 || index >= (int)s_macros.size()) continue;
      m = s_macros[index];
    }
    Serial.printf("[macros] run \"%s\"\n", m.name.c_str());
    for (const String &st : m.steps) run_step(st);
  }
}

// ---------------- Public API ----------------
void macros_begin() {
  s_mutex = xSemaphoreCreateMutex();
  s_queue = xQueueCreate(4, sizeof(int));
  if (!LittleFS.begin(true)) {
    Serial.println("[macros] flash filesystem failed; using defaults");
    s_macros = default_macros();
  } else if (!LittleFS.exists(MACRO_FILE)) {
    s_macros = default_macros();
    save_locked();
    Serial.println("[macros] wrote default macros");
  } else {
    File f = LittleFS.open(MACRO_FILE, "r");
    String json = f.readString();
    f.close();
    String err;
    if (!parse_json(json, s_macros, &err)) {
      Serial.printf("[macros] %s: %s; using defaults\n", MACRO_FILE, err.c_str());
      s_macros = default_macros();
    }
  }
  Serial.printf("[macros] %d loaded\n", (int)s_macros.size());
  xTaskCreatePinnedToCore(runner_task, "macros", 4096, nullptr, 3, nullptr, 1);
}

int macros_count() {
  Lock lock;
  return s_macros.size();
}

String macro_name(int index) {
  Lock lock;
  return (index >= 0 && index < (int)s_macros.size()) ? s_macros[index].name : "";
}

std::vector<Macro> macros_get_all() {
  Lock lock;
  return s_macros;
}

bool macros_set_all(const std::vector<Macro> &list, String *error) {
  if (!validate(list, error)) return false;
  Lock lock;
  s_macros = list;
  save_locked();
  s_version++;
  return true;
}

void macros_reset_defaults() { macros_set_all(default_macros()); }

String macros_to_json() {
  Lock lock;
  return to_json(s_macros);
}

bool macros_from_json(const String &json, String *error) {
  std::vector<Macro> list;
  if (!parse_json(json, list, error)) return false;
  return macros_set_all(list, error);
}

bool macro_is_holdable(int index) {
  Lock lock;
  if (index < 0 || index >= (int)s_macros.size()) return false;
  const Macro &m = s_macros[index];
  if (m.steps.size() != 1) return false;
  String t = m.steps[0].substring(0, m.steps[0].indexOf(':'));
  t.toLowerCase();
  return t == "key" || t == "media";
}

static String first_step(int index) {
  Lock lock;
  return (index >= 0 && index < (int)s_macros.size()) ? s_macros[index].steps[0] : "";
}

void macro_hold_press(int index) {
  String st = first_step(index);
  Serial.printf("[macros] hold %s\n", st.c_str());
  int colon = st.indexOf(':');
  if (colon < 0) return;
  String type = st.substring(0, colon), arg = st.substring(colon + 1);
  type.toLowerCase();
  arg.trim();
  if (type == "key") {
    uint8_t m, k;
    if (parse_combo(arg, m, k, nullptr)) key_press(m, k);
  } else {
    uint16_t code;
    if (lookup(MEDIA_NAMES, sizeof(MEDIA_NAMES) / sizeof(MEDIA_NAMES[0]), arg, code)) media_press(code);
  }
}

void macro_hold_release(int index) {
  Serial.println("[macros] let go");
  key_release_all();
  media_release();
}

void macro_run(int index) { xQueueSend(s_queue, &index, 0); }

uint32_t macros_version() { return s_version; }
