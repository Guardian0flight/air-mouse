# Shire Air Mouse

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
