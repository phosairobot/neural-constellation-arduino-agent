# Standalone visual engine

Normal mode runs a self-contained generative constellation. It does not depend on USB Serial, agent integrations, or LED hardware. The renderer refinement in this version responds to physical feedback on the prior image: stars and connections were visible, but the stars appeared too small and point-like, glow was not perceptible, and the composition looked like connected dots.

## Structure and animation

- `ConstellationEngine` owns fixed-capacity arrays: 35 star nodes, 70 connections, and 20 particles. The initial scene uses 15 connected stars in three groups, 12 unconnected field stars, 20 quiet connections, and 12 moving particles.
- Initial positions are seeded and persistent. `visual_config::kRandomSeed` is the reproducible default; `RenderEngine::begin(now, seed)` accepts a different seed for debugging.
- Nodes drift with low velocities and sinusoidal wobble, reflect at display bounds, and pulse occasionally. Connection energy follows a slow wave and endpoint energy. Particles travel along bounded connection indices.
- Delta time is capped at 0.20 seconds after a pause. The frame scheduler targets 40 ms per frame (25 FPS), has no blocking delays, and allocates no recurring memory.
- Connections and particles are drawn before the luminous node pass so star cores and halos remain visually dominant. Three stars, one in each existing five-node group, are primary focal points. Other graph nodes are secondary; the 12 unconnected nodes stay background-level and dim.

## Luminous rendering

Each node is drawn by the reusable `RenderEngine::drawLuminousStar` routine. It paints one-pixel radial bands from the outside inward, then a saturated colored inner shell, optional short diffraction rays for primary stars, and a small bright core tinted toward white. It does not blend the whole star toward white. The inner halo keeps more of the selected palette hue; the outer halo is dimmer but has an intensity floor so RGB565 quantization is less likely to erase its color. This gives a soft radial impression without display readback or a native bloom shader.

`RenderEngine::initializeRadialLookup` builds a fixed 17-entry exponential profile at startup using `exp(-falloff * distance²)`. Frame rendering uses integer radius steps and this lookup rather than per-pixel transcendental calculations. `saturatedColor` adjusts palette chroma once per star, before RGB565 conversion. `scaledColor` then applies brightness uniformly to each channel; it does not introduce white. The core is the only layer mixed toward white. RGB565 still quantizes low-intensity channels, so the outer intensity floor and saturated palette colors help retain hue while leaving the background black.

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
| Color saturation | 1.12 |
| Core whiteness (mix toward white) | 0.18 |
| Inner halo intensity | 0.96 |
| Outer halo intensity floor | 0.32 |
| Global visual brightness | 1.00 |
| Warm accent frequency | 1 per 9 scene nodes |
| Active palette | `NEURAL_ENERGY` |
| Diffraction effect | Disabled by default; `kEnableDiffraction` |
| Diffraction brightness | 0.15 |

The primary/secondary/background category sizes and brightness can be tuned independently. Palette presets and exact RGB values are defined in `include/VisualConfig.h`; change `kActivePalettePreset` to select a preset. `COSMIC` uses blue, cyan, violet and cool white: `#387BFF`, `#00CFFF`, `#903DFF`, `#E2F0FF`. `NEURAL_ENERGY` uses electric blue, cyan, violet and amber: `#007BFF`, `#00E5FF`, `#B52BFF`, `#FFAD32`. `DEEP_SPACE` uses cyan, orange, violet and gold: `#00C9FF`, `#FF5830`, `#A855F7`, `#FFD166`. The active initial preset is `NEURAL_ENERGY`.

Warm accents are assigned at the configured node interval (one per nine nodes by default), rather than rotating every star through the whole palette. The default preset uses amber for those accents. `DEEP_SPACE` alternates orange and gold accents; other stars use its cyan and violet. Traveling particles and connections inherit their source star's hue. This keeps most of the artwork cool-toned. Diffraction remains off by default.

## Buffering, memory, and performance

The renderer still attempts one 320 × 240 RGB565 `LGFX_Sprite` in internal RAM only. Pixel storage is 153,600 bytes. The allocation result is checked once at startup after the existing size-plus-48-KiB free-heap reserve check. If allocation is unsafe or fails, the same art pass draws directly to the LCD. PSRAM is not assumed. No second full-screen framebuffer or per-frame allocation was added.

The radial lookup occupies 17 bytes in `RenderEngine`; the reported static RAM rose by 16 bytes after alignment. Current builds report:

