# Project state and handoff

This is the primary handoff document for future Codex sessions and coding agents. Update it after each task.

## Project objective

Build Neural Constellation: a generative-art display that visualizes AI coding activity as a living constellation. Protect privacy by using only minimal normalized metadata for any future integrations. The intended result is an artwork, not a monitoring dashboard.

## Current milestone

**M02 - Constellation Visual Engine**

- Implementation: **IMPLEMENTED**
- Compilation: **VERIFIED** in both normal and diagnostic build modes
- Physical visual validation: **PENDING**

M01 LCD Foundation is the last completed milestone. Complete M02 physical validation or explicitly acknowledge it is pending before starting M03.

## Latest implementation summary

- Normal mode renders a standalone animated scene with 15 connected stars in three groups, 12 ambient stars, 20 connections and 12 moving particles.
- Visual state is held in fixed-capacity arrays. Positions use a reproducible seed; animation uses bounded delta time and a 40 ms frame target.
- The normal renderer tries one internal-RAM RGB565 sprite and falls back to direct drawing if the free-heap reserve check or allocation fails.
- `NC_DISPLAY_TEST_MODE=0` is the current default. Diagnostic mode preserves the RGB test screens and display animation.
- The verified LCD hardware configuration is unchanged.

## Verified functionality

- M01's centered Neural Constellation title has run on the Arduino Nano ESP32 and LCD, as reported by the project owner.
- M02 normal and diagnostic firmware configurations compiled with PlatformIO and LovyanGFX 1.3.1.
- The latest constellation firmware has **not** been physically validated on the display.
- No automated tests exist in the current repository. `test/README` is PlatformIO's placeholder; no test source files are present.

## Latest M02 build results

Board: Arduino Nano ESP32. Display library: LovyanGFX 1.3.1. Diagnostics are disabled by default.

| Build mode | Static RAM | Flash |
|---|---:|---:|
| Normal constellation | 62,556 bytes | 521,487 bytes |
| Display diagnostics | 62,556 bytes | 519,695 bytes |

The normal build may conditionally allocate a 320 × 240 RGB565 sprite: 153,600 bytes of pixel storage. It requires a 48 KiB free-heap reserve beyond the sprite size, uses internal RAM only, checks allocation, and has a direct-render fallback. PlatformIO's static RAM figure does not include that runtime allocation.

At this documentation update, `platformio.ini` is restored to diagnostics off, while the ignored `.pio` firmware artifact is from the last successful diagnostics-on build. Rebuild before uploading so the artifact matches the selected build flag.

## Known limitations and pending validation

- M02 visual quality, sprite allocation success, measured frame rate and flicker have not been checked on physical hardware.
- Direct-render fallback may show tearing or flicker.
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

Complete the M02 physical validation checklist in `docs/VISUAL_ENGINE.md` and record the actual sprite status, observed rendering, cadence and flicker. If physical validation is not available, explicitly acknowledge that status before requesting authorization to begin **M03 - Graph Engine and Physics**. Do not start M03 automatically.

## Repository and history inspection

The initial local Git baseline was established with the LCD and M02 constellation source, build configuration, project memory and ignore rules. Existing `origin` configuration was already present and was not changed; nothing was pushed. Generated PlatformIO artifacts and machine-specific IDE files are excluded. There was no usable prior commit history: the current `main` branch had no commits and its `origin/main` reference was gone. The repository has no test source files. Previous session build results above were recorded from reported PlatformIO outputs; this version-control setup did not run another build.
