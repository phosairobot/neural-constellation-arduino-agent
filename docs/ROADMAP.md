# Neural Constellation roadmap

> Provider expansion update (2026-12-25): Added Google Antigravity native hooks as a separate provider expansion after the existing M08 Codex work. Automated validation and physical validation are recorded separately in `docs/PROJECT_STATE.md`. This addition does not change completed milestone history or mark M10 complete.

> Documentation update (2026-12-25): Public README and hardware guides now document the current 8-pixel strip wiring (D7/GPIO10, VUSB (OUT), common GND) and USB-dependent supply limits. Strip current compatibility and integrated LCD+LED validation remain open; no firmware milestone or implementation status changed.

> Documentation update (2026-12-24): Refined the public visual guide and all eleven SVG assets after owner readability feedback. This documentation pass does not advance firmware milestones; integrated LCD+LED validation remains pending.

> Documentation update (2026-12-24): Ignored repository-local `.codex/` state in Git. Milestone scope and status are unchanged.

> Documentation update (2026-12-24): Public-facing README and ten conceptual SVG assets completed. This documentation task does not advance or alter firmware milestones; integrated LCD+LED validation remains pending, and no later milestone was started.

> Latest owner report (2026-12-24): M01–M07 are completed, real Codex activity has produced visible LCD states, and the M09 LED diagnostic was physically tested and owner-confirmed working at `3a3d7a5`. The exact Codex surface/version, LED chipset, supply voltage and color order remain unspecified. Integrated LCD+LED operation remains pending. Earlier status notices below are historical.


> Historical status notice: this M08 gate exception was recorded before the later owner reports that M07 was completed and real Codex activity appeared on the LCD. See current status above.


> M07 installer convenience update: executable install-hooks.sh reuses the M07 editor, previews/confirms changes, creates private backups, reports status, and guards project/global overlap. Tests use temporary configurations only; no active owner configuration or firmware changed. M07 physical validation remains pending; M08 not started. See README.md and CLAUDE_CODE_INTEGRATION.md.


> M07 Claude Code adapter IMPLEMENTED; real-session/LCD validation PENDING. Installed CLI2.1.353 and current official hook schemas researched. No active Claude settings changed. M06 remains owner-approved (`01a4735`), visuals/firmware `abda943`; M08 is not started. See [integration procedure](CLAUDE_CODE_INTEGRATION.md). Earlier authorization/pending notes below are historical.


> Owner M06 approval (2026-12-24): collector→USB→LCD physically confirmed. M06 COMPLETED, implementation baseline `01a4735`; visual baseline `abda943`. Earlier pending notes are historical. Throughput, reconnect stress, MCU/runtime performance and sprite metrics remain unmeasured. M07 explicitly authorized; M08 not authorized.


> M06 host collector IMPLEMENTED (2026-12-24); automated validation recorded below and in [COLLECTOR.md](COLLECTOR.md). M04/M05 remain owner-approved at `abda943`. Host→physical USB→LCD collector validation is pending; M07 is not authorized. Firmware/visual sources are unchanged.


> Owner approval, 2026-12-24: `abda943` is the physically approved visual and external-event baseline. M04 and M05 are COMPLETED. Approved USB serial processing, ambient/operational separation, semantic colors, dynamic composition, node placement/separation, connections/particles, extended persistence and slow fading. Earlier pending/failed review notes below are historical. Frame cadence, render/physics cost, sprite allocation, quantitative flicker and burst/reconnect throughput remain unmeasured. M06 is explicitly authorized; M07 is not.


> 2026-12-24 galaxy recovery: owner review of `195759e` found overlapping blue-white spheres and poor cluster/color distinction. Added collision-aware spatial hierarchy, unique live anchor slots, operational home forces, and `galaxy-validation`. See [findings and retest](GALAXY_VALIDATION.md). M05 remains open for physical approval; no M06 or upload.


> 2026-12-24 lifecycle update: operational entities now retain completed visual memory with configurable 1.5s birth, 3s minimum activity, 1s completion pulse, 30s memory at 60% brightness and 15s fade (sessions 20s). Historical traces are reclaimed oldest-first before rejecting active work. See [visual lifecycle](VISUAL_LIFECYCLE.md) for precise timing, capacity analysis and hardware retest. M05 remains open; M06 is not started.


> 2026-12-24: Owner physical visual review of `23366d7` FAILED. M05 remains open. Regression recovery restores ambient packets/visibility, persistent entity links, category colors and transient effects while preserving dual layers. See [recovery evidence and event matrix](VISUAL_REGRESSION_RECOVERY.md). Corrected firmware still requires owner physical validation; do not start M06.


Milestones are ordered and gated. A later milestone must not start automatically when an earlier milestone finishes. Record implementation, compilation and physical validation separately.

