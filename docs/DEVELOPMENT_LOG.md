# Development log

### 2026-12-24 — README illustration readability pass

- Replaced the visual-state image table with full-width titled illustrations and short explanations, preserving the existing setup and usage sections. Replaced the clone placeholder with `https://github.com/phosairobot/neural-constellation-arduino-agent.git`.
- Redesigned the hero, ambient/session/tool/subagent/parallel/energy/memory/color/LED/architecture SVGs with stronger radial glow, saturated semantic colors, clearer graph hierarchy, high-contrast labels and consistent black-space styling.
- Corrected multi-agent edges to terminate on their node coordinates, separated parallel sessions into two complete colored clusters, placed energy particles on their explicit agent-to-tool edges, and documented visual lifecycle durations from `VisualConfig.h`.
- Rendered all eleven SVG assets to Quick Look PNG previews at 320, 400 and 750 px and visually inspected full-size, representative mobile and intermediate-width previews. Adjusted labels, title spacing, architecture arrows and graph endpoints based on the rendered images. Previews were kept in temporary storage; no full GitHub renderer/browser preview was available.
- No firmware or collector behavior changed. Next recommended task remains owner validation of integrated LCD+LED behavior; no later milestone was started.

### 2026-12-24 — Public README and visual guide

- Rewrote `README.md` for first-time GitHub visitors, covering verified features, visual states/colors, hardware, compatibility limits, setup, hook installation, daily use, simulator, architecture, privacy, troubleshooting and contribution paths.
- Added eleven original black-background SVG illustrations in `docs/assets/` for the hero, ambient/session/tool/subagent/parallel states, energy propagation, visual memory, semantic colors, the eight-pixel linear strip and architecture.
- Updated references to the M09 integrated LED validation boundary and Codex surface uncertainty. No firmware, collector behavior, provider configuration or license claim was changed.
- Validation: reviewed commands against repository CLI/configuration and provider documentation; checked relative links and SVG XML/structure; `git diff --check` passed. No firmware build, automated tests or hardware validation were run because this was documentation-only.
- Next recommended task: obtain the pending owner validation of integrated LCD+LED operation; do not begin another milestone without authorization.

### 2026-12-24 — M09 LED strip and energy engine (initial implementation)

- Updated M08 records from the owner report: real Codex activity produced visible LCD states. The specific client surface/version was not supplied, so documentation does not claim individual CLI, IDE or desktop compatibility. Concurrent-provider, multi-agent and runtime-performance checks remain open.
- Added `LedConfig`, `LedDriver` and `LedEnergyEngine`. Accepted EventEngine events feed fixed-capacity semantic effects; active agent/tool counts drive bounded intensity. Added separate LED diagnostic PlatformIO environment, leaving every existing environment's output disabled.
- Owner's linear 8-pixel strip is documented at physical D7 / GPIO10. WS2812B-compatible chipset, supply voltage, color order and electrical wiring remain pending. Verified LCD pin assignments and unmanaged backlight were not changed.
- Added LED strip guide, architecture and decision updates, plus native energy-engine coverage. Selected FastLED 3.10.8 against the installed espressif32 9.0.0 / Arduino core 3.3.6 configuration. Diagnostic/manual upload command is documented; no firmware upload was performed.
- Final validation: all five PlatformIO environments PASS. DEMO 73,948/535,535; SERIAL 73,948/542,247; SERIAL-debug 73,964/544,575; display diagnostic 73,948/524,819; LED diagnostic 75,836/599,639 bytes static RAM/flash. Python suite 60/60 PASS; graph/physics, EventEngine, SerialProtocol and LED energy native suites PASS. FastLED 3.10.8 compiled against Arduino-ESP32 3.3.6 with its RMT5 backend. No board execution, upload, LED transmission timing or LCD/USB coexistence measurement occurred. The diagnostic build carries 1,888 more static RAM bytes than DEMO; normal firmware delta is 112 bytes (128 in serial-debug) against the prior 73,836-byte baseline.
- At this initial implementation, owner hardware validation was pending; the following entry records the later diagnostic report. M10 was not started.

### 2026-12-24 — M09 LED-enabled DEMO and SERIAL environments

- Owner reports physically testing the LED diagnostic from baseline `3a3d7a5` and confirming that it works. Recorded this separately from combined LCD+LED operation; the owner did not identify actual chipset, supply voltage or color order.
- Added `arduino_nano_esp32_demo_led` and `arduino_nano_esp32_serial_led`, both enabling `NC_LED_ENABLED=1` with FastLED 3.10.8 and retaining the existing 40/255 brightness cap. The prior DEMO/SERIAL builds remain disabled fallbacks; diagnostic mode stays independent.
- Accepted EventEngine callback remains shared by Claude Code, Codex and DEMO synthetic events. Integration still requires the owner's combined LCD/LED/USB validation; no firmware upload was performed.
- All seven PlatformIO environments PASS. LED-enabled DEMO is 75,836 bytes static RAM / 600,159 bytes flash; LED-enabled SERIAL is 75,836 / 606,771. Disabled fallback DEMO/SERIAL and both diagnostics also PASS at their sizes in PROJECT_STATE.md. Python suite: 60/60 PASS. Native graph/physics, EventEngine, SerialProtocol and LED energy tests PASS.
- FastLED 3.10.8 compiled with the ESP32-S3 RMT5 backend. `FastLED.show()` still transmits synchronously; its runtime duration and effects on LCD cadence/USB CDC have not been measured. No integrated firmware upload or physical LCD+LED test was performed. The owner's separate LED diagnostic confirmation remains the only M09 physical LED validation; M10 was not started.
- Full-matrix command: `PLATFORMIO_CORE_DIR=.pio/platformio-core PLATFORMIO_PLATFORMS_DIR=.pio/platforms PLATFORMIO_PACKAGES_DIR=.pio/packages pio run` compiled all seven environments successfully.

Append entries in date order. Use the actual task date; write `Date unknown` when the historical date is not recorded. Keep build, automated test and physical hardware results distinct.

### Date unknown - M01 - LCD foundation

