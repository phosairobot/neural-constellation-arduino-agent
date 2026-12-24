# M09 LED strip and energy engine

## Hardware report and open checks

The owner specified a straight strip with 8 LEDs. On the Arduino Nano ESP32 board, physical header pin D7 maps to ESP32 GPIO10 when `BOARD_USES_HW_GPIO_NUMBERS` is active. The LCD uses GPIO48, 38, 17, 21 and 18; GPIO10 is not in that set. LCD assignments are unchanged, and the backlight remains unmanaged.

At baseline `3a3d7a5`, the owner physically tested the LED diagnostic firmware and confirmed it works. This is diagnostic hardware approval only. It does not confirm the LED part number, supply voltage, actual color order, current draw or simultaneous operation with normal LCD rendering, graph physics and USB CDC. Those integrated checks remain pending.

| Setting | Firmware value | Status |
|---|---:|---|
| Physical data pin | D7 | Owner-proposed |
| ESP32 data GPIO | 10 | Owner-proposed board mapping |
| Pixel count | 8 | Owner-confirmed layout |
| Pixel chipset | WS2812B-compatible driver | Firmware configuration; actual strip part not identified |
| Color order | GRB default, RGB option | Firmware configuration; actual strip order not owner-confirmed |
| LED supply voltage and wiring | Not configured/assumed | Owner must verify against actual strip |
| Normal output | Disabled | Compile-time gate is off in every existing environment |

Before connecting power, verify the strip's exact part, required supply, input logic requirements, ground reference and wiring from its datasheet. Do not feed strip power from the board's 3.3 V output or infer that the board pin can source strip current. The software brightness ceiling is not an electrical protection device. A configurable 250 mA FastLED software estimate is recorded, but is not applied until the supply voltage and strip type are confirmed; no physical current budget is claimed.

## Library choice

PlatformIO is currently resolving `espressif32 9.0.0` and Arduino-ESP32 framework package `4.40000.0` (Arduino core 3.3.6). FastLED 3.10.8 is pinned in the LED diagnostic environment in `platformio.ini`; existing firmware environments do not link it while output is disabled. FastLED supports WS2812-class protocols and this build compiled its ESP32 RMT5 backend rather than a software bit-bang loop. This avoids assigning the LCD SPI bus to LED output. It does not establish that USB CDC, the active LovyanGFX SPI/DMA setup, or the board's available peripheral channels coexist correctly under physical load; the diagnostic procedure is required.

The successful diagnostic compile emitted upstream FastLED/framework warnings for deprecated LEDC `intr_type`, an atomic compare-exchange failure memory order, a deprecated ESP ROM UART header, and unused backend helpers. These did not fail the build; review them when upgrading the library/framework.

The eight pixels require 24 bytes of RGB pixel storage. The energy engine has six fixed effect records (12 bytes each on this target), plus scalar timing/intensity state. No per-frame heap allocation is used. FastLED and framework internal state add static memory; use the recorded PlatformIO build figure instead of estimating it. Actual transmission duration is sampled around `FastLED.show()` and exposed by `LedDriver`, but measurement requires physical firmware execution. Both integrated LED-enabled builds use 75,836 static RAM bytes; DEMO uses 600,159 flash bytes and SERIAL uses 606,771 flash bytes.

## Animation architecture

`EventEngine` sends accepted normalized events to the energy engine after duplicate, lifecycle and capacity checks. No independent session or tool tracking is introduced. Active agent/tool counts contribute bounded intensity. `LedEnergyEngine` is independent of LCD drawing and combines three conceptual layers:

- Ambient: low blue-violet breathing, with a slow spatial wave.
- Activity: violet/magenta agent effects and semantic read (blue), search (cyan), edit/write (orange), shell (amber) and completion (white) packets.
- Priority: temporary red tool/agent failures.

Effects travel along the straight 8-pixel line, reflect to form bidirectional waves, use a smooth Gaussian spatial falloff and fade by elapsed time. Completion adds a brief white accent without clearing other effects. Repeated same-class events coalesce; the fixed six-slot pool replaces the oldest record when full. Intensity and brightness are clamped. No synthetic operational event is generated in SERIAL mode; ambient animation runs even without collector input. DEMO follows its existing accepted synthetic events.

