# Architecture

> Provider expansion update (2026-12-25): Three optional provider adapters now feed the existing collector and firmware path. Antigravity support is automatically validated only; no client version was installed and physical validation remains pending. Firmware, collector, graph capacities and LED configuration are unchanged.

## M09 LED energy path

`EventEngine` invokes a small accepted-event callback only after schema, identity, lifecycle and capacity checks succeed. `LedEnergyEngine` consumes those normalized events and current active agent/tool counts; it does not own lifecycle state and does not depend on LCD rendering. It composes a low blue-violet ambient layer, semantic traveling activity effects and short priority effects in six fixed slots. `LedDriver` samples at 30 Hz and transmits an eight-pixel frame using FastLED. `LedConfig.h` separates board pin/count and output gates from animation tuning. The original DEMO/SERIAL builds remain output-disabled fallbacks; dedicated LED-enabled DEMO/SERIAL and LED diagnostic environments opt in. Owner approval covers the LED diagnostic only, while combined LCD+LED operation awaits integrated validation. See [LED_STRIP.md](LED_STRIP.md).

> Latest project status (2026-12-24): M01–M07 are completed; owner reports real Codex activity producing visible LCD states. Exact Codex client/version remains unspecified. Owner separately approved the LED diagnostic; integrated LCD+LED validation and some strip details remain pending.

> Latest owner report (2026-12-24): corrected Claude Code integration at `5619be4` was physically tested and appears to work correctly; M07 is COMPLETED. Stress, subagent, concurrent-session and runtime-performance evidence remains limited as recorded in PROJECT_STATE.md. M08 implementation is preserved and resumed; real Codex→LCD validation is pending. Earlier notices below are historical.


> Historical status notice: this M08 gate exception predates the later owner reports that M07 was completed and real Codex activity appeared on the LCD. See current status above.


> M07 Claude Code adapter IMPLEMENTED; real-session/LCD validation PENDING. Installed CLI2.1.353 and current official hook schemas researched. No active Claude settings changed. M06 remains owner-approved (`01a4735`), visuals/firmware `abda943`; M08 is not started. See [integration procedure](CLAUDE_CODE_INTEGRATION.md). Earlier authorization/pending notes below are historical.


> Owner M06 approval (2026-12-24): collector→USB→LCD physically confirmed. M06 COMPLETED, implementation baseline `01a4735`; visual baseline `abda943`. Earlier pending notes are historical. Throughput, reconnect stress, MCU/runtime performance and sprite metrics remain unmeasured. M07 explicitly authorized; M08 not authorized.


> M06 host collector IMPLEMENTED (2026-12-24); automated validation recorded below and in [COLLECTOR.md](COLLECTOR.md). M04/M05 remain owner-approved at `abda943`. Host→physical USB→LCD collector validation is pending; M07 is not authorized. Firmware/visual sources are unchanged.


> Owner approval, 2026-12-24: `abda943` is the physically approved visual and external-event baseline. M04 and M05 are COMPLETED. Approved USB serial processing, ambient/operational separation, semantic colors, dynamic composition, node placement/separation, connections/particles, extended persistence and slow fading. Earlier pending/failed review notes below are historical. Frame cadence, render/physics cost, sprite allocation, quantitative flicker and burst/reconnect throughput remain unmeasured. M06 is explicitly authorized; M07 is not.


> 2026-12-24 galaxy recovery: owner review of `195759e` found overlapping blue-white spheres and poor cluster/color distinction. Added collision-aware spatial hierarchy, unique live anchor slots, operational home forces, and `galaxy-validation`. See [findings and retest](GALAXY_VALIDATION.md). M05 remains open for physical approval; no M06 or upload.


> 2026-12-24 lifecycle update: operational entities now retain completed visual memory with configurable 1.5s birth, 3s minimum activity, 1s completion pulse, 30s memory at 60% brightness and 15s fade (sessions 20s). Historical traces are reclaimed oldest-first before rejecting active work. See [visual lifecycle](VISUAL_LIFECYCLE.md) for precise timing, capacity analysis and hardware retest. M05 remains open; M06 is not started.


