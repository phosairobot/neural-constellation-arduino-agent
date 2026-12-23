# Event Engine (M04)

`EventEngine` accepts typed `NormalizedEvent` values from in-process callers. It has no USB Serial or JSON code. Event records contain only an internal nonzero idempotency key, an `EventKind`, and opaque session/agent/tool IDs; they carry no prompts, source text, paths, credentials, or provider identity.

## Vocabulary and correlation

The vocabulary is `SESSION_STARTED`, `PROMPT_RECEIVED`, `AGENT_STARTED`, `TOOL_STARTED`, `TOOL_COMPLETED`, `TOOL_FAILED`, `AGENT_COMPLETED`, `AGENT_FAILED`, and `SESSION_COMPLETED`. A session must exist before its agent starts; the agent must belong to that session before its tool starts. Completion/error events must reference their active entity. `AGENT_STARTED` may carry a parent agent ID in the same session, and prompt receipt pulses the correlated active agent. Tool category is preserved in the typed event. These checks are the firmware normalization seam; provider-specific adapters remain out of scope.

Internal entity capacities are 4 sessions, 12 agents, and 16 tools. The graph itself remains bounded at 35 nodes and 70 links, so available graph slots can cap concurrent event-created nodes before those bookkeeping capacities are reached. EventEngine retains the latest 32 nonzero event IDs for duplicate suppression. Duplicate event IDs are rejected; malformed kinds/IDs and duplicate active entity starts are rejected; missing or mismatched references are counted separately; full entity or graph capacity is reported as a capacity drop. Calls are deterministic and perform no heap allocation.

## Visual mapping

Session nodes use cyan, agent nodes electric blue, and active tool nodes violet. Tool/agent completion applies a restrained mint energy pulse; failures use an amber pulse. Nodes are added as secondary stars near their correlated parent and linked temporarily; completion fades the active entity out. Agent activity pulses its node. The existing renderer still controls sizes, glow, palette defaults and black background; M04 only changes event-created node color and energy. The graph is stepped by the existing physics path.

The normal standalone artwork sends a deterministic synthetic session → agent → tool → completion sequence periodically through this same API. Diagnostic mode keeps the established display checks and does not run event scenarios.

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

For physical review, connect the known Nano ESP32/LCD, confirm the serial upload port, and upload manually using the project's established PlatformIO procedure. In normal mode, watch the initial M02 scene, then wait about six seconds for a cyan session node, blue agent node, violet tool node and temporary links. Observe the tool completion pulse/fade and later agent/session fades, then confirm the base constellation and dynamic M03 motion continue. Check that the black background, star sizes, glow, palette and density remain acceptable. Retry repeated tool completion or unknown agent/session IDs only through a future caller; M04 native tests exercise duplicates and invalid references. Do not treat compilation or host simulation as owner hardware validation.

## Limits

M05 `SerialProtocol` now supplies the external normalized event path in SERIAL builds. The 32-ID deduplication window only suppresses repeats retained in that bounded window. On-device event-processing duration, graph update cost under concurrent load, render cadence, sprite allocation and flicker are not measured. M04 physical visual review remains pending.