- **Objective:** Establish an ILI9341 display foundation on the Arduino Nano ESP32.
- **Implementation:** Added LovyanGFX display ownership, the owner-verified board setup, landscape geometry and diagnostic rendering.
- **Files created:** `include/BoardDisplayConfig.h`, `include/DisplayDriver.h`, `src/DisplayDriver.cpp` (reported as created during the milestone; exact historical file list is not preserved in Git here).
- **Files modified:** `platformio.ini`, `src/main.cpp` (reported; exact historical diff unavailable).
- **Technical decisions:** Keep LCD setup in one driver and preserve the verified pins and bus configuration.
- **Build results:** Successful PlatformIO compilation was reported; exact historical sizes are not recorded in the handoff.
- **Test results:** No automated test result is recorded.
- **Hardware validation:** The centered Neural Constellation title was reported running on the Nano ESP32. LCD configuration was physically verified by the project owner.
- **Known limitations:** Exact date and Git history are unavailable in this workspace.
- **Next action:** Build the standalone visual engine (M02).

### 2026-12-22 - M01 - PlatformIO permission issue and workspace-local build setup

- **Objective:** Resolve the PlatformIO permission issue encountered when its default state directory attempted to write outside the permitted workspace.
- **Implementation:** Set `PLATFORMIO_CORE_DIR` to `.pio/platformio-core`; pointed PlatformIO's platform/package directories at workspace-local paths populated with symlinks to already installed packages. `.pio` is Git-ignored.
- **Files created:** Workspace-local `.pio` state, generated build data and symlinks (not tracked).
- **Files modified:** No firmware source or hardware configuration was changed for this setup.
- **Technical decisions:** Reuse installed packages read-only and keep writable PlatformIO state under `.pio`.
- **Build results:** Workspace-local setup supported successful normal and diagnostic builds.
- **Test results:** Not applicable; this was build environment setup.
- **Hardware validation:** None performed as part of this setup.
- **Known limitations:** The exact original permission error text is not preserved. Workspace symlinks depend on the existing user PlatformIO package installation.
- **Next action:** Use the documented workspace-local environment for future builds.

### 2026-12-22 - M02 - Standalone constellation visual engine

- **Objective:** Replace normal-mode title rendering with a bounded standalone generative scene while retaining display diagnostics.
- **Implementation:** Added seeded node/connection/particle state; slow movement, energy modulation and particles; RGB565 rendering; conditional internal-RAM sprite allocation with direct-render fallback; render statistics.
- **Files created:** `include/ConstellationEngine.h`, `include/VisualConfig.h`, `src/ConstellationEngine.cpp`.
- **Files modified:** `include/RenderEngine.h`, `src/RenderEngine.cpp`, `src/main.cpp`, `platformio.ini`, `docs/VISUAL_ENGINE.md`.
- **Technical decisions:** Fixed-capacity state; 40 ms frame target; delta-time clamp; no PSRAM assumption; one-time checked sprite allocation with fallback.
- **Build results:** Normal mode: 62,556 bytes static RAM and 521,487 bytes flash. Diagnostics mode: 62,556 bytes static RAM and 519,695 bytes flash. LovyanGFX 1.3.1; Nano ESP32 board.
- **Test results:** Both PlatformIO configurations compiled. No automated test sources were present or run.
- **Hardware validation:** M02 visual output, sprite allocation and flicker are pending physical validation. Do not treat compilation as hardware validation.
- **Known limitations:** Static graph; no force-directed physics, event protocol, integrations or LED ring.
- **Next action:** Physically validate M02, then seek authorization before M03.

### 2026-12-23 - Documentation - Persistent project memory and workflow

- **Objective:** Establish repository-local project memory and agent workflow instructions.
- **Implementation:** Added milestone roadmap, state handoff, current/planned architecture, decision records and append-oriented log; reconciled hardware and visual docs.
- **Files created:** `AGENTS.md`, `docs/PROJECT_STATE.md`, `docs/ROADMAP.md`, `docs/ARCHITECTURE.md`, `docs/DECISIONS.md`, `docs/DEVELOPMENT_LOG.md`.
- **Files modified:** `docs/HARDWARE.md`, `docs/VISUAL_ENGINE.md`.
- **Technical decisions:** Documented M01 complete, M02 implemented/compiled but awaiting physical visual validation, and M03 as the next planned implementation milestone gated on M02 validation or explicit acknowledgement.
- **Build results:** No build run; this task changed documentation only. Existing reported M02 build results were recorded in project state.
- **Test results:** No tests run; no automated test sources exist in the inspected repository.
- **Hardware validation:** None performed during documentation work. M01 title validation remains owner-reported; M02 is pending.
- **Known limitations:** The workspace has a `.git` directory but no commits on `main`; its `origin/main` reference is gone. No historical commit data is available, and current project files are uncommitted/untracked.
- **Next action:** Complete or explicitly acknowledge pending M02 physical validation. Stop before M03 pending user authorization.

### 2026-12-23 - Repository - Establish initial Git baseline

- **Objective:** Prepare the current project for incremental, version-controlled development.
- **Implementation:** Reviewed repository status/configuration and project files; added ignore rules for PlatformIO outputs, local editor state, Python environments/caches, temporary files, credentials and key material; retained only the shared VS Code extension recommendation from `.vscode`.
- **Files created:** None.
- **Files modified:** `.gitignore`, `docs/DEVELOPMENT_LOG.md`, `docs/PROJECT_STATE.md`, `docs/ROADMAP.md`.
- **Technical decisions:** Keep generated and machine-specific files out of the initial baseline; preserve existing `origin` configuration without adding a remote or pushing.
- **Build results:** Not run; no firmware changes were made.
- **Test results:** Ignore-rule and staged-file review performed; no automated tests run.
- **Hardware validation:** None. M02 constellation firmware remains physically unvalidated.
- **Known limitations:** No prior commit history was available in this repository snapshot; the initial baseline is the first local commit.
- **Next action:** Continue only after explicit task authorization; M02 physical validation remains pending before M03.

### 2026-12-23 - M02 - Luminous constellation rendering refinement