> 2026-12-24: Owner physical visual review of `23366d7` FAILED. M05 remains open. Regression recovery restores ambient packets/visibility, persistent entity links, category colors and transient effects while preserving dual layers. See [recovery evidence and event matrix](VISUAL_REGRESSION_RECOVERY.md). Corrected firmware still requires owner physical validation; do not start M06.


This document separates current implementation from planned components. Planned components are not implied to exist in firmware or the host repository.

## Implemented architecture

`main.cpp` composes the display driver and renderer. `DisplayDriver` is the only module that initializes the LovyanGFX panel. The renderer receives the already initialized display. Visual simulation is independent of panel configuration and is held in bounded data structures by `ConstellationEngine`. One `GraphEngine` stores both ambient and operational entities with layer tags and dedicated capacity partitions; this avoids duplicating the renderer or physics solver.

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
- **`RenderEngine`:** Runs the approximately 25 FPS non-blocking draw schedule and calls the constellation update on every loop pass, independently from frame rendering. It selects normal artwork or preserved diagnostics, draws decorative field stars, ambient links/nodes, operational nodes/links/particles, then semantic effects, optionally pushes an RGB565 sprite, and exposes counters through `stats()`.
- **`ConstellationEngine`:** Initializes the ambient-only scene, orchestrates the graph, physics accumulator, bounded semantic effects, ambient looping particles and one-shot operational particle progress. DEMO sends synthetic events through `EventEngine`; SERIAL leaves operational graph capacity empty until an accepted event arrives.
- **`GraphEngine`:** Owns one fixed-capacity graph with 32 ambient node slots and 40 operational node slots (the 32 live EventEngine entity limit plus eight fade slots). Its 70 links are also partitioned: 24 ambient and 46 operational. Globally monotonic 32-bit IDs identify nodes and links across both layers. Cross-layer parents and connections are rejected.
- **`PhysicsEngine`:** Applies spring attraction, short-range repulsion, ambient cluster cohesion, operational home tethers and halo-aware separation, soft boundary forces, velocity damping, speed limits and energy recovery. Repulsion and cluster forces only compare nodes in the same layer; ambient motion uses a lower configured scale. Force scratch arrays are fixed-size stack storage; no frame-loop allocation occurs.
- **`EventEngine`:** Accepts typed normalized lifecycle events, correlates bounded session/agent/tool entities by internal IDs, rejects duplicate or invalid references, and creates only operational nodes, links, traveling particles and semantic effects. It owns no input protocol and cannot promote ambient nodes into event entities.
- **`SerialProtocol`:** Incrementally consumes USB CDC bytes into bounded JSON Lines records, validates protocol v1 and maps provider-scoped string identities into exact fixed-capacity internal ID tables before delivering typed events to `EventEngine`. It does not update graph, physics or rendering state directly.
- **`VisualConfig`:** Holds artistic capacities, palette, timing, brightness and movement parameters, separate from hardware configuration.
- **`main.cpp`:** Initializes `DisplayDriver`, validates geometry and calls `RenderEngine::update(millis())`. SERIAL builds read at most 64 available CDC bytes per loop; startup never waits for a host.

With `NC_SERIAL_DEBUG=1`, `RenderEngine` draws a temporary LCD overlay from the SerialProtocol/EventEngine counters after the normal scene. This compile-time path is disabled by default, does not print on CDC, and is separate from `NC_DISPLAY_TEST_MODE`.

### Dual-layer scene and rendering pipeline

`ConstellationEngine::begin` creates 15 connected ambient stars plus 12 ambient field nodes. These use the approved saturated palette at reduced brightness, visible connections and slow movement. No ambient entity is registered with `EventEngine`. The operational graph starts with zero nodes. Accepted events create prominent session, agent and tool entities using the approved `NEURAL_ENERGY` palette and semantic colors.

