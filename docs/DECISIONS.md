# Architecture decisions

> Provider expansion update (2026-12-25): ADR-029 records the Antigravity native-hook adapter and its automated-only validation state. No firmware or collector protocol decision changed.

> Latest owner report (2026-12-24): M01–M07 are completed and real Codex activity has produced visible LCD states. Exact Codex interface/version is unspecified; concurrent-provider, multi-agent and runtime checks remain unverified. M09 implements a disabled-by-default 8-LED linear energy path with chipset/electrical validation pending.


> Historical status notice: this M08 gate exception predates the later owner reports that M07 was completed and real Codex activity appeared on the LCD. See current status above.


> M07 Claude Code adapter IMPLEMENTED; real-session/LCD validation PENDING. Installed CLI2.1.353 and current official hook schemas researched. No active Claude settings changed. M06 remains owner-approved (`01a4735`), visuals/firmware `abda943`; M08 is not started. See [integration procedure](CLAUDE_CODE_INTEGRATION.md). Earlier authorization/pending notes below are historical.


> Owner M06 approval (2026-12-24): collector→USB→LCD physically confirmed. M06 COMPLETED, implementation baseline `01a4735`; visual baseline `abda943`. Earlier pending notes are historical. Throughput, reconnect stress, MCU/runtime performance and sprite metrics remain unmeasured. M07 explicitly authorized; M08 not authorized.


> M06 host collector IMPLEMENTED (2026-12-24); automated validation recorded below and in [COLLECTOR.md](COLLECTOR.md). M04/M05 remain owner-approved at `abda943`. Host→physical USB→LCD collector validation is pending; M07 is not authorized. Firmware/visual sources are unchanged.


> Owner approval, 2026-12-24: `abda943` is the physically approved visual and external-event baseline. M04 and M05 are COMPLETED. Approved USB serial processing, ambient/operational separation, semantic colors, dynamic composition, node placement/separation, connections/particles, extended persistence and slow fading. Earlier pending/failed review notes below are historical. Frame cadence, render/physics cost, sprite allocation, quantitative flicker and burst/reconnect throughput remain unmeasured. M06 is explicitly authorized; M07 is not.


> 2026-12-24: Owner physical visual review of `23366d7` FAILED. M05 remains open. Regression recovery restores ambient packets/visibility, persistent entity links, category colors and transient effects while preserving dual layers. See [recovery evidence and event matrix](VISUAL_REGRESSION_RECOVERY.md). Corrected firmware still requires owner physical validation; do not start M06.


Lightweight decision records. A future design decision marked **Accepted (planned)** is an agreed direction, not evidence that the component is implemented.

## ADR-001: Arduino Nano ESP32 as current hardware target

- **Status:** Accepted; current target
- **Context:** The confirmed LCD configuration is integrated and compiled for the Nano ESP32 PlatformIO board target.
- **Decision:** Use `arduino_nano_esp32` as the current firmware target.
- **Rationale:** It is the project owner's current board and the M01/M02 builds target it.
- **Consequences:** Keep other board targets out of scope until requested; verify physical board details rather than extrapolating.

## ADR-002: LovyanGFX as the LCD driver library

- **Status:** Accepted; implemented
- **Context:** The owner supplied and verified an ILI9341 configuration using LovyanGFX.
- **Decision:** Use LovyanGFX 1.3.1 behind `DisplayDriver`.
- **Rationale:** It matches the verified bus and panel configuration and supports RGB565 drawing and sprites.
- **Consequences:** UI rendering uses its drawing API; library version is pinned in PlatformIO.

## ADR-003: Preserve verified LCD hardware configuration

- **Status:** Accepted; implemented
- **Context:** LCD wiring and bus settings are owner-verified and already run on the board.
- **Decision:** Keep the verified SPI2 host, 40 MHz write and 16 MHz read settings, GPIO48 SCLK, GPIO38 MOSI, GPIO17 DC, GPIO21 CS, GPIO18 reset, no MISO and disabled display readback. Do not assign a backlight PWM GPIO.
- **Rationale:** A working physical hardware baseline is more valuable than speculative changes.
- **Consequences:** Changes to these values require explicit owner approval; no other LED GPIO may be inferred from this proposed mapping.

