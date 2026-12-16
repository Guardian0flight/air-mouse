# Third-party software

This project's own code, case model and artwork are under the [MIT License](LICENSE).
It is built with the open-source software below, which keeps its own licenses. None of
it is copied into this repository: PlatformIO and pip download it when you build.

## Compiled into the firmware

| Component | Version | License | Source |
|---|---|---|---|
| Arduino core for ESP32 | 2.0.17 | LGPL-2.1 | https://github.com/espressif/arduino-esp32 |
| ESP-IDF (used by the Arduino core) | 4.4 | Apache-2.0 | https://github.com/espressif/esp-idf |
| LVGL (graphics library) | 8.4.0 | MIT | https://github.com/lvgl/lvgl |
| Montserrat font (bundled with LVGL) | | SIL OFL 1.1 | https://github.com/JulietaUla/Montserrat |
| Font Awesome Free symbols (bundled with LVGL) | | SIL OFL 1.1 (font) | https://fontawesome.com/license/free |
| GFX Library for Arduino | 1.4.9 | BSD-style (Adafruit GFX license) | https://github.com/moononournation/Arduino_GFX |
| NimBLE-Arduino (Bluetooth LE) | 1.4.3 | Apache-2.0 | https://github.com/h2zero/NimBLE-Arduino |
| ArduinoJson | 7.4.3 | MIT | https://github.com/bblanchon/ArduinoJson |

**If you share compiled firmware** (a `.bin` file) rather than the source, these licenses
ask you to pass on their copyright and license notices. The Arduino core's LGPL-2.1 also
asks that people can rebuild the firmware against a modified core; sharing this
repository's source alongside the binary covers that.

## Tools used to make the case (not part of the firmware)

| Tool | License | Source |
|---|---|---|
| CadQuery | Apache-2.0 | https://github.com/CadQuery/cadquery |
| matplotlib | Matplotlib license (BSD-style) | https://matplotlib.org |
| Pillow (screenshot conversion) | MIT-CMU | https://python-pillow.org |

## Other

- The sunrise/sunset calculation in `src/daynight.cpp` follows the published
  [sunrise equation](https://en.wikipedia.org/wiki/Sunrise_equation) (a formula, written
  from scratch here).
- Board dimensions in `case/case.py` come from Waveshare's published dimension drawing
  for the ESP32-S3-Touch-LCD-1.69, plus our own measurements.

## Names

"The Shire", "Mirkwood", "hobbit" and other names from J.R.R. Tolkien's works are
trademarks of their owners and are used here only to describe the look of this fan-made
theme. This project is not affiliated with or endorsed by the Tolkien Estate, Middle-earth
Enterprises or any film studio. All artwork in this repository (leaf brooches, hobbit-door
scene) was drawn in code for this project.
