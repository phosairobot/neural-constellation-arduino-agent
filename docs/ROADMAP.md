# Neural Constellation roadmap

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

- **Objective:** Define a provider-independent vocabulary and map events to visual behavior.
- **Dependencies:** M03.
- **Deliverables:** Normalized internal event vocabulary; agent and session entities; tool activity; error and completion effects; synthetic event validation.
- **Acceptance criteria:** Synthetic events map deterministically to bounded visual changes and do not require provider-specific firmware logic.
- **Implementation status:** PLANNED.
- **Compilation status:** NOT STARTED.
- **Hardware validation status:** NOT STARTED.

## M05 - USB Serial Protocol

- **Objective:** Define a bounded, versioned JSON Lines link for normalized events.
- **Dependencies:** M04 event vocabulary.
- **Deliverables:** Protocol versioning; incremental parsing; validation; bounded buffers; malformed-message handling.
- **Acceptance criteria:** Valid messages round-trip through fixtures; fragmented and malformed input is safely handled within fixed limits.
- **Implementation status:** PLANNED.
- **Compilation status:** NOT STARTED.
- **Hardware validation status:** NOT STARTED.

## M06 - Python Event Collector

- **Objective:** Collect normalized events locally and forward them to firmware.
- **Dependencies:** M05.
- **Deliverables:** Local TCP receiver; provider normalization seam; bounded queue; sole-owner serial transport; reconnection; synthetic demo events; automated tests.
- **Acceptance criteria:** Synthetic and normalized events traverse collector and protocol with bounded queues and tested reconnect/error behavior.
- **Implementation status:** PLANNED.
- **Compilation status:** NOT STARTED (host software).
- **Hardware validation status:** NOT STARTED.

## M07 - Claude Code Integration

- **Objective:** Add a privacy-preserving Claude Code event adapter.
- **Dependencies:** M06 and verified official supported hook mechanisms.
- **Deliverables:** Provider-specific adapter; minimal metadata extraction; event normalization; end-to-end testing.
- **Acceptance criteria:** Supported hooks generate normalized events without capturing prompts, source text, credentials or file contents; end-to-end path is tested.
- **Implementation status:** PLANNED.
- **Compilation status:** NOT STARTED (host software).
- **Hardware validation status:** NOT STARTED.

## M08 - OpenAI Codex Integration

- **Objective:** Add a provider-specific adapter using verified official Codex integration mechanisms.
- **Dependencies:** M06 and verified officially supported integration mechanisms.
- **Deliverables:** Event normalization; representation of parallel agent activity where observable; end-to-end testing.
- **Acceptance criteria:** Supported Codex activity is normalized with privacy-preserving metadata and tested end to end; parallel activity is represented only where evidence permits.
- **Implementation status:** PLANNED.
- **Compilation status:** NOT STARTED (host software).
- **Hardware validation status:** NOT STARTED.

## M09 - LED Ring

- **Objective:** Add ambient and event-driven light effects after hardware is confirmed.
- **Dependencies:** M03 and M04, plus owner-confirmed LED ring model and wiring.
- **Deliverables:** 16-LED RGB ring; verified hardware configuration; non-blocking effects; ambient idle animation; event-driven energy pulses.
- **Acceptance criteria:** Hardware values are verified rather than inferred; display and LED animation run without blocking or unstable power behavior.
- **Implementation status:** PLANNED.
- **Compilation status:** NOT STARTED.
- **Hardware validation status:** BLOCKED pending ring identification and wiring confirmation.

## M10 - Integration and Optimization

- **Objective:** Validate the full system and document installation.
- **Dependencies:** M01–M09 as applicable.
- **Deliverables:** End-to-end tests; simultaneous provider activity; performance tuning; long-running stability; final hardware validation; complete installation documentation.
- **Acceptance criteria:** End-to-end provider, collector, firmware and display behavior is tested; resource use and stability are recorded; installation procedure is reproducible.
- **Implementation status:** PLANNED.
- **Compilation status:** NOT STARTED.
- **Hardware validation status:** NOT STARTED.
