# Architecture

This document separates current implementation from planned components. Planned components are not implied to exist in firmware or the host repository.

## Implemented architecture

`main.cpp` composes the display driver and renderer. `DisplayDriver` is the only module that initializes the LovyanGFX panel. The renderer receives the already initialized display. Visual simulation is independent of panel configuration and is held in bounded data structures by `ConstellationEngine`.

```mermaid
flowchart TD
  Main[main.cpp: setup and non-blocking loop] --> Driver[DisplayDriver]
  Driver --> Hardware[LovyanGFX ILI9341 device]
  Main --> Render[RenderEngine]
  Render --> Visual[ConstellationEngine]
  Visual --> State[Fixed node, connection and particle arrays]
  Render --> Sprite[RGB565 sprite when safe allocation succeeds]
  Render --> Direct[Direct-render fallback]
  Sprite --> Hardware
  Direct --> Hardware
  Config[VisualConfig] --> Visual
  Config --> Render
  Board[BoardDisplayConfig] --> Driver
```

### Module responsibilities

- **`DisplayDriver`:** Owns the concrete LovyanGFX device, applies the panel and SPI configuration once, sets RGB565 and landscape rotation, and reports whether logical dimensions are 320 × 240.
- **`BoardDisplayConfig`:** Holds the verified LCD pins and bus/panel configuration values. It is hardware configuration, not visual tuning.
- **`RenderEngine`:** Runs the approximately 25 FPS non-blocking schedule, clamps frame delta, selects normal artwork or preserved diagnostics, renders the scene in layers, optionally pushes an RGB565 sprite, and exposes counters through `stats()` without drawing them.
- **`ConstellationEngine`:** Owns persistent, bounded `StarNode`, `Connection` and `TravelingParticle` arrays. It creates a reproducible initial scene and updates drift, energy, pulses and particle progress. It does not own display calls.
- **`VisualConfig`:** Holds artistic capacities, palette, timing, brightness and movement parameters, separate from hardware configuration.
- **`main.cpp`:** Initializes `DisplayDriver`, validates geometry and calls `RenderEngine::update(millis())`. It does not block or read USB Serial.

### Rendering pipeline

In normal mode each frame is built in this order: black background, dim connections, traveling particles, small node halos, sharp node cores. The renderer writes to a full-screen sprite when the internal-heap check and allocation succeed, then pushes the frame once. If allocation is unsafe or fails, the same drawing routine targets the display directly.

Diagnostic mode remains a separate compile-time path controlled by `NC_DISPLAY_TEST_MODE`; it shows RGB test screens followed by its boundary and animation scene. It does not allocate the normal-mode sprite.

### State and memory

The scene uses fixed arrays sized by `VisualConfig`: 35 nodes, 70 connections and 20 particles. Current population is 27 nodes, 20 connections and 12 particles. Indexes are checked at insertion, update and render boundaries. No frame-loop heap allocation occurs.

The sprite is 320 × 240 × 2 bytes = 153,600 bytes and uses internal RAM only. Allocation is attempted once at startup only if free heap is at least the buffer size plus 48 KiB; the return value is checked. No PSRAM is assumed. The direct-draw path remains available after either failed check.

## Planned future architecture

The following components are roadmap design, not implemented modules:

- **GraphEngine:** Dynamic graph topology and entity lifecycle.
- **PhysicsEngine:** Bounded node attraction, repulsion, cluster behavior and stable movement.
- **EventEngine:** Normalized internal vocabulary and event-to-visual mapping.
- **SerialProtocol:** Versioned JSON Lines parser with bounded buffers and validation.
- **Python collector:** Sole owner of USB Serial, reconnect logic, bounded queues and normalized provider events.
- **Claude Code adapter:** Provider-specific source using verified official hooks and privacy-preserving metadata.
- **OpenAI Codex adapter:** Provider-specific source using verified supported mechanisms and normalized events.
- **LedEngine:** Non-blocking 16-LED ring behavior, after hardware is identified and verified.

```mermaid
flowchart LR
  Claude[Planned Claude adapter] --> Collector[Planned Python collector]
  Codex[Planned Codex adapter] --> Collector
  Collector --> Protocol[Planned JSON Lines SerialProtocol]
  Protocol --> Events[Planned firmware EventEngine]
  Events --> Graph[Planned GraphEngine]
  Graph --> Physics[Planned PhysicsEngine]
  Physics --> Render[Implemented RenderEngine]
  Render --> Display[Implemented DisplayDriver]
  Events -. planned effects .-> LED[Planned LedEngine]
```

The future Python collector is intended to be the single serial-port owner. Provider adapters should emit only approved minimal normalized metadata. These are accepted roadmap decisions, not present functionality.
