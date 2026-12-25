# Project state and handoff

> Provider expansion update (2026-12-25): Google Antigravity native hooks are implemented on `feature/antigravity-integration` as a provider expansion alongside the completed milestone history. Sanitized fixture, installer, spool and firmware-parser checks are automated; no Antigravity client version was installed and physical Antigravity validation remains pending. Firmware and collector behavior are unchanged. See [ANTIGRAVITY_INTEGRATION.md](ANTIGRAVITY_INTEGRATION.md).

> Documentation update (2026-12-25): Public README tone and validation wording were revised, and the current 8-pixel strip wiring was recorded as D7/GPIO10 data, VUSB (OUT) power and common GND. Arduino documentation confirms USB-dependent 4.4–5.5 V availability and no universal strip-current allowance; strip current compatibility and integrated LCD+LED operation remain unverified. LCD pin assignments, firmware and brightness/current settings are unchanged. Link, Markdown, SVG and whitespace checks were performed; no build, automated test, hardware test or upload was performed.

> Documentation update (2026-12-24): Reworked all eleven README SVG illustrations for stronger luminous hierarchy, 4:3 layouts, corrected node-edge geometry, and clearer mobile labels. Replaced the visual-state Markdown table with standalone image sections, documented the configured lifecycle timings, and replaced the clone placeholder with the repository URL. Quick Look PNG previews were rendered at 320, 400, and 750 px and inspected. No firmware or collector behavior changed; no hardware validation was performed.

> Documentation update (2026-12-24): Added the repository-local `.codex/` directory to `.gitignore` so local Codex state is not tracked. No firmware, milestone, or hardware status changed.

> Documentation update (2026-12-24): Replaced the repository README with a public developer guide and added original conceptual SVG illustrations under `docs/assets/`. The guide reflects current provider, hardware, simulator, build and privacy boundaries. No firmware or collector behavior changed. Validation is limited to documentation/link/SVG review and `git diff --check`; no firmware build, automated test or hardware validation was needed or performed. No license file is present.

> Latest owner report (2026-12-24): M01–M07 are completed; real Codex activity has produced visible LCD states. The owner also physically tested the M09 LED diagnostic at `3a3d7a5` and confirmed it works. Integrated LCD+LED validation remains pending. The 8-LED strip uses the existing D7/GPIO10 FastLED configuration; actual chipset, supply voltage and color order are not confirmed.


> Historical status notice: this M08 gate exception predates the later owner reports that M07 was completed and real Codex activity appeared on the LCD. See current status above.


> M07 installer convenience update: executable install-hooks.sh reuses the M07 editor, previews/confirms changes, creates private backups, reports status, and guards project/global overlap. Tests use temporary configurations only; no active owner configuration or firmware changed. M07 physical validation remains pending; M08 not started. See README.md and CLAUDE_CODE_INTEGRATION.md.


> M07 Claude Code adapter IMPLEMENTED; real-session/LCD validation PENDING. Installed CLI2.1.353 and current official hook schemas researched. No active Claude settings changed. M06 remains owner-approved (`01a4735`), visuals/firmware `abda943`; M08 is not started. See [integration procedure](CLAUDE_CODE_INTEGRATION.md). Earlier authorization/pending notes below are historical.


> Owner M06 approval (2026-12-24): collector→USB→LCD physically confirmed. M06 COMPLETED, implementation baseline `01a4735`; visual baseline `abda943`. Earlier pending notes are historical. Throughput, reconnect stress, MCU/runtime performance and sprite metrics remain unmeasured. M07 explicitly authorized; M08 not authorized.


> M06 host collector IMPLEMENTED (2026-12-24); automated validation recorded below and in [COLLECTOR.md](COLLECTOR.md). M04/M05 remain owner-approved at `abda943`. Host→physical USB→LCD collector validation is pending; M07 is not authorized. Firmware/visual sources are unchanged.


> Owner approval, 2026-12-24: `abda943` is the physically approved visual and external-event baseline. M04 and M05 are COMPLETED. Approved USB serial processing, ambient/operational separation, semantic colors, dynamic composition, node placement/separation, connections/particles, extended persistence and slow fading. Earlier pending/failed review notes below are historical. Frame cadence, render/physics cost, sprite allocation, quantitative flicker and burst/reconnect throughput remain unmeasured. M06 is explicitly authorized; M07 is not.