## ADR-004: Separate hardware, visual state and rendering

- **Status:** Accepted; implemented for M01/M02
- **Context:** The verified panel configuration should remain independent from visual generation.
- **Decision:** `DisplayDriver`/`BoardDisplayConfig` own display hardware, `ConstellationEngine` owns visual state and updates, and `RenderEngine` owns rendering.
- **Rationale:** This keeps visual simulation testable and protects working hardware setup.
- **Consequences:** Future graph and event modules should feed visual state through clear interfaces rather than configure the panel.

## ADR-005: Use bounded data structures

- **Status:** Accepted; implemented for current visual state
- **Context:** Embedded memory is limited and predictable resource use is required.
- **Decision:** Use fixed arrays with configured limits for nodes, connections and particles, and check indexes.
- **Rationale:** Bounds are inspectable and avoid uncontrolled runtime growth.
- **Consequences:** Future dynamic event/graph input must have explicit limits and safe overflow behavior.

## ADR-006: Prefer non-blocking execution

- **Status:** Accepted; implemented for current renderer
- **Context:** Animation must remain responsive and can later coexist with integrations.
- **Decision:** Use millis-based frame pacing and delta-time updates; do not use blocking delays in animation paths.
- **Rationale:** Animation cadence and future event handling should not be stalled by waits.
- **Consequences:** Future I/O and LED effects must also be incremental or asynchronous.

## ADR-007: Conditional RGB565 sprite with rendering fallback

- **Status:** Accepted; implemented
- **Context:** Full-screen buffering can reduce flicker but consumes 153,600 bytes for this display.
- **Decision:** At startup, conditionally attempt one internal-RAM 320 × 240 RGB565 sprite after a heap-reserve check; check allocation and fall back to direct drawing.
- **Rationale:** It improves the buffered path without assuming PSRAM or making startup depend on allocation success.
- **Consequences:** Physical flicker and actual sprite allocation still need validation; fallback may show tearing.

## ADR-008: Develop incrementally through explicit milestones

- **Status:** Accepted
- **Context:** The project combines firmware, host integrations and unverified peripherals.
- **Decision:** Track M01–M10 with separate implementation, compile and hardware statuses; agents stop after the requested milestone.
- **Rationale:** Small verified steps preserve the working baseline and make handoffs clear.
- **Consequences:** No agent starts a later milestone without explicit user authorization.

## ADR-009: Privacy-preserving AI event metadata

- **Status:** Accepted (planned; not implemented)
- **Context:** Future provider adapters may observe sensitive prompts, code and local activity.
- **Decision:** Collect only the minimum normalized metadata needed for visualization; do not capture or expose prompts, source text, credentials or file contents.
- **Rationale:** The art needs event category/state, not user work content.
- **Consequences:** Provider adapters require review of official mechanisms and data minimization before implementation.

## ADR-010: Python collector as the sole owner of USB Serial

- **Status:** Accepted; implemented in M06.
- **Decision:** One collector owns the serial port, serializes v1 metadata and manages bounded buffering/reconnection. Generic forwarders and simulator TCP use the loopback receiver; direct development senders run only with the collector stopped.
- **Consequences:** POSIX exclusive opens request an advisory lock. No v1 acknowledgements imply exactly-once delivery; ambiguous writes are not blindly retried. Actual firmware is `abda943`, unchanged and physically approved.

## ADR-011: Generative art instead of a monitoring dashboard

- **Status:** Accepted
- **Context:** The project is named Neural Constellation and aims to express activity as an ambient visual work.
- **Decision:** Keep the user-facing display atmospheric and generative; keep performance counters and diagnostics separate from the artwork.
- **Rationale:** A dashboard would conflict with the project's visual identity.
- **Consequences:** Diagnostics remain optional and should not become normal-mode overlays.