| Build mode | Static RAM | Flash |
|---|---:|---:|
| Normal constellation | 62,572 bytes | 522,031 bytes |
| Display diagnostics | 62,572 bytes | 520,543 bytes |
| Normal constellation, chromatic refinement | 62,572 bytes | 522,523 bytes |
| Display diagnostics, chromatic refinement | 62,572 bytes | 520,639 bytes |
| Normal constellation with M03 | 64,988 bytes | 526,603 bytes |
| Display diagnostics with M03 | 64,988 bytes | 522,331 bytes |
| Normal constellation with M04 | 65,660 bytes | 528,667 bytes |
| Display diagnostics with M04 | 65,660 bytes | 522,551 bytes |
| M05 normal, DEMO source | 69,964 bytes | 529,123 bytes |
| M05 normal, SERIAL source | 69,964 bytes | 534,919 bytes |
| M05 display diagnostics | 69,964 bytes | 522,819 bytes |

M03 adds 2,416 bytes of reported static RAM over the owner-approved M02 baseline; M04 adds 672 more; M05 adds 4,304 more for the bounded JSON receive and exact ID-map state. Static RAM does not include the optional sprite. Runtime free heap, actual sprite success, physics/event throughput and render duration on the board have not been measured.

The new pass makes roughly 180–210 small `fillCircle` calls in a typical frame, plus connections, cores and a single sprite push when buffering is available. The call count is bounded and there are no per-pixel transcendental operations, but the direct-render fallback may have higher bus overhead. `RenderEngine::stats()` continues to collect average and maximum render time; compare those values on hardware if available. The current build verifies resource accounting but cannot establish a 25 FPS physical result.

## Build and physical comparison

Normal mode is the default (`NC_DISPLAY_TEST_MODE=0`). Compile it with the workspace-local PlatformIO paths:

```sh
PLATFORMIO_CORE_DIR=.pio/platformio-core PLATFORMIO_PLATFORMS_DIR=.pio/platforms PLATFORMIO_PACKAGES_DIR=.pio/packages ~/.platformio/penv/bin/pio run -e arduino_nano_esp32
```

The project owner physically validated and approved the current M02 appearance, including star size, glow, and the `NEURAL_ENERGY` palette. With M03, normal mode compiled at 64,988 bytes static RAM / 526,603 bytes flash; diagnostic mode compiled at 64,988 bytes / 522,331 bytes. The compile-time diagnostic flag was restored to `0` afterward. The owner has physically tested M03 and reports it works correctly; measured physics timing, render cadence, sprite allocation and flicker remain unverified.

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

The project owner approved the current palette and glow appearance. Sprite allocation status, actual cadence, render duration and flicker remain unverified.

## Graph and physics integration (M03)

The renderer still uses the M02 star-role radii, halo profile, palette, global brightness, black background, fade-in and draw cadence. Dynamic nodes use the existing secondary-star treatment; the physics solver changes positions and graph topology without changing color or glow parameters.

`GraphEngine` holds up to 35 nodes and 70 links with stable 32-bit IDs. `PhysicsEngine` runs at 30 Hz through the `ConstellationEngine` accumulator, independently of the 25 FPS render gate. Catch-up is limited to four physics steps; excess whole steps are dropped and counted. The demo has 27 initial nodes and caps its active population at 29. It periodically adds a fading-in child and temporary parent connection, then removes that child with a fade and immediate incident-link cleanup. Particles use connection IDs and deactivate safely if a link is removed or expires.

Host tests cover graph capacity and invalid references, removal cleanup, stable IDs, parent relationships, temporary-link expiry, particle invalidation, bounded catch-up and ten simulated minutes of finite movement. This does not establish board-side physics duration, render cadence, flicker, or physical visual quality. See [GRAPH_ENGINE.md](GRAPH_ENGINE.md) and the M03 checklist in [HARDWARE.md](HARDWARE.md).

## Event-driven graph accents (M04)

The normal artwork now injects a synthetic typed session/agent/tool sequence through `EventEngine`. Correlated entities become small secondary nodes with temporary links and semantic cyan/blue/violet colors. Completion uses a mint energy pulse, while failure uses amber; completed entities fade out. Existing star radii, glow parameters, base palette, background, render timing and M03 force solver are unchanged. The diagnostic mode does not inject synthetic events. Firmware event path, render cadence under load and physical color quality remain unverified; see [EVENT_ENGINE.md](EVENT_ENGINE.md).

## USB event input (M05)

SERIAL builds deliver bounded v1 JSON Lines input through `SerialProtocol` to the same `EventEngine`; DEMO builds retain synthetic M04 input. Serial processing reads at most 64 bytes per main-loop pass and does not print on CDC or place counters in the artwork. Both modes retain the same M02 rendering parameters and M03 physics path. Physical serial reliability and event-driven display behavior remain unverified; see [EVENT_PROTOCOL.md](EVENT_PROTOCOL.md).

## Current limits

DEMO mode evolves through deterministic synthetic activity; SERIAL mode accepts external normalized events over USB CDC. No Python collector, provider adapter or LED ring integration exists. The glow is a software approximation made from nested RGB565 circles. Actual sprite allocation, direct-path performance, panel banding, M03 frame/physics timing, serial burst throughput and flicker remain unmeasured. The owner has physically confirmed M03 works correctly; M05 serial validation is pending.