- **Objective:** Address physical feedback that the prior visible stars looked too small and point-like, glow was imperceptible, and the composition looked like connected dots.
- **Implementation:** Added hierarchical primary, secondary and background star rendering; larger cores and halos; an exponential radial lookup; RGB565 radial bands; energy-reactive, unsynchronized breathing; luminous particle packets; dimmer connections; optional restrained primary diffraction; explicit canvas-edge clipping.
- **Files created:** None.
- **Files modified:** `include/VisualConfig.h`, `include/RenderEngine.h`, `src/RenderEngine.cpp`, `docs/PROJECT_STATE.md`, `docs/ROADMAP.md`, `docs/VISUAL_ENGINE.md`, `docs/DEVELOPMENT_LOG.md`.
- **Technical decisions:** Build a 17-entry exponential lookup once at startup and draw bounded nested circles; use existing contiguous five-node groups for one primary star each; keep diffraction disabled by default; preserve the sprite reserve/allocation/fallback logic and diagnostic rendering.
- **Build results:** Final normal mode compiled successfully: 62,572 bytes static RAM and 522,031 bytes flash. Final diagnostic mode compiled successfully: 62,572 bytes static RAM and 520,543 bytes flash. `platformio.ini` was restored to `NC_DISPLAY_TEST_MODE=0` after the diagnostic build.
- **Test results:** No automated tests are present or run. `git diff --check` passed. No firmware upload was performed.
- **Hardware validation:** Prior rendering was physically displayed and produced the feedback recorded above. At that time, refined appearance validation was pending; it was subsequently confirmed by the owner in the M02 completion entry below.
- **Known limitations:** RGB565 radial bands may still show quantization; the direct-draw fallback performs many small circle draws and its cadence/flicker has not been measured on the board. The optional sprite remains a conditional 153,600-byte runtime allocation.
- **Next action:** Record owner physical visual validation and close M02; runtime sprite status, cadence and flicker remain unverified.

### 2026-12-23 - M02 - Visual engine completion

- **Objective:** Complete M02 after owner validation of the refined constellation appearance.
- **Implementation:** Preserved the existing luminous star renderer, glow profile and firmware behavior. Documented the nested RGB565 circle glow, startup exponential lookup, tiered star sizes/brightness, breathing parameters and runtime performance limits.
- **Files modified:** `docs/PROJECT_STATE.md`, `docs/ROADMAP.md`, `docs/VISUAL_ENGINE.md`, `docs/DEVELOPMENT_LOG.md`; the already present M02 implementation changes in `include/RenderEngine.h`, `include/VisualConfig.h`, and `src/RenderEngine.cpp` were retained unchanged.
- **Technical decisions:** Marked visual appearance as owner-confirmed and M02 complete. Runtime allocation and timing measurements remain open hardware metrics, not claimed as measured results.
- **Build results:** Rebuilt normal mode successfully: 62,572 bytes static RAM and 522,031 bytes flash. Rebuilt diagnostic mode successfully: 62,572 bytes static RAM and 520,543 bytes flash. Restored `NC_DISPLAY_TEST_MODE=0` in `platformio.ini`.
- **Test results:** No automated tests are present or run. `git diff --check` was run as a whitespace validation.
- **Hardware validation:** Project owner reports physically testing the refined constellation and confirms its visual appearance is significantly improved. No firmware upload was performed during this task.
- **Known limitations:** Runtime sprite allocation success, measured render duration/frame cadence, and flicker remain unverified. No new hardware performance claims are made.
- **Next action:** M03 Graph Engine and Physics is recommended, but requires explicit owner authorization. No M03 work was started.

### 2026-12-23 - M02 - Chromatic intensity and palette presets

- **Objective:** Address owner feedback that the physically improved constellation still looked muted and its blue, cyan and violet hues were hard to distinguish.
- **Implementation:** Added configurable `COSMIC`, `NEURAL_ENERGY` (default), and `DEEP_SPACE` palettes; saturation and global brightness controls; a limited core white tint; stronger inner halo and dimmer outer halo floor; and sparse warm accents. Particles inherit source-star color. Existing star dimensions, glow radii, animation, background, buffer path and frame pacing are preserved.
- **Files modified:** `include/VisualConfig.h`, `src/ConstellationEngine.cpp`, `src/RenderEngine.cpp`, `docs/PROJECT_STATE.md`, `docs/ROADMAP.md`, `docs/DECISIONS.md`, `docs/HARDWARE.md`, `docs/VISUAL_ENGINE.md`, `docs/DEVELOPMENT_LOG.md`.
- **Technical decisions:** Saturate palette RGB channels before brightness scaling and RGB565 conversion; mix only the small core toward white. Apply an outer halo intensity floor to retain chromatic presence after RGB565 quantization. Warm accents default to one per nine scene nodes.
- **Build results:** Normal mode compiled successfully: 62,572 bytes static RAM and 522,523 bytes flash. Diagnostic mode compiled successfully: 62,572 bytes static RAM and 520,639 bytes flash. `platformio.ini` restored to `NC_DISPLAY_TEST_MODE=0`.
- **Test results:** No automated tests are present or run. `git diff --check` passed.
- **Hardware validation:** The previous refined rendering was owner-confirmed as significantly improved. The new chromatic balance has not yet been physically validated. No upload was performed.
- **Known limitations:** RGB565 channel quantization and runtime display performance should be reviewed on the panel; sprite allocation, frame cadence, render duration and flicker remain unverified.
- **Next action:** Physically review palette separation, saturated inner glow, dim colored outer glow, and sparse warm accents using `docs/VISUAL_ENGINE.md`. Do not start M03 without explicit authorization.

### 2026-12-23 - M02 - Owner approval and baseline finalization

- **Objective:** Record owner physical approval of the completed M02 appearance and establish a committed visual baseline before M03.
- **Implementation:** Recorded the owner's approval of star size, glow, and the `NEURAL_ENERGY` palette. Preserved the current visual configuration and recorded the latest successful normal and diagnostic build sizes.
- **Files modified:** `docs/PROJECT_STATE.md`, `docs/ROADMAP.md`, `docs/HARDWARE.md`, `docs/VISUAL_ENGINE.md`, `docs/DECISIONS.md`, `docs/DEVELOPMENT_LOG.md`.
- **Build results:** Latest M02 baseline results: normal 62,572 bytes static RAM / 522,523 bytes flash; diagnostic 62,572 bytes / 520,639 bytes.
- **Test results:** No tests run; no source behavior changed during this documentation finalization.
- **Hardware validation:** Owner confirms physical validation and approval of star size, glow and `NEURAL_ENERGY` color palette.
- **Known limitations:** Runtime sprite allocation, frame cadence, render duration and flicker are still unmeasured.
- **Next action:** Begin the explicitly authorized M03 graph and physics implementation. Keep its physical validation pending.

