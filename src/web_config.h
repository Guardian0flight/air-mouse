// Wi-Fi macro editor. Off until turned on from the Workshop page.
//  - No home Wi-Fi saved yet: the board makes its own setup network; you join it
//    and enter your home Wi-Fi name and password on the page.
//  - Home Wi-Fi saved: the board joins it; open http://airmouse.local
// Every change needs the 6-digit PIN shown on the board's screen.
#pragma once
#include <Arduino.h>

enum WebMode { WEB_OFF, WEB_CONNECTING, WEB_ONLINE, WEB_SETUP_AP };

void web_begin();
void web_loop();  // call every loop()

void web_set_enabled(bool on);
bool web_enabled();
WebMode web_mode();

String web_pin();       // PIN to type on the phone
String web_address();   // e.g. "192.168.1.40" or "192.168.4.1"
String web_ap_name();   // setup network name (setup mode)
String web_ap_pass();   // setup network password (setup mode)
String web_home_ssid(); // saved home network ("" if none)
String web_note();      // last problem, e.g. "Couldn't join MyWifi"

void web_forget_wifi();
uint32_t web_version();

// Joins home Wi-Fi briefly in the background to get the time from the internet, then
// turns Wi-Fi off again (unless the Workshop page turned it on meanwhile).
void web_time_sync();  // bumped whenever anything above changes