The repository's initial local Git baseline captures the current LCD foundation and implemented M02 visual engine. Version-control setup does not change milestone or validation status.

## M01 - LCD Foundation

- **Objective:** Establish a reliable ILI9341 display foundation on the current Nano ESP32 target.
- **Dependencies:** Verified LCD configuration and PlatformIO board target.
- **Deliverables:** LovyanGFX display driver, verified Nano ESP32 configuration, 320 × 240 landscape rendering, display diagnostics.
- **Acceptance criteria:** Firmware compiles and a basic physical display test succeeds.
- **Implementation status:** COMPLETED.
- **Compilation status:** VERIFIED.
- **Hardware validation status:** VERIFIED for centered title/basic display operation, as reported by the project owner.

## M02 - Constellation Visual Engine

- **Objective:** Turn the display into a standalone animated constellation.
- **Dependencies:** M01.
- **Deliverables:** Persistent stars, connections and particles; RGB565 rendering; conditional sprite buffering with fallback; bounded visual state; configurable visual parameters.
- **Acceptance criteria:** Normal and diagnostic modes compile; bounded scene animates without external events, blocking delays or per-frame allocation; physical appearance is checked on display. The optional buffer allocation and fallback are bounded and checked in firmware; runtime allocation, cadence and flicker remain measured-performance follow-ups.
- **Implementation status:** COMPLETED; luminous rendering refinement retained.
- **Compilation status:** VERIFIED in normal and diagnostic modes for the owner-approved baseline (62,572 bytes RAM / 522,523 bytes flash normal; 62,572 / 520,639 diagnostic; 2026-12-23).
- **Hardware validation status:** OWNER APPROVED the physical M02 visualization, including star size, glow and `NEURAL_ENERGY` palette. Runtime sprite allocation, frame timing and flicker remain unverified.

## M03 - Graph Engine and Physics

- **Objective:** Evolve the static scene into a stable, dynamic graph.
- **Dependencies:** M02 completed; explicit owner authorization to start M03.
- **Deliverables:** Dynamic graph management; node and connection lifecycle; cluster relationships; force-directed physics; attraction and repulsion; energy decay; stable animation.
- **Acceptance criteria:** Bounded graph lifecycle and stable movement are validated in repeatable runs; no out-of-range references or blocking animation.
- **Implementation status:** COMPLETED.
- **Compilation status:** VERIFIED in normal and diagnostic modes (64,988 bytes RAM / 526,603 bytes flash normal; 64,988 / 522,331 diagnostic).
- **Automated validation status:** Native tests passed capacity, lifecycle, reference safety, catch-up, deterministic replay and ten-minute simulation checks.
- **Hardware validation status:** OWNER CONFIRMED. The project owner physically tested M03 and reports that it works correctly. No quantitative MCU performance metrics were reported; M02 visual approval remains the baseline.
- **Validated implementation baseline:** `24134d2` (preserved; documentation is committed separately).

## M04 - Event Engine

- **Objective:** Define a strongly typed provider-independent vocabulary and map normalized events to deterministic graph and visual behavior.
- **Dependencies:** M03.
- **Deliverables:** Strongly typed normalized internal events; fixed-capacity `EventEngine`; bounded session, agent and tool entity management; internal-ID correlation; deterministic graph/physics/constellation integration; separate ambient/operational visual layers with protected capacities; semantic colors and energy effects; duplicate, missing and invalid-event handling; deterministic synthetic scenarios; native tests; firmware builds and manual validation instructions.
- **Acceptance criteria:** Entity and event storage is fixed-capacity with explicit overflow behavior; IDs correlate sessions, agents and tools without provider-specific logic; duplicate events are idempotent and missing/invalid references fail safely; accepted events produce deterministic bounded graph/energy/color changes; SERIAL starts ambient-only with an empty operational graph; ambient entities cannot consume operational capacity or participate in event correlation; cross-layer links and forces are rejected; synthetic scenarios and native tests cover lifecycle, layer isolation, capacity, duplicates and invalid events; normal and diagnostic firmware compile; operational `NEURAL_ENERGY` treatment and M03 graph/physics behavior remain preserved.
- **Scope exclusions:** USB Serial, JSON parsing/serialization, Python collector, real provider adapters, Claude Code, OpenAI Codex and LED strip effects remain later milestones.
- **Implementation status:** COMPLETED; owner physically approved `abda943`.
- **Compilation status:** VERIFIED in normal and diagnostic modes (65,660 bytes RAM / 528,667 bytes flash normal; 65,660 / 522,551 diagnostic).
- **Automated validation status:** Native EventEngine and graph/physics tests pass, including correlation, duplicate/missing/invalid events, ambient/operational capacity isolation, session fade, ambient persistence, deterministic replay and ten-minute physics checks.
- **Hardware validation status:** OWNER APPROVED at `abda943`.

