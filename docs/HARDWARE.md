# Hardware

## Current physical wiring

The verified LCD wiring and unmanaged backlight configuration are fixed. The 8-pixel linear LED strip is connected with DIN to Arduino D7 / ESP32 GPIO10, VCC to VUSB (OUT), and GND to common GND. Arduino's Nano ESP32 documentation calls the USB 5 V output VBUS. It is powered directly from USB and is inactive when the board is powered through VIN. Arduino's USB guidance gives 4.4–5.5 V for that supply line; the board documentation does not set a universal current allowance for LED strips. Check the actual strip voltage/current requirements against the USB source, cable, board path and all other loads. This connection does not imply support for arbitrary strip length or current. Use a suitable external regulated supply only when required by the strip specifications or available USB budget; keep grounds common and do not connect positive supply outputs together. The strip chipset and color order remain unverified. No level converter or protection component is documented as installed.

| Function | Arduino Nano ESP32 pin | ESP32-S3 GPIO / setting |
|---|---|---:|
| LCD SCLK | D13 | GPIO48 |
| LCD MOSI | D11 | GPIO38 |
| LCD CS | D10 | GPIO21 |
| LCD DC | D8 | GPIO17 |
| LCD RESET | D9 | GPIO18 |
| LCD MISO | Not connected | Disabled (`-1`) |
| LCD backlight | Existing unmanaged configuration | No GPIO (`-1`) |
| LED DIN | D7 | GPIO10 |
| LED VCC | VUSB (OUT) | USB-powered 5 V output (VBUS) |
| LED GND | Common GND | — |