## ADR-012: Configurable saturated color presets

- **Status:** Accepted; implemented and owner-approved physically
- **Context:** Owner feedback on the physically validated glow renderer reported muted and insufficiently distinct star colors.
- **Decision:** Keep the small bright core, limit its white tint, preserve saturation in inner and outer halo bands through RGB565 conversion, and offer `COSMIC`, `NEURAL_ENERGY`, and `DEEP_SPACE` compile-time palette presets. Use `NEURAL_ENERGY` by default and apply warm accents sparsely.
- **Rationale:** Distinct palette hues should survive the panel's RGB565 quantization without changing star geometry, animation, black background, or the renderer's bounded drawing path.
- **Consequences:** Preserve the approved palette and color treatment during M03. Palette changes remain separate from LCD hardware and backlight settings.

## ADR-013: Fixed-step bounded graph physics

- **Status:** Accepted; implemented and owner-validated physically
- **Context:** M03 adds topology and movement while preserving deterministic resource limits and the owner-approved M02 appearance.
- **Decision:** Keep graph nodes and connections in fixed arrays with monotonic 32-bit IDs; use a 30 Hz physics step with at most four catch-up iterations per update; drop excess whole steps; keep particles keyed by connection ID.
- **Rationale:** Stable references and bounded work prevent topology changes from invalidating renderer/particle references or creating unbounded catch-up work.
- **Consequences:** The owner reports M03 works correctly on hardware. Quantitative physics/render timing, sprite allocation and flicker measurements remain unverified. Diagnostic rendering remains independent.

## ADR-014: Typed bounded event mapping inside firmware

- **Status:** Accepted; implemented in M04
- **Context:** Normalized activity must create meaningful graph operations while USB transport and provider adapters remain later milestones.
- **Decision:** Use an enum-based `NormalizedEvent` with opaque internal correlation IDs and a 32-entry recent-event deduplication window. Store at most 4 sessions, 12 agents and 16 tools in fixed arrays. Map lifecycle events to deterministic graph nodes, temporary links, semantic colors and energy pulses.
- **Rationale:** The event-to-art path can be tested without provider coupling, serialized input or recurring allocation.
- **Consequences:** Duplicate IDs are suppressed within the recent window; unknown references and capacity exhaustion are counted and rejected. The synthetic source is deterministic and normal-mode only. No external event input or hardware validation is implied.

## ADR-015: Incremental USB CDC JSON Lines protocol

- **Status:** Accepted; implemented in M05
- **Context:** The external host needs a bounded way to deliver normalized events without blocking artwork updates or coupling transport to graph logic.
- **Decision:** Use the Nano ESP32 board's CDC-on-boot Arduino `Serial` at 115200 baud. Parse one JSON object per LF/CRLF line with ArduinoJson 6.21.5 and a fixed 384-byte content limit. Read at most 64 bytes per main-loop pass. Keep exact, bounded string-to-internal-ID maps and reject overlong identifiers rather than truncate or hash them.
- **Rationale:** JSON Lines is easy to inspect and fixture-test, while fixed buffers and the loop budget bound memory and work.
- **Consequences:** Sequence/timestamp are validated but advisory; event IDs drive deduplication. No acknowledgement or debug text is emitted on CDC. DEMO and SERIAL are separate builds; diagnostic rendering skips protocol input. CDC physical behavior is not yet owner-validated.

## ADR-016: Opt-in LCD serial diagnostics and paced fixture delivery

- **Status:** Accepted; implemented for M05 troubleshooting
- **Context:** The owner could not visually observe activity after sending the full fixture. Lifecycle completion starts bounded fades, and the original sender sent all lines without a pause.
- **Decision:** Preserve protocol v1 as input-only and add no CDC response text. Add a compile-time `NC_SERIAL_DEBUG` overlay (off by default) that reads bounded protocol/EventEngine counters. Make the development sender write complete newline-terminated objects one at a time, verify writes, wait for CDC startup and support an event interval plus fresh correlation IDs.
- **Rationale:** Per-event pacing makes lifecycle changes observable, and on-screen counters distinguish transport, parse, EventEngine and graph-lifecycle failures without contaminating the JSON stream.
- **Consequences:** The debug build overlays artwork while enabled. Ordinary artwork and LCD hardware configuration are unchanged. Physical serial validation remains pending.

