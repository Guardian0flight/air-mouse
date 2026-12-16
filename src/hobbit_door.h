// Startup and closing animations: going in through a round hobbit door, and back out.
#pragma once
#include <stdint.h>

// Door swings open, we go through it into the lamplight, then fade to the UI. ~2.5 s.
void door_intro_play();

// The reverse: back out of the doorway, the door swings shut, the screen fades dark. ~2.4 s.
// Leaves the backlight off.
void door_outro_play();

// For checking the drawing: show one frame (ms into the intro or outro) and leave it up.
void door_debug_frame(bool outro, uint32_t ms);
void door_debug_clear();