### 2026-12-23 - M03 - Graph engine and fixed-step physics

- **Objective:** Add bounded dynamic topology and stable physics while preserving the owner-approved M02 star rendering and `NEURAL_ENERGY` palette.
- **Implementation:** Added independent `GraphEngine` and `PhysicsEngine`; integrated both through `ConstellationEngine`; added stable node/connection IDs, cluster and parent links, dynamic create/removal, incident-edge cleanup, fading temporary connection expiry, node fades, spring attraction, short-range repulsion, cluster cohesion, damping, soft boundaries, energy recovery, and a 30 Hz fixed timestep capped at four catch-up steps. Particles resolve stable connection IDs. Normal mode includes sparse dynamic demo operations; diagnostic mode remains independent.
- **Files created:** `include/GraphEngine.h`, `src/GraphEngine.cpp`, `include/PhysicsEngine.h`, `src/PhysicsEngine.cpp`, `include/PhysicsConfig.h`, `test/native/test_graph_physics.cpp`, `docs/GRAPH_ENGINE.md`.
- **Files modified:** `include/ConstellationEngine.h`, `src/ConstellationEngine.cpp`, `src/RenderEngine.cpp`, `test/README`, `docs/PROJECT_STATE.md`, `docs/ROADMAP.md`, `docs/ARCHITECTURE.md`, `docs/DECISIONS.md`, `docs/HARDWARE.md`, `docs/VISUAL_ENGINE.md`, `docs/DEVELOPMENT_LOG.md`.
- **Technical decisions:** Keep 35 node, 70 connection and 20 particle slots; use monotonic 32-bit IDs independent of slots; cap demonstration population at 29; perform fixed work without recurring heap allocation; drop excess whole physics steps after four catch-up iterations.
- **Build results:** Normal mode compiled successfully: 64,988 bytes static RAM and 526,603 bytes flash. Diagnostic mode compiled successfully: 64,988 bytes static RAM and 522,331 bytes flash. Normal mode is restored in `platformio.ini`.
- **Test results:** Native C++ harness passed capacity, slot reuse/stable ID, invalid references, parent cycle/reparenting, incident connection cleanup, fading, temporary expiry, particle invalidation, bounded catch-up, deterministic replay and ten simulated minutes of finite/bounded movement. Built with `-Wall -Wextra -Werror -pedantic`.
- **Hardware validation:** M02 appearance is owner-approved. M03 firmware was not uploaded; its motion, visual density, fade, sprite performance and frame cadence remain physically unvalidated.
- **Known limitations:** Host stability is not board performance. Physics CPU time, actual render cadence, sprite allocation, flicker, and appearance under dynamic motion require on-device owner review.
- **Next action:** Owner-authorized manual upload and review using `docs/HARDWARE.md`. Keep M04 unstarted.

### 2026-12-23 - M03 - Owner physical validation

- **Objective:** Record the project owner's physical validation of the M03 graph and physics firmware.
- **Implementation:** Documentation-only update. Marked M03 hardware validation owner-confirmed and M03 completed; preserved implementation baseline commit `24134d2`.
- **Files modified:** `docs/PROJECT_STATE.md`, `docs/ROADMAP.md`, `docs/DECISIONS.md`, `docs/HARDWARE.md`, `docs/VISUAL_ENGINE.md`, `docs/DEVELOPMENT_LOG.md`.
- **Build results:** No build run; firmware source and build configuration were unchanged. Latest M03 results remain 64,988 bytes static RAM / 526,603 bytes flash normal and 64,988 / 522,331 diagnostic.
- **Test results:** No tests run; this entry records hardware feedback only.
- **Hardware validation:** Project owner reports physically testing M03 and confirms it works correctly.
- **Known limitations:** The owner did not report quantitative MCU physics time, render cadence, sprite allocation or flicker measurements; these remain unverified.
- **Next action:** M04 scope is based on the roadmap unless additional requirements are supplied. Do not start M05.

### 2026-12-23 - M04 - Bounded event engine

- **Objective:** Implement the explicitly approved normalized event vocabulary, entity correlation, deterministic graph/visual effects, native coverage, firmware builds and manual review instructions.
- **Implementation:** Added typed session/agent/tool lifecycle events and fixed entity tables (4/12/16) with a 32-event duplicate window. Added safe missing/invalid/capacity handling, session-agent-tool correlation, deterministic secondary nodes and temporary links, semantic color/energy effects and cascading completion cleanup. The normal standalone scene periodically sends a synthetic lifecycle sequence. No M05 transport or later integration was added; LCD and backlight configuration were untouched.
- **Documentation:** Added `docs/EVENT_ENGINE.md`; updated roadmap acceptance criteria, project state, architecture, decisions, hardware review steps and visual-engine notes.
- **Automated validation:** Event tests passed duplicate suppression, invalid and missing references, entity capacity/no-leak rejection, deterministic lifecycle mapping and bounded graph state. Existing graph/physics tests passed again, including ten simulated minutes.
- **Build results:** Normal firmware compiled at 65,660 bytes static RAM / 528,667 bytes flash. Diagnostic firmware compiled at 65,660 / 522,551. `platformio.ini` was restored to `NC_DISPLAY_TEST_MODE=0` after both builds.
- **Hardware validation:** Not performed in this task. M04 remains pending owner review. Existing M02 and M03 owner validations remain recorded. Runtime event cost, sprite allocation, frame cadence, flicker and physical semantic color quality are unverified.
- **Next action:** Owner can manually review M04 using `docs/EVENT_ENGINE.md`. Do not start M05.

### 2026-12-23 - M05 - USB CDC JSON Lines protocol

