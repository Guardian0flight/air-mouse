# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

Firmware for a handheld BLE air mouse / remote ("Shire Air Mouse") for a Linux HTPC, on a **Waveshare ESP32-S3-Touch-LCD-1.69** (240x280 ST7789, CST816 touch, QMI8658 IMU, LiPo). PlatformIO + Arduino core 2.0.17, LVGL 8.4, NimBLE 1.4.3. `case/` holds a parametric CadQuery model of the 3D-printed case.

## Build, flash, debug

PlatformIO lives in its own venv (no global `pio`):

```bash
~/.platformio/penv/bin/pio run                 # build
~/.platformio/penv/bin/pio run -t upload       # build + flash over USB-C (/dev/ttyACM0)
```

- No unit tests or linter; verification is on hardware via the serial log and user testing.
- Upload fails with "device reports readiness to read but returned no data" if something else (e.g. your own serial reader) holds `/dev/ttyACM0`. Close it first.
- Open the port with pyserial `dtr=True, rts=False` (no reset). Other settings / older esptool left the board stuck in download mode; `platform_packages` pins esptool 4.8.1 for this reason.
- Decode a `Guru Meditation` backtrace with
  `~/.platformio/packages/toolchain-xtensa-esp32s3/bin/xtensa-esp32s3-elf-addr2line -pfiaC -e .pio/build/airmouse/firmware.elf <addrs>`.

### Serial commands (115200, newline-terminated; handled in `poll_serial()` in `src/main.cpp`)

`speed N`, `swap`, `invx`, `invy`, `air`, `cfg`, `btn`, `macros`, `macros reset`, `run N`, `wifi on|off`, plus test hooks:
- `shot` dumps the LVGL screen as hex RGB565 between `SHOT w h` / `ENDSHOT` lines (convert to PNG with PIL, little-endian 565). Use it to check UI changes visually before asking the user.
- `clock` prints time/sunrise/sunset/palette; `theme day|night|auto` forces a palette; `page N` jumps to a page; `wrapl` / `wrapr` trigger wrap-around paging.
- `intro`, `outro` play the hobbit-door animations; `doorf i|o <ms>` shows one frame (so `shot` can capture it), `doorclear` removes it.

Log lines are tagged `[ble] [air] [btn] [pwr] [ui] [door] [status] ...`; `[status]` prints every 5 s.

## Architecture

`setup()` order matters: SYS_EN held HIGH first (keeps battery power on), I2C mutex created before any I2C user, then display -> power -> IMU -> BLE -> air -> macros -> web -> `daynight_begin` (sets the palette) -> `ui_build` -> buttons -> `door_intro_play()` (blocking). `loop()` polls status/buttons/serial/web/power and calls `display_loop()` (LVGL `lv_timer_handler`).

Concurrency:
- `air_mouse.cpp` runs a 200 Hz task on core 1 (gyro -> mouse deltas); `macros.cpp` runs a queue-driven runner task. Both send HID reports from outside the LVGL loop.
- Touch and IMU share I2C: always take `I2CLock` (`src/i2c_bus.h`). HID report sends are serialized by a mutex in `ble_hid.cpp`.
- LVGL itself is only touched from `loop()`; the door animations block `loop()` and draw straight to the panel with `display_push()` (bypassing LVGL) for speed.

