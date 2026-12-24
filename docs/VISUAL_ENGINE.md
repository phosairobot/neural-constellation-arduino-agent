# Standalone visual engine

> Owner approval, 2026-12-24: `abda943` is the physically approved visual and external-event baseline. M04 and M05 are COMPLETED. Approved USB serial processing, ambient/operational separation, semantic colors, dynamic composition, node placement/separation, connections/particles, extended persistence and slow fading. Earlier pending/failed review notes below are historical. Frame cadence, render/physics cost, sprite allocation, quantitative flicker and burst/reconnect throughput remain unmeasured. M06 is explicitly authorized; M07 is not.


> 2026-12-24 galaxy recovery: owner review of `195759e` found overlapping blue-white spheres and poor cluster/color distinction. Added collision-aware spatial hierarchy, unique live anchor slots, operational home forces, and `galaxy-validation`. See [findings and retest](GALAXY_VALIDATION.md). M05 remains open for physical approval; no M06 or upload.


> 2026-12-24 lifecycle update: operational entities now retain completed visual memory with configurable 1.5s birth, 3s minimum activity, 1s completion pulse, 30s memory at 60% brightness and 15s fade (sessions 20s). Historical traces are reclaimed oldest-first before rejecting active work. See [visual lifecycle](VISUAL_LIFECYCLE.md) for precise timing, capacity analysis and hardware retest. M05 remains open; M06 is not started.


> 2026-12-24: Owner physical visual review of `23366d7` FAILED. M05 remains open. Regression recovery restores ambient packets/visibility, persistent entity links, category colors and transient effects while preserving dual layers. See [recovery evidence and event matrix](VISUAL_REGRESSION_RECOVERY.md). Corrected firmware still requires owner physical validation; do not start M06.


Normal mode runs a self-contained generative constellation. Its ambient layer remains visible without USB Serial, agent integrations, or LED hardware. A distinct operational layer is created only by accepted EventEngine events. The owner-approved M02 `NEURAL_ENERGY` treatment remains the foreground baseline.

## Structure and animation

- `ConstellationEngine` owns fixed-capacity arrays: 72 star nodes, 70 connections, 20 traveling particles, and 8 semantic effects. The initial scene uses 15 connected ambient stars in three groups, 12 unconnected ambient field nodes, 20 quiet ambient connections, and 36 decorative pixel stars. Operational particles are emitted by accepted events only.
- Initial positions are seeded and persistent. `visual_config::kRandomSeed` is the reproducible default; `RenderEngine::begin(now, seed)` accepts a different seed for debugging.
- Ambient nodes drift slowly with sinusoidal wobble and dim breathing. Operational nodes are moved by the same bounded solver, with repulsion and cluster forces restricted to same-layer entities. Operational particles travel once along bounded event links.
- Delta time is capped at 0.20 seconds after a pause. The frame scheduler targets 40 ms per frame (25 FPS), has no blocking delays, and allocates no recurring memory.
- Ambient and operational entities have independent fixed slot partitions and different renderer profiles. The 12 unconnected ambient graph nodes stay background-level and dim.

## Dual-layer architecture

One `GraphEngine` holds both layers. The ambient layer reserves 32 node slots and 24 connection slots; it starts with 27 nodes and 20 connections and the demo may grow to 29 ambient nodes. The operational layer reserves 40 node slots and 46 connection slots. Its 40 nodes cover EventEngine's 32 live session/agent/tool entities plus eight nodes that may still be fading. Graph node and connection IDs are globally allocated, so ambient and operational IDs never collide. The graph rejects cross-layer parent and connection relationships.

`EventEngine` can create only operational nodes. Ambient stars have no session, agent, or tool records and cannot be selected by event correlation. SERIAL starts with zero operational nodes; DEMO sends its existing synthetic activity through EventEngine. The shared `PhysicsEngine` skips cross-layer repulsion and cluster attraction and applies a 0.30 motion scale to ambient movement.

Normal rendering draws black, decorative field pixels, ambient links, ambient glows/cores, operational links, operational one-shot particles, operational node glows/cores, and semantic pulse effects. Operational stars use the approved saturated `NEURAL_ENERGY` colors and are drawn after ambient art. Foreground brightness and saturation are configured separately, so the ambient constellation remains visible under activity.

## Luminous rendering

Each node is drawn by the reusable `RenderEngine::drawLuminousStar` routine. It paints one-pixel radial bands from the outside inward, then a saturated colored inner shell, optional short diffraction rays for primary stars, and a small bright core tinted toward white. It does not blend the whole star toward white. The inner halo keeps more of the selected palette hue; the outer halo is dimmer but has an intensity floor so RGB565 quantization is less likely to erase its color. This gives a soft radial impression without display readback or a native bloom shader.

`RenderEngine::initializeRadialLookup` builds a fixed 17-entry exponential profile at startup using `exp(-falloff * distance²)`. Frame rendering uses integer radius steps and this lookup rather than per-pixel transcendental calculations. `saturatedColor` adjusts palette chroma once per star, before RGB565 conversion. `scaledColor` then applies brightness uniformly to each channel; it does not introduce white. The core is the only layer mixed toward white. RGB565 still quantizes low-intensity channels, so the outer intensity floor and saturated palette colors help retain hue while leaving the background black.