> 2026-12-24 galaxy recovery: owner review of `195759e` found overlapping blue-white spheres and poor cluster/color distinction. Added collision-aware spatial hierarchy, unique live anchor slots, operational home forces, and `galaxy-validation`. See [findings and retest](GALAXY_VALIDATION.md). M05 remains open for physical approval; no M06 or upload.


> 2026-12-24 lifecycle update: operational entities now retain completed visual memory with configurable 1.5s birth, 3s minimum activity, 1s completion pulse, 30s memory at 60% brightness and 15s fade (sessions 20s). Historical traces are reclaimed oldest-first before rejecting active work. See [visual lifecycle](VISUAL_LIFECYCLE.md) for precise timing, capacity analysis and hardware retest. M05 remains open; M06 is not started.


> 2026-12-24: Owner physical visual review of `23366d7` FAILED. M05 remains open. Regression recovery restores ambient packets/visibility, persistent entity links, category colors and transient effects while preserving dual layers. See [recovery evidence and event matrix](VISUAL_REGRESSION_RECOVERY.md). Corrected firmware still requires owner physical validation; do not start M06.


This is the primary handoff document for future Codex sessions and coding agents. Update it after each task.

## Project objective

Build Neural Constellation: a generative-art display that visualizes AI coding activity as a living constellation. Protect privacy by using only minimal normalized metadata for any future integrations. The intended result is an artwork, not a monitoring dashboard.

## Current milestone

**M01–M07 COMPLETED; M08 physical activity observed on an unspecified client surface; M09 diagnostic path physically tested, integrated LED operation pending.**

- M01–M03 remain completed with their recorded owner validation.
- M04 and M05 are COMPLETED. The owner physically approved `abda943`: USB serial event processing, dual-layer visual separation, semantic hues, dynamic clusters, placement/separation, connections/particles, extended visual memory and slow fade.
- `abda943` remains the approved visual/firmware baseline. Approval was recorded separately in documentation commit `549d6d5`.
- M06 implements bounded loopback TCP input, allowlisted v1 normalization, a bounded age-limited queue, sole-owner pyserial transport/reconnection, a generic short-timeout forwarder and simulator TCP mode. M07 is completed at `5619be4`: corrected Claude hook concurrency and event ordering, plus the 3-second minimum visual lifetime protection, were included in the owner-reported physical test.
- M06 automated tests use real localhost sockets and mocked serial; the actual native firmware parser accepts both collector-normalized scenarios. Owner confirmed collector→USB→LCD; reconnect stress and measured throughput remain unverified.
- Quantitative MCU render/physics cost, cadence, sprite allocation and flicker are still unmeasured. Owner visual approval does not imply these measurements.
- Owner reports real Codex activity produced visible LCD states. The exact surface/version was not supplied; CLI, IDE, desktop and concurrency claims remain unverified unless separately recorded.
- M09's LED diagnostic was physically tested at `3a3d7a5`. Separate LED-enabled DEMO and SERIAL environments are implemented; existing disabled fallbacks and diagnostic mode remain distinct. All seven firmware environments compile. Current physical strip wiring is D7/GPIO10 DIN, VUSB (OUT) VCC and common GND. The USB output is USB-dependent; available current depends on the source, cable, board path and shared loads. Exact strip current requirements, chipset and color order remain unverified, and integrated LCD+LED behavior has not been validated.

## Latest implementation summary