## ADR-017: Keep the M05 simulator separate from production collection

- **Status:** Accepted; implemented for M05 validation
- **Context:** The paced fixture sender covers only one short lifecycle, and protocol v1 has no acknowledgement channel. Physical review needs repeatable, interactive activity without introducing M06 collection behavior.
- **Decision:** Provide a development-only single-port simulator with protocol-v1 events, bounded local lifecycle state, fresh per-invocation identifiers, paced scenarios, randomized activity, and an intentional same-ID resend action. Treat host writes as transport evidence only; use firmware debug counters for parse and EventEngine evidence.
- **Rationale:** The simulator exercises richer visual sequences while preserving the M05 wire contract and firmware's existing duplicate suppression.
- **Consequences:** The utility is not a provider collector or a firmware acknowledgement source. M05 remains physically pending until the owner reviews expected visual behavior.

## ADR-018: Separate ambient and operational entities inside one bounded graph

- **Status:** Accepted; implemented for M04/M05 visual validation
- **Context:** The ambient artwork is visible before events, but owner review needs actual agent activity to read as a distinct foreground while preserving the ambient scene. Separate full graph/render/physics engines would duplicate lifecycle and timing code.
- **Decision:** Keep one `GraphEngine` with explicit ambient/operational layer tags and dedicated fixed node/link slot partitions. Maintain globally unique graph IDs, reject cross-layer parents and links, and restrict repulsion/cluster physics to same-layer nodes. EventEngine creates only operational entities; DEMO synthetic events use that same path while SERIAL starts operationally empty.
- **Rationale:** Layer tags and partitions provide graph identity and capacity isolation while retaining a shared bounded solver and renderer. Draw the ambient artwork first and operational activity afterward.
- **Consequences:** Defaults reserve 32 ambient nodes/24 ambient links and 40 operational nodes/46 operational links; the operational node reserve covers 32 live EventEngine entities plus eight fading nodes. Palette, brightness, radius, motion, effects and fade values remain tunable in `VisualConfig.h`. Physical contrast, timing and sprite-path behavior still require owner review.

## ADR-019: Recover visibility without merging graph layers

- **Status:** Implemented; physical validation pending following failed review of `23366d7`.
- **Decision:** Preserve layer partitions and the approved radial algorithm. Use saturated ambient input with one explicit layer brightness, restore eight ambient particle loops within the shared twenty slots, and retain operational edges until entity removal. Render operational links/packets after node halos; separate persistent entity hue from semantic effect color.
- **Consequences:** Twelve simultaneous operational packets fit beside ambient loops; excess emissions may drop. Diagnostic overlay is temporary and can obscure art. Shared RGB565/link helpers permit native graph-to-render data regression checks; owner retesting remains required.

## ADR-020: Decouple completed artwork from active event entities

- **Decision:** Release completed EventEngine bookkeeping immediately and retain bounded graph traces with independent age/completion clocks. Preserve persistent semantic colors and parent edges, apply a smooth brightness envelope, and reclaim oldest completed traces under pressure before rejecting new active nodes. Retain the current capacities pending measured render performance.
- **Consequences:** Full retention is best effort under pressure. Historical parent reclamation may remove links but never removes active children; natural expiry preserves child dependencies. Two floats per node add 576 bytes; no arrays or sprite size increase. See VISUAL_LIFECYCLE.md. Physical validation remains pending.

## ADR-021: Use collision-aware operational homes and live anchor allocation

