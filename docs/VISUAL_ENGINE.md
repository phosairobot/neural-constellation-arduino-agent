# Standalone visual engine

Normal mode runs a self-contained generative constellation. It does not depend on USB Serial, agent integrations, or LED hardware. The renderer refinement in this version responds to physical feedback on the prior image: stars and connections were visible, but the stars appeared too small and point-like, glow was not perceptible, and the composition looked like connected dots.

## Structure and animation

- `ConstellationEngine` owns fixed-capacity arrays: 35 star nodes, 70 connections, and 20 particles. The initial scene uses 15 connected stars in three groups, 12 unconnected field stars, 20 quiet connections, and 12 moving particles.
- Initial positions are seeded and persistent. `visual_config::kRandomSeed` is the reproducible default; `RenderEngine::begin(now, seed)` accepts a different seed for debugging.
- Nodes drift with low velocities and sinusoidal wobble, reflect at display bounds, and pulse occasionally. Connection energy follows a slow wave and endpoint energy. Particles travel along bounded connection indices.
- Delta time is capped at 0.20 seconds after a pause. The frame scheduler targets 40 ms per frame (25 FPS), has no blocking delays, and allocates no recurring memory.
- Connections and particles are drawn before the luminous node pass so star cores and halos remain visually dominant. Three stars, one in each existing five-node group, are primary focal points. Other graph nodes are secondary; the 12 unconnected nodes stay background-level and dim.

## Luminous rendering

Each node is drawn by the reusable `RenderEngine::drawLuminousStar` routine. It paints one-pixel radial bands from the outside inward, then a saturated colored inner shell, optional short diffraction rays for primary stars, and a near-white core. As intensity decreases toward the edge, the colored bands approach black. This gives a soft radial impression without relying on display readback or a native bloom shader.

`RenderEngine::initializeRadialLookup` builds a fixed 17-entry exponential profile at startup using `exp(-falloff * distance²)`. Frame rendering uses integer radius steps and this lookup rather than per-pixel floating-point calculations. RGB565 still quantizes low-intensity colors, so very faint outer bands can disappear on the panel; the tuned intensity and gradual profile aim to leave a visible intermediate halo while keeping black space.

The renderer scales halo radius and brightness with node energy. A small, per-node phase and slightly different breathing rate prevent synchronized pulses. Breathing is restrained; energy and pulse do not change the simulation or connection lifecycle. Each particle uses the same routine at a small radius to read as a packet of light rather than a single hard pixel.

The same drawing routine targets either the existing full-screen sprite or the display directly. The direct path does not require readback and does not allocate another framebuffer. The outer radius is clipped to the 320 × 240 canvas before circles and optional rays are submitted.

## Visual tuning

Edit `include/VisualConfig.h` for these initial 320 × 240 RGB565 values:

| Parameter | Default |
|---|---:|
| Primary core radius | 3 px |
| Secondary core radius | 2 px |
| Background core radius | 1 px |
| Primary glow radius | 12 px |
| Secondary glow radius | 8 px |
| Background glow radius | 3 px |
| Primary / secondary / background glow intensity | 0.88 / 0.66 / 0.26 |
| Primary / secondary / background core brightness | 1.00 / 0.92 / 0.50 |
| Radial falloff coefficient | 2.20 |
| Unsynchronized pulse amplitude | 0.09 |
| Connection brightness | 0.34 |
| Particle glow / core brightness | 0.78 / 0.84 |
| Diffraction effect | Disabled by default; `kEnableDiffraction` |
| Diffraction brightness | 0.15 |

The primary/secondary/background category sizes and brightness can be tuned independently. The 15 graph nodes are currently grouped in contiguous sets of five; index 2 within each group is the primary. Ambient nodes are the background stars. Diffraction remains off by default to preserve the restrained visual style.

## Buffering, memory, and performance