- Normal mode renders a persistent ambient scene with 15 connected stars in three groups, 12 field nodes, 36 decorative pixel stars and 20 dim connections. Operational sessions, agents and tools are added separately by EventEngine.
- Visual state is held in fixed-capacity arrays. Positions use a reproducible seed; animation uses bounded delta time and a 40 ms frame target.
- The normal renderer tries one internal-RAM RGB565 sprite and falls back to direct drawing if the free-heap reserve check or allocation fails.
- The renderer now draws three primary focal stars, secondary cluster stars and dim background stars with an exponential radial glow, near-white cores and unsynchronized energy-driven breathing.
- The active `NEURAL_ENERGY` palette uses saturated RGB565-aware halos, a limited white tint on the small core, and one warm accent per nine scene nodes. `COSMIC` and `DEEP_SPACE` presets are also configurable.
- `GraphEngine` owns one fixed-capacity store partitioned into 32 ambient and 40 operational node slots, plus 24 ambient and 46 operational connection slots. Node/link IDs are globally unique across both layers; cross-layer links and parent relationships are rejected.
- `PhysicsEngine` applies bounded spring, repulsion, cluster, damping, energy and boundary forces at a 30 Hz fixed timestep. Cross-layer repulsion and cluster forces are skipped; ambient motion uses a lower speed scale. `ConstellationEngine` caps catch-up at four steps and schedules sparse ambient graph changes.
- Traveling particles include eight ambient loops and operational one-shot events referencing stable connection IDs. Eight bounded semantic pulse effects add violet prompt pulses, white completion highlights and saturated red error effects.
- `EventEngine` accepts typed session/prompt/agent/tool lifecycle events, including nested parent IDs and tool categories. It keeps fixed capacities (4/12/16) and a 32-event duplicate window, correlates internal IDs, and creates only operational nodes/effects. Sessions create small cyan anchor markers; main agents are violet primary focal stars, subagents magenta branches and tools semantic satellites.
- `SerialProtocol` receives JSON Lines over the board's CDC-backed `Serial`, validates v1, and maps exact provider/session/agent/tool strings into fixed internal-ID tables before calling EventEngine. It reads no more than 64 bytes per loop; DEMO and SERIAL are separate builds.
- `tools/event_simulator.py` is a development-only single-port v1 event sender with manual, randomized and predefined scenarios, including `visual-validation` for ambient idle, event activity and return to ambient. It tracks valid lifecycle references, obeys firmware capacities, uses fresh IDs per invocation and explicitly reports that USB writes are not firmware acknowledgements.
- M09 `LedEnergyEngine` observes accepted events from EventEngine (shared by Claude Code, Codex and DEMO synthetic events) through a callback, with current active agent/tool counts. `LedDriver` samples at 33 ms. The two new LED-enabled environments and the separate diagnostic link FastLED; fallback environments compile LED output off. Six 12-byte fixed effect records and 24 RGB pixel bytes bound the engine/driver data.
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
| M05 after serial visibility fix, DEMO | 70,012 bytes | 529,331 bytes |
| M05 after serial visibility fix, SERIAL | 70,012 bytes | 535,879 bytes |
| M05 temporary SERIAL LCD debug | 70,012 bytes | 536,359 bytes |
| M05 display diagnostics | 70,012 bytes | 523,043 bytes |
| Dual-layer DEMO | 72,508 bytes | 531,643 bytes |
| Dual-layer SERIAL | 72,508 bytes | 538,191 bytes |
| Dual-layer SERIAL debug | 72,508 bytes | 538,767 bytes |
| Dual-layer display diagnostics | 72,508 bytes | 523,039 bytes |

For comparison, the prior reported builds used 62,556 bytes static RAM and 521,487 bytes flash in normal mode, and 62,556 bytes static RAM and 519,695 bytes flash in diagnostic mode. The radial lookup adds 16 bytes of reported static RAM. These are build-time static figures, not runtime free-heap measurements.

The normal build may conditionally allocate a 320 × 240 RGB565 sprite: 153,600 bytes of pixel storage. It requires a 48 KiB free-heap reserve beyond the sprite size, uses internal RAM only, checks allocation, and has a direct-render fallback. PlatformIO's static RAM figure does not include that runtime allocation.

M03 normal and diagnostic configurations both compiled successfully. Static RAM increased by 2,416 bytes over the owner-approved M02 baseline. The current base PlatformIO environment has diagnostics off and builds DEMO mode.

M04 normal and diagnostic firmware configurations compile successfully. M04 adds 672 bytes of reported static RAM over M03. Builds do not upload firmware. The normal synthetic path exercises event-driven additions/fades; the diagnostic build preserves its previous display test path.