In normal mode each frame is built in this order: black background; decorative pixel stars; ambient connections; ambient node glows and cores; operational node glows and cores; operational connections; ambient looping and operational one-shot traveling particles; temporary semantic pulse effects. Foreground operations are drawn after the ambient layer. The renderer writes to the existing full-screen sprite when the internal-heap check and allocation succeed, then pushes the frame once. If allocation is unsafe or fails, the same drawing routine targets the display directly.

Diagnostic mode remains a separate compile-time path controlled by `NC_DISPLAY_TEST_MODE`; it shows RGB test screens followed by its boundary and animation scene. It does not allocate the normal-mode sprite.

The optional serial debug overlay does not change `DisplayDriver`, panel settings, sprite choice or graph rendering. It draws over the finished normal-mode frame only in the debug build.

### State and memory

The graph uses fixed arrays sized by `VisualConfig`: 72 nodes and 70 connections. Ambient nodes have 32 reserved slots and ambient links have 24. Operational nodes have 40 slots, including a fade reserve beyond EventEngine's 32 live session/agent/tool entities; operational links have 46 slots. The initial scene has 27 ambient nodes and 20 ambient connections. The demo can grow ambient activity to 29 nodes. Operational particles are one-shot and reference stable connection IDs; they deactivate safely after link removal or arrival. Eight semantic effects are stored in a fixed array. No frame-loop heap allocation occurs.

Layer counts and artistic defaults live in `VisualConfig.h`. The serial-debug overlay reports ambient and operational node counts separately.

Normal rendering uses the graph's explicit star role, so M02 primary, secondary and background sizes remain unchanged. Physics and graph motion are disabled in compile-time diagnostic mode.

The sprite is 320 × 240 × 2 bytes = 153,600 bytes and uses internal RAM only. Allocation is attempted once at startup only if free heap is at least the buffer size plus 48 KiB; the return value is checked. No PSRAM is assumed. The direct-draw path remains available after either failed check.

## Provider-independent ingestion path

The host now includes three optional provider adapters. Each adapter validates its provider-native hook payload, emits only normalized protocol-v1 events and forwards them through `collector.forwarder`; none opens USB serial. The collector remains the sole host serial owner. Accepted firmware events continue through the existing EventEngine, graph, physics, LCD and optional LED Energy Engine without provider-specific rendering or firmware behavior.

```mermaid
flowchart LR
  Claude[Claude Code native hooks] --> ClaudeAdapter[Claude adapter]
  Codex[Codex native hooks] --> CodexAdapter[Codex adapter]
  Antigravity[Antigravity native hooks] --> AntigravityAdapter[Antigravity adapter]
  ClaudeAdapter --> Collector[Python Event Collector]
  CodexAdapter --> Collector
  AntigravityAdapter --> Collector
  Collector --> Protocol[Implemented USB SerialProtocol]
  Protocol --> Events[Implemented firmware EventEngine]
  Events --> Graph[Implemented GraphEngine]
  Graph --> Physics[Implemented PhysicsEngine]
  Physics --> Render[Implemented RenderEngine]
  Render --> Display[Implemented DisplayDriver]
  Events --> LedEnergy[Implemented LedEnergyEngine]
  LedEnergy --> LedDriver[Implemented LedDriver / FastLED]
  LedDriver --> Strip[8-LED linear strip]
```

Claude Code and Codex retain their own documented scope and lifecycle limitations. Antigravity targets Google’s native `.agents/hooks.json` workspace and `~/.gemini/config/hooks.json` global schema. Its source events are SessionStart, PreToolUse, PostToolUse, PreInvocation, PostInvocation and Stop. Invocation boundaries are not treated as user prompt events; a root visual session closes only when Stop reports `fullyIdle: true`. Child conversations are correlated through documented rootConversationId and attach to the primary agent because native hook metadata does not supply a complete nested-parent chain. See the provider guides for exact event mappings and client compatibility limits.

