// Builders for each swipeable page (internal to the UI).
#pragma once
#include <lvgl.h>

void page_mouse_build(lv_obj_t *page);
void page_dpad_build(lv_obj_t *page);
void page_macros_build(lv_obj_t *page);
void page_macros_poll();  // rebuilds the grid if the macro list changed
void page_workshop_build(lv_obj_t *page);
void page_workshop_poll();