Modules:
- `ble_hid` - composite HID: keyboard (report 1), mouse with wheel/pan (2), consumer/media (3). Bonded "just works".
- `air_mouse` - gyro bias calibration on stillness, gravity-based yaw/pitch, EMA + deadzone + gain curve. Tuning persisted in Preferences namespace `airmouse`; `air_freeze(ms)` suppresses motion right after clicks.
- `buttons` - external choc switches to GND (LEFT GPIO2, RIGHT GPIO17, AIR GPIO18) + BOOT; pins in `board_pins.h` (from the Waveshare schematic).
- `macros` - JSON in LittleFS `/macros.json` (steps like `key:ctrl+alt+t`, `media:vol_up`, `text:...`, `delay:300`). Single key/media steps are "holdable" (press on touch-down, release on touch-up). UI rebuilds the grid when `macros_version()` changes.
- `web_config` + `web_page.h` - Wi-Fi off by default. Joins home Wi-Fi or opens AP `Shire-AirMouse-Setup` with a captive portal (DNS catch-all + manual DHCP DNS offer, because core 2.0.17 doesn't offer DNS). mDNS `airmouse.local`; API calls need the on-screen PIN in `X-Pin`. Idle-off after 15 min.
- `power` - screen dim/off timers, wake on touch (`display.cpp` swallows the waking touch), battery curve, PWR button (resting level is learned at boot; hold 2 s + release = `switch_off()`, which plays `door_outro_play()`, drops SYS_EN, and falls back to deep sleep on USB).
- UI: `ui.cpp` owns a 4-page LVGL tileview (Mouse, D-pad, Macros, Workshop) with wrap-around paging done by hand (press-to-release travel on the page background + snapshot slide). Pages live in `ui_*.cpp`; shared widgets in `ui_widgets.cpp`; leaf-brooch art is drawn at boot onto canvases in `leaf_art.cpp`.

LVGL pitfalls hit here:
- `lv_tileview_get_tile_act()` is NULL until the first page change; derive the page from `lv_obj_get_scroll_x()`.
- Software polygons are limited to ~16 edges (`_LV_MASK_MAX_NUM`); more points silently drop edges. `hobbit_door.cpp` uses its own scanline rasterizer instead.
- Interactive controls clear `LV_OBJ_FLAG_SCROLL_CHAIN` so swipes on them never change pages; pages themselves are non-scrollable (decorations near edges would otherwise add scrollbars).
- Large buffers (canvases, snapshots) go in PSRAM via `heap_caps_malloc(..., MALLOC_CAP_SPIRAM)`.

## UI style

Colors only via the role macros in `src/ui_theme.h` (`COLOR_BUTTON`, `COLOR_TEXT`, ..., which read the active `UiPalette`; `DOOR_*` constants for the door scene), never `lv_color_hex` literals in UI code. Palettes live in `src/ui_theme.cpp` (Shire by day, Mirkwood by night). `daynight.cpp` picks one from sunrise/sunset (PCF85063 RTC, else a brief NTP fetch over saved home Wi-Fi via `web_time_sync()`) (location/TZ: `ui_config.h` defaults, overridden by Preferences `daynight` set via `/api/location`; the page can also set the clock via `/api/time`) and calls `ui_set_palette()`, which deletes and rebuilds the tileview and dots: anything a page keeps across builds (timers, widget lists, cached state) must be reset in its build function. Leaf art redraws itself when `ui_pal` changes. User-facing names, labels, captions and screen timings come from `src/ui_config.h`; `docs/CUSTOMIZING.md` is the user guide to both files, so keep it in step. Leaf greens, bark brown, silver "mithril" accents, round green door buttons, elven leaf-brooch decorations from `leaf_art.h`. Keep decorations out of title areas and away from the panel's rounded corners; keep labels plain.

## Case (`case/`)

`case.py` is a CadQuery model; all measurements are constants at the top (board/glass from Waveshare's dimension drawing, depths measured by the user). CadQuery is not installed system-wide; it lives in a git-ignored venv at `case/.venv` (recreate with `python3 -m venv case/.venv && case/.venv/bin/pip install cadquery matplotlib`).

```bash
case/.venv/bin/python case/case.py              # -> case/out/*.step (import into Onshape), *.stl (print-oriented), fit_test_head.stl
case/.venv/bin/python case/render.py case/out   # depth-shaded PNG views for checking
```

Screen mounting: the glass sits on top of the front face in a 0.5 mm recess; the hole below is sized to the metal frame under the glass (wider than the PCB), so the board drops through.

The user designs in Onshape, so STEP is the hand-off format.
