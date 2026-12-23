# Project state and handoff

This is the primary handoff document for future Codex sessions and coding agents. Update it after each task.

## Project objective

Build Neural Constellation: a generative-art display that visualizes AI coding activity as a living constellation. Protect privacy by using only minimal normalized metadata for any future integrations. The intended result is an artwork, not a monitoring dashboard.

## Current milestone

**M05 - USB Serial Protocol: IMPLEMENTED; awaiting owner physical validation**

- M02: **COMPLETED**; owner-approved physical baseline preserved.
- M03 implementation: **COMPLETED** with bounded graph lifecycle and independent 30 Hz physics stepping.
- M03 compilation: **VERIFIED** in normal and diagnostic firmware modes.
- M03 automated checks: **PASSED** in the native graph/physics harness, including a ten-minute simulated run.
- M03 hardware validation: **OWNER CONFIRMED**; the project owner physically tested M03 and reports that it works correctly.
- Validated implementation baseline: **`24134d2`**; this documentation update does not amend it.
- M04: **IMPLEMENTED** with typed bounded event correlation, deterministic semantic visual effects, synthetic normal-mode events and native tests.
- M04 physical validation: **PENDING**. Do not treat successful builds or host tests as owner approval.
- M05: **IMPLEMENTED** with CDC JSON Lines v1, bounded parsing, exact identifier mapping, DEMO/SERIAL builds, fixtures and native tests.
- M05 physical serial validation: **PENDING**; no firmware upload or host-to-board test was performed.

M03 implementation baseline `24134d2` is preserved unchanged; this owner-validation record is committed separately.

## Latest implementation summary

- Normal mode renders a standalone animated scene with 15 connected stars in three groups, 12 ambient stars, 20 connections and 12 moving particles.
- Visual state is held in fixed-capacity arrays. Positions use a reproducible seed; animation uses bounded delta time and a 40 ms frame target.
- The normal renderer tries one internal-RAM RGB565 sprite and falls back to direct drawing if the free-heap reserve check or allocation fails.
- The renderer now draws three primary focal stars, secondary cluster stars and dim background stars with an exponential radial glow, near-white cores and unsynchronized energy-driven breathing.
- The active `NEURAL_ENERGY` palette uses saturated RGB565-aware halos, a limited white tint on the small core, and one warm accent per nine scene nodes. `COSMIC` and `DEEP_SPACE` presets are also configurable.
- `GraphEngine` owns fixed-capacity node and connection slots with stable 32-bit IDs, cluster and parent metadata, lifecycle opacity and temporary-link expiry.
- `PhysicsEngine` applies bounded spring, repulsion, cluster, damping, energy and boundary forces at a 30 Hz fixed timestep. `ConstellationEngine` caps catch-up at four steps and schedules sparse dynamic graph additions/removals.
- Traveling particles reference connections by stable ID and are deactivated when their target connection disappears.
- `EventEngine` accepts typed session/prompt/agent/tool lifecycle events, including nested parent IDs and tool categories. It keeps fixed capacities (4/12/16) and a 32-event duplicate window, correlates internal IDs, and maps activity to bounded graph operations and semantic colors/energy.
- `SerialProtocol` receives JSON Lines over the board's CDC-backed `Serial`, validates v1, and maps exact provider/session/agent/tool strings into fixed internal-ID tables before calling EventEngine. It reads no more than 64 bytes per loop; DEMO and SERIAL are separate builds.
- `NC_DISPLAY_TEST_MODE=0` is the current default. Diagnostic mode preserves the RGB test screens and display animation.
- The verified LCD hardware configuration is unchanged.

## Verified functionality

- M01's centered Neural Constellation title has run on the Arduino Nano ESP32 and LCD, as reported by the project owner.
- M02 normal and diagnostic firmware configurations compiled with PlatformIO and LovyanGFX 1.3.1.
- The previous constellation rendering was physically displayed. Owner feedback: stars and connections were visible, but stars looked too small and point-like, glow was not perceptible, and the composition looked like connected dots.
- The project owner physically validated and approved the current refined renderer, including star size, glow, and the `NEURAL_ENERGY` palette. Runtime performance and sprite allocation were not reported as measured.
- The project owner physically tested the M03 graph and physics firmware and confirmed it works correctly. No quantitative physics or render timing, sprite allocation or flicker measurements were reported.
- The M03 native graph/physics harness is in `test/native/test_graph_physics.cpp`; no on-device test framework is configured.

## Build results by milestone

Board: Arduino Nano ESP32. Display library: LovyanGFX 1.3.1. Diagnostics are disabled by default.

| Build mode | Static RAM | Flash |
|---|---:|---:|
| Normal constellation, refined renderer | 62,572 bytes | 522,031 bytes |
| Display diagnostics, refined renderer | 62,572 bytes | 520,543 bytes |
| Normal constellation, owner-approved M02 baseline | 62,572 bytes | 522,523 bytes |
| Display diagnostics, owner-approved M02 baseline | 62,572 bytes | 520,639 bytes |
| Normal constellation with M03 | 64,988 bytes | 526,603 bytes |
| Display diagnostics with M03 | 64,988 bytes | 522,331 bytes |
| Normal constellation with M04 | 65,660 bytes | 528,667 bytes |
| Display diagnostics with M04 | 65,660 bytes | 522,551 bytes |
| M05 normal, DEMO source | 69,964 bytes | 529,123 bytes |
| M05 normal, SERIAL source | 69,964 bytes | 534,919 bytes |
| M05 display diagnostics | 69,964 bytes | 522,819 bytes |

