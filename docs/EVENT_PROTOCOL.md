# USB event protocol v1 (M05)

> M06 host collector IMPLEMENTED (2026-12-24); automated validation recorded below and in [COLLECTOR.md](COLLECTOR.md). M04/M05 remain owner-approved at `abda943`. Host→physical USB→LCD collector validation is pending; M07 is not authorized. Firmware/visual sources are unchanged.


> Owner approval, 2026-12-24: `abda943` is the physically approved visual and external-event baseline. M04 and M05 are COMPLETED. Approved USB serial processing, ambient/operational separation, semantic colors, dynamic composition, node placement/separation, connections/particles, extended persistence and slow fading. Earlier pending/failed review notes below are historical. Frame cadence, render/physics cost, sprite allocation, quantitative flicker and burst/reconnect throughput remain unmeasured. M06 is explicitly authorized; M07 is not.


> For concurrent-session spatial/color review, use `python3 tools/event_simulator.py --port /dev/cu.usbmodemXXXX --mode scenario --scenario galaxy-validation`. The actual protocol is unchanged. See [galaxy validation](GALAXY_VALIDATION.md) for expectations and diagnostic interpretation.


## Transport and modes

The Nano ESP32 board definition installed with this project sets `ARDUINO_USB_CDC_ON_BOOT=1` and `ARDUINO_USB_DFU_ON_BOOT=1`. The installed framework's USB configuration defaults `ARDUINO_USB_MODE` to 0 for ESP32-S3, and its `HardwareSerial.h` aliases `Serial` to `USBSerial` (native USB CDC) when CDC on boot is enabled. Firmware starts `Serial` at 115200 baud without waiting for a connected host and disables debug output on that stream. CDC baud is the host line-coding setting; the USB CDC link itself is not a UART GPIO connection. The [Nano ESP32 hardware guide](https://docs.arduino.cc/hardware/nano-esp32) identifies its USB-C port for serial send/receive, and [Espressif's CDC documentation](https://docs.espressif.com/projects/arduino-esp32/en/latest/libraries/usb_cdc.html) documents CDC and `Serial.begin(baud)` behavior.

Build modes:

```sh
# DEMO mode (default, keeps M04 synthetic events)
pio run -e arduino_nano_esp32

# SERIAL mode (external USB CDC JSON Lines input)
pio run -e arduino_nano_esp32_serial

# Temporary LCD serial diagnostics
pio run -e arduino_nano_esp32_serial_debug

# Independent display diagnostic screens
pio run -e arduino_nano_esp32_display_diagnostic
```

`NC_EVENT_SOURCE_MODE=0` is DEMO; `=1` is SERIAL. Only one source is active: SERIAL mode does not inject synthetic agent events. The base constellation and physics continue while the CDC connection is absent or idle. `NC_DISPLAY_TEST_MODE=1` remains a separate diagnostic build and does not poll the event protocol. No upload is performed by either command.

Main-loop input is nonblocking. Each loop reads at most 64 available bytes; there is no waiting for connection or newline and no protocol `delay()`. A complete message can span multiple loop passes. The parser owns a 385-byte buffer (384 content bytes plus terminator), a fixed ArduinoJson 6.21.5 `StaticJsonDocument<768>` parse arena, and fixed identity maps. No per-message heap allocation occurs. ArduinoJson 6.21.5 is compatible with the project's C++11/Arduino Nano ESP32 PlatformIO environment and uses a fixed-capacity document.

## JSON Lines framing

UTF-8 JSON objects are sent one per newline. LF and CRLF are accepted; empty lines are ignored. The maximum JSON content length is **384 bytes**, excluding LF or CRLF. With the schema's maximum field sizes for the largest valid event (`tool_start`), the largest valid v1 object is 311 bytes, leaving 73 bytes of whitespace margin. If a line exceeds 384 bytes, it is counted once and all bytes are discarded through the next LF; parsing then resumes on the following line. Malformed or invalid objects are dropped without affecting later lines. No acknowledgements or diagnostic output are sent.

Unknown JSON keys are rejected, including arbitrary content fields. Duplicate JSON object keys are not part of the schema and should not be sent. Values must have the stated JSON type; numeric strings, floats in integer fields, and implicit conversions are rejected.

## Field schema

| Field | Type and limit | Required | Meaning |
|---|---|---:|---|
| `v` | JSON unsigned integer, exactly `1` | Yes | Protocol version. Other integer versions increment `unsupportedVersions`. |
| `seq` | JSON unsigned integer, 1–4294967295 | Yes | Collector-local sequence. Informational only. |
| `event_id` | 1–32 ASCII chars: letters, digits, `.`, `_`, `-`, `:` | Yes | Per-provider idempotency key. |
| `agent` | 1–24 lowercase ASCII chars: `a-z`, digits, `.`, `_`, `-` | Yes | Provider identifier, not an individual agent ID. |
| `session` | 1–32 ASCII identifier chars | Yes | Provider session identifier. |
| `agent_id` | 1–32 ASCII identifier chars | Event dependent | Individual agent identifier; remains distinct from `agent`. |
| `parent_id` | 1–32 ASCII identifier chars | Optional | Parent individual agent ID; valid only on `agent_start`. |
| `event` | One supported name below, at most 23 chars | Yes | Normalized event kind. |
| `tool` | `read`, `write`, `edit`, `shell`, `search`, or `other` | Tool events | Normalized category. Optional; omitted category maps to `other`. |
| `tool_id` | 1–32 ASCII identifier chars | Tool events | Individual tool execution ID, scoped to provider/session/agent. |
| `timestamp` | JSON unsigned integer, 0–18446744073709551615 | Yes | Unix epoch milliseconds UTC. Informational only; no clock ordering is enforced. |

Identifier fields allow ASCII letters (upper or lowercase), digits, `.`, `_`, `-`, and `:`. They are validated at full length and copied without truncation. The firmware maps provider-scoped string IDs into bounded internal numeric IDs using exact string comparisons, not hashes; a full identity slot or EventEngine capacity rejects the event rather than aliasing another identifier.

### Event-specific fields

| `event` | Required event references | Optional fields |
|---|---|---|
| `session_start` | `session` | none |
| `prompt_received` | `session`, `agent_id` | none |
| `agent_start` | `session`, `agent_id` | `parent_id` |
| `agent_complete`, `agent_error` | `session`, `agent_id` | none |
| `tool_start`, `tool_complete`, `tool_error` | `session`, `agent_id`, `tool_id` | `tool` |
| `session_complete` | `session` | none |

`agent` (provider), `event_id`, `seq`, and `timestamp` are required for every event. A session must start before its agent; an agent must start before its tool. `parent_id` must name an active agent in the same provider/session. Tool IDs are scoped to one agent, so parallel tool executions use separate `tool_id` values.

## Examples

```jsonl
{"v":1,"seq":1,"event_id":"evt-01","agent":"example-provider","session":"sess-a","event":"session_start","timestamp":1797984000000}
{"v":1,"seq":2,"event_id":"evt-02","agent":"example-provider","session":"sess-a","agent_id":"root","event":"agent_start","timestamp":1797984000100}
{"v":1,"seq":3,"event_id":"evt-03","agent":"example-provider","session":"sess-a","agent_id":"root","event":"prompt_received","timestamp":1797984000200}
{"v":1,"seq":4,"event_id":"evt-04","agent":"example-provider","session":"sess-a","agent_id":"root","tool":"read","tool_id":"read-1","event":"tool_start","timestamp":1797984000300}
{"v":1,"seq":5,"event_id":"evt-05","agent":"example-provider","session":"sess-a","agent_id":"root","tool":"read","tool_id":"read-1","event":"tool_complete","timestamp":1797984000400}
{"v":1,"seq":6,"event_id":"evt-06","agent":"example-provider","session":"sess-a","agent_id":"root","tool":"shell","tool_id":"shell-1","event":"tool_error","timestamp":1797984000500}
{"v":1,"seq":7,"event_id":"evt-07","agent":"example-provider","session":"sess-a","agent_id":"child","parent_id":"root","event":"agent_start","timestamp":1797984000600}
{"v":1,"seq":8,"event_id":"evt-08","agent":"example-provider","session":"sess-a","agent_id":"child","event":"agent_complete","timestamp":1797984000700}
{"v":1,"seq":9,"event_id":"evt-09","agent":"example-provider","session":"sess-a","event":"session_complete","timestamp":1797984000800}
```

Parallel tool activity consists of multiple `tool_start` messages with distinct IDs before their corresponding completion/error messages. See `test/fixtures/m05_minimal_events.jsonl` for a minimal lifecycle fixture (session start, required agent start, prompt, tool start, tool completion, session completion) and `test/fixtures/m05_events.jsonl` for a complete fixture.

## Sequence, timestamps, reconnection, and restart

`seq` is not used for deduplication, ordering, or identity, and may restart at 1 whenever a host collector reconnects or restarts. New valid `event_id` values are accepted regardless of sequence reset. `timestamp` is not used for ordering; wall-clock adjustment and stale timestamps do not reject an otherwise valid event. Deduplication uses the latest 32 accepted event IDs per provider, matching M04's bounded recent-event window. Repeats inside that window are rejected by EventEngine. Repeating a fixture run with unchanged `event_id` values therefore produces duplicate rejections even if `seq` has restarted; `seq` is not an event identity. Use the fixture sender's `--fresh-session` option or the simulator, which creates fresh IDs on every invocation. On firmware reset, all protocol identity and deduplication state resets; the sender should start a fresh session with fresh event IDs. Active entity correlation persists across host serial reconnects that do not reset firmware.

## Error behavior and counters

Invalid JSON, wrong field types, missing required data, disallowed characters, oversized identifiers, unknown keys, invalid event names, bad event-field combinations, and unknown references increment `invalidEvents` and `droppedEvents`. Unsupported integer `v` increments `unsupportedVersions` and `droppedEvents`. Oversized lines increment `oversizedMessages` and `droppedEvents` once at the first excess byte. EventEngine lifecycle/capacity rejection increments `eventEngineRejected`, `invalidEvents`, and `droppedEvents`. Invalid/rejected event IDs are not added to the protocol's recent accepted-ID window, allowing a caller to retry a corrected or newly satisfiable event. Empty lines are counted as lines but ignored. Diagnostic counters are in memory only and never printed on CDC.

## Temporary LCD serial diagnostics

Diagnostics are disabled by default (`NC_SERIAL_DEBUG=0` when unset). Build `arduino_nano_esp32_serial_debug` to show a compact overlay on the artwork. It displays the DEMO/SERIAL source, received bytes, JSON lines, valid and rejected counts, EventEngine duplicate and accepted counts, active session/agent/tool entities, last parsed event type, and last rejection reason. Rejection reasons include `malformed_json`, `oversized`, `unsupported_version`, `unknown_field`, `unknown_event_type`, `invalid_or_missing_field`, `missing_session`, `missing_agent`, `missing_parent`, `missing_tool`, and `event_engine_rejected`. The overlay does not emit serial text and is absent from ordinary DEMO/SERIAL builds. Display test mode stays independent and does not poll USB CDC.

“Event nodes” counts active event-managed session, agent and tool entities. Completed entities may already be fading visually after their active count reaches zero.

## Privacy

Messages contain only normalized event metadata. Never send prompts, source text, tool arguments, command lines, file paths, file contents, credentials, or arbitrary descriptions. Unknown fields are rejected as a guard against accidental content transmission. The `agent` field identifies the provider namespace; `agent_id` identifies an individual agent instance.

## Manual end-to-end testing

Install the one-shot test utility dependency (`python3 -m pip install pyserial`), build SERIAL mode, manually upload that firmware if physical validation is desired, and identify the USB CDC port. The sender waits 2.5 seconds after opening the port because opening CDC may reset the board, writes each complete newline-terminated JSON object, checks write completion, and flushes before the next event. To observe each event individually and avoid immediate completion fades, run:

```sh
python3 tools/send_fixture.py /dev/cu.usbmodemXXXX --interval 3 --fresh-session
```

The utility defaults to `m05_minimal_events.jsonl`; pass `test/fixtures/m05_events.jsonl` as the second positional argument for the larger fixture. `--interval` is the pause between lines; `--fresh-session` consistently replaces session, event, agent/parent and tool identifiers. `--startup-wait` can adjust the CDC reset settling interval. The utility is not a collector, does not discover providers, and does not read replies. In SERIAL mode, watch the session node after event 1, the agent node after event 2, then the tool node after event 4; completed nodes fade gradually. If an event does not appear, use the temporary debug build and inspect counters/rejection reason. Physical serial validation remains pending until performed by the owner.

## Interactive event simulator

`tools/event_simulator.py` is a development and hardware-validation tool. It keeps one serial connection open for its run, writes protocol v1 JSONL, and does not collect production provider events. It reports successful USB writes only: protocol v1 has no acknowledgement, so a write cannot establish that the firmware parsed or accepted an event. Use the optional SERIAL debug build to inspect valid/rejected/duplicate/accepted counters.

Install the only external Python requirement for hardware mode and build/upload SERIAL firmware manually when ready to review hardware:

```sh
python3 -m pip install pyserial
pio run -e arduino_nano_esp32_serial
# After reviewing the selected port and deciding to flash the board:
pio run -e arduino_nano_esp32_serial -t upload
```

Start the interactive menu (default mode is manual). The simulator waits 2.5 seconds after opening CDC by default because opening the port can reset the board; adjust with `--startup-wait`:

```sh
python3 tools/event_simulator.py --port /dev/cu.usbmodemXXXX --mode manual
```

The menu can create sessions, prompt activity, read/search/write/edit/terminal tool activity, complete or fail tools, create and complete subagents, idle an agent, interrupt or complete a session, start an independent session, and intentionally resend the previous event with the same `event_id`. Protocol v1 has no model-start/model-end event, so those actions are not offered. “Set session idle” completes the selected agent's active tools; there is no separate idle wire event. Session interrupt emits valid `agent_error` completions (children first) followed by `session_complete` because v1 has no session-interrupt event. Sessions start with a root agent so subsequent protocol events have a valid agent reference. Active entities are bounded to the firmware's 4 sessions, 12 agents and 16 tools. The simulator does not silently truncate identifiers or send a lifecycle completion without an active matching entity.

Run randomized development activity continuously (Ctrl+C stops it), with optional duration, seed, intervals and probability/capacity overrides:

```sh
python3 tools/event_simulator.py --port /dev/cu.usbmodemXXXX --mode random --seed 42
python3 tools/event_simulator.py --port /dev/cu.usbmodemXXXX --mode random --seed 42 --duration 180 --min-interval 1 --max-interval 4
```

Run a paced named scenario; available names are `coding`, `parallel-tools`, `multi-agent`, `error-recovery`, `two-sessions`, and `idle-resume`:

```sh
python3 tools/event_simulator.py --port /dev/cu.usbmodemXXXX --mode scenario --scenario coding
python3 tools/event_simulator.py --port /dev/cu.usbmodemXXXX --mode scenario --scenario parallel-tools --min-interval 1 --max-interval 2
```

All modes support `--dry-run` to print protocol records without opening hardware. A new invocation starts `seq` at 1 and generates a new identifier namespace. To inspect the duplicate test without a board, run `python3 tools/event_simulator.py --mode manual --dry-run`, start a session, then choose “resend previous event”; the resend advances `seq` while intentionally repeating the same `event_id`.

## Native test command

Run the mocked-serial simulator tests with Python's standard library (no hardware or pyserial required):

```sh
python3 -m unittest discover -s test/python -v
```

With PlatformIO dependencies installed in `.pio/libdeps/arduino_nano_esp32`, run the protocol test:

```sh
c++ -std=c++11 -O2 -Wall -Wextra -pedantic -Iinclude \
  -I.pio/libdeps/arduino_nano_esp32/ArduinoJson/src \
  src/GraphEngine.cpp src/PhysicsEngine.cpp src/ConstellationEngine.cpp \
  src/EventEngine.cpp src/SerialProtocol.cpp test/native/test_serial_protocol.cpp \
  -o /tmp/neural-constellation-serial-tests
/tmp/neural-constellation-serial-tests
```

The protocol harness is separate from the existing EventEngine and graph/physics harnesses in `test/README`.

## M06 collector integration

The implemented collector accepts the same sanitized fields (with generated missing v/seq/event_id/timestamp as documented), then emits compact protocol v1 with strict UTF-8 byte sizing. See COLLECTOR.md for lifecycle loss/reconnect limitations and simulator TCP commands. Firmware remains the approved `abda943` baseline. Collector USB writes carry no acknowledgements.

## M07 rapid-event accounting update

The corrective candidate adds parserAccepted before identity lookup, fixed rejectedByReason[20] counters with rejectionReasonName(), and explicit session/agent/tool capacity reasons. Legacy validEvents remains combined parser/identity/EventEngine success, not independent schema acceptance; invalidEvents also includes downstream rejections. lastEventType now stores only verified vocabulary. SERIAL-debug rotates stage/type, graph/effect/draw and rejection-reason pages; normal artwork is unchanged. See EVENT_VISUAL_COVERAGE.md. Protocol v1 and its no-ACK boundary are unchanged.
