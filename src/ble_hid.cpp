#include "ble_hid.h"
#include "ui_config.h"
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>

static const uint8_t RID_KEYBOARD = 1;
static const uint8_t RID_MOUSE = 2;
static const uint8_t RID_MEDIA = 3;

static const uint8_t REPORT_MAP[] = {
  // ---- Keyboard (report 1): modifiers, reserved, 6 keys ----
  0x05, 0x01, 0x09, 0x06, 0xA1, 0x01, 0x85, RID_KEYBOARD,
  0x05, 0x07, 0x19, 0xE0, 0x29, 0xE7, 0x15, 0x00, 0x25, 0x01,
  0x75, 0x01, 0x95, 0x08, 0x81, 0x02,
  0x95, 0x01, 0x75, 0x08, 0x81, 0x01,
  0x95, 0x06, 0x75, 0x08, 0x15, 0x00, 0x25, 0x65,
  0x05, 0x07, 0x19, 0x00, 0x29, 0x65, 0x81, 0x00,
  0xC0,
  // ---- Mouse (report 2): buttons, x, y, wheel, horizontal pan ----
  0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x85, RID_MOUSE,
  0x09, 0x01, 0xA1, 0x00,
  0x05, 0x09, 0x19, 0x01, 0x29, 0x05, 0x15, 0x00, 0x25, 0x01,
  0x95, 0x05, 0x75, 0x01, 0x81, 0x02,
  0x95, 0x01, 0x75, 0x03, 0x81, 0x03,
  0x05, 0x01, 0x09, 0x30, 0x09, 0x31, 0x09, 0x38,
  0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x03, 0x81, 0x06,
  0x05, 0x0C, 0x0A, 0x38, 0x02,
  0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x01, 0x81, 0x06,
  0xC0, 0xC0,
  // ---- Consumer control (report 3): one 16-bit usage ----
  0x05, 0x0C, 0x09, 0x01, 0xA1, 0x01, 0x85, RID_MEDIA,
  0x15, 0x00, 0x26, 0xFF, 0x03, 0x19, 0x00, 0x2A, 0xFF, 0x03,
  0x75, 0x10, 0x95, 0x01, 0x81, 0x00,
  0xC0,
};

static NimBLEHIDDevice *hid;
static NimBLECharacteristic *in_keyboard, *in_mouse, *in_media;
static volatile bool connected = false;
static uint8_t mouse_buttons = 0;

// Reports are sent from the UI and the air-mouse task, so serialize them.
static SemaphoreHandle_t report_mutex = xSemaphoreCreateMutex();
struct ReportLock {
  ReportLock() { xSemaphoreTake(report_mutex, portMAX_DELAY); }
  ~ReportLock() { xSemaphoreGive(report_mutex); }
};

class ServerCallbacks : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer *server, ble_gap_conn_desc *desc) override {
    connected = true;
    Serial.println("[ble] connected");
  }
  void onDisconnect(NimBLEServer *server) override {
    connected = false;
    Serial.println("[ble] disconnected, advertising again");
  }
  void onAuthenticationComplete(ble_gap_conn_desc *desc) override {
    Serial.printf("[ble] pairing %s (bonded=%d)\n",
                  desc->sec_state.encrypted ? "OK" : "FAILED", desc->sec_state.bonded);
  }
};

void ble_hid_begin(const char *name) {
  NimBLEDevice::init(name);
  NimBLEDevice::setPower(ESP_PWR_LVL_P9);
  // Bonding + secure connections, "just works" pairing (no PIN on the remote)
  NimBLEDevice::setSecurityAuth(true, false, true);
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);

  NimBLEServer *server = NimBLEDevice::createServer();
  server->setCallbacks(new ServerCallbacks());

  hid = new NimBLEHIDDevice(server);
  in_keyboard = hid->inputReport(RID_KEYBOARD);
  in_mouse = hid->inputReport(RID_MOUSE);
  in_media = hid->inputReport(RID_MEDIA);
  hid->manufacturer()->setValue(DEVICE_MAKER);
  hid->pnp(0x02, 0xE502, 0xA111, 0x0210);
  hid->hidInfo(0x00, 0x01);
  hid->reportMap((uint8_t *)REPORT_MAP, sizeof(REPORT_MAP));
  hid->startServices();
  hid->setBatteryLevel(100);

  NimBLEAdvertising *adv = server->getAdvertising();
  adv->setAppearance(0x03C2);  // HID mouse
  adv->addServiceUUID(hid->hidService()->getUUID());
  adv->setScanResponse(true);
  adv->start();
  Serial.printf("[ble] advertising as \"%s\" (%s)\n", name,
                NimBLEDevice::getAddress().toString().c_str());
}

bool ble_hid_connected() { return connected; }

static void send_mouse(int dx, int dy, int wheel, int pan) {
  if (!connected) return;
  ReportLock lock;
  uint8_t r[5] = {mouse_buttons, (uint8_t)(int8_t)dx, (uint8_t)(int8_t)dy,
                  (uint8_t)(int8_t)wheel, (uint8_t)(int8_t)pan};
  in_mouse->setValue(r, sizeof(r));
  in_mouse->notify();
}

static int clamp127(int v) { return v > 127 ? 127 : (v < -127 ? -127 : v); }

void mouse_move(int dx, int dy, int wheel, int pan) {
  // Split large moves into several reports so nothing is clipped
  while (dx || dy || wheel || pan) {
    int sx = clamp127(dx), sy = clamp127(dy), sw = clamp127(wheel), sp = clamp127(pan);
    send_mouse(sx, sy, sw, sp);
    dx -= sx; dy -= sy; wheel -= sw; pan -= sp;
  }
}

void mouse_press(uint8_t b) {
  { ReportLock lock; mouse_buttons |= b; }
  send_mouse(0, 0, 0, 0);
}
void mouse_release(uint8_t b) {
  { ReportLock lock; mouse_buttons &= ~b; }
  send_mouse(0, 0, 0, 0);
}
void mouse_click(uint8_t b) { mouse_press(b); delay(10); mouse_release(b); }

void key_press(uint8_t modifiers, uint8_t keycode) {
  if (!connected) return;
  ReportLock lock;
  uint8_t r[8] = {modifiers, 0, keycode, 0, 0, 0, 0, 0};
  in_keyboard->setValue(r, sizeof(r));
  in_keyboard->notify();
}

void key_release_all() {
  if (!connected) return;
  ReportLock lock;
  uint8_t r[8] = {0};
  in_keyboard->setValue(r, sizeof(r));
  in_keyboard->notify();
}

void key_tap(uint8_t modifiers, uint8_t keycode) {
  key_press(modifiers, keycode);
  delay(10);
  key_release_all();
}

void media_press(uint16_t usage) {
  if (!connected) return;
  ReportLock lock;
  uint8_t r[2] = {(uint8_t)(usage & 0xFF), (uint8_t)(usage >> 8)};
  in_media->setValue(r, 2);
  in_media->notify();
}

void media_release() {
  if (!connected) return;
  ReportLock lock;
  uint8_t z[2] = {0, 0};
  in_media->setValue(z, 2);
  in_media->notify();
}

void media_tap(uint16_t usage) {
  media_press(usage);
  delay(10);
  media_release();
}

void ble_hid_set_battery(uint8_t percent) {
  if (hid) hid->setBatteryLevel(percent);
}
