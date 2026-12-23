# Hardware

## Confirmed LCD configuration

The project owner physically verified the ILI9341 module and wiring. The LCD foundation has since run on the Nano ESP32 and shown its centered title. The owner has physically validated and approved the current M02 constellation appearance, including the `NEURAL_ENERGY` palette. M03 physics changes still require physical review.

| LCD signal / setting | ESP32-S3 GPIO / value |
|---|---:|
| SPI SCLK | GPIO48 (occupied by LCD SPI clock) |
| SPI MOSI | GPIO38 |
| SPI MISO | Not connected; disabled (`-1`) |
| SPI data/command | GPIO17 |
| SPI chip select | GPIO21 |
| Panel reset | GPIO18 |
| Panel busy | Disabled (`-1`) |
| LCD backlight | No PWM GPIO assigned (`-1`); unmanaged |
| SPI host | `SPI2_HOST` |
| SPI mode | 0 |
| Write frequency | 40 MHz |
| Read frequency setting | 16 MHz (panel readback is disabled) |
| 3-wire SPI | Disabled |
| SPI lock | Enabled |
| DMA channel | `SPI_DMA_CH_AUTO` |
| Native panel dimensions | 240 × 320 |
| Landscape rotation | 1; expected logical area 320 × 240 |
| Panel offsets / rotation offset | 0 / 0 / 0 |
| Readable / invert / RGB order / 16-bit data length | false / false / false / false |
| Shared bus | false |
| Backlight | No GPIO; unmanaged, no PWM output |

LovyanGFX bus and panel settings are centralized in `include/BoardDisplayConfig.h` and applied by `src/DisplayDriver.cpp`. The owner's sample listed a `Light_PWM` object with `pin_bl = -1`, non-inverted, 44.1 kHz, channel 7; the firmware leaves the backlight unmanaged because no backlight GPIO is wired. The panel is initialized once by `DisplayDriver`; application and renderer code receive that same device. `begin()` sets RGB565 and landscape rotation, then checks that LovyanGFX reports 320 × 240.

## Other hardware and open items

- The active PlatformIO environment is named `arduino_nano_esp32`, but the exact physical Nano ESP32 board/revision has not been independently recorded here. Keep the PlatformIO board selection under review against the actual board.
- Backlight wiring/control is unknown. The confirmed configuration assigns no GPIO and must remain so until verified.
- LED ring model, power requirements, and data GPIO are unknown. No ring pin is assigned.
- Touch hardware/controller and wiring have not been established in this project snapshot; no touch driver is configured.
- No IMU, audio output, or persistent configuration has been established for this display milestone.

## Display test mode

The diagnostic renderer is independent of USB Serial, agent integrations, and the LED ring. Set `-DNC_DISPLAY_TEST_MODE=1` in the active environment's `build_flags` in `platformio.ini`, build and upload, then restore `0` to disable it. On boot it shows red, green, then blue screens with edge/orientation markers and labels, followed by a black-background diagnostic scene. These diagnostics are separate from the normal constellation artwork.

The diagnostic loop is nonblocking and uses elapsed time for animation. See [VISUAL_ENGINE.md](VISUAL_ENGINE.md) for the active renderer's buffering strategy, memory report and build instructions.

## Physical validation procedure

The LCD wiring was physically verified by the owner, the M01 centered title was reported running on the Nano ESP32, and the current M02 star size, glow and `NEURAL_ENERGY` palette were physically approved. For M03, upload is intentionally a separate manual action. Review this checklist after an owner-authorized upload: observe whether clusters remain recognizable, stars move smoothly without jitter, temporary links appear and disappear gradually, node creation/removal fades cleanly, particles never jump to unrelated links, and the black background and M02 color hierarchy remain intact. Watch for overcrowding, flicker or tearing and compare cadence with the 40 ms render target. Keep M03 hardware validation pending until the owner reports results.

From the project root on macOS, enable diagnostics, compile, and upload with:

```sh
mkdir -p .pio/platforms .pio/packages .pio/platformio-core
ln -s ~/.platformio/platforms/espressif32 .pio/platforms/espressif32
for item in ~/.platformio/packages/*; do ln -s "$item" ".pio/packages/${item##*/}"; done
sed -i '' 's/-DNC_DISPLAY_TEST_MODE=0/-DNC_DISPLAY_TEST_MODE=1/' platformio.ini
PLATFORMIO_CORE_DIR=.pio/platformio-core PLATFORMIO_PLATFORMS_DIR=.pio/platforms PLATFORMIO_PACKAGES_DIR=.pio/packages ~/.platformio/penv/bin/pio run -e arduino_nano_esp32
PLATFORMIO_CORE_DIR=.pio/platformio-core PLATFORMIO_PLATFORMS_DIR=.pio/platforms PLATFORMIO_PACKAGES_DIR=.pio/packages ~/.platformio/penv/bin/pio run -e arduino_nano_esp32 -t upload
```

The first three lines are one-time setup and should be skipped if those local symlinks already exist. Upload is intentionally a separate command. Connect the Nano ESP32 and confirm the selected upload port before running it. After testing, disable diagnostics with:

```sh
sed -i '' 's/-DNC_DISPLAY_TEST_MODE=1/-DNC_DISPLAY_TEST_MODE=0/' platformio.ini
```

Validation checklist:

- Orientation: confirm the landscape image is 320 pixels wide by 240 high; red/green markers appear at the top corners and blue/white markers at the bottom corners.
- RGB: confirm the first three full-screen phases are red, green, and blue, with no swapped channels or unexpected inversion.
- Boundaries: verify the thin inset border and all four corner markers are visible without clipping or wrapping.
- Animation: observe stars twinkle, particles move along connections, and nodes pulse smoothly after the color phases.
- Chromatic refinement: verify blue, cyan, violet and amber stars remain distinguishable; most stars should remain cool-toned, with warm accents appearing occasionally. Check that the inner halo remains saturated, the outer halo is dim but colored, and only the small core is pale.
- Flicker: watch for tearing, flashes, or full-screen instability during the black-background scene. The direct-draw path has not yet been assessed on-panel.
- Frame timing: use a high-frame-rate camera to record the animated scene and inspect consecutive visible update intervals; the target is about 40 ms per frame (25 FPS). USB Serial is not needed by this renderer.
