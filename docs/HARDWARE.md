# Hardware

> Latest owner feedback (2026-12-24): real Claude events reach the collector and produce operational stars/effects. M07 is functional with visual coverage only partially validated. Targeted rapid-event corrections and counters are implemented/tested; their candidate firmware needs owner LCD review and has not been uploaded. M08 is unchanged and separately pending. See [event coverage findings](EVENT_VISUAL_COVERAGE.md). Earlier notices below are historical.


> Explicit owner gate exception (2026-12-24): proceed with M08 although M07 physical validation is unavailable. M07 stays implemented/pending, not approved. M08 native Codex observer is implemented with synthetic validation; real Codex→LCD approval is pending. M01–M06 approvals and firmware abda943 remain preserved. M09 is not started. See CODEX_INTEGRATION.md.


> M07 Claude Code adapter IMPLEMENTED; real-session/LCD validation PENDING. Installed CLI2.1.353 and current official hook schemas researched. No active Claude settings changed. M06 remains owner-approved (`01a4735`), visuals/firmware `abda943`; M08 is not started. See [integration procedure](CLAUDE_CODE_INTEGRATION.md). Earlier authorization/pending notes below are historical.


> Owner M06 approval (2026-12-24): collector→USB→LCD physically confirmed. M06 COMPLETED, implementation baseline `01a4735`; visual baseline `abda943`. Earlier pending notes are historical. Throughput, reconnect stress, MCU/runtime performance and sprite metrics remain unmeasured. M07 explicitly authorized; M08 not authorized.


> M06 host collector IMPLEMENTED (2026-12-24); automated validation recorded below and in [COLLECTOR.md](COLLECTOR.md). M04/M05 remain owner-approved at `abda943`. Host→physical USB→LCD collector validation is pending; M07 is not authorized. Firmware/visual sources are unchanged.


> Owner approval, 2026-12-24: `abda943` is the physically approved visual and external-event baseline. M04 and M05 are COMPLETED. Approved USB serial processing, ambient/operational separation, semantic colors, dynamic composition, node placement/separation, connections/particles, extended persistence and slow fading. Earlier pending/failed review notes below are historical. Frame cadence, render/physics cost, sprite allocation, quantitative flicker and burst/reconnect throughput remain unmeasured. M06 is explicitly authorized; M07 is not.


> 2026-12-24 galaxy recovery: owner review of `195759e` found overlapping blue-white spheres and poor cluster/color distinction. Added collision-aware spatial hierarchy, unique live anchor slots, operational home forces, and `galaxy-validation`. See [findings and retest](GALAXY_VALIDATION.md). M05 remains open for physical approval; no M06 or upload.


> 2026-12-24: Owner physical visual review of `23366d7` FAILED. M05 remains open. Regression recovery restores ambient packets/visibility, persistent entity links, category colors and transient effects while preserving dual layers. See [recovery evidence and event matrix](VISUAL_REGRESSION_RECOVERY.md). Corrected firmware still requires owner physical validation; do not start M06.


## Confirmed LCD configuration

The project owner physically verified the ILI9341 module and wiring. The LCD foundation has since run on the Nano ESP32 and shown its centered title. The owner has physically validated and approved the current M02 constellation appearance, including the `NEURAL_ENERGY` palette, and reports that M03 works correctly on hardware. Quantitative physics timing, frame cadence, sprite allocation and flicker remain unmeasured.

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

Owner physically confirmed M06 collector→USB→LCD at01a4735. Throughput, reconnect stress, measured MCU/render performance and sprite/flicker metrics remain unverified. M07 changes host metadata tooling only. No upload or change to approved abda943 embedded sources/configuration; actual Claude→LCD validation remains pending the owner's explicit hook installation/review.

## Hook installer convenience update

Host-only shell/Python configuration utility and runtime scope guard. No firmware, LCD configuration or upload changes. Temporary settings tests establish configuration behavior, not physical Claude→LCD validation or measured runtime performance.

## M08 validation boundary

Owner confirms M01–M06 physically validated, but cannot currently validate Claude. Explicit M08 authorization preserves M07 as implemented/pending. Codex work changes only host observer/configuration tooling/tests; approved abda943 sources, display configuration and firmware remain unchanged. No upload or actual provider LCD validation occurred. Runtime cadence, throughput and reconnect stress remain unverified.

## M07 owner feedback and corrective candidate

Owner confirms real Claude activity reaches the collector and LCD stars/effects appear, with incomplete rapid-event visual coverage. Targeted minimum-lifetime/counter firmware is built but not uploaded; abda943 remains the owner-approved appearance reference. LCD pins, SPI, palette, timing defaults, node/connection/particle capacities and sprite configuration are unchanged. Safe SERIAL-debug accounting and mixed20ms–1s owner retest are documented in EVENT_VISUAL_COVERAGE.md. No new physical or MCU performance measurement is claimed.