## M05 - USB Serial Protocol

- **Objective:** Receive bounded, versioned normalized events over the Nano ESP32 USB CDC link and deliver them to M04 `EventEngine`.
- **Dependencies:** M04 event vocabulary.
- **Deliverables:** USB CDC at 115200 baud; incremental JSON Lines v1 parsing and strict field validation; 384-byte maximum line; fixed exact-string identity maps; DEMO/SERIAL source builds; bounded per-loop byte budget; in-memory protocol counters; minimal and full manual JSONL fixtures; paced one-shot sender with fresh-ID support; optional `NC_SERIAL_DEBUG` LCD counters; interactive/random/scenario development simulator, including the paced dual-layer `visual-validation` scenario; mocked-serial simulator tests; native protocol and event-to-graph tests; firmware builds and manual validation instructions.
- **Acceptance criteria:** Fragmented, multi-line, LF/CRLF, malformed, oversized, invalid, unsupported-version, duplicate, missing-reference and burst inputs recover or fail safely within fixed limits; no identifier truncation or provider/agent conflation; simulator lifecycle references remain valid, all generated IDs are fresh/valid and each JSONL event fits 384 bytes; intentional duplicates continue to be suppressed; accepted session/agent/tool starts create graph nodes and accepted events reach EventEngine; demo and serial builds compile; source modes stay exclusive; optional diagnostics do not write to the protocol stream and remain disabled by default; serial startup does not wait for a host; paced manual testing is documented. Physical USB CDC-to-LCD visualization is owner-approved at `abda943`; measured runtime performance remains unverified.
- **Implementation status:** COMPLETED; owner physically approved `abda943`.
- **Compilation status:** VERIFIED for DEMO, SERIAL, temporary SERIAL debug, and display diagnostics (sizes recorded in `PROJECT_STATE.md`).
- **Automated validation status:** Native serial parser, M04 EventEngine and graph/physics tests passed; Python mocked-serial simulator tests pass for ID freshness, lifecycle/hierarchy, scenarios, random seed, duplicate resend and maximum message length; regression confirms accepted session and tool starts add graph nodes.
- **Hardware validation status:** OWNER APPROVED at `abda943`; previous failures are resolved by owner-confirmed review.

## M06 - Python Event Collector

- **Objective:** Receive sanitized provider-independent normalized metadata locally and deliver protocol-v1 events to approved firmware.
- **Dependencies:** M04/M05 physically approved at `abda943`; explicit owner authorization granted.
- **Deliverables:** Modular config, bounded concurrent localhost JSONL receiver, strict allowlist/types/IDs/UTF-8 sizing, collector-local sequence and fresh event IDs when missing, bounded age-limited FIFO with loss policies, sole-owner pyserial transport/partial writes/reconnect, safe shutdown, short-timeout generic forwarder, port/CLI/logging commands, optional simulator TCP and synthetic scenarios.
- **Acceptance criteria:** Fragmented/concurrent/malformed input stays bounded; sensitive unknown metadata is rejected without logging contents; identifiers preserve correlation; encoded output fits M05; queue overflow/age/reconnect and partial writes are tested; real provider hooks remain absent; installation and ambiguous delivery are documented.
- **Implementation status:** COMPLETED; owner end-to-end approved.
- **Compilation status:** Host Python software; approved embedded sources/config remain unchanged.
- **Automated validation status:** PASS: complete Python suite and existing three native firmware suites; actual M05 parser accepts45/45 collector-normalized visual/galaxy scenario lines with zero invalid/rejected events.
- **Hardware validation status:** OWNER CONFIRMED collector→USB→LCD. Reconnect stress/throughput remain unverified.

## M07 - Claude Code Integration

- **Objective:** Observe real Claude Code activity through verified official hooks using metadata only and the existing collector.
- **Dependencies:** Owner-approved M06 `01a4735`, visual baseline `abda943`, explicit M07 authorization.
- **Deliverables:** Official schema/version research, separate allowlisted adapter, opaque cross-invocation correlation, bounded private state, fail-open async command hooks, ordered forwarder batches, category mapping, configuration preview/idempotent merge/clean removal, sanitized fixtures, native protocol compatibility and manual real-session procedure.
- **Acceptance criteria:** Hook names/fields are verified; no sensitive payload is stored/forwarded/logged; callbacks cannot change Claude permissions/prompts/results; lifecycle normalization is deterministic within documented observability limits; unavailable collectors do not block operations; installation preserves unrelated settings and requires an explicit owner decision.
- **Implementation status:** COMPLETED at `5619be4`; corrected Claude hook concurrency, event ordering and minimum visual lifetime are included.
- **Automated validation status:** 60 Python tests, three native suites, 349/349 timed parser burst events and all four firmware builds passed; details and bounded saturation semantics are in EVENT_VISUAL_COVERAGE.md.
- **Physical validation status:** OWNER REPORTED: physically tested the corrected Claude Code integration and it appears to work correctly. This satisfies M07 acceptance. Subagent behavior, concurrent sessions, sustained stress, complete event-by-event visual coverage and runtime performance remain unverified.