M05 and dual-layer DEMO, SERIAL, temporary SERIAL debug, and display-diagnostic configurations compile successfully. The dual-layer graph adds bounded node/effect state, and the debug overlay reports ambient and operational node counts separately. The optional sprite buffer remains a separate runtime allocation. The base PlatformIO environment defaults to DEMO; `arduino_nano_esp32_serial` selects `NC_EVENT_SOURCE_MODE=1`, and the dedicated debug environment adds `NC_SERIAL_DEBUG=1`.

## M09 build and test results

All seven fallback, diagnostic and LED-enabled firmware environments compile with PlatformIO/espressif32 9.0.0 (Arduino-ESP32 3.3.6). FastLED 3.10.8 is linked by LED-enabled builds and the separate diagnostic. Static RAM / flash results:

| Environment | Static RAM | Flash |
|---|---:|---:|
| DEMO `arduino_nano_esp32` | 73,948 bytes | 535,535 bytes |
| SERIAL `arduino_nano_esp32_serial` | 73,948 bytes | 542,247 bytes |
| SERIAL-debug `arduino_nano_esp32_serial_debug` | 73,964 bytes | 544,575 bytes |
| Display diagnostic | 73,948 bytes | 524,819 bytes |
| LED diagnostic | 75,836 bytes | 599,639 bytes |
| LED-enabled DEMO | 75,836 bytes | 600,159 bytes |
| LED-enabled SERIAL | 75,836 bytes | 606,771 bytes |

Compared with the prior recorded DEMO/SERIAL baseline of 73,836 static bytes, the normal engine adds 112 bytes (128 bytes in debug mode). Each LED-enabled mode adds 1,888 static bytes over its corresponding disabled build. These are build-time figures; runtime heap and peripheral resource use are unmeasured. Python discovery passes all 60 tests. Four native suites pass: graph/physics, EventEngine, SerialProtocol and LED energy. The owner has physically approved the LED diagnostic only; integrated LED-enabled DEMO/SERIAL builds have not been physically run.

## Known limitations and pending validation

- Physical visual quality of the refined M02 artwork is owner-confirmed as significantly improved.
- Runtime sprite allocation success, measured frame rate/render duration and flicker have not been checked or measured on physical hardware.
- The direct-render fallback uses the same radial drawing routine and may be slower or show tearing/flicker; no board-side timing was measured for this refinement.
- M03 fixed-step throughput and render cadence have not been measured on the Nano ESP32. The native ten-minute simulation is a host stability check, not an MCU performance result.
- M03 motion and dynamic graph behavior have owner-confirmed physical validation; measured MCU physics throughput, render cadence, sprite allocation and flicker remain unverified.
- M05 protocol v1 has no acknowledgements. Simulator write summaries prove only that the host serial API accepted each complete write; inspect optional on-screen counters to establish parser/EventEngine acceptance. CDC backpressure behavior has not been tested on hardware.
- M06 collector and M07 Claude Code adapter are completed. Owner reports real Codex activity producing visible LCD states; the exact surface/version is unspecified. M09 diagnostic hardware operation is owner-approved; integrated enabled-mode interaction remains pending.
- The diagnostic report leaves actual chipset, supply voltage, color order and current draw unconfirmed. No runtime frame-rate, USB throughput or simultaneous LCD/LED measurement has been made.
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
- M05 event simulator and mocked-serial tests: `tools/event_simulator.py`, `test/python/test_event_simulator.py`
- Visual tuning: `include/VisualConfig.h`
- Build: `platformio.ini`
- Hardware and visual notes: `docs/HARDWARE.md`, `docs/VISUAL_ENGINE.md`
- Architecture, decisions and roadmap: `docs/ARCHITECTURE.md`, `docs/DECISIONS.md`, `docs/ROADMAP.md`

## Open technical questions

- Does the full-screen sprite allocate on the actual board while retaining adequate runtime heap?
- Does sprite push meet the visual target without tearing, and is the direct-draw fallback acceptable?
- What are the strip chipset, supply voltage, color order and electrical wiring? D7/GPIO10 and count 8 are owner-proposed; the remaining details are not assumed.
- What provider-supported mechanisms and minimal privacy-safe metadata will be available for the future Claude Code and Codex adapters?