- **Objective:** Receive normalized v1 events through the Nano ESP32 USB CDC port using bounded incremental parsing and deliver them through the existing EventEngine.
- **Implementation:** Added ArduinoJson 6.21.5 with a fixed document, 384-byte line limit, LF/CRLF framing, discard-to-newline recovery, strict schema/type/identifier validation, exact provider-scoped string-to-internal-ID maps, counters, 64-byte loop budget and separate DEMO/SERIAL builds. SERIAL mode starts CDC at 115200 without waiting and disables debug text on the data stream. Added prompt-received and parent-agent metadata to the M04 typed path. Added JSONL fixtures and one-shot serial sender only; no collector was implemented.
- **Hardware inspection:** The installed `arduino_nano_esp32` board definition enables `ARDUINO_USB_CDC_ON_BOOT=1`; installed Arduino-ESP32 `HardwareSerial.h` maps `Serial` to CDC when enabled. The board definition also has DFU on boot. No USB mode flags, LCD pins or unrelated board flags were changed. Official Arduino Nano ESP32 and Espressif CDC documentation is linked from `docs/EVENT_PROTOCOL.md`.
- **Automated validation:** Native tests passed fragmented input, multiple lines, LF/CRLF, maximum line, oversized recovery, malformed recovery, unsupported version, missing/wrong fields, identifier limits, unknown event, provider/session separation, nested agents, parallel tools, EventEngine delivery and sequence reset behavior. Existing M04 and graph/physics suites passed.
- **Build results:** DEMO and SERIAL normal firmware and display diagnostics compiled successfully; exact static RAM/flash figures are in `docs/PROJECT_STATE.md`.
- **Hardware validation:** Not performed. No serial firmware upload or physical host-to-board test occurred. CDC runtime behavior, throughput under burst load and visual response remain pending owner review.
- **Next action:** Owner may manually test a SERIAL build with `test/fixtures/m05_events.jsonl` and `tools/send_fixture.py`. Do not start M06.

### 2026-12-23 - M05 - Serial visibility investigation and diagnostics

- **Objective:** Investigate the owner's report that sending the M05 fixture did not visibly create LCD events, preserve M02/M03 behavior, and provide bounded evidence for a physical retest.
- **Findings:** Traced USB CDC setup and polling through JSON validation, EventEngine, GraphEngine and rendering. `NC_EVENT_SOURCE_MODE=1` calls `Serial.begin(115200)` without waiting, disables CDC debug output, excludes synthetic scenario injection, and polls up to 64 available bytes on each loop before rendering. The complete fixture uses v1 names, fields and allowed ID characters. Native pipeline review found that session start creates a node, agent start creates its child, and tool start creates its child; completion begins fade-out. The prior sender sent the full fixture as one burst, so several lifecycle transitions and completion fades could occur without a useful observation interval. Physical root cause remains unconfirmed until retested on the board.
- **Implementation:** Added `m05_minimal_events.jsonl` with session start, required agent start, prompt, tool start, tool completion and session completion. Updated `send_fixture.py` to handle lines individually, enforce newline termination, check partial write completion, flush each event, allow startup settling, and support `--interval` and `--fresh-session`. Added `NC_SERIAL_DEBUG`-gated LCD counters, last event/rejection reason and separate SERIAL debug build; no serial protocol output was added. LCD hardware and default art path are unchanged.
- **Automated validation:** Native serial, EventEngine, and graph/physics suites passed. A regression test asserts session, agent and tool starts each add a visible graph node and that completed entities remain in the graph for their configured fades. Python sender syntax/help checks passed.
- **Build results:** DEMO 70,012 bytes static RAM / 529,331 bytes flash; SERIAL 70,012 / 535,879; temporary SERIAL debug 70,012 / 536,359; display diagnostic 70,012 / 523,043. No upload was run.
- **Hardware validation:** Still pending. No post-fix firmware upload or physical serial test was performed, and the owner has not confirmed that events now appear.
- **Known limitations:** CDC behavior under board reset/reconnect and sustained bursts, actual rendered visibility on the LCD, runtime frame cost of the temporary overlay and sprite allocation remain unmeasured.
- **Next action:** Owner can manually test using the paced command and optional debug environment in `docs/EVENT_PROTOCOL.md`. Do not start M06.

### 2026-12-24 - M05 - Interactive event simulator and duplicate investigation

- **Objective:** Provide realistic, paced manual/random/scenario activity for physical review of M05 transport and M04 visual semantics, and explain duplicate debug counts without weakening firmware deduplication.
- **Duplicate finding:** `seq` is advisory; the protocol maps repeated `(provider, event_id)` pairs to the same internal event ID. The fixture sender's default static event IDs can therefore trigger duplicate suppression on repeated sends unless `--fresh-session` is enabled. Firmware's 32-event duplicate window is preserved and the native serial test now asserts a repeated session event is rejected without adding another graph node.
- **Implementation:** Added `tools/event_simulator.py` with one open serial connection, manual lifecycle menu, configurable seeded randomized activity, six paced scenarios, fresh invocation IDs, bounded 4/12/16 entity tracking, and an exact previous-event resend. Outgoing summaries explicitly distinguish USB writes from firmware acceptance. Protocol v1 has no model-start/model-end or idle event, so the simulator does not invent these event types. Added mocked-serial Python tests and documented installation, CLI modes, tests and owner physical review procedure.
- **Validation:** Python simulator tests pass for fresh IDs/sequence restart, valid parallel tool lifecycles, agent hierarchy, scenario generation, seeded randomized output, duplicate resend and 384-byte JSONL size. Native serial protocol, EventEngine, and graph/physics tests pass. PlatformIO DEMO, SERIAL, SERIAL-debug and display-diagnostic builds all succeeded: 70,012 / 529,331; 70,012 / 535,879; 70,012 / 536,359; and 70,012 / 523,043 bytes of static RAM / flash, respectively.
- **Hardware:** No firmware upload or simulator-to-board run was performed. M05 physical validation remains pending owner confirmation of visible behavior and debug counters.
- **Next action:** Owner should build and manually upload `arduino_nano_esp32_serial`, run simulator scenarios per `docs/EVENT_PROTOCOL.md`, and confirm expected visual activity. Do not start M06.

