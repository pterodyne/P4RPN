# P4RPN

A touchscreen scientific calculator for the **Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3** (480 × 800, ST7701 / GT911). It uses classic four-level reverse Polish notation. Try `3 ENTER 4 + 5 ×` to get **35**. No equals key required.

![LCD digits, decimal comma, thousands grouping and hidden stack](docs/lcd.png)

| Scientific | Unit conversion | Settings |
|:---:|:---:|:---:|
| ![Stack and keyboard](docs/science.png) | ![US gallons to liters](docs/volume.png) | ![Timeout and rotation](docs/settings.png) |

| Standard landscape | Display settings |
|:---:|:---:|
| ![Standard landscape](docs/landscape.png) | ![Display settings](docs/display.png) |

These are host captures of the firmware’s LVGL UI. The host has no battery ADC, so voltage is unavailable. Physical rotation, touch alignment, battery accuracy and setting retention still need on-board checks.

## Controls

- **ENTER** duplicates X. SWAP, roll, LAST X and ten STO/RCL registers support longer calculations. Press **f** for gold functions, including **f ANGLE** for single-line view.
- Scientific functions include powers, roots, logarithms, trigonometry, factorial, percentages, degrees, radians and grads. Calculations use binary double precision, not a vintage ROM.
- **History** shows the last three successful calculation or conversion results in shaded red rows, newest at the bottom. They are separate from T/Z/Y. Tap a history result or the current X value for the [memory menu](docs/memory.png). Copy keeps a number on the calculator; tap a value and select Paste to recall it into X. Tap M0–M9 to replace the displayed slot immediately. These are the same registers as STO/RCL. History, clipboard and registers are RAM-only.
- **CONV** cycles through distance, volume, weight, temperature, area, speed, pressure, energy, power, time, kitchen and back to scientific mode. Choose a page, enter a value, press ENTER, then tap the source and destination units. **SCI** exits early.
- **SET** beside the battery opens settings. Under **Display**, choose Standard or seven-segment LCD digits, decimal point or comma, optional thousands grouping (`1,234.56` or `1.234,56`), and brightness from 10% to 100%. **T Z Y** hides or restores the stack without changing its values or hiding history. These preferences are saved in NVS.
- **General** controls the timeout. Choose 10, 30, 60 (default) or 120 seconds. The backlight goes off, not the processor. Tap once to wake without entering a key.
- **Lefty (landscape)** swaps the two key groups immediately, with numbers and operators on the left and functions on the right. The preference is saved in NVS and leaves portrait unchanged. [See left-handed layout](docs/lefty.png). Battery voltage is at the upper left.
- **Rotate** cycles clockwise through 0°, 90°, 180° and 270°. **Apply & restart** saves the rotation and restarts the display driver via a reboot. Timeout saves on selection. Both use NVS; the stack and calculator registers are volatile.
- Voltage is sampled at [BAT_ADC](https://files.waveshare.com/wiki/ESP32-P4-WIFI6-Touch-LCD-4.3/ESP32-P4-WIFI6-Touch-LCD-4.3-schematic.pdf) on GPIO20 using the 3:1 divider. Green above 3.90 V, amber from 3.60 through 3.90 V, red below. This is an approximate rail voltage, not charge percentage or proof a cell is present. The charger status test point does not report USB insertion to the CPU.

## Build and flash

Use ESP-IDF 5.5.5 with the ESP32-P4 tools installed and exported. The following configuration targets **3.x silicon** and 32 MB flash. Check your chip revision and back up the board first. A full merged flash can erase settings.

```sh
idf.py -DIDF_TARGET=esp32p4 '-DSDKCONFIG_DEFAULTS=sdkconfig.defaults;rev30.defaults' build
idf.py -p PORT flash
```

Replace `PORT` with the actual serial device. Start from a clean checkout; an existing sdkconfig overrides defaults. No account or network is needed to use the calculator. The first build downloads dependencies.

### Native tests

```sh
cc test.c main/calc.c -lm -o test && ./test
cc policy_test.c -o policy_test && ./policy_test
```

`host_test.c` additionally exercises LVGL hit testing, wake isolation and coordinate transforms. Link it and `main/calc.c` with a native LVGL build using `LV_CONF_SKIP`, `LV_MEM_SIZE=131072`, `LV_FONT_MONTSERRAT_20=1` and `LV_FONT_MONTSERRAT_32=1`. Run with argument 0, 1, 2 or 3 for the four orientations.

## Disclaimer and license

P4RPN was coded via **Hermes Agent using OpenAI Codex / Astra 6.3**. AI-generated code may contain errors. Verify important results independently. Use at your own risk; no warranty is provided. This is an independent project, not an official HP or Waveshare product.

Original project code is released under the [Zero-Clause BSD license](LICENSE) (0BSD). Third-party dependencies retain their own licenses.