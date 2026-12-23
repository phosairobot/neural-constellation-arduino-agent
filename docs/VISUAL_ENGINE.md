# Standalone visual engine

Normal mode now runs a self-contained generative constellation. It does not depend on USB Serial, agent integrations, or LED hardware.

## Structure and animation

- `ConstellationEngine` owns fixed-capacity arrays: 35 star nodes, 70 connections, and 20 particles. The initial scene uses 15 connected stars in three groups, 12 unconnected field stars, 20 quiet connections, and 12 moving particles.
- Initial positions are seeded and persistent. `visual_config::kRandomSeed` is the reproducible default; `RenderEngine::begin(now, seed)` accepts a different seed for debugging.
- Nodes drift with low velocities and sinusoidal wobble, reflect gently at display bounds, and pulse occasionally. Connection energy follows a slow wave and endpoint energy. Particles travel along bounded connection indices.
- Delta time is capped at 0.20 seconds after a pause. The frame scheduler targets 40 ms per frame (25 FPS), has no blocking delays, and allocates no recurring memory.
- `RenderEngine` draws black, dim connections, traveling particles, small node halos, then sharp star cores. The RGB565 palette uses blue, cyan, violet and cool white.

## Tuning

Edit `include/VisualConfig.h` for maximum node/connection/particle capacity, initial graph counts, black background, palette, 40 ms frame period, movement speed, pulse intensity, particle speed, connection brightness, fade-in duration, and reproducible seed. The number of groups and their initial layout are defined in `src/ConstellationEngine.cpp`.

## Buffering and memory

The renderer tries a single 320 × 240 RGB565 `LGFX_Sprite` in internal RAM only. Pixel storage is 153,600 bytes. The allocation result is checked once at startup. When it succeeds, the complete frame is pushed to the LCD; when it fails, rendering falls back to direct drawing. PSRAM is not assumed. This fallback preserves operation but could show more tearing/flicker, so validate the physical panel.

The latest normal-mode compile reported 62,556 bytes static RAM and 521,487 bytes flash; diagnostic mode reported 62,556 bytes static RAM and 519,695 bytes flash. The static RAM figure does not include the optional 153,600-byte runtime sprite. If allocated, the simple subtraction from the PlatformIO 327,680-byte RAM total leaves 111,524 bytes for remaining runtime needs; real usable heap is lower due to runtime reservations and fragmentation. Before allocating, the renderer requires at least the sprite size plus a 48 KiB free-heap reserve. There is no full-screen second buffer or per-frame allocation.

`RenderEngine::stats()` exposes current FPS, average and maximum render time, active object counts, and whether the sprite allocation succeeded. These counters are not drawn in the artwork.

## Build and physical check

The active default is `NC_DISPLAY_TEST_MODE=0`, which renders the constellation. Compile with the workspace-local PlatformIO paths:

```sh
PLATFORMIO_CORE_DIR=.pio/platformio-core PLATFORMIO_PLATFORMS_DIR=.pio/platforms PLATFORMIO_PACKAGES_DIR=.pio/packages ~/.platformio/penv/bin/pio run -e arduino_nano_esp32
```

Upload only after connecting the board and confirming its port:

```sh
PLATFORMIO_CORE_DIR=.pio/platformio-core PLATFORMIO_PLATFORMS_DIR=.pio/platforms PLATFORMIO_PACKAGES_DIR=.pio/packages ~/.platformio/penv/bin/pio run -e arduino_nano_esp32 -t upload
```

Observe the overall balance and dark connection contrast, check for persistent star positions, verify continuous slow motion and particle travel, then watch for tearing or flicker. A high-frame-rate recording can estimate cadence against the 40 ms target. Enable the preserved color/boundary diagnostic by changing the build flag to `-DNC_DISPLAY_TEST_MODE=1`; return it to `0` for artwork mode. Do not expect diagnostic timing statistics on the display.

## Current limits

This is a deterministic static graph with slow bounded drift, energy pulses and traveling lights. It does not create, remove, or rearrange graph topology, respond to external events, implement force-directed physics, or drive an LED ring. Direct-draw fallback quality and the sprite allocation result have not been physically checked in this milestone.