The driver updates no faster than every 33 ms (about 30 Hz), independently of the 40 ms LCD frame. `FastLED.show()` may synchronously wait for a frame; eight WS2812-class pixels have a nominal data frame of roughly 0.24 ms plus reset/driver overhead, but actual timing has not been measured. The implementation uses no animation delay. Physical proof of preserved 25 FPS LCD rendering and 30 Hz physics is pending.

## Build and manual diagnostic upload

Build only; this does not upload:

```sh
PLATFORMIO_CORE_DIR=.pio/platformio-core PLATFORMIO_PLATFORMS_DIR=.pio/platforms PLATFORMIO_PACKAGES_DIR=.pio/packages pio run -e arduino_nano_esp32_led_diagnostic
```

The distinct diagnostic environment defines `NC_LED_ENABLED=1` and `NC_LED_DIAGNOSTIC=1`; it does not depend on display diagnostic mode. `arduino_nano_esp32_demo_led` and `arduino_nano_esp32_serial_led` enable LED effects in normal DEMO and SERIAL operation. Their existing `arduino_nano_esp32` and `arduino_nano_esp32_serial` counterparts remain LED-disabled fallbacks; SERIAL-debug and display-diagnostic also remain unchanged and disabled. All LED-enabled environments retain the FastLED brightness cap of 40/255. The diagnostic cycles through individual-index, red, green, blue, white, forward/reverse travel, multiple packets, ambient breathing, error and completion phases.

Only after the owner has identified the strip and verified its electrical wiring, a manual upload command is:

```sh
PLATFORMIO_CORE_DIR=.pio/platformio-core PLATFORMIO_PLATFORMS_DIR=.pio/platforms PLATFORMIO_PACKAGES_DIR=.pio/packages pio run -e arduino_nano_esp32_led_diagnostic -t upload
```

The original DEMO and SERIAL environments remain disabled fallbacks. Build integrated DEMO with:

```sh
PLATFORMIO_CORE_DIR=.pio/platformio-core PLATFORMIO_PLATFORMS_DIR=.pio/platforms PLATFORMIO_PACKAGES_DIR=.pio/packages pio run -e arduino_nano_esp32_demo_led
```

Build the integrated SERIAL image with:

```sh
PLATFORMIO_CORE_DIR=.pio/platformio-core PLATFORMIO_PLATFORMS_DIR=.pio/platforms PLATFORMIO_PACKAGES_DIR=.pio/packages pio run -e arduino_nano_esp32_serial_led
```

The exact SERIAL upload command for a manual owner-run integrated check is:

```sh
PLATFORMIO_CORE_DIR=.pio/platformio-core PLATFORMIO_PLATFORMS_DIR=.pio/platforms PLATFORMIO_PACKAGES_DIR=.pio/packages pio run -e arduino_nano_esp32_serial_led -t upload
```

No upload is performed by this task. The LED-enabled environments preserve the current 40/255 brightness cap and FastLED configuration. This build-time activation does not mean combined LCD+LED operation has been owner-validated.

## Physical validation checklist

1. Confirm exact strip model, voltage, color order and wiring from its markings/datasheet; verify D7 means GPIO10 on the board setup.
2. With the display disconnected from neither its verified wiring nor its power requirements, run the low-brightness diagnostic and verify only index 0 through 7 respond in order.
3. Check red/green/blue/white channel order and that measured supply current stays within the verified supply and wiring limits.
4. Observe forward/reverse packets, overlap, ambient breathing, error and completion for smoothness and no abrupt flashes.
5. Confirm the LCD retains its verified orientation/colors and remains near its existing 25 FPS target while physics remains at 30 Hz; exercise USB CDC reception in SERIAL mode and check for dropped or malformed events.
6. Record measured transmission overhead, LCD cadence, strip supply behavior and any peripheral conflicts. The owner's diagnostic approval is already recorded; keep integrated M09 validation pending until the owner reports combined LCD+LED results.

## Current validation boundary

Native engine tests validate mapping, intensity clamping, decay, capacity and pixel bounds. PlatformIO compilation checks source/framework compatibility only. They do not prove physical D7 wiring, LED part, color order, current, LCD coexistence, USB CDC timing or performance.