The renderer scales halo radius and brightness with node energy. A small, per-node phase and slightly different breathing rate prevent synchronized pulses. Breathing is restrained; energy and pulse do not change the simulation or connection lifecycle. Each particle uses the same routine at a small radius to read as a packet of light rather than a single hard pixel.

Ambient node halos use a low brightness/saturation profile and small radius. Operational session nodes use the largest primary radius, agents use a secondary radius, and tools use their own smaller radius. Event effects use a bounded eight-slot array and expand/fade over configured durations; effects do not allocate memory or change the graph lifecycle.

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

Dual-layer defaults are starting values for owner tuning on the ILI9341:

| Layer setting | Ambient | Operational |
|---|---:|---:|
| Node slot capacity | 32 | 40 (32 active-entity reserve + 8 fade reserve) |
| Initial graph nodes | 27 | 0 in SERIAL; events create nodes |
| Connection slot capacity | 24 | 46 |
| Brightness scale | 0.22 | 0.98 |
| Saturation scale | 0.42 | 1.24 |
| Core radius | 1 px | session 4 px, agent 3 px, tool 2 px |
| Glow radius | 4 px | session 14 px, agent 11 px, tool 9 px |
| Glow intensity | 0.20 | session 1.00, agent 0.86, tool 0.88 |
| Motion scale | 0.30 | 1.00 |
| Connection brightness/opacity | 0.16 | 0.72 |
| Birth/fade defaults | ambient 2.1 s birth | operational 0.90 s birth; 1.35–2.40 s fade by role |

Event pulse intensity is 0.78; ordinary semantic effects last 0.90 seconds and error effects last 1.35 seconds. Values are centralized in `include/VisualConfig.h`.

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
| Dual-layer DEMO | 72,508 bytes | 531,643 bytes |
| Dual-layer SERIAL | 72,508 bytes | 538,191 bytes |
| Dual-layer SERIAL debug | 72,508 bytes | 538,767 bytes |
| Dual-layer display diagnostics | 72,508 bytes | 523,039 bytes |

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

`GraphEngine` holds up to 72 nodes and 70 links with stable globally unique 32-bit IDs. `PhysicsEngine` runs at 30 Hz through the `ConstellationEngine` accumulator, independently of the 25 FPS render gate. Catch-up is limited to four physics steps; excess whole steps are dropped and counted. The ambient demo has 27 initial nodes and caps its active population at 29. It periodically adds a fading-in ambient child and temporary parent connection, then removes that child with a fade and immediate incident-link cleanup. Operational particles use connection IDs and deactivate safely if a link is removed or expires.

Host tests cover graph capacity and invalid references, removal cleanup, stable IDs, parent relationships, temporary-link expiry, particle invalidation, bounded catch-up and ten simulated minutes of finite movement. This does not establish board-side physics duration, render cadence, flicker, or physical visual quality. See [GRAPH_ENGINE.md](GRAPH_ENGINE.md) and the M03 checklist in [HARDWARE.md](HARDWARE.md).

## Event-driven graph accents (M04)

The normal artwork injects a synthetic typed session/agent/tool sequence through `EventEngine`; SERIAL does not. Session starts become prominent primary cyan stars, agent starts become electric-blue children, and tool starts become category-colored children with traveling energy. Prompt receipt creates a violet pulse, completion creates mint highlights, and errors create saturated red effects. Operational entities fade while ambient art persists. See [EVENT_ENGINE.md](EVENT_ENGINE.md).

## USB event input (M05)

SERIAL builds deliver bounded v1 JSON Lines input through `SerialProtocol` to the same `EventEngine`; the operational graph remains empty until an event is accepted. Serial processing reads at most 64 bytes per main-loop pass and does not print on CDC. Optional serial-debug overlays show ambient and operational counts. Physical serial reliability and layer contrast remain unverified; see [EVENT_PROTOCOL.md](EVENT_PROTOCOL.md).

## Current limits

DEMO mode evolves through deterministic synthetic activity over persistent ambient art; SERIAL mode accepts external normalized events over USB CDC and starts ambient-only. No Python collector, provider adapter or LED ring integration exists. The glow is a software approximation made from nested RGB565 circles. Actual sprite allocation, direct-path performance, panel banding, M03 frame/physics timing, serial burst throughput, layer contrast and flicker remain unmeasured. The owner has physically confirmed M03 works correctly; M04 visual semantics and M05 serial visualization remain pending owner review.

### Dual-layer physical validation

Build and manually upload `arduino_nano_esp32_serial_debug`; the build does not upload by itself. After confirming the USB CDC port, run:

```sh
python3 tools/event_simulator.py --port /dev/cu.usbmodemXXXX --mode scenario --scenario visual-validation
```

The scenario waits in ambient-only mode before sending a session, prompt, read tool, parallel search tool, subagent, tool completion, tool error, and session completion, with 1–4 second event spacing by default. Review the ambient-only scene before activity, the brighter saturated foreground and its hierarchy while active, the violet pulse and red error response, smooth fade after session completion, and the ambient scene afterward. Confirm the debug overlay's operational node count is zero before the session and returns to zero after fade while ambient nodes persist. Protocol v1 has no acknowledgement; use debug counters to distinguish USB writes from firmware acceptance. Physical validation remains pending owner confirmation.
