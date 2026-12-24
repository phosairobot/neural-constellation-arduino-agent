# M07 rapid event-to-visual investigation

## Owner evidence and scope

2026-12-24: the owner confirms real Claude events reach the collector and operational stars/effects appear. This establishes a functional real path, not complete visual coverage or final M07 acceptance. The original rapid event sequence and firmware counters were not captured in this task, so the frequency/cause of each observed missed visual cannot be assigned retrospectively. M08 development is separate and unchanged. No active settings or firmware upload occurred.

## Concrete findings and corrections

1. **Concurrent callbacks were dropped before normalization.** The previous private-state lock was nonwaiting; every overlapping callback returned silently. Claude's installed asynchronous handlers can overlap. M07 now retries the lock for at most750ms, sleeping5ms between attempts in the background hook process. The installed hooks remain async: actual tool execution is not delayed. A timeout is counted, never an agent failure. TCP retains its150ms deadline. The state/network transaction remains serialized, preserving dependent batch order.
2. **Completion-first lost the whole tool trace.** Previously an unknown terminal entered the duplicate window; the matching later real start was suppressed. M07 now holds at most32 opaque terminal records for five seconds, reconciles only with an observed matching tool/subagent start, and emits start then completion in the same ordered batch. No tool is invented from a terminal alone. Expiry is checked on subsequent hooks; no timer/daemon or content queue is introduced. Session closure clears its pending records. Duplicate terminals remain bounded/idempotent within the existing window.
3. **History reclamation bypassed the three-second minimum.** The normal opacity envelope was correct, but capacity pressure could erase a newly completed, still-invisible node. Reclamation now considers completed nodes only after three seconds since birth. Oldest eligible completion wins; active entities are never evicted. If all40 slots contain active/protected nodes, a new start is rejected and counted. Logical completion still frees tool correlation immediately. Palette, radii, birth/pulse/memory/fade defaults and the dual-layer layout are unchanged.
4. **Effects have independent limits.** Eight semantic effects and twelve available operational particle slots cannot give every event a separately perceived flash during a burst. Effects replace the oldest slot when full; particle emission drops when full. Their application/replacement/drop counters are now exposed. This is separate from loss of an event or its persistent graph mutation. Repeated prompt pulses on one agent modify that star; they do not create new stars.
5. **Write logs were insufficient evidence.** The collector already labeled writes unacknowledged, but lacked per-type normalization/write totals and a live accounting snapshot. Those are added. Firmware now separately counts valid schemas before identity resolution and successful EventEngine processing. Specific identity capacity reasons replace misleading missing-agent/tool labels on full tables. Diagnostics retain only known event vocabulary and fixed rejection names, including for invalid input.