- **Decision:** Allocate independent session anchor slots from actual live roots, not their count. Store an immutable spawn home per node. Search bounded angular/radial candidates using rendered halo sizes and retained traces; use operational-specific tether, repulsion, spring and damping instead of centroid attraction. Keep ambient physics independent. Main agents are violet focal stars; small session roots support the cluster, with magenta subagents and semantic satellites.
- **Consequences:** Adds 576 bytes of node state without increasing graph capacities. Crowded layouts use best available clearance; full-panel separation and runtime cadence require owner review. Preserve existing visual memory and safe oldest-history reclamation. White completion is transient ring only; persistent semantic halo remains colored. See GALAXY_VALIDATION.md.

## ADR-022: Bounded local collector with explicit loss semantics

- **Decision:** Use loopback asyncio TCP JSONL and strict allowlisted normalized metadata, with byte-based384-content limits and no payload logging. Preserve entity/event correlation IDs, assign collector-local sequence and generate only absent event IDs/timestamps. Use one bounded FIFO and monotonic age; default session-suffix invalidation favors lifecycle consistency under overflow/expiry/ambiguous writes. Block history is also bounded.
- **Consequences:** Best-effort cleanup session_complete is allowed for blocked scopes; other descendants wait for a fresh session_start. No persistent replay or automatic firmware-state reconstruction is claimed. Reconnect newline restores framing but board reset requires fresh lifecycles. Serial and TCP writes are not acknowledgements. See COLLECTOR.md; M07 remains unstarted.

## ADR-023: Observational async Claude hooks with bounded opaque correlation

- **Decision:** Use installed Claude Code2.1.353 official command-hook schemas. Extract only hook/session/prompt/agent/tool-execution identity and tool name; drop all content. Domain-separated128-bit opaque mappings and bounded private metadata state preserve cross-invocation correlation without raw IDs. Structural starts satisfy M05; unobserved tools are never invented.
- **Consequences:** Async ordering, lock contention, callback cancellation and no-ACK TCP can drop observations. Missing nested-parent metadata is not inferred from tool input; attach branches to the main agent. Add forward_batch only to preserve dependency ordering on one connection without changing the existing single-event API. Preview/manual installation preserves unrelated settings; no actual owner settings were changed. Physical M07 approval remains pending.

## ADR-024: Thin confirmed hook setup with runtime scope precedence

- **Decision:** Reuse the M07 editor behind a root executable/menu. Always preview and confirm before writes; save exact prior bytes privately before atomic replacement. Updated project callbacks take precedence over updated global callbacks using configuration-only scope discovery, rather than relying on merged Claude hook lists. Legacy global callbacks take safety priority until upgraded.
- **Consequences:** No automatic migration or active-profile changes. Shared project hooks require an explicit uninstall before local migration; project uninstall handles both files with per-file backups. Raw cwd is never forwarded/stored/logged. Unknown externally-created legacy duplicates require explicit cleanup. Common private state supports scope changes. Physical M07 review remains pending; M08 stays unstarted.

## ADR-025: Authorize M08 before M07 physical validation and prefer native Codex hooks

- **Authorization:** Owner explicitly waived M07 physical completion as a prerequisite to M08. Neither provider is marked physically approved by this implementation.
- **Decision:** Use verified CLI0.180.0 native hooks for normal interactive observation. Avoid SDK/exec replacement clients, private logs and undocumented app taps. Reuse lifecycle/state/forwarder with a separate Codex namespace; category mapping reads tool names only. Do not infer errors from result text or treat model-request retries as agent failure.
- **Consequences:** No uniform tool/agent failure telemetry. Native hooks are version/surface dependent; installed older IDE and desktop require real validation. End cleanup is detached because Codex SessionEnd is synchronous. Provider-aware installer preserves Claude defaults and reuses backups/merges; active owner settings stay untouched. M09 remains unstarted.

## ADR-026: Account for rapid telemetry and protect minimum presentation under pressure

