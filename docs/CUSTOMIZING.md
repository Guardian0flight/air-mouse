# Customizing the Shire Air Mouse

Most of the look and wording lives in **two files**, so you can make the remote your own
without reading the rest of the code:

| File | What it controls |
|---|---|
| [`src/ui_theme.h`](../src/ui_theme.h) | Every colour on every screen, plus the hobbit-door scene |
| [`src/ui_config.h`](../src/ui_config.h) | Bluetooth name, page titles, button labels, captions, brightness, sleep timers, animations on/off |

After any change, rebuild and flash (board plugged in over USB-C):

```bash
~/.platformio/penv/bin/pio run -t upload
```

If the upload says the port is busy, close any serial monitor first.

---

## 1. Change the colours

### Use a ready-made theme
Open `src/ui_theme.h` and change one line:

```c
#define UI_THEME UI_THEME_SHIRE      // light green (default)
#define UI_THEME UI_THEME_MIRKWOOD   // dark forest at night
```

### Make your own theme
1. Copy the whole `#elif UI_THEME == UI_THEME_MIRKWOOD` block (down to the next `#else`).
2. Paste it above `#else`, change the name, e.g. `#elif UI_THEME == UI_THEME_RIVENDELL`.
3. Add `#define UI_THEME_RIVENDELL 3` next to the other theme numbers and select it.
4. Change the colours. Each is `0xRRGGBB` hex, the same as web colours.

Every colour is named for **what it does**, so you know what you are changing:

| Name | Used for |
|---|---|
| `COLOR_BG_TOP`, `COLOR_BG_BOTTOM` | Screen background gradient |
| `COLOR_TITLE` | Page titles, the Wi-Fi PIN |
| `COLOR_TEXT`, `COLOR_TEXT_SOFT` | Normal text, hints |
| `COLOR_TEXT_WARN` | Low-battery warning |
| `COLOR_PANEL`, `COLOR_PANEL_PRESSED`, `COLOR_BORDER` | Pill buttons, swipe pad, their outlines |
| `COLOR_BUTTON`, `COLOR_BUTTON_PRESSED`, `COLOR_TEXT_ON_BUTTON` | Round doors, macro tiles, Air ON, page dots |
| `COLOR_DOOR_CAPTION` | "Left"/"Right" on the round doors |
| `COLOR_ACTIVE` | Outline of anything switched on or being touched |
| `COLOR_ACCENT` | Thin outlines, swipe-pad arrows, divider line |
| `COLOR_LEAF`, `COLOR_LEAF_DEEP` | Faint leaves in the bottom corners |
| `COLOR_METAL`, `COLOR_METAL_DARK` | Silver on the leaf brooches |
| `COLOR_ENAMEL`, `COLOR_ENAMEL_LIGHT` | Green enamel on the leaf brooches |
| `COLOR_LAMP_WAITING*` | Small title brooch while not connected |
| `DOOR_*` | The start-up / shut-down hobbit-door scene (shared by all themes) |

**Tips**
- Keep text and its background far apart in brightness, or it is hard to read on a small screen.
- The screen shows 16-bit colour: two shades that differ only slightly may look identical.
- Want gold brooches instead of silver? Change `COLOR_METAL` / `COLOR_METAL_DARK` only.

## 2. Change names, words and timings

Everything in `src/ui_config.h` is a plain setting with a comment:

- **`DEVICE_NAME`**: the name the computer shows when pairing. If you change it after pairing,
  remove the remote in the computer's Bluetooth settings and pair again.
- **`SHOW_INTRO` / `SHOW_OUTRO`**: set to `0` to skip the hobbit-door animations.
- **`INTRO_CAPTION` / `OUTRO_CAPTION`**: text under the door (about 16 letters fit).
- **Titles and labels**: page titles about 12 letters, button labels about 6.
- **Brightness and sleep**: `SCREEN_BRIGHTNESS` (0-255), dim level, and seconds before
  dimming / switching the screen off.
- **`PAGE_WRAP_SLIDE_MS`**: how long the slide takes when you swipe past the last page.

## 3. Change the macro buttons (no code needed)

The Macros page is edited from your phone:

1. Open the **Workshop** page on the remote and switch Wi-Fi on.
2. Join the Wi-Fi network shown on screen, or open `http://airmouse.local` if the remote
   is already on your home Wi-Fi.
3. Enter the PIN from the screen, then add, rename, reorder or delete macros.

Each macro is a list of steps:

| Step | Does |
|---|---|
| `key:ctrl+alt+t` | Key combo. Modifiers: `ctrl` `shift` `alt` `super` |
| `key:f`, `key:esc`, `key:f11`, `key:up` | A single key |
| `media:vol_up` | Media key: `play_pause` `next` `prev` `stop` `vol_up` `vol_down` `mute` `fast_forward` `rewind` |
| `text:hello` | Types text (US keyboard layout) |
| `delay:300` | Waits, in milliseconds |

A macro that is a single `key:` or `media:` step can be **held** like a real key
(e.g. hold Vol + to keep turning it up). The first-boot defaults are in `src/macros.cpp`.

## 4. Going further (code changes)

- **Leaf-brooch art**: drawn in `src/leaf_art.cpp`. `add_corner_sprigs()` places the corner
  decorations on every page (called from `ui_build()` in `src/ui.cpp`); remove that call for
  plain pages.
- **Hobbit-door scene**: `src/hobbit_door.cpp`. The timeline is in `intro_at()` /
  `outro_at()` (times in milliseconds); the drawing is in `draw_background()` and `draw_scene()`.
- **Pages**: each page is its own file, `src/ui_*.cpp`, built from the shared widgets in
  `src/ui_widgets.cpp` (`make_page_title`, `make_oak_button`, round doors).
- **Swipe-pad feel**: the constants at the top of `src/ui_dpad.cpp` (`STEP_PX` = finger travel
  per arrow press, repeat delay and rate).
- **Air-mouse feel**: speed and axis directions can be changed live over USB serial with
  `speed N`, `swap`, `invx`, `invy` (115200 baud), and are remembered.
- **Buttons / pins**: `src/board_pins.h`.

### Checking a change without the board in your hand
With the board on USB, send `shot` over serial to get a screenshot of the screen (see
`CLAUDE.md` for the format), and `page N` to jump to a page first.

## 5. The case

The 3D-printable case is `case/case.py` (CadQuery). Every measurement is a named constant at
the top of the file, with a comment saying what it is. See the project README for how to
rebuild the STEP/STL files.
