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
  Visual --> Graph[GraphEngine: bounded IDs and lifecycle]
  Visual --> Physics[PhysicsEngine: fixed 30 Hz solver]
  Visual --> Particle[Fixed particle array keyed by connection ID]
  Events[EventEngine: typed bounded correlation] --> Visual
  Events --> Graph
  Main[main.cpp: bounded CDC poll] --> Protocol[SerialProtocol: bounded JSON Lines]
  Protocol --> Events
  Graph --> State[Fixed node and connection slots]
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
- **`RenderEngine`:** Runs the approximately 25 FPS non-blocking draw schedule and calls the constellation update on every loop pass, independently from frame rendering. It selects normal artwork or preserved diagnostics, renders in layers, optionally pushes an RGB565 sprite, and exposes counters through `stats()` without drawing them.
- **`ConstellationEngine`:** Orchestrates the graph, physics accumulator, deterministic pulses and particle progress. Physics uses fixed 1/30-second steps with no more than four catch-up steps per update; excess whole steps are dropped and counted. It does not own display calls.
- **`GraphEngine`:** Owns fixed-capacity node and connection arrays. Monotonic 32-bit IDs identify nodes and links independently of storage slots. It validates endpoints/parents, manages cluster and parent-child metadata, cleans incident links on removal, fades nodes and temporary links, and expires temporary connections.
- **`PhysicsEngine`:** Applies spring attraction, short-range repulsion, cluster cohesion, soft boundary forces, velocity damping, speed limits and energy recovery. Force scratch arrays are fixed-size stack storage; no frame-loop allocation occurs.
- **`EventEngine`:** Accepts typed normalized lifecycle events, correlates bounded session/agent/tool entities by internal IDs, rejects duplicate or invalid references, and maps accepted activity to graph nodes, temporary links, semantic colors and energy pulses. It owns no input protocol.
- **`SerialProtocol`:** Incrementally consumes USB CDC bytes into bounded JSON Lines records, validates protocol v1 and maps provider-scoped string identities into exact fixed-capacity internal ID tables before delivering typed events to `EventEngine`. It does not update graph, physics or rendering state directly.
- **`VisualConfig`:** Holds artistic capacities, palette, timing, brightness and movement parameters, separate from hardware configuration.
- **`main.cpp`:** Initializes `DisplayDriver`, validates geometry and calls `RenderEngine::update(millis())`. SERIAL builds read at most 64 available CDC bytes per loop; startup never waits for a host.

With `NC_SERIAL_DEBUG=1`, `RenderEngine` draws a temporary LCD overlay from the SerialProtocol/EventEngine counters after the normal scene. This compile-time path is disabled by default, does not print on CDC, and is separate from `NC_DISPLAY_TEST_MODE`.

### Rendering pipeline

In normal mode each frame is built in this order: black background, dim connections, traveling particles, small node halos, sharp node cores. The renderer writes to a full-screen sprite when the internal-heap check and allocation succeed, then pushes the frame once. If allocation is unsafe or fails, the same drawing routine targets the display directly.

Diagnostic mode remains a separate compile-time path controlled by `NC_DISPLAY_TEST_MODE`; it shows RGB test screens followed by its boundary and animation scene. It does not allocate the normal-mode sprite.

The optional serial debug overlay does not change `DisplayDriver`, panel settings, sprite choice or graph rendering. It draws over the finished normal-mode frame only in the debug build.

### State and memory

The graph uses fixed arrays sized by `VisualConfig`: 35 nodes and 70 connections. The initial scene has 27 nodes, 20 connections and 12 particles. The demo caps its active population at 29 nodes. Particles hold stable connection IDs and resolve them before use; they deactivate safely after link removal. No frame-loop heap allocation occurs.

Normal rendering uses the graph's explicit star role, so M02 primary, secondary and background sizes remain unchanged. Physics and graph motion are disabled in compile-time diagnostic mode.

The sprite is 320 × 240 × 2 bytes = 153,600 bytes and uses internal RAM only. Allocation is attempted once at startup only if free heap is at least the buffer size plus 48 KiB; the return value is checked. No PSRAM is assumed. The direct-draw path remains available after either failed check.

## Planned future architecture

The following components are roadmap design, not implemented modules:

- **Python collector:** Sole owner of USB Serial, reconnect logic, bounded queues and normalized provider events.
- **Claude Code adapter:** Provider-specific source using verified official hooks and privacy-preserving metadata.
- **OpenAI Codex adapter:** Provider-specific source using verified supported mechanisms and normalized provider events.
- **LedEngine:** Non-blocking 16-LED ring behavior, after hardware is identified and verified.

M04 implements the EventEngine and the in-process synthetic source. M05 adds the firmware SerialProtocol and a development fixture sender; the host collector and provider integrations above remain planned.

```mermaid
flowchart LR
  Claude[Planned Claude adapter] --> Collector[Planned Python collector]
  Codex[Planned Codex adapter] --> Collector
  Collector --> Protocol[Implemented USB SerialProtocol]
  Protocol --> Events[Implemented firmware EventEngine]
  Events --> Graph[Implemented GraphEngine]
  Graph --> Physics[Implemented PhysicsEngine]
  Physics --> Render[Implemented RenderEngine]
  Render --> Display[Implemented DisplayDriver]
  Events -. planned effects .-> LED[Planned LedEngine]
```

The future Python collector is intended to be the single host serial-port owner. Provider adapters should emit only approved minimal normalized metadata. The current firmware protocol accepts normalized metadata from a development utility; no collector or provider adapter is present.
