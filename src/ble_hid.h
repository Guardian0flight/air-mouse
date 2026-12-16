// Bluetooth LE HID: one device that is a mouse, a keyboard and a media remote.
#pragma once
#include <stdint.h>

#define MOUSE_LEFT   0x01
#define MOUSE_RIGHT  0x02
#define MOUSE_MIDDLE 0x04

void ble_hid_begin(const char *name);
bool ble_hid_connected();

// Mouse
void mouse_move(int dx, int dy, int wheel = 0, int pan = 0);
void mouse_press(uint8_t buttons);
void mouse_release(uint8_t buttons);
void mouse_click(uint8_t buttons);

// Keyboard (HID usage codes; modifiers are the HID modifier bitmask)
void key_press(uint8_t modifiers, uint8_t keycode);
void key_release_all();
void key_tap(uint8_t modifiers, uint8_t keycode);

// Media / consumer-control keys (HID consumer usage, e.g. 0xCD play/pause)
void media_press(uint16_t usage);
void media_release();
void media_tap(uint16_t usage);

// 0-100, shown as the device battery level on the PC
void ble_hid_set_battery(uint8_t percent);