### 2026-12-24 - M05 - Ambient and operational visual layers

- **Objective:** Keep the ambient constellation visible while rendering incoming operational events as a distinct, brighter layer, and provide a paced physical review scenario.
- **Implementation:** Split bounded graph capacity into 32 ambient nodes / 24 ambient links and 40 operational nodes / 46 operational links, with globally unique IDs and same-layer relationship checks. Ambient and operational motion does not exert cross-layer forces. Added a 15-node connected ambient constellation, 12 ambient field nodes, restrained ambient styling, vivid role and tool-category styling, semantic prompt/completion/error effects, traveling operational energy, and a fixed fade reserve. SERIAL mode starts ambient-only. Added simulator `visual-validation` scenario for idle, lifecycle activity, error and return to ambient.
- **Documentation:** Updated project state, roadmap, architecture, decisions, event engine and visual engine notes. LCD configuration remains unchanged.
- **Automated validation:** Python simulator suite passed (7 tests). Native EventEngine, graph/physics and serial protocol suites passed, including layer isolation and fade checks. PlatformIO DEMO, SERIAL, SERIAL-debug and display-diagnostic builds all succeeded: 72,508 / 531,675; 72,508 / 538,223; 72,508 / 538,799; and 72,508 / 523,039 bytes of static RAM / flash, respectively.
- **Hardware validation:** No firmware upload or physical review was performed. Ambient/foreground contrast, effect legibility, frame cadence and physical fade quality remain pending owner review.
- **Next action:** Owner should review the SERIAL-debug firmware with the `visual-validation` scenario documented in `docs/VISUAL_ENGINE.md`. Do not start M06.

### 2026-12-24 - M05 - Failed physical review and regression recovery

- Owner reports `23366d7` failed physical visual validation: ambient, links, packets and semantic effects were not recognizable. M05 remains open.
- Compared approved M02 `2f7f4ed`, pre-layer `8f1211d` and dual-layer implementation. Restored ambient packets, RGB565-visible ambient tuning, event-lifetime edges with wider placement and visible render ordering, expected category colors and independent transient effects. Kept bounded graph/layer separation, LCD settings, glow algorithm and sprite checks.
- Expanded native coverage of real graph endpoints, shared render brightness/RGB565 helpers, category hues, subagent and lifecycle effects; expanded four-second simulator sequence and temporary diagnostics. See VISUAL_REGRESSION_RECOVERY.md for per-problem causes, event matrix and retest.
- No firmware upload. No corrected appearance is claimed physically validated. Next task: owner manual SERIAL-debug transport/effect review, then SERIAL artwork review. Do not start M06.
- Final validation: all three native suites and seven Python tests PASS. All four PlatformIO builds PASS: DEMO 72,556 / 532,099; SERIAL 72,556 / 538,635; SERIAL-debug 72,556 / 539,671; display diagnostic 72,556 / 523,243 bytes static RAM / flash. `git diff --check` passed. Tests cover shared graph-to-render data helpers, not full raster output or physical perception.

### 2026-12-24 - M05 - Longer operational visual memory

- Added separate graph lifecycle clocks, configured birth/minimum activity/completion/memory/fade defaults, retained semantic hue and parent connections, synchronized nonlinear opacity, safe one-shot particle completion and oldest-completed reclamation. Active EventEngine slots release immediately.
- Retained fixed capacities after evaluating the eight-history-slot reserve at peak activity, 46-second ordinary tool retention and increased average density. Documented pressure truncation and parent dependencies in VISUAL_LIFECYCLE.md; no MCU performance claims.
- Hardware: no upload or physical validation. Next task is owner review of persistence/fade and measured density/cadence on SERIAL, optionally using SERIAL-debug for acceptance evidence. M05 remains open; do not start M06.
- Validation: all three native suites and seven Python tests PASS; all four final PlatformIO builds PASS. Static RAM 73,132 bytes for all environments (+576); flash DEMO 533,087, SERIAL 539,611, SERIAL-debug 540,695, diagnostic 523,503 bytes. `git diff --check` passes. Physical timing/appearance remains pending.

### 2026-12-24 - M05 - Spatial hierarchy and semantic galaxy recovery

- Owner reports overlapping blue-white spheres and unrecognizable clusters after `195759e`; SVG supplied as visual reference. Found count-based anchor reuse, unchecked hash placement, weak 16px repulsion and centroid collapse. No persistent semantic color overwrite was found; completion's white halo could temporarily obscure hues.
- Added unique live session anchor slots, bounded collision-aware placement, stored spawn homes, separate operational forces, proper session/main/subagent/tool hierarchy, color-preserving white completion ring and diagnostics. Added concurrent galaxy-validation scenario and regression coverage.
- Native comparison: two sessions / twelve accepted nodes / zero capacity drops on both versions. Minimum distance previously 12.22→10.08px over60s; corrected 24.75→24.15px. This is host geometry evidence only. Graph capacities and hardware configuration preserved; bounded home state adds576 bytes.
- No upload or physical success claimed. Next action: owner galaxy-validation review on SERIAL, optional debug evidence, and measured high-density cadence. M05 stays open; M06 not started.
- Final validation: three native suites and seven Python tests PASS; all four firmware builds PASS. Static RAM73,708 bytes (+576), flash DEMO534,227 / SERIAL540,811 / SERIAL-debug542,059 / diagnostic523,515. `git diff --check` passes. No hardware upload.

### 2026-12-24 - M04/M05 - Owner approval of abda943

- Owner physically tested and approved USB serial events, dual layers, semantic colors, growing dynamic clusters, placement/separation, links/particles, persistence and slow fading. M04 and M05 acceptance criteria are satisfied using existing automated/build evidence plus this owner physical approval. Both milestones are completed.
- Preserve `abda943` as approved firmware/visual baseline; this separate commit changes documentation only. No tests or builds rerun for this record. Runtime cadence, render/physics costs, sprite allocation, quantitative flicker and burst/reconnect throughput remain unmeasured.
- Next: explicitly authorized M06 collector; no M07 or real provider hooks.

### 2026-12-24 - M06 - Local Python event collector