## Implemented M06 host service

`collector/` is a standard-library asyncio service with pyserial confined to `serial_transport.py`. Configuration validates capacities/timeouts/loopback binding. TCP handlers validate an explicit metadata allowlist, assign sequence IDs and enqueue bounded FIFO records without awaiting between normalization and insertion. One worker owns USB and performs timeout-bounded writes in a thread. Queue age is monotonic; default overflow/expiry invalidates a provider/session's queued suffix. Recovery is best effort because protocol v1 has no acknowledgements.

`forwarder.py` sends sanitized events and short ordered batches with bounded deadlines. `tools/event_simulator.py --transport tcp` reuses all existing modes without opening serial. Dry run never opens USB. Provider adapters forward only normalized events. COLLECTOR.md documents module boundaries, queue limitations, concurrency, diagnostics and restart/reset behavior. The firmware remains unchanged by provider expansion.

## M07 observational hook path

Official command callbacks invoke integrations/claude_code/hook.py. The adapter extracts only correlation metadata and known tool names, maintains bounded mode-0600 opaque-ID state under a bounded lock, and emits protocol-compatible batches via collector.forwarder.forward_batch. One TCP connection per batch preserves structural initialization ordering. The original forward(event) API and collector/firmware behavior remain compatible. The hook never opens serial, prints model context, changes permissions or reads transcripts. Configuration tooling previews by default and writes only after explicit confirmation; tests use temporary settings only.

## M07 thin installation utility

Root install-hooks.sh resolves its own repository/interpreter and delegates to integrations.setup, which selects provider, scope, status and preview/apply/remove actions. The shared settings editor provides atomic updates and private backups. Provider-specific configuration guards prevent duplicate project/global forwarding where supported. Activity content remains excluded; cwd is read solely to locate applicable settings. No setup daemon, collector lifecycle management, permission changes or embedded modifications are introduced.

## M08 Codex provider

Native trusted local hooks invoke integrations/codex/hook.py; no custom session client, serial access or log scraper. The adapter sanitizes a narrow identity/name allowlist and reuses the bounded M07 lifecycle core with an explicit provider namespace and category map. Default Claude behavior is unchanged. Normal callbacks are asynchronous; the synchronous Codex SessionEnd callback delegates only sanitized metadata to a detached bounded worker.

Codex uses its supported native local hook callbacks and the shared bounded lifecycle/forwarder path. Its surface-specific compatibility limits and physical evidence are recorded in CODEX_INTEGRATION.md. The installer preserves `both` as Claude Code + Codex and uses `all` for all three providers. All providers share the collector and existing firmware capacities.

## Antigravity provider

Google Antigravity native callbacks invoke `integrations/antigravity/hook.py`. The adapter allowlists opaque conversation and tool-call IDs, documented tool names, the presence of a tool error, and documented Stop fields. A private bounded spool allows the hook to return without waiting on the collector; input parsing, enqueue and worker launch still have a small synchronous cost because Antigravity documents command hooks as synchronous. The detached worker forwards sanitized records in order through the existing collector forwarder. Failed or ambiguous sends are dropped; no protocol acknowledgement or retry is claimed. Native hook definitions are merged into the named Antigravity configuration without modifying permissions, workspace trust, prompts, tool arguments or tool results. See [ANTIGRAVITY_INTEGRATION.md](ANTIGRAVITY_INTEGRATION.md).

## M07 rapid-event correction boundary

Claude callbacks use a bounded750ms background state-lock retry and a32-entry/5s opaque terminal reconciliation map over the existing lifecycle core. The Codex processor retains its previous nonwaiting path. Numeric hook accounting is independent of delivery state. Collector snapshots distinguish normalization, queue and USB writes; no ACK is added. Firmware protects completed births younger than3s from capacity reclamation and exposes bounded parser/reason/graph/effect counters plus debug-only draw submissions. No layout/palette/hardware/capacity changes. See EVENT_VISUAL_COVERAGE.md.