- **Decision:** Fix the demonstrated M07 nonwaiting-lock and completion-first losses with bounded background retry and opaque, expiring terminal reconciliation. Await a real start; never infer missing tools or errors. Leave Codex behavior unchanged.
- **Firmware decision:** A completed node becomes reclaimable only after its3s birth-relative minimum presentation. Prefer eligible oldest history; reject/count if all slots are active or protected. Unlimited20ms arrivals cannot fit fixed40-node storage with a3s minimum. Do not enlarge arrays without MCU measurements.
- **Accounting:** Separate hook, normalized, queue, unacknowledged write, schema/identity/EventEngine, graph/effect and render-submission evidence. Transient replacement and particle drops are explicit. Numeric diagnostics remain best effort and privacy-safe. Normal artwork has no overlay or new visual parameters.
- **Status:** Automated/native/four-build checks pass. Owner reports physically testing corrected Claude integration at `5619be4`; M07 is COMPLETED. This report does not verify untested stress/subagent/concurrent-session/runtime-performance behavior. Existing M08 implementation is preserved and resumed; no M09.

## ADR-027: Add a disabled-by-default linear LED energy output

- **Status:** Implemented; LED diagnostic owner-validated; integrated operation pending.
- **Context:** The owner specified an 8-LED linear strip at physical D7 / Nano ESP32 GPIO10. Chipset, supply voltage, color order and electrical wiring are not confirmed.
- **Decision:** Keep the LED board mapping in `LedConfig.h`, preserve all verified LCD values, select pinned FastLED 3.10.8 for ESP32 hardware-assisted output, and gate normal output off at compile time. Provide a separate LED diagnostic environment. Consume only accepted EventEngine events through a callback; keep the effect engine independent from rendering and bounded to six slots.
- **Consequences:** No power budget or electrical safety is inferred from the conservative software brightness/current configuration. FastLED transmission uses the platform's ESP32 LED peripheral backend, but runtime overlap with LovyanGFX/USB and physical timing still require board validation. The diagnostic build intentionally enables output and must be manually uploaded by the owner after wiring checks.

## ADR-028: Keep LED-enabled operating modes explicit

- **Status:** Implemented.
- **Context:** The owner approved the LED diagnostic hardware test and requested LED operation for normal DEMO and SERIAL, while preserving known LED-disabled fallback builds.
- **Decision:** Add separate `arduino_nano_esp32_demo_led` and `arduino_nano_esp32_serial_led` environments. Both opt into `NC_LED_ENABLED=1` and the existing pinned FastLED configuration. Keep the existing DEMO/SERIAL and display diagnostic environments disabled, and keep `NC_LED_DIAGNOSTIC=1` only in the dedicated LED diagnostic.
- **Consequences:** Output remains bounded by the existing brightness configuration. Successful compilation does not prove combined LCD/LED/USB behavior; integrated M09 validation remains pending owner review. No hardware details are inferred from the diagnostic report.

## ADR-029: Observe Antigravity through native hooks and bounded sanitized forwarding

- **Status:** Implemented; automated validation only; physical and runtime-version validation pending.
- **Context:** Google documents native command hooks for lifecycle and tool events, with synchronous execution and fail-open user/workspace hook failures. The selected schema has no dedicated user prompt-submission event, and root conversation metadata does not provide complete nested-parent depth.
- **Decision:** Use the native `.agents/hooks.json` workspace and `~/.gemini/config/hooks.json` global locations. Allowlist only documented lifecycle, opaque conversation/tool identity, tool name, error presence and Stop metadata. Reuse the provider lifecycle core and protocol-v1 collector path. A bounded private FIFO spool moves forwarding to a detached worker; installed handlers return no-op responses and never change Antigravity policy or content.
- **Consequences:** Parsing, queueing and worker launch remain a small synchronous hook cost. Queue overflow, worker failure, collector outage and ambiguous writes may lose observations; no retry or firmware acknowledgement is claimed. `PreInvocation`/`PostInvocation` never create `prompt_received`. Root sessions close only at fully idle Stop; resumed activity creates a new visual generation. Subagents attach to the root primary agent when nested parent identity is unavailable. Firmware, collector, visual capacities and LED configuration remain unchanged.
