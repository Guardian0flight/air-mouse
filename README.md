# Shire Air Mouse

![License: MIT](https://img.shields.io/badge/license-MIT-green.svg)

A handheld Bluetooth air mouse and remote for a Linux home-theatre PC, with a
Lord-of-the-Rings Shire theme: leafy greens, elven leaf-brooch art and a hobbit door that
opens when it starts up and closes when it switches off.

- **Air mouse**: point and tilt to move the pointer (gyro), with physical left/right click
  switches and an Air on/off button
- **D-pad page**: swipe for arrow keys, tap for Enter, plus Back and Menu
- **Macros page**: one-tap shortcuts and media keys, edited from your phone over Wi-Fi
- **Workshop page**: Wi-Fi setup, PIN and status
- **Day and night themes**: Shire colours by day, dark Mirkwood after sunset (time from the
  board's clock chip, or briefly from home Wi-Fi)
- Pairs as a normal Bluetooth keyboard + mouse + media remote, no software needed on the PC
- 3D-printable wand-style case (`case/`)

## Screenshots

Screenshots taken from the device itself (240 x 280 screen).

**By day: Shire**

![Air Mouse, D-pad and Macros pages in the light Shire theme](docs/images/day.png)

**After sunset: Mirkwood**

![The same pages in the dark Mirkwood theme](docs/images/night.png)

**Start-up: through the hobbit door** (it plays in reverse when switching off)

![Start-up animation: the round green door opens and the view moves into the lamplit hall](docs/images/door_intro.png)

## Hardware

- Waveshare **ESP32-S3-Touch-LCD-1.69** (240x280 touch screen, IMU, battery charger)
- 3.7 V LiPo battery (3000 mAh, 67 x 36 x 12 mm fits the case)
- 3 Kailh Choc switches wired to GND: Left click GPIO2, Right click GPIO17, Air GPIO18
- 6 x M2 self-tapping screws, 6-10 mm long, for the case

## Build and flash

Uses [PlatformIO](https://platformio.org/):

```bash
pio run -t upload
```

Then pair "Shire Air Mouse" from the PC's Bluetooth settings.

## Make it your own

Colours, day/night switching, names, labels, animations and screen timings are all in a few
commented files.
See **[docs/CUSTOMIZING.md](docs/CUSTOMIZING.md)**.

## Case

`case/case.py` is a parametric CadQuery model. To rebuild the STEP (for Onshape / other CAD)
and STL (for printing) files:

```bash
python3 -m venv case/.venv && case/.venv/bin/pip install cadquery matplotlib
case/.venv/bin/python case/case.py              # writes case/out/*.step, *.stl
case/.venv/bin/python case/render.py case/out   # preview images
```

Print `fit_test_head.stl` first to check the screen and side buttons fit your board.

![Case views: the front with a hobbit-door arch around the screen, the back with an engraved leaf, and the inside of both halves](case/out/views.png)

## License

The firmware, case model and artwork in this repository are released under the
**[MIT License](LICENSE)**: you're free to use, change, share and sell them, as long as you
keep the copyright notice.

The project is built with open-source libraries that keep their own licenses (LVGL, NimBLE,
ArduinoJson, the ESP32 Arduino core and others). See
**[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)** for the full list, and for what to
include if you share compiled firmware.

This is a fan-made project, not affiliated with or endorsed by the Tolkien Estate,
Middle-earth Enterprises or any film studio. Tolkien names are used only to describe the
theme; all artwork was drawn in code for this project.