Official behavior checked against the [Claude hook reference](https://code.claude.com/docs/en/hooks): matching handlers run concurrently, async command handlers continue in background, and parallel tools have concurrent callbacks. Noninteractive teardown can cancel async processes. Async arrival is therefore not treated as source execution order. No prompts, transcripts, private logs, commands or results were read to perform this investigation.

## Accounting boundaries

| Stage | Evidence / counters | What it does not establish |
|---|---|---|
| Callback process entered | Private diagnostics.json: callback_entries, stdin_timeout/oversized, scope_skipped, callback_failure | Provider callbacks never launched/cancelled before entry cannot be counted |
| Scope-eligible hook | hook_invocations, hooks_processed, lock_timeout, rejected_tool_capacity/agent_capacity, io_or_delivery_failure | Hook count is not normalized-event count |
| Lifecycle normalization | normalized_events and normalized_EVENT; metadata.json accounting: terminal_deferred/reconciled, pending_expired/capacity_rejected/closed, session_capacity_rejected, no_normalized_events | Structural starts can make one hook emit several events; duplicates may emit none |
| TCP write | tcp_written_events | Collector validation/queue acceptance is unknown without an ACK |
| Collector schema validation | stats normalized and normalized_EVENT; invalid/framing/incomplete/client limits | A valid event can still be dropped by the queue |
| Queue | queued, queued_EVENT, queue_dropped; separate queue counters/depth | Overflow/blocked/expired/suffix/shutdown counters describe different, sometimes overlapping operations; do not sum them blindly |
| USB API write | written, written_EVENT; ambiguous_dropped | No firmware ACK exists; framing reset newline is not an event write |
| Firmware valid schema | SerialProtocolStats.parserAccepted | Identity lookup/capacity and EventEngine processing may still reject |
| Firmware/EventEngine acceptance | Legacy validEvents and engine accepted/acceptedByType | validEvents is the legacy combined success counter, not independent parser success; invalidEvents also includes downstream rejections |
| Reject reasons | rejectedByReason[20], identityMissing/identityCapacity; EventEngine duplicates/missingReferences/invalidEvents/capacityDrops | These are counters at different stages, not mutually exclusive totals |
| Graph mutation | Operational nodesCreated/connectionsCreated/completed/reclaimed, node/connectionCapacityRejected, minimumLifetimeProtected; completedNodeCount | A retained node is not necessarily a currently executing tool |
| Transient state | applied/replaced, particlesEmitted/particlesCapacityDropped | An allocated effect can be replaced before a frame draws it |
| Renderer submission | SERIAL-debug operationalNodeDraws/semanticEffectDraws | Repeated draw calls are not unique events or proof of physical perception, frame delivery, contrast or LCD pixels |

Hook counters are numeric only, in mode0600 atomic JSON files beside the existing metadata state. The independent diagnostics lock has a50ms bound and an8KiB read guard. Diagnostics are best effort: process cancellation, filesystem failure or diagnostics-lock overload can lose increments. They are not an audit log. State commits after successful TCP writes; attempted-normalization counters in diagnostics can exceed committed lifecycle accounting after delivery failure. No raw provider identifier or content is added to diagnostics.

## Expected accepted-event effects

| Normalized event | New nodes / links | Existing state and temporary effect |
|---|---|---|
| session_start | One small cyan anchor; no parent link | Birth envelope and cyan creation pulse |
| agent_start | One violet main or magenta child star; one parent link | Creation pulse and attempted one-shot packet |
| prompt_received | None | Existing agent energy and violet semantic pulse |
| tool_start | One category-colored satellite and one parent link | Parent energy, creation pulse and attempted one-shot packet |
| tool_complete | None | Free live tool slot immediately; keep its color/link/minimum presentation, white ring, memory then fade |
| tool_error | None | Same logical completion/retention with red transient error effect |
| agent_complete | None | Free agent and its tool slots; complete retained graph nodes; white agent ring |
| agent_error | None | Same cleanup with red agent effect |
| session_complete | None | Free session/agents/tools; retain their graph traces; white session ring and session fade |

Implicit descendant cleanup is not an observed successful tool result: it does not fabricate tool_complete events or a separate success ring for every unfinished descendant. All accepted events have their intended graph/energy/lifecycle/effect-state operation. Rejected/duplicate inputs have no intended new visual. The timed test verifies mutation counts for every one of its349 accepted events. The existing native event suite covers all nine kinds, including failures, nested activity, category colors and RGB565/link state. Neither test runs the LCD renderer.

## Capacity and minimum lifetime

Capacities are unchanged:4 sessions,12 agents,16 live tool correlations in both identity and EventEngine tables;40 operational nodes,46 operational links,20 particles including8 ambient loops,8 semantic effects. Completed correlations release immediately. Completed graph nodes remain until expiry or eligible oldest-history reclamation. Graph IDs/connection IDs are stable; packets referencing reclaimed links deactivate safely. There is no continuous operational emission after completion.

With one session/main agent,38 node slots are available to tools/history. Full46-second post-completion retention cannot be guaranteed much above0.8 completions/s. The protected three-second presentation admits at most roughly38 new tools in three seconds at that occupancy (about12.7/s), before accounting for new agents/sessions. At the maximum32 live entities, only8 history slots remain. No finite unchanged capacity can guarantee both unlimited incoming bursts and three seconds for every accepted birth. Protected-capacity rejection is explicit; increasing arrays was not used to conceal it.

Measured deterministic host results for100 sequential attempts, with the interval used once before and once after each completion:

| Interval | Tool starts accepted | Capacity rejected | Historical nodes reclaimed |
|---|---:|---:|---:|
|20ms|62|38|24|
|100ms|100|0|62|
|250ms|100|0|62|
|500ms|100|0|62|
|1s|100|0|0|

The realistic mixed scenario includes150 completed tools, one unfinished tool at session closure,15 child-agent lifecycles, repeated prompts, shell failure, and concurrent batches across main/child agents. It uses20/100/250/500/1000ms intervals, about89.76 simulated seconds:349/349 accepted,168 nodes created,128 old traces reclaimed, zero capacity rejection. Retained young nodes survive new allocations; accepted starts create exactly one node and the required link; every event applies its semantic effect state; final session cleanup releases every live correlation and natural fade removes operational traces.

Maximum graph/render population remains unchanged. Added fixed counters increase reported static RAM by128 bytes in normal/SERIAL/diagnostic builds and144 bytes in SERIAL-debug versus the73,708-byte approved baseline. The optional153,600-byte sprite remains runtime storage behind its existing reserve/allocation checks. No target render/physics/heap measurement was made; capacity increases remain deferred until full-density cadence and RAM are measured on hardware.

## Automated evidence and remaining ordering limits

60 Python tests pass with no skips, including existing M08 regression coverage. Three existing native suites pass; a fourth timed parser/graph harness is compiled/run by Python. The unchanged interleaved fixture contract still accepts71/71 events. Tests cover twelve simultaneous hook transactions, completion-first tools (including failures) and subagents, duplicate terminals, missing structural starts, bounded deferred expiry/overflow, collector failure, lock deadline,1000 rapid turns in one bounded session, session end with live tools, full identity tables and graph-history pressure.

Known limits remain: five-second unmatched-terminal expiry deliberately loses incomplete observations; a missing start is never reconstructed. No source turn identifier means a late Stop versus a later prompt cannot always be distinguished. Bounded dedup cannot recognize arbitrary old replays. SessionEnd arriving before any start has insufficient evidence for a session lifecycle; async teardown can still cancel callbacks. Absent hooks, failures, overload, collector suffix invalidation and board resets cannot be repaired without reliable upstream evidence/ACKs. After reset use fresh correlated sessions rather than replaying old state. These are telemetry losses, never agent errors.

## Build and manual review

All four candidate builds pass; compilation is not new physical approval:

| Environment | Static RAM | Flash |
|---|---:|---:|
|DEMO|73,836|534,467|
|SERIAL|73,836|541,167|
|SERIAL-debug|73,852|543,475|
|Display diagnostic|73,836|523,683|

Do not assume the connected board is running this candidate. No automatic upload occurred. For an owner-authorized manual upload/review, use SERIAL-debug temporarily, then repeat with normal SERIAL. The overlay rotates every6s through acceptance/type totals, graph/effect/draw accounting, and two pages of fixed rejection-reason totals. It is absent from normal artwork and never writes to the USB protocol stream.

Start only one collector/serial owner, substituting the actual port. Stop any previous collector before this command:

```sh
python3 -m collector run --serial-port /dev/cu.usbmodemXXXX --diagnostics-interval 5
```

In another terminal, reproduce the fast mixed sequence through that collector:

```sh
python3 tools/event_simulator.py --transport tcp --mode scenario --scenario burst-validation
```

This scenario has fixed timings; --min-interval/--max-interval do not override it. --dry-run avoids transport but still follows its timing. Automated tests use the same timeline on a virtual clock. Do not combine a direct serial simulator with a running collector. Allow at least55s after closure for slow fade. Capture numeric snapshots before and after the same activity, and compare deltas at quiescence: hook counters persist, collector counters reset on restart, firmware counters reset on reboot, and the framing newline adds a non-event line. Compare collector write-by-type deltas with firmware parser/engine deltas, not unrelated lifetime totals. Photograph/debug counters locally if useful; do not enable raw hook logging. Then repeat normal real Claude coding activity, checking recognizable semantic satellites and preserved links rather than one new node per log line.

Read only numeric hook summaries (adjust path for an older custom installation):

```sh
python3 - <<'PY'
import json
from pathlib import Path
root = Path.home()/'.local/state/neural-constellation-claude'
for name in ('diagnostics.json', 'metadata.json'):
    path = root/name
    data = json.loads(path.read_text()) if path.exists() else {}
    print(name, data.get('accounting', {}) if name == 'metadata.json' else data)
PY
```

Remaining owner work: validate the correction on the LCD under real rapid Claude activity, capture safe end-to-end counters, and measure full-density frame cadence/heap. M07 remains functional with incomplete coverage validation; the corrective candidate is not physically approved. M08 validation/development is separate; no later milestone is started.
