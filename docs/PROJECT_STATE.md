# Project state and handoff

This is the primary handoff document for future Codex sessions and coding agents. Update it after each task.

## Project objective

Build Neural Constellation: a generative-art display that visualizes AI coding activity as a living constellation. Protect privacy by using only minimal normalized metadata for any future integrations. The intended result is an artwork, not a monitoring dashboard.

## Current milestone

**M02 - Constellation Visual Engine: COMPLETED**

- Implementation: **COMPLETED; luminous visual refinement preserved**
- Compilation: **VERIFIED** in normal and diagnostic build modes (2026-12-23)
- Physical visual validation: **OWNER APPROVED** the refined M02 visualization, including star size, glow, and the `NEURAL_ENERGY` palette.
- Runtime sprite allocation, measured frame cadence/render duration and flicker are still unverified performance details.

M03 Graph Engine and Physics is the next recommended milestone and requires separate owner authorization before work begins.

## Latest implementation summary

- Normal mode renders a standalone animated scene with 15 connected stars in three groups, 12 ambient stars, 20 connections and 12 moving particles.
- Visual state is held in fixed-capacity arrays. Positions use a reproducible seed; animation uses bounded delta time and a 40 ms frame target.
- The normal renderer tries one internal-RAM RGB565 sprite and falls back to direct drawing if the free-heap reserve check or allocation fails.
- The renderer now draws three primary focal stars, secondary cluster stars and dim background stars with an exponential radial glow, near-white cores and unsynchronized energy-driven breathing.
- The active `NEURAL_ENERGY` palette uses saturated RGB565-aware halos, a limited white tint on the small core, and one warm accent per nine scene nodes. `COSMIC` and `DEEP_SPACE` presets are also configurable.
- `NC_DISPLAY_TEST_MODE=0` is the current default. Diagnostic mode preserves the RGB test screens and display animation.
- The verified LCD hardware configuration is unchanged.

## Verified functionality

- M01's centered Neural Constellation title has run on the Arduino Nano ESP32 and LCD, as reported by the project owner.
- M02 normal and diagnostic firmware configurations compiled with PlatformIO and LovyanGFX 1.3.1.
- The previous constellation rendering was physically displayed. Owner feedback: stars and connections were visible, but stars looked too small and point-like, glow was not perceptible, and the composition looked like connected dots.
- The project owner physically validated and approved the current refined renderer, including star size, glow, and the `NEURAL_ENERGY` palette. Runtime performance and sprite allocation were not reported as measured.
- No automated tests exist in the current repository. `test/README` is PlatformIO's placeholder; no test source files are present.

## Latest M02 build results

Board: Arduino Nano ESP32. Display library: LovyanGFX 1.3.1. Diagnostics are disabled by default.

| Build mode | Static RAM | Flash |
|---|---:|---:|
| Normal constellation, refined renderer | 62,572 bytes | 522,031 bytes |
| Display diagnostics, refined renderer | 62,572 bytes | 520,543 bytes |
| Normal constellation, owner-approved M02 baseline | 62,572 bytes | 522,523 bytes |
| Display diagnostics, owner-approved M02 baseline | 62,572 bytes | 520,639 bytes |

For comparison, the prior reported builds used 62,556 bytes static RAM and 521,487 bytes flash in normal mode, and 62,556 bytes static RAM and 519,695 bytes flash in diagnostic mode. The radial lookup adds 16 bytes of reported static RAM. These are build-time static figures, not runtime free-heap measurements.

The normal build may conditionally allocate a 320 × 240 RGB565 sprite: 153,600 bytes of pixel storage. It requires a 48 KiB free-heap reserve beyond the sprite size, uses internal RAM only, checks allocation, and has a direct-render fallback. PlatformIO's static RAM figure does not include that runtime allocation.

Both configurations compiled successfully for the owner-approved M02 baseline. `platformio.ini` is restored to diagnostics off; the ignored `.pio` firmware artifact is from the last successful diagnostics-on build. Rebuild before uploading so the artifact matches the selected build flag.

## Known limitations and pending validation

- Physical visual quality of the refined M02 artwork is owner-confirmed as significantly improved.
- Runtime sprite allocation success, measured frame rate/render duration and flicker have not been checked or measured on physical hardware.
- The direct-render fallback uses the same radial drawing routine and may be slower or show tearing/flicker; no board-side timing was measured for this refinement.
- The graph is static: no dynamic topology or force-directed physics.
- No event input, USB Serial protocol, Python collector, agent integration or LED effects are implemented.
- LED ring model, wiring and GPIO remain unconfirmed. No LED GPIO is assigned.
- No touch controller, IMU, audio hardware or persistent settings are established.

## Relevant files

- Hardware: `include/BoardDisplayConfig.h`, `include/DisplayDriver.h`, `src/DisplayDriver.cpp`
- Main loop: `src/main.cpp`
- Rendering and optional diagnostics: `include/RenderEngine.h`, `src/RenderEngine.cpp`
- Current visual state and animation: `include/ConstellationEngine.h`, `src/ConstellationEngine.cpp`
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

Implement M03 Graph Engine and Physics as currently authorized. Preserve the owner-approved M02 rendering and keep M03 physical validation pending until owner confirmation.

## Repository and history inspection

The initial local Git baseline was established with the LCD and M02 constellation source, build configuration, project memory and ignore rules. Existing `origin` configuration was already present and was not changed; nothing was pushed. Generated PlatformIO artifacts and machine-specific IDE files are excluded. There was no usable prior commit history: the current `main` branch had no commits and its `origin/main` reference was gone. The repository has no test source files. Previous session build results above were recorded from reported PlatformIO outputs; this version-control setup did not run another build.