## Next recommended task

Owner's next recommended action is to manually upload `arduino_nano_esp32_serial_led` after reviewing the unresolved strip identity/electrical details, then validate combined LCD rendering, LED animation, physics and USB CDC under activity. Diagnostic hardware approval is recorded separately; integrated M09 validation remains pending. Do not start M10.

## Repository and history inspection

The initial local Git baseline was established with the LCD and M02 constellation source, build configuration, project memory and ignore rules. Existing `origin` configuration was already present and was not changed; nothing was pushed. Generated PlatformIO artifacts and machine-specific IDE files are excluded. There was no usable prior commit history: the current `main` branch had no commits and its `origin/main` reference was gone. M03's host test source is `test/native/test_graph_physics.cpp`; no on-device test framework is configured.

## Recovery build and test results

All three native suites passed (EventEngine, graph/physics including ten simulated minutes, SerialProtocol). All seven Python simulator tests passed, including full supported event/category coverage in the review scenario. Native checks exercise the shared RGB565 conversion and connection/particle data used by the renderer; no panel screenshot or physical perception is tested.

| Environment | Static RAM | Flash |
|---|---:|---:|
| DEMO | 72,556 | 532,099 |
| SERIAL | 72,556 | 538,635 |
| SERIAL-debug | 72,556 | 539,671 |
| Display diagnostic | 72,556 | 523,243 |

All four PlatformIO builds succeeded on the final source. Optional RGB565 sprite storage remains 153,600 runtime bytes behind the existing reserve/allocation checks. No upload occurred.

## Lifecycle validation results

All three native suites and all seven Python tests passed. The EventEngine suite adds exact timing/fade assertions, retained links, parent dependency survival, deterministic oldest-history reclamation, active-child preservation, full-active rejection, and eighty rapid tool cycles. All four final PlatformIO builds passed:

| Environment | Static RAM | Flash |
|---|---:|---:|
| DEMO | 73,132 | 533,087 |
| SERIAL | 73,132 | 539,611 |
| SERIAL-debug | 73,132 | 540,695 |
| Display diagnostic | 73,132 | 523,503 |

Static RAM increases by 576 bytes from the regression recovery baseline. The optional sprite remains separate runtime storage. No upload or physical validation occurred. Next task: owner persistence/fade review and measured frame cadence under a full history population; M05 stays open.

## Galaxy validation results

All three native suites and all seven Python tests PASS. New checks cover unique anchors after out-of-order completion, stable two-session separation and panel bounds, full protocol-category to shared render preparation, preserved completion colors and concurrent-session scenario ordering. Existing ten-minute physics, visual-memory timing and eighty rapid-tool pressure tests still pass.

| Firmware | Static RAM | Flash |
|---|---:|---:|
| DEMO | 73,708 | 534,227 |
| SERIAL | 73,708 | 540,811 |
| SERIAL-debug | 73,708 | 542,059 |
| Display diagnostic | 73,708 | 523,515 |

All four final builds PASS. Static RAM increases by576 bytes; graph capacities and the optional153,600-byte runtime sprite are unchanged. No upload or physical success is claimed. Next action: owner galaxy-validation review of multicolored distributed clusters, with debug evidence as needed and measured cadence at higher density. M05 remains open.

## M06 validation results

The complete Python suite passes25 tests (including the existing seven simulator tests), with no skips in this environment. It uses real loopback TCP and mocked serial, plus the actual native firmware parser. Collector-normalized visual-validation and galaxy-validation produce45/45 accepted lines, zero invalid events and zero EventEngine rejections. All three existing native suites pass again. CLI help and single-event dry-run checks pass.

`git diff abda943 -- src include platformio.ini` is empty: no approved firmware/config change and no rebuild or upload was needed for M06. Physical collector→USB→LCD, reset/reconnect recovery and sustained throughput still need owner review. MCU cadence, sprite allocation and quantitative flicker remain unmeasured.

## M07 validation results

