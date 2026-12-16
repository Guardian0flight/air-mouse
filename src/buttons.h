// Physical buttons: 3 external choc switches + the on-board BOOT button.
#pragma once

void buttons_begin();
void buttons_poll();  // call every loop; debounces and acts on presses

// Prints each button's raw state (for checking wiring).
void buttons_print_state();