References: [Arduino Nano ESP32 datasheet](https://docs-content.arduino.cc/resources/datasheets/ABX00083-datasheet.pdf) and [Arduino VUSB/VBUS guidance](https://support.arduino.cc/hc/en-us/articles/360014779679-Supply-USB-power-via-the-VUSB-VBUS-or-5V-pin-on-Nano-boards).

> Latest owner report (2026-12-24): M01–M07 are completed and real Codex activity has produced visible LCD states. The owner physically tested the LED diagnostic at baseline `3a3d7a5` and confirmed that it works. This diagnostic approval is separate from integrated LCD+LED operation. The strip remains 8 LEDs at physical D7 / GPIO10; actual chipset, supply voltage and color order are not explicitly confirmed.


> Historical status notice: this M08 gate exception predates the later owner reports that M07 was completed and real Codex activity appeared on the LCD. See current status above.


> M07 Claude Code adapter IMPLEMENTED; real-session/LCD validation PENDING. Installed CLI2.1.353 and current official hook schemas researched. No active Claude settings changed. M06 remains owner-approved (`01a4735`), visuals/firmware `abda943`; M08 is not started. See [integration procedure](CLAUDE_CODE_INTEGRATION.md). Earlier authorization/pending notes below are historical.


> Owner M06 approval (2026-12-24): collector→USB→LCD physically confirmed. M06 COMPLETED, implementation baseline `01a4735`; visual baseline `abda943`. Earlier pending notes are historical. Throughput, reconnect stress, MCU/runtime performance and sprite metrics remain unmeasured. M07 explicitly authorized; M08 not authorized.


> M06 host collector IMPLEMENTED (2026-12-24); automated validation recorded below and in [COLLECTOR.md](COLLECTOR.md). M04/M05 remain owner-approved at `abda943`. Host→physical USB→LCD collector validation is pending; M07 is not authorized. Firmware/visual sources are unchanged.


> Owner approval, 2026-12-24: `abda943` is the physically approved visual and external-event baseline. M04 and M05 are COMPLETED. Approved USB serial processing, ambient/operational separation, semantic colors, dynamic composition, node placement/separation, connections/particles, extended persistence and slow fading. Earlier pending/failed review notes below are historical. Frame cadence, render/physics cost, sprite allocation, quantitative flicker and burst/reconnect throughput remain unmeasured. M06 is explicitly authorized; M07 is not.


> 2026-12-24 galaxy recovery: owner review of `195759e` found overlapping blue-white spheres and poor cluster/color distinction. Added collision-aware spatial hierarchy, unique live anchor slots, operational home forces, and `galaxy-validation`. See [findings and retest](GALAXY_VALIDATION.md). M05 remains open for physical approval; no M06 or upload.


> 2026-12-24: Owner physical visual review of `23366d7` FAILED. M05 remains open. Regression recovery restores ambient packets/visibility, persistent entity links, category colors and transient effects while preserving dual layers. See [recovery evidence and event matrix](VISUAL_REGRESSION_RECOVERY.md). Corrected firmware still requires owner physical validation; do not start M06.


## Confirmed LCD configuration

The project owner physically verified the ILI9341 module and wiring. The LCD foundation has since run on the Nano ESP32 and shown its centered title. The owner has physically validated and approved the current M02 constellation appearance, including the `NEURAL_ENERGY` palette, and reports that M03 works correctly on hardware. Quantitative physics timing, frame cadence, sprite allocation and flicker remain unmeasured.

| LCD signal / setting | Arduino pin | ESP32-S3 GPIO / value |
|---|---|---|
| SPI SCLK | D13 | GPIO48 (occupied by LCD SPI clock) |
| SPI MOSI | D11 | GPIO38 |
| SPI MISO | Not connected | Disabled (`-1`) |
| SPI data/command | D8 | GPIO17 |
| SPI chip select | D10 | GPIO21 |
| Panel reset | D9 | GPIO18 |
| Panel busy | — | Disabled (`-1`) |
| LCD backlight | Existing unmanaged configuration | No PWM GPIO assigned (`-1`) |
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
- LED strip: 8 linear pixels, D7/GPIO10 data, VUSB (OUT) power and common GND. The USB output is inactive under VIN power; available strip current depends on the USB source and shared loads. Exact strip current requirement, chipset and color order remain unverified. Firmware retains the existing WS2812B-compatible/GRB FastLED configuration, 40/255 brightness cap and FastLED 3.10.8. The LED diagnostic path was physically tested; integrated LCD+LED behavior remains pending validation. See [LED_STRIP.md](LED_STRIP.md).
- Touch hardware/controller and wiring have not been established in this project snapshot; no touch driver is configured.
- No IMU, audio output, or persistent configuration has been established for this display milestone.

## Display test mode

The display diagnostic is independent of USB Serial, agent integrations and the proposed 8-LED strip. Set `-DNC_DISPLAY_TEST_MODE=1` in the display diagnostic environment, build and upload, then restore the normal environment. On boot it shows red, green, then blue screens with edge/orientation markers and labels, followed by a black-background diagnostic scene. LED diagnostics have their own environment; see [LED_STRIP.md](LED_STRIP.md).

The diagnostic loop is nonblocking and uses elapsed time for animation. See [VISUAL_ENGINE.md](VISUAL_ENGINE.md) for the active renderer's buffering strategy, memory report and build instructions.

## M04 event visualization review

M04 is not physically validated yet. Build normal mode with `pio run -e arduino_nano_esp32`. The normal standalone scene injects a synthetic session/agent/tool sequence after about six seconds; review the cyan session, electric-blue agent, violet tool, mint completion pulse, temporary links and gradual fades while checking that the M02 star size/glow/palette and M03 motion remain intact. Diagnostic mode can be compiled with `NC_DISPLAY_TEST_MODE=1`; restore `0` afterward. No upload is performed by either build command. See [EVENT_ENGINE.md](EVENT_ENGINE.md) for exact scenario and native-test details.

## M05 USB CDC protocol review

The installed Nano ESP32 board definition enables CDC on boot and the framework maps `Serial` to USB CDC; the firmware uses 115200 baud and does not wait for the host. Build DEMO with `pio run -e arduino_nano_esp32` or SERIAL with `pio run -e arduino_nano_esp32_serial`. For manual testing, identify the USB CDC port and manually upload a SERIAL build if physical validation is desired. The paced default fixture command is `python3 tools/send_fixture.py /dev/cu.usbmodemXXXX --interval 3 --fresh-session`; the sender waits 2.5 seconds after opening the port, writes one newline-terminated event at a time, checks completion, and flushes each write. Watch the session node, agent node and tool node appear one by one while the base artwork remains animated. For troubleshooting, manually upload `arduino_nano_esp32_serial_debug`; its temporary LCD overlay reports source mode, byte/line counts, valid/rejected/duplicate/accepted counts, active event entities, last event and rejection reason. Diagnostics do not write to USB Serial. M05 remains physically unvalidated after this fix; no firmware upload was performed by the implementation task. See [EVENT_PROTOCOL.md](EVENT_PROTOCOL.md).

## Physical validation procedure

The LCD wiring was physically verified by the owner, the M01 centered title was reported running on the Nano ESP32, and the current M02 star size, glow and `NEURAL_ENERGY` palette were physically approved. The owner has since physically tested M03 and confirmed that it works correctly. The following checklist records the validation points for future regression checks: verify that clusters remain recognizable, stars move smoothly without jitter, temporary links appear and disappear gradually, node creation/removal fades cleanly, particles never jump to unrelated links, and the black background and M02 color hierarchy remain intact. Quantitative physics timing, cadence, sprite allocation and flicker were not included in the owner's report.

Build the normal M03 scene from the project root on macOS. This compile command does not upload:

```sh
PLATFORMIO_CORE_DIR=.pio/platformio-core PLATFORMIO_PLATFORMS_DIR=.pio/platforms PLATFORMIO_PACKAGES_DIR=.pio/packages ~/.platformio/penv/bin/pio run -e arduino_nano_esp32
```

For physical M03 review, keep `NC_DISPLAY_TEST_MODE=0`, connect the Nano ESP32, confirm the selected port and invoke this upload command manually:

```sh
PLATFORMIO_CORE_DIR=.pio/platformio-core PLATFORMIO_PLATFORMS_DIR=.pio/platforms PLATFORMIO_PACKAGES_DIR=.pio/packages ~/.platformio/penv/bin/pio run -e arduino_nano_esp32 -t upload
```

Diagnostic mode can still be compiled by changing the build flag to `-DNC_DISPLAY_TEST_MODE=1`; it checks panel RGB/orientation but does not run M03 graph physics. Restore `0` before building or uploading the normal artwork. The workspace-local PlatformIO paths above assume the symlink setup described in the development log has already been completed.

Validation checklist:

- Orientation: confirm the landscape image is 320 pixels wide by 240 high; red/green markers appear at the top corners and blue/white markers at the bottom corners.
- RGB: confirm the first three full-screen phases are red, green, and blue, with no swapped channels or unexpected inversion.
- Boundaries: verify the thin inset border and all four corner markers are visible without clipping or wrapping.
- Animation: observe stars twinkle, particles move along connections, and nodes pulse smoothly after the color phases.
- Chromatic refinement: verify blue, cyan, violet and amber stars remain distinguishable; most stars should remain cool-toned, with warm accents appearing occasionally. Check that the inner halo remains saturated, the outer halo is dim but colored, and only the small core is pale.
- Flicker: watch for tearing, flashes, or full-screen instability during the black-background scene. The direct-draw path has not yet been assessed on-panel.
- Frame timing: use a high-frame-rate camera to record the animated scene and inspect consecutive visible update intervals; the target is about 40 ms per frame (25 FPS). USB Serial is not needed by this renderer.

## M06 host-only validation boundary

The owner approved all M04/M05 event-driven visuals at `abda943`. M06 changes only host tooling/docs/tests: no LCD pins, firmware, visual configuration or upload. Leave approved SERIAL firmware installed for collector→USB→LCD review. Native parser acceptance and mocked serial reconnection do not establish physical CDC reset/reconnect behavior, throughput, sprite allocation or measured cadence. Use COLLECTOR.md for the owner procedure.

## M06 approval and M07 boundary

Owner physically confirmed M06 collector→USB→LCD at01a4735. Throughput, reconnect stress, measured MCU/render performance and sprite/flicker metrics remain unverified. M07 host metadata tooling was physically exercised on the corrected path per the owner report at `5619be4`. No upload was performed by this documentation task; approved appearance baseline remains `abda943`.

## Hook installer convenience update

Host-only shell/Python configuration utility and runtime scope guard. No firmware, LCD configuration or upload changes. Temporary settings tests establish configuration behavior, not physical Claude→LCD validation or measured runtime performance.

## M08 validation boundary

Owner reports M01–M07 completed and real Codex activity producing visible LCD states. The surface and version used for that report are unspecified, so no individual CLI, IDE or desktop build is certified. Concurrent-provider, multi-agent and runtime-performance checks remain unverified.

## M09 LED diagnostic approval and integrated boundary

The owner reports physically testing the 8-LED diagnostic firmware at `3a3d7a5` and confirming that it works. This approves the diagnostic test path only. It does not confirm the LED part number, supply voltage or actual color order, and does not validate normal LCD rendering, graph physics and USB CDC while LEDs are active. The D7/GPIO10 mapping, FastLED 3.10.8 configuration, LED count and existing LCD wiring are preserved. Separate LED-enabled DEMO/SERIAL builds are available; combined operation remains pending owner confirmation. No firmware upload was performed in this task.

## M07 owner feedback and corrective baseline

The owner reports physically testing the corrected Claude Code integration at `5619be4` and that it appears to work correctly. The commit includes hook concurrency/order corrections and minimum visual lifetime protection. No LCD pin, SPI, palette, timing default, node/connection/particle capacity or sprite configuration was changed by the corrections. This positive owner report completes M07 acceptance but does not measure sustained stress, subagent/concurrent-session behavior, heap, cadence or render performance. `abda943` remains the approved appearance reference; see EVENT_VISUAL_COVERAGE.md for bounded-pressure behavior.