Complete Python suite:35 tests PASS, no skips. All three existing native suites PASS. Native contract coverage now includes45 collector scenario lines plus13 Claude-adapter fixture events, with all58 accepted by the actual M05 parser and no invalid/EventEngine rejections. Fixtures are sanitized; this is not a real Claude hook session or hardware validation. Settings --apply tests used temporary directories only. CLI help, silent unavailable-collector behavior, configuration preview/idempotence/removal, lock/capacity policies and whitespace checks passed.

At initial M07 adapter implementation, firmware/configuration matched `abda943`; this predates the corrective firmware changes in `5619be4`. Collector baseline `01a4735` remains preserved and the additive ordered batch forwarder kept its original single-event API. No upload or active hook installation occurred in that adapter task. M07 completion is recorded above; M08 remains pending real Codex validation.

## Hook utility validation results

Complete Python suite:45 tests PASS, no skips. This includes the existing collector/adapter tests and actual M05 parser compatibility (58 accepted fixture/scenario events), plus temporary-only installer tests for confirmation, exact-byte private backups, idempotence, backup failure preservation/cleanup, removal, scope overlap/legacy handling, stale callbacks, custom configuration directories, relative/space/symlink paths, Python resolution and git worktree locations. `bash -n install-hooks.sh` and `git diff --check` pass.

Historical installer validation used temporary configurations only; no active owner configuration was changed. This predates M08 and the M07 correction at `5619be4`. M07 is completed on the owner report recorded above; M08 remains pending real Codex validation. Quantitative performance and reconnect stress remain unverified.

Final M08 validation (2026-12-24): 54 Python tests PASS/no skips; all three existing native suites PASS (graph/physics, EventEngine, SerialProtocol). Actual firmware-parser compatibility accepts 71/71 interleaved scenario/provider events, zero invalid/rejected. Bash syntax and whitespace checks PASS. Approved firmware/hardware sources are unchanged. No active provider settings, real model task, USB access or firmware upload; M07 and M08 physical validation remain pending. Next: owner configuration preview and real Codex→LCD validation; no M09.

## M07 completion and validation

Owner reports physically testing the corrected Claude Code integration at `5619be4` and that it appears to work correctly. M07 is COMPLETED against its documented acceptance criteria. The report covers the integrated Claude→collector→display path; it does not certify every visual effect under every event pattern. Concurrent async hook callbacks now retry bounded state-lock contention; dependent lifecycle events are forwarded in ordered batches; opaque terminal reconciliation handles completion arriving before its start; and firmware history reclamation preserves each node’s 3-second minimum presentation lifetime. Existing fixed capacities remain bounded and saturated 20 ms traffic can be rejected to preserve that minimum.

Automated evidence at `5619be4`: 60 Python tests PASS/no skips; three native suites PASS; timed parser/graph burst 349/349 accepted, 168 nodes created and 128 old traces reclaimed; four firmware builds PASS. These are build/test results, distinct from owner-reported physical validation. Subagent behavior, concurrent Claude sessions, sustained stress beyond tested fixtures, real-device event-by-event visual coverage, runtime cadence/heap/render performance, throughput and reconnect stress remain unverified. No upload was performed by the implementation task.

## Provider expansion: Google Antigravity

This work extends the host provider layer after the M08 Codex integration; it does not rename, reopen or complete M10. The native Antigravity adapter maps SessionStart, PreToolUse, PostToolUse, PreInvocation, PostInvocation and Stop through the existing protocol-v1 collector path. User prompts are not observable through these native callbacks and are not represented as `prompt_received`. `Stop` closes the root visual generation only when `fullyIdle` is true. Documented root conversation metadata supports root/child correlation; nested parent depth is not available from the selected hooks, so subagents attach to the root primary agent.

Automated validation includes sanitized payload fixtures, lifecycle resumption, root/child identity, tool correlation and categories, privacy, bounded spool behavior, installation preview/backup/idempotence/removal, project/global overlap, provider-selection compatibility and simultaneous three-provider session traffic through the actual M05 parser. Antigravity runtime version and physical LCD/LED behavior remain unverified. The current native parser and firmware capacities are unchanged. No active provider configuration, firmware upload, push or merge was performed.