- Explicitly authorized after owner M04/M05 approval, recorded separately in `549d6d5`; approved firmware/visual baseline `abda943` is unchanged.
- Implemented loopback concurrent JSONL input, strict privacy allowlist and v1 normalization/serialization, bounded age-limited queue with session-suffix invalidation, exclusive POSIX pyserial owner, partial-write deadlines/reconnect/framing recovery, graceful shutdown, CLI/port listing/dry run and single-event generic forwarder. Added simulator TCP without touching its direct serial mode or configuring real provider hooks.
- Tests use real ephemeral localhost sockets plus mocked serial; native compatibility sends collector-normalized visual/galaxy scenarios to actual SerialProtocol.cpp.45/45 lines accepted with zero invalid/EventEngine rejections. Existing three native suites also PASS. Complete Python results recorded below.
- Documentation: COLLECTOR.md covers installation, commands, module architecture, metadata, queue policies, ambiguous delivery, reset/reconnect and physical review. All required project memory updated.
- Physical collector→USB→LCD and reset/reconnect review remain pending. No firmware upload, no M07. Next task: owner end-to-end collector scenario using approved SERIAL firmware and fresh session lifecycles after reset.
- Final automated results:25 Python tests PASS, no skips; three existing native suites PASS; actual firmware parser45/45 accepted collector scenario lines, zero invalid/rejected. CLI help/dry-run and whitespace checks PASS. Approved src/include/platformio.ini diff from abda943 is empty. Socket tests required sandbox permission for localhost binding; serial remained mocked.

### 2026-12-24 - M06 owner end-to-end approval

- Owner physically confirmed collector→USB→LCD. M06 completed; preserve implementation `01a4735` and visual baseline `abda943`. Documentation-only approval commit; no new tests/upload. Throughput, reconnect stress, quantitative runtime performance and sprite metrics remain unverified. M07 expressly authorized; no M08.

### 2026-12-24 - M07 - Claude Code observational integration

- After separate M06 approval commit483ecff, inspected installed Claude Code2.1.353 and current official hooks/settings/tools documentation. Implemented dedicated metadata-only adapter with deterministic opaque identities, bounded private state, structural lifecycle initialization, conservative unexpected-event handling and fail-open async execution. No access to hidden reasoning, transcripts, tool content or serial.
- Added bounded forward_batch on the existing forwarder to preserve dependent initialization order in one TCP connection; existing API/service/firmware preserved. Added preview/idempotent install/removal utility, but used --apply only on temporary test settings. Owner active Claude settings remain untouched.
- Added sanitized fixtures, correlation/privacy/duplicate/resume/capacity/lock/configuration tests, ordered batch integration and actual C++ parser fixture compatibility. Existing native suites passed; complete Python results below.
- No real Claude task or physical M07 validation occurred. No firmware upload. Next action: owner review/explicit project-local installation and manual disposable task per CLAUDE_CODE_INTEGRATION.md. Keep M07 physical pending; do not start M08.
- Final results:35 Python tests PASS/no skips; existing three native suites PASS. Actual M05 parser accepts58/58 lines (45 collector scenarios +13 adapter fixture events), zero invalid/rejected. No active settings edits, real Claude task, physical M07 claim or firmware/configuration changes. M07 owner review remains pending.

### 2026-12-24 - M07 - Thin hook installation utility

- Added executable root menu/noninteractive wrapper, reliable invocation/repository/interpreter resolution, status and explicit confirmation. Reused the existing M07 configuration editor for all merges/removals; added private exact-byte backups there.
- Added configuration-only scope guard to prevent duplicate forwarding in supported project/global combinations. Project precedence for updated hooks; legacy global safety precedence until upgrade. Shared/local migration requires explicit cleanup. State remains private and bounded; no raw provider data transmitted.
- Added temporary-directory tests for backup/idempotence/confirmation, project/global precedence/removal, legacy hooks, custom config directories, paths with spaces, script symlinks and cwd-independent hook execution. Full validation results below.
- No active owner settings edited, no firmware changes/upload, no M08. Next: owner preview/confirmed installation and actual M07 LCD review.
- Final validation:45 Python tests PASS/no skips (including existing58-event actual M05 parser compatibility). Bash syntax/whitespace checks PASS. Backup failure leaves original configuration intact and removes temporary files. No active settings or firmware/configuration changes, no upload. M07 physical approval still pending.

### 2026-12-24 - M08 - Native Codex observation

- Owner explicitly authorized proceeding while M07 real Claude validation is unavailable; M07 remains pending. Inspected CLI0.180.0, installed IDE extension26.1117.31558/harness0.171.0-alpha.13, official docs and pinned release hook source; generated installed app-server schemas without starting a conversation.
- Selected native hooks for the normal local workflow. Added Codex sanitizer/processor over shared bounded lifecycle/state, domain-separated provider identities, canonical name-only classification, conservative unsupported-error policy, detached sanitized SessionEnd cleanup, and provider-aware hook installer over the existing merge/backup/confirmation path. Claude defaults and collector/firmware remain preserved.
- Added sanitized Codex fixture, privacy/correlation/subagent/ID/unavailability/installation/removal tests, concurrent provider TCP test, and interleaved provider native-parser validation. Final results below.
- No active owner settings changed, no real model task or physical Codex validation, no firmware/upload, no M09. Next: owner preview/trust/install and real Codex LCD test; older IDE/desktop compatibility tested separately.

Final M08 validation (2026-12-24): 54 Python tests PASS/no skips; all three existing native suites PASS (graph/physics, EventEngine, SerialProtocol). Actual firmware-parser compatibility accepts 71/71 interleaved scenario/provider events, zero invalid/rejected. Bash syntax and whitespace checks PASS. Approved firmware/hardware sources are unchanged. No active provider settings, real model task, USB access or firmware upload; M07 and M08 physical validation remain pending. Next: owner configuration preview and real Codex→LCD validation; no M09.

### 2026-12-24 - M07 rapid-event visual coverage investigation

