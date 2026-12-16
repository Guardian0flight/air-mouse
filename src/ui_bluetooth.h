// Bluetooth panel: pick which paired computer the remote talks to, pair a new one, or
// forget one. Opened from the Workshop page; covers the whole screen.
#pragma once

void bt_panel_open();
void bt_panel_close();  // also called before the screen is rebuilt
void bt_panel_poll();   // a few times a second: keeps it up to date
bool bt_panel_is_open();
