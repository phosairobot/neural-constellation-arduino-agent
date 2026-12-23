# Development log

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