## M08 - OpenAI Codex Integration

- **Objective:** Observe real local Codex activity through supported hooks, preserving ordinary interactive clients and approved collector/firmware.
- **Authorization:** Owner explicitly permitted M08 before M07 physical validation. This is not M07 approval.
- **Deliverables:** Version/surface/source research; dedicated Codex allowlist adapter; shared bounded lifecycle/forwarder; canonical tool mapping; subagent identity; nonblocking end cleanup; provider-aware preview/confirmed backup installer; cross-provider fixtures and actual firmware compatibility; manual validation documentation.
- **Implementation status:** IMPLEMENTED; no active Codex configuration installed.
- **Automated validation:** Python/native suites and actual firmware parser compatibility, including interleaved providers with shared raw IDs.
- **Compatibility:** Primary target CLI0.180.0 native hooks. Installed IDE harness0.171.0-alpha.13 and unverified desktop require separate validation. No private log scraping or arbitrary existing-session SDK observer.
- **Physical validation:** OWNER REPORTED: real Codex activity produced visible LCD states. Exact client surface and version were not identified, so only this integrated activity path is recorded as tested; CLI 0.180.0, IDE 0.171.0-alpha.13, desktop and other surfaces are not individually certified by this report.
- **Limitations:** tool_error/agent_error and command-derived read/search intent are not fabricated; global firmware capacities still apply across providers. Concurrent-provider, multi-agent and runtime performance checks remain explicitly unverified.

## M09 - LED Strip and Energy Engine

- **Objective:** Add a complementary energy display for an 8-LED linear strip.
- **Dependencies:** M03/M04 event and graph layers; physical strip details remain owner validation items.
- **Deliverables:** Centralized D7/GPIO10, eight-pixel configuration; LED diagnostic; dedicated LED-enabled DEMO/SERIAL builds alongside disabled fallbacks; bounded accepted-event effects; native engine tests; LED hardware guide.
- **Acceptance criteria:** Fixed-capacity effects and elapsed-time updates compile; Claude/Codex/DEMO events share accepted EventEngine integration; conservative limits and LCD GPIO values are preserved; physical diagnostic approval and integrated LCD+LED operation are recorded separately.
- **Implementation status:** IMPLEMENTED; diagnostic physically approved by owner; integrated LCD+LED validation pending.
- **Compilation status:** PASS: fallback DEMO 73,948/535,535; fallback SERIAL 73,948/542,247; SERIAL-debug 73,964/544,575; display diagnostic 73,948/524,819; LED diagnostic 75,836/599,639; LED-enabled DEMO 75,836/600,159; LED-enabled SERIAL 75,836/606,771 bytes static RAM/flash.
- **Automated tests:** 60 Python tests and four native suites PASS, including new LED energy coverage.
- **Hardware validation status:** The LED diagnostic path was physically tested at `3a3d7a5`. Integrated LCD+LED/USB behavior remains PENDING. The current strip power connection is VUSB (OUT), available only with USB power; actual strip current requirements, chipset and color order remain unverified.

## M10 - Integration and Optimization

- **Objective:** Validate the full system and document installation.
- **Dependencies:** M01–M09 as applicable.
- **Deliverables:** End-to-end tests; simultaneous provider activity; performance tuning; long-running stability; final hardware validation; complete installation documentation.
- **Acceptance criteria:** End-to-end provider, collector, firmware and display behavior is tested; resource use and stability are recorded; installation procedure is reproducible.
- **Implementation status:** PLANNED.
- **Compilation status:** NOT STARTED.
- **Hardware validation status:** NOT STARTED.

## Provider expansion - Google Antigravity (separate from M10)

- **Objective:** Observe documented native Antigravity lifecycle/tool metadata through the existing collector and firmware protocol.
- **Implementation status:** Implemented on `feature/antigravity-integration`; no active Antigravity configuration is installed.
- **Automated validation:** Sanitized hook fixtures, lifecycle and privacy tests, installer tests, bounded spool tests and three-provider interleaving through the actual M05 parser.
- **Client compatibility:** Google documents native hooks for App, CLI, standalone IDE and ACP-based IDE integrations. No installed Antigravity version was available during implementation; individual client/version runtime compatibility is unverified.
- **Physical validation:** Pending real Antigravity activity through collector, LCD and optional LED strip.
- **Limitations:** No prompt submission event is exposed by the native schema; nested subagent parent metadata is incomplete; async native hook execution is not documented; protocol v1 has no firmware acknowledgement. Existing firmware capacities apply across providers.