- Owner confirms real Claude events reach the collector and LCD stars/effects appear, with incomplete coverage. This is partial functional evidence, not final M07 acceptance. M08 development remains separate. No original event sequence/counters were supplied to attribute each missed effect retrospectively.
- Reproduced/fixed M07 immediate lock-contention drops and completion-before-start suppression. Added bounded750ms async state-lock retry,32-entry/5s opaque terminal reconciliation and private numeric diagnostics. Codex retains its previous processor/nonwaiting behavior; no integration/installation configuration changed.
- Found graph history reclamation bypassed the3s minimum under pressure. Protect young completed nodes, reclaim eligible oldest history, explicitly reject/count when all40 slots are active/protected. Preserve active entities, palette, timing defaults, dual layers, hardware and capacities. Added stage/reason/graph/effect counters and debug-only draw submissions; normal artwork remains free of diagnostics.
- Added fixed-timing burst-validation scenario and timed actual-firmware harness:349/349 accepted,168 nodes created,128 old traces reclaimed, zero capacity rejection. Sustained20ms start/completion intervals over100 attempts accept62/reject38 (bounded protected storage);100/250/500/1000ms each accept100/100.1000 rapid turns and twelve concurrent hooks pass correlation/privacy/bounds checks.
- Final checks:60 Python tests PASS/no skips, three existing native suites PASS, existing interleaved parser71/71. All four firmware builds PASS: DEMO73,836 RAM/534,467 flash; SERIAL73,836/541,167; SERIAL-debug73,852/543,475; diagnostic73,836/523,683. Static increase128 bytes normal or144 debug; optional153,600-byte runtime sprite and all capacities unchanged. No target cadence/heap/perception measurement.
- Documented every normalized visual effect and independent accounting boundary in EVENT_VISUAL_COVERAGE.md. No active settings edits, real provider task, USB access or firmware upload. Corrective candidate awaits owner-authorized physical retest; M07 remains partially validated, M08 pending/separate, no later milestone.


### 2026-12-24 - M07 completion; M08 resumed

- Owner reports physically testing the corrected Claude Code integration at `5619be4` and that it appears to work correctly. Marked M07 COMPLETED against its documented acceptance criteria; preserved `5619be4` as the working baseline.
- Recorded the M07 corrections: bounded retry for concurrent async hook state contention; dependency-preserving event batch ordering and opaque reconciliation for terminal-before-start races; and protection of each operational node's 3-second minimum presentation lifetime during graph pressure. Bounded capacity rejection remains explicit. No firmware or visual behavior was changed in this documentation task.
- Kept subagent behavior, concurrent Claude sessions, sustained stress, event-by-event coverage, runtime cadence/heap/render performance, throughput and reconnect stress unverified. Automated test/build evidence remains distinct from owner physical validation.
- Preserved existing M08 implementation from `4d45b04` and resumed M08. Next: owner-run real Codex→collector→USB→LCD validation per CODEX_INTEGRATION.md. No M09.
- Documentation-only local commit planned; no firmware upload or provider settings change.
### 2026-12-24 - Ignore local Codex state

- Added `/.codex/` to `.gitignore` so repository-local Codex data is excluded from Git.
- Updated project state and roadmap; no firmware or milestone changed. Existing unrelated workspace changes were left untouched.
- Validation: confirmed the ignore rule matches `.codex/`; no build or tests were needed for this Git configuration change.
- Next recommended task remains the M09 integrated LCD+LED physical validation recorded in `docs/PROJECT_STATE.md`.

### 2026-12-25 - Public README and LED power documentation

- Revised README wording to remove project-owner/internal references, distinguish implemented functionality from physical validation and unverified client compatibility, and state current LED wiring.
- Updated the wiring tables with Arduino pin labels and GPIOs: LCD D13/48, D11/38, D10/21, D8/17, D9/18; LED D7/10, VUSB (OUT), common GND. LCD backlight remains unmanaged.
- Checked Arduino's Nano ESP32 datasheet and VUSB/VBUS guidance. VUSB/VBUS is powered from USB, inactive when powered via VIN, and follows a 4.4–5.5 V USB line range. No universal LED-strip current allowance is specified, so compatibility remains conditional on the strip datasheet and actual USB source/load budget. No assumed chipset, color order, installed protection part or converter was added.
- Updated `docs/HARDWARE.md`, `docs/LED_STRIP.md`, `docs/PROJECT_STATE.md` and `docs/ROADMAP.md`. Firmware, collector, GPIO assignments and brightness/current settings are unchanged. Existing validation history remains recorded internally; integrated LCD+LED validation is pending.
- Validation: README owner-reference scan, all 55 README link/anchor checks, wiring consistency review, XML validation of all 11 SVG assets and `git diff --check` PASS. No build, automated test, physical test or firmware upload was performed. Next recommended task remains integrated LCD+LED hardware validation.

### 2026-12-25 — Google Antigravity provider expansion

- Created `feature/antigravity-integration` from local `main` at `f6c5243`; no changes were made to `main`. Official Google native hook documentation was checked for event names, payload fields, configuration locations, synchronous handler behavior, no-op output and fail-open semantics. No Antigravity executable or installed client version was available.
- Added the Antigravity allowlist adapter, bounded private spool and detached forwarding worker, native workspace/global hook installer, and `both`/`all` provider selection while preserving `both` as Claude Code + Codex. Added sanitized fixtures, lifecycle/privacy/installer tests and interleaved provider validation through the M05 parser.
- Updated the public README, architecture SVG, architecture/collector/project state/roadmap/decision documentation and added the Antigravity installation and manual LCD/LED validation guide. Validation status distinguishes automated parser evidence from pending real-client and physical checks.
- Firmware sources, collector behavior, active provider settings, hardware GPIO, LED configuration and brightness/current limits were not changed. No firmware upload, push or merge occurred.
- Validation: 72 Python tests pass with loopback access; all four standalone native suites pass, the burst suite passes through Python, and the actual M05 parser accepts 63 scenario/provider lines with zero invalid or rejected events. The updated architecture SVG was rendered at 750 px and inspected. All 71 local documentation links/anchors, SVG XML, README owner-reference scan, Python syntax, installer shell syntax and `git diff --check` pass.
- Next recommended task: review this branch and run the documented manual Antigravity→collector→LCD/LED validation with a known client version. Do not mark physical Antigravity support validated from these automated results.
