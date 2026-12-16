# Customizing the Shire Air Mouse

Most of the look and wording lives in **three files**, so you can make the remote your own
without reading the rest of the code:

| File | What it controls |
|---|---|
| [`src/ui_theme.cpp`](../src/ui_theme.cpp) | The colour palettes: Shire (day) and Mirkwood (night), or your own |
| [`src/ui_config.h`](../src/ui_config.h) | Which palette shows when, your location for sunset, Bluetooth name, titles, labels, captions, brightness, sleep timers, animations on/off |
| [`src/ui_theme.h`](../src/ui_theme.h) | The hobbit-door scene colours (`DOOR_*`) and the list of palette fields |

After any change, rebuild and flash (board plugged in over USB-C):

```bash
~/.platformio/penv/bin/pio run -t upload
```

If the upload says the port is busy, close any serial monitor first.

---

## 1. Colours, day and night

### Day and night
The screen shows the **Shire** palette from sunrise to sunset and **Mirkwood** after dark.

**Your location** is easiest to set from your phone: the **Day and night** card on the
Workshop web page (see [BUILD.md, section 9](BUILD.md#9-using-it)). The remote remembers it.

In `src/ui_config.h`:

- `LATITUDE` / `LONGITUDE` / `TIME_ZONE`: the location used until one is saved from the
  web page (decimal degrees, west is negative).
- `DAY_PALETTE` / `NIGHT_PALETTE`: which palette to use for each.
- `AUTO_DAY_NIGHT 0`: always use the day palette.

**How the remote knows the time.** The board has a clock chip. When it doesn't know the
time (first start, or the battery ran flat), the remote joins your **saved home Wi-Fi**
for a few seconds after switching on, fetches the time, and turns Wi-Fi off again. Save
your Wi-Fi once from the Workshop page (section 3). With no saved Wi-Fi it stays on the
day palette.

The switch at sunrise or sunset waits until the screen has dimmed or gone off, so the
screen never changes while you're using it.

### Change a palette
Open `src/ui_theme.cpp`. Each line is one colour, named for **what it does**, as
`0xRRGGBB` hex (the same as web colours):

| Name | Used for |
|---|---|
| `bg_top`, `bg_bottom` | Screen background gradient |
| `title` | Page titles, the Wi-Fi PIN |
| `text`, `text_soft` | Normal text, hints |
| `text_warn` | Low-battery warning |
| `panel`, `panel_pressed`, `border` | Pill buttons, swipe pad, their outlines |
| `button`, `button_pressed`, `text_on_button` | Round doors, macro tiles, Air ON, page dots |
| `door_caption` | "Left"/"Right" on the round doors |
| `active` | Outline of anything switched on or being touched |
| `accent` | Thin outlines, swipe-pad arrows, divider line |
| `leaf`, `leaf_deep` | Faint leaves in the corners |
| `metal`, `metal_dark` | Silver on the leaf brooches |
| `enamel`, `enamel_light` | Green enamel on the leaf brooches |
| `lamp_waiting`, `lamp_waiting_lt` | Small title brooch while not connected |

Keep the lines in order: the `/* name */` comment says which colour each one is.

### Make your own palette
1. Copy the whole `PALETTE_MIRKWOOD` block in `src/ui_theme.cpp` and rename it,
   e.g. `PALETTE_RIVENDELL` (and its `"Mirkwood"` name string).
2. In `src/ui_theme.h`, add `extern const UiPalette PALETTE_RIVENDELL;` next to the others.
3. In `src/ui_config.h`, set it as `DAY_PALETTE` or `NIGHT_PALETTE`.

### Try palettes without waiting for sunset
Over USB serial (115200 baud): `theme day`, `theme night`, `theme auto`. `clock` prints
the time, today's sunrise and sunset, and the palette in use.

**Tips**
- Keep text and its background far apart in brightness, or it is hard to read on a small screen.
- The screen shows 16-bit colour: two shades that differ only slightly may look identical.
- Want gold brooches instead of silver? Change `metal` / `metal_dark` only.
- The hobbit-door start-up scene keeps its own colours (`DOOR_*` in `src/ui_theme.h`).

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
