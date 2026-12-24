# Event Engine (M04)

> Owner approval, 2026-12-24: `abda943` is the physically approved visual and external-event baseline. M04 and M05 are COMPLETED. Approved USB serial processing, ambient/operational separation, semantic colors, dynamic composition, node placement/separation, connections/particles, extended persistence and slow fading. Earlier pending/failed review notes below are historical. Frame cadence, render/physics cost, sprite allocation, quantitative flicker and burst/reconnect throughput remain unmeasured. M06 is explicitly authorized; M07 is not.


> 2026-12-24 galaxy recovery: owner review of `195759e` found overlapping blue-white spheres and poor cluster/color distinction. Added collision-aware spatial hierarchy, unique live anchor slots, operational home forces, and `galaxy-validation`. See [findings and retest](GALAXY_VALIDATION.md). M05 remains open for physical approval; no M06 or upload.


> 2026-12-24 lifecycle update: operational entities now retain completed visual memory with configurable 1.5s birth, 3s minimum activity, 1s completion pulse, 30s memory at 60% brightness and 15s fade (sessions 20s). Historical traces are reclaimed oldest-first before rejecting active work. See [visual lifecycle](VISUAL_LIFECYCLE.md) for precise timing, capacity analysis and hardware retest. M05 remains open; M06 is not started.


> 2026-12-24: Owner physical visual review of `23366d7` FAILED. M05 remains open. Regression recovery restores ambient packets/visibility, persistent entity links, category colors and transient effects while preserving dual layers. See [recovery evidence and event matrix](VISUAL_REGRESSION_RECOVERY.md). Corrected firmware still requires owner physical validation; do not start M06.


`EventEngine` accepts typed `NormalizedEvent` values from in-process callers. It has no USB Serial or JSON code. Event records contain only an internal nonzero idempotency key, an `EventKind`, and opaque session/agent/tool IDs; they carry no prompts, source text, paths, credentials, or provider identity.

## Vocabulary and correlation

The vocabulary is `SESSION_STARTED`, `PROMPT_RECEIVED`, `AGENT_STARTED`, `TOOL_STARTED`, `TOOL_COMPLETED`, `TOOL_FAILED`, `AGENT_COMPLETED`, `AGENT_FAILED`, and `SESSION_COMPLETED`. A session must exist before its agent starts; the agent must belong to that session before its tool starts. Completion/error events must reference their active entity. `AGENT_STARTED` may carry a parent agent ID in the same session, and prompt receipt pulses the correlated active agent. Tool category is preserved in the typed event. These checks are the firmware normalization seam; provider-specific adapters remain out of scope.

Internal entity capacities are 4 sessions, 12 agents, and 16 tools. `GraphEngine` reserves 40 operational node slots (32 live entities plus eight fading nodes) and 46 operational connection slots, independent from 32 ambient nodes and 24 ambient links. EventEngine can neither adopt ambient nodes nor use their capacity. Node IDs are allocated globally across both layers; cross-layer links and parent relationships are rejected. EventEngine retains the latest 32 nonzero event IDs for duplicate suppression. Duplicate event IDs are rejected; malformed kinds/IDs and duplicate active entity starts are rejected; missing or mismatched references are counted separately; full entity or operational graph capacity is reported as a capacity drop. Calls are deterministic and perform no heap allocation.

## Visual mapping

Session start creates a bright cyan primary node in the operational layer, with an observable birth fade. Agent nodes are bright electric-blue secondary stars parented to their session/agent. Tool nodes inherit their agent relationship and use category colors for read, write, edit, shell and search. Prompt receipt creates a violet pulse. Tool starts emit one-shot traveling particles over their operational parent links. Tool and agent completion use mint highlights; failures use a saturated red effect; session completion fades all active operational entities. Eight semantic effects are held in a fixed array. The approved `NEURAL_ENERGY` palette, black background and ambient profile are controlled separately by `VisualConfig.h`.

The normal standalone artwork begins with ambient art and sends a deterministic synthetic session → agent → tool → completion sequence periodically through this same API. SERIAL mode starts with the ambient graph only and does not inject synthetic operational events. Ambient entities never enter EventEngine's entity tables. The shared physics solver isolates ambient and operational nodes from cross-layer repulsion and cluster forces. Display diagnostic mode keeps the established checks and does not run event scenarios.

## Dual-layer event checks

`test/native/test_event_engine.cpp` verifies that the operational graph starts empty, accepted events create operational nodes, ambient node capacity can be filled without blocking session/agent/tool capacity, ambient and operational IDs remain separate, cross-layer graph relationships are rejected, and completed operational sessions eventually fade while the ambient graph persists. `test/native/test_graph_physics.cpp` covers the separate slot partitions and existing bounded movement behavior. The ten-minute host simulation is not an MCU performance result.

## Native validation

Run the event and graph/physics harnesses from the repository root:

```sh
c++ -std=c++11 -O2 -Wall -Wextra -pedantic -Iinclude src/GraphEngine.cpp src/PhysicsEngine.cpp src/ConstellationEngine.cpp src/EventEngine.cpp test/native/test_event_engine.cpp -o /tmp/neural-constellation-event-tests
/tmp/neural-constellation-event-tests
c++ -std=c++11 -O2 -Wall -Wextra -pedantic -Iinclude src/GraphEngine.cpp src/PhysicsEngine.cpp src/ConstellationEngine.cpp test/native/test_graph_physics.cpp -o /tmp/neural-constellation-graph-tests
/tmp/neural-constellation-graph-tests
```

## Firmware and manual display review

Build without uploading using `pio run -e arduino_nano_esp32`. For diagnostic compilation, change only `NC_DISPLAY_TEST_MODE` in `platformio.ini` to `1`, build, then restore it to `0`. No LCD configuration or backlight settings are changed.

For physical review, connect the known Nano ESP32/LCD, confirm the serial upload port, and upload the SERIAL-debug firmware manually. Then run the simulator's paced `visual-validation` scenario:

```sh
python3 tools/event_simulator.py --port /dev/cu.usbmodemXXXX --mode scenario --scenario visual-validation
```

Observe ambient-only idle, the cyan primary session, electric-blue agent, violet prompt pulse, semantic read/search/shell tools, traveling energy, saturated red tool error, and session fade. Confirm ambient nodes remain subdued but visible throughout and remain after operational node count returns to zero. The debug overlay distinguishes ambient and operational node counts. Build success and native scenarios are not owner physical validation.

## Limits

M05 `SerialProtocol` now supplies the external normalized event path in SERIAL builds. The 32-ID deduplication window only suppresses repeats retained in that bounded window. On-device event-processing duration, graph update cost under concurrent load, render cadence, sprite allocation and flicker are not measured. M04 physical visual review remains pending.

## M07 rapid-event accounting update

Accepted starts create exactly one operational node (and a link except for session roots); prompt/completion/error events modify existing entities. Logical completion immediately frees bounded correlation while graph memory persists. New GraphOperationStats and VisualEffectStats distinguish mutation/effect application from actual draw submissions or physical perception. History reclamation protects node age<3s; overload counts/rejects safely. The mixed timed349-event harness verifies every accepted mutation; sustained20ms saturation is explicitly capacity limited. See EVENT_VISUAL_COVERAGE.md for the complete effect matrix and owner retest.