For comparison, the prior reported builds used 62,556 bytes static RAM and 521,487 bytes flash in normal mode, and 62,556 bytes static RAM and 519,695 bytes flash in diagnostic mode. The radial lookup adds 16 bytes of reported static RAM. These are build-time static figures, not runtime free-heap measurements.

The normal build may conditionally allocate a 320 × 240 RGB565 sprite: 153,600 bytes of pixel storage. It requires a 48 KiB free-heap reserve beyond the sprite size, uses internal RAM only, checks allocation, and has a direct-render fallback. PlatformIO's static RAM figure does not include that runtime allocation.

M03 normal and diagnostic configurations both compiled successfully. Static RAM increased by 2,416 bytes over the owner-approved M02 baseline. The current base PlatformIO environment has diagnostics off and builds DEMO mode.

M04 normal and diagnostic firmware configurations compile successfully. M04 adds 672 bytes of reported static RAM over M03. Builds do not upload firmware. The normal synthetic path exercises event-driven additions/fades; the diagnostic build preserves its previous display test path.

M05 DEMO, SERIAL and display-diagnostic configurations compile successfully. The bounded serial state and event identity maps add 4,304 bytes of reported static RAM over the M04 normal build. The optional sprite buffer remains a separate runtime allocation. The base PlatformIO environment is DEMO; the serial environment inherits the same board/LCD flags and selects `NC_EVENT_SOURCE_MODE=1`.

## Known limitations and pending validation

- Physical visual quality of the refined M02 artwork is owner-confirmed as significantly improved.
- Runtime sprite allocation success, measured frame rate/render duration and flicker have not been checked or measured on physical hardware.
- The direct-render fallback uses the same radial drawing routine and may be slower or show tearing/flicker; no board-side timing was measured for this refinement.
- M03 fixed-step throughput and render cadence have not been measured on the Nano ESP32. The native ten-minute simulation is a host stability check, not an MCU performance result.
- M03 motion and dynamic graph behavior have owner-confirmed physical validation; measured MCU physics throughput, render cadence, sprite allocation and flicker remain unverified.
- M04 event processing time under concurrent event load, visual quality of semantic pulses on the physical LCD, and interaction with sprite fallback remain unverified until owner hardware review.
- M05 CDC throughput under sustained bursts, physical port/reconnect behavior and end-to-end serial visualization are unverified. Native tests do not model hardware CDC buffer overflow.
- No Python collector, provider adapter or LED effects are implemented.
- LED ring model, wiring and GPIO remain unconfirmed. No LED GPIO is assigned.
- No touch controller, IMU, audio hardware or persistent settings are established.

## Relevant files

- Hardware: `include/BoardDisplayConfig.h`, `include/DisplayDriver.h`, `src/DisplayDriver.cpp`
- Main loop: `src/main.cpp`
- Rendering and optional diagnostics: `include/RenderEngine.h`, `src/RenderEngine.cpp`
- Graph lifecycle: `include/GraphEngine.h`, `src/GraphEngine.cpp`
- Physics and timestep: `include/PhysicsEngine.h`, `src/PhysicsEngine.cpp`, `include/PhysicsConfig.h`
- Constellation orchestration: `include/ConstellationEngine.h`, `src/ConstellationEngine.cpp`
- Event vocabulary and bounded mapping: `include/EventEngine.h`, `src/EventEngine.cpp`, `docs/EVENT_ENGINE.md`
- USB CDC JSON Lines protocol: `include/SerialProtocol.h`, `src/SerialProtocol.cpp`, `include/EventSourceConfig.h`, `docs/EVENT_PROTOCOL.md`
- Visual tuning: `include/VisualConfig.h`
- Build: `platformio.ini`
- Hardware and visual notes: `docs/HARDWARE.md`, `docs/VISUAL_ENGINE.md`
- Architecture, decisions and roadmap: `docs/ARCHITECTURE.md`, `docs/DECISIONS.md`, `docs/ROADMAP.md`

## Open technical questions

- Does the full-screen sprite allocate on the actual board while retaining adequate runtime heap?
- Does sprite push meet the visual target without tearing, and is the direct-draw fallback acceptable?
- What are the verified LED ring model, electrical requirements and data GPIO? No value is assumed.
- What provider-supported mechanisms and minimal privacy-safe metadata will be available for the future Claude Code and Codex adapters?

## Next recommended task

M05 implementation and builds are complete, but physical serial validation is pending. The next task is owner review using `docs/EVENT_PROTOCOL.md` and `docs/EVENT_ENGINE.md`. Do not start M06.

## Repository and history inspection

The initial local Git baseline was established with the LCD and M02 constellation source, build configuration, project memory and ignore rules. Existing `origin` configuration was already present and was not changed; nothing was pushed. Generated PlatformIO artifacts and machine-specific IDE files are excluded. There was no usable prior commit history: the current `main` branch had no commits and its `origin/main` reference was gone. M03's host test source is `test/native/test_graph_physics.cpp`; no on-device test framework is configured.