The renderer still attempts one 320 × 240 RGB565 `LGFX_Sprite` in internal RAM only. Pixel storage is 153,600 bytes. The allocation result is checked once at startup after the existing size-plus-48-KiB free-heap reserve check. If allocation is unsafe or fails, the same art pass draws directly to the LCD. PSRAM is not assumed. No second full-screen framebuffer or per-frame allocation was added.

The radial lookup occupies 17 bytes in `RenderEngine`; the reported static RAM rose by 16 bytes after alignment. Current builds report:

| Build mode | Static RAM | Flash |
|---|---:|---:|
| Normal constellation | 62,572 bytes | 522,031 bytes |
| Display diagnostics | 62,572 bytes | 520,543 bytes |

The prior reported builds were 62,556 bytes static RAM / 521,487 bytes flash in normal mode and 62,556 / 519,695 bytes in diagnostic mode. Static RAM does not include the optional sprite. Runtime free heap, actual sprite success, and render duration on the board have not been measured for the refined renderer.

The new pass makes roughly 180–210 small `fillCircle` calls in a typical frame, plus connections, cores and a single sprite push when buffering is available. The call count is bounded and there are no per-pixel transcendental operations, but the direct-render fallback may have higher bus overhead. `RenderEngine::stats()` continues to collect average and maximum render time; compare those values on hardware if available. The current build verifies resource accounting but cannot establish a 25 FPS physical result.

## Build and physical comparison

Normal mode is the default (`NC_DISPLAY_TEST_MODE=0`). Compile it with the workspace-local PlatformIO paths:

```sh
PLATFORMIO_CORE_DIR=.pio/platformio-core PLATFORMIO_PLATFORMS_DIR=.pio/platforms PLATFORMIO_PACKAGES_DIR=.pio/packages ~/.platformio/penv/bin/pio run -e arduino_nano_esp32
```

The renderer was rebuilt successfully on 2026-12-23 in normal mode at 62,572 bytes static RAM and 522,031 bytes flash. Diagnostic mode also built successfully at 62,572 bytes and 520,543 bytes. Diagnostics remain a separate compile-time path; no luminous-rendering calls are used by its RGB/boundary scene. The project owner has physically tested the refined constellation and confirmed that its visual appearance is significantly improved.

For physical comparison, upload the normal build only after connecting the board and confirming the port. The upload is a separate manual action:

```sh
PLATFORMIO_CORE_DIR=.pio/platformio-core PLATFORMIO_PLATFORMS_DIR=.pio/platforms PLATFORMIO_PACKAGES_DIR=.pio/packages ~/.platformio/penv/bin/pio run -e arduino_nano_esp32 -t upload
```

Compare the displayed refinement with the prior observed version, which showed small point-like stars and little perceptible glow. Check:

1. Primary stars have clearly larger near-white cores and broad but restrained colored halos; secondary stars support the three groups without competing.
2. Background stars stay dim, and the frame retains substantial empty black space.
3. Halos show a gradual falloff instead of a sharply bounded ring; RGB565 quantization should not reduce them to isolated colored pixels.
4. Energy pulses and breathing are slow and unsynchronized. Connections remain subdued; traveling particles look like small lights.
5. Stars near edges remain clipped cleanly. Watch for tearing or flicker and record whether the sprite path is enabled if `RenderEngine::stats()` is observable.
6. Check actual frame cadence against the 40 ms target. Record average/max render time and whether direct fallback was used if those stats can be observed.

The project owner has confirmed the refined appearance was physically tested and is significantly improved. Sprite allocation status, actual cadence, render duration and flicker were not included in that confirmation and remain unverified.

## Current limits

The graph remains deterministic and static, with bounded drift, energy pulses and traveling lights. It does not create, remove, or rearrange graph topology, respond to external events, implement force-directed physics, or drive an LED ring. The glow is a software approximation made from nested RGB565 circles. Actual sprite allocation, direct-path performance, panel banding, frame cadence and flicker remain unmeasured. M02 is complete; M03 remains planned and has not started.
