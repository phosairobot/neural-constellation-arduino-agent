# M06 local event collector

> M07 Claude Code adapter IMPLEMENTED; real-session/LCD validation PENDING. Installed CLI2.1.353 and current official hook schemas researched. No active Claude settings changed. M06 remains owner-approved (`01a4735`), visuals/firmware `abda943`; M08 is not started. See [integration procedure](CLAUDE_CODE_INTEGRATION.md). Earlier authorization/pending notes below are historical.


> Owner M06 approval (2026-12-24): collector→USB→LCD physically confirmed. M06 COMPLETED, implementation baseline `01a4735`; visual baseline `abda943`. Earlier pending notes are historical. Throughput, reconnect stress, MCU/runtime performance and sprite metrics remain unmeasured. M07 explicitly authorized; M08 not authorized.


M04/M05 firmware and visual behavior at `abda943` are owner approved. M06 adds host software only. The collector→physical USB→LCD path still requires its own owner end-to-end review. No firmware upload or real provider hooks are configured here; M07 is not started.

## Installation and ownership

Use Python 3.11+ on macOS/Linux, from the repository root:

```sh
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements-collector.txt
python -m collector ports
```

Only pyserial is an external runtime dependency; parsing, TCP, queues, logging and tests otherwise use the standard library. The native contract test also uses the existing C++ compiler and `.pio` ArduinoJson dependency; it reports a skip when either is unavailable. No dependencies are installed globally by this workflow.

The collector owns the USB port for normal operation. Close serial monitors and direct fixture/simulator senders first. POSIX opens request pyserial's exclusive lock to prevent another cooperating exclusive owner. Uncooperative tools may ignore advisory locking; do not run them against the same port. TCP clients never open USB. The baud rate is fixed to protocol-v1's115200.

## Commands

Foreground service (stop with Ctrl+C):

```sh
python -m collector run --serial-port /dev/cu.usbmodemXXXX
```

A background service can be stopped gracefully with SIGTERM:

```sh
python -m collector run --serial-port /dev/cu.usbmodemXXXX &
COLLECTOR_PID=$!
kill -TERM "$COLLECTOR_PID"
```

Configuration example:

```sh
python -m collector run --serial-port /dev/cu.usbmodemXXXX --host 127.0.0.1 --tcp-port 8765 --queue-capacity 128 --max-age 30 --overflow drop-session --log-level INFO --startup-delay 2.5 --write-timeout 1 --reconnect-delay 1 --client-timeout 30 --max-clients 16
```

The defaults match that command. `--host` accepts numeric loopback addresses (including `::1`); external binding is rejected. Port8765 may already belong to another local service: choose another `--tcp-port` consistently on server and clients. Queue capacity is1–4096 and clients1–128. Timeouts must be finite and positive; startup delay may be zero. `--log-level` choices are DEBUG/INFO/WARNING/ERROR.

Dry run validates and queues events, logs fixed status/counters, and never opens USB or prints event bodies:

```sh
python -m collector run --dry-run
```

Send a single sanitized test event (one JSON line on stdin):

```sh
printf '%s\n' '{"agent":"example","session":"demo-1","event":"session_start"}' | python -m collector send
```

`python -m collector send --dry-run` validates stdin without opening TCP or serial. The single session example creates only a session marker; use a scenario below to see agents and tools. Do not pipe raw provider payloads into this command.

## Simulator through TCP

Keep one collector running with the correct USB device. Use any existing mode through TCP:

```sh
python tools/event_simulator.py --transport tcp --mode manual
python tools/event_simulator.py --transport tcp --mode random --duration 180 --seed 42
python tools/event_simulator.py --transport tcp --mode scenario --scenario visual-validation
python tools/event_simulator.py --transport tcp --mode scenario --scenario galaxy-validation
```

For a different listener add `--tcp-host 127.0.0.1 --tcp-port 8766`. The TCP simulator keeps one connection with a250ms write timeout. Scenario sleeps occur between sends, not inside a serial critical section. Its default four-second visual intervals are below the collector's thirty-second idle timeout; randomized or manual idle pauses longer than that close the connection. For long manual pauses, increase the service's `--client-timeout` (for example300 seconds), or restart the simulator with fresh session IDs after a disconnect. The simulator intentionally does not auto-retry ambiguous TCP sends. `--port` together with TCP is rejected, and TCP mode does not import pyserial. `--dry-run` on the simulator prints development protocol records without opening either transport.

The original direct serial development path remains:

```sh
python tools/event_simulator.py --port /dev/cu.usbmodemXXXX --mode scenario --scenario galaxy-validation
```

Stop the collector before direct mode. Successful TCP writes prove only that the local socket accepted bytes. Successful USB writes prove only that pyserial accepted the whole line. Neither is firmware acceptance.

## Modules and data path

| Module | Responsibility |
|---|---|
| `collector/config.py` | Validated service bounds/defaults |
| `collector/protocol.py` | Explicit allowlist, strict JSON/types/IDs, normalization, UTF-8 byte limit and compact v1 serialization |
| `collector/queue.py` | Bounded volatile FIFO, age expiration, session suffix invalidation and drop counters |
| `collector/serial_transport.py` | Sole serial owner, exclusive POSIX open, bounded partial writes and close |
| `collector/server.py` | Concurrent TCP clients, normalization/queue insertion, delivery worker and reconnection/shutdown |
| `collector/forwarder.py` | One-event short-timeout generic metadata forwarder |
| `collector/__main__.py` | CLI, log setup, SIGINT/SIGTERM handling and port listing |
| `tools/event_simulator.py` | Direct serial or TCP manual/random/synthetic scenarios |

```mermaid
flowchart LR
  Hook[Generic sanitized forwarder] --> TCP[Loopback TCP JSONL]
  Sim[Existing simulator TCP mode] --> TCP
  TCP --> Validate[Allowlist and normalization]
  Validate --> Queue[Bounded volatile FIFO]
  Queue --> Worker[Serial worker with reconnect]
  Worker --> Firmware[Approved M05 protocol / EventEngine]
  Firmware --> LCD[Approved LCD artwork]
```

The event loop serializes queue insertion and sequence assignment without awaiting between them. One worker performs serial operations in a thread, leaving TCP receipt responsive during USB waits. There are no provider-specific adapters or hook installation steps.

## TCP contract and privacy

The stream is newline-delimited UTF-8 JSON, one object per LF/CRLF line. Concurrent clients are bounded; complete lines from each connection retain their order, and the collector orders complete messages across clients by arrival at normalization. Fragmentation is supported. Input content over384 bytes closes that client; malformed JSON or metadata drops just that line. An incomplete final line is dropped at EOF. Empty lines are ignored. Duplicate object keys, non-UTF-8 data, unsupported metadata and implicit numeric conversions are rejected. The line reader has a386-byte framing limit; asyncio's socket transport may temporarily buffer a bounded extra read chunk, so this is not a claim of386 total bytes of memory per client.

Only these fields are accepted: `v`, `seq`, `event_id`, `agent`, `session`, `event`, `timestamp`, `agent_id`, `parent_id`, `tool`, `tool_id`. Unknown metadata is rejected, never copied through. No prompts, responses, source/code, files/paths, commands, terminal output, credentials or full provider records may be sent. Do not encode sensitive content inside allowed identifiers; syntax validation cannot establish what an opaque ID means.

Required normalized input is `agent` (provider), `session`, `event`, plus the event's references below. Missing `v` becomes1; missing `event_id` gets a fresh32-character UUID; missing `timestamp` gets current epoch milliseconds. The collector validates incoming `seq` if supplied and replaces it with its own monotonically increasing1–4294967295 sequence in processing order. Rejected/queue-dropped records can leave sequence gaps, which firmware permits. Exhaustion rejects further events until service restart. Caller-supplied event IDs and all entity IDs are preserved exactly, never silently truncated, hashed or rewritten. For retries, callers should supply a stable event_id; omitting it on each attempt generates distinct logical events.

Provider IDs are1–24 lowercase ASCII letters/digits/`._-`. Entity/event IDs are1–32 ASCII letters/digits/`._-:`. Optional fields supplied as null are rejected; omit them instead. Integer bools/floats/strings are rejected. Timestamp range is0–2^64−1. UTF-8 encoded output content must fit384 bytes excluding newline after generated fields, not just before normalization.

| Event | Required entity references | Optional |
|---|---|---|
| `session_start`, `session_complete` | session | none |
| `agent_start` | session, agent_id | parent_id |
| `prompt_received`, `agent_complete`, `agent_error` | session, agent_id | none |
| `tool_start`, `tool_complete`, `tool_error` | session, agent_id, tool_id | tool |

Tool categories are exactly read/write/edit/shell/search/other; omission maps to other on firmware. No model-start, idle, interrupt or provider-specific events are invented. The schema matches `docs/EVENT_PROTOCOL.md` and `src/SerialProtocol.cpp`. Firmware remains authoritative for lifecycle references, duplicates and4/12/16 entity capacity. The collector does not pretend its local state reflects firmware acceptance. Callers must send session→agent→tool starts before completions, keep IDs correlated and serialize dependencies across clients. There is no TCP application acknowledgement in this version either.

Logs contain fixed reason/status messages and aggregate counts only. Invalid input, exceptions, payload bodies, identifiers, port strings and arbitrary exception messages are not logged. Debug does not enable payload logging. In-memory queue and bounded blocked-session scopes contain only allowed metadata. This service is for trusted processes on the same machine; it has no authentication and does not provide a remote endpoint.

## Queue policy

Default capacity128 events, maximum age30 seconds since receipt measured with a monotonic clock. Protocol timestamps remain advisory and do not determine expiration. Queue storage is in memory only; shutdown/restart loses pending events. The worker expires pending events even while USB is unavailable, avoiding indefinite accumulation.

Default `drop-session`: if an incoming event overflows capacity, drop that event and any queued events for the same provider/session, then block its dependent suffix. Expiration likewise removes and blocks the pending session suffix rather than knowingly forwarding an orphan completion after its queued start expired. Other sessions preserve FIFO ordering. A blocked scope may still send `session_complete` as a best-effort cleanup; a fresh `session_start` releases its block. Prefer fresh session and event IDs for recovery. The block cache itself is bounded to queue capacity; oldest scopes are forgotten under extreme churn, so this is best-effort lifecycle protection, not an unbounded authoritative registry.

Alternative `drop-newest` rejects only the new overflow event and preserves the existing queue. It can leave incomplete lifecycles; choose it only when the caller can recover. Expiry/session invalidation still apply. No queued event is promoted ahead of another, no persistent backlog is created, and no completion can be guaranteed under overload. Drops are reported without payloads; a firmware session that was already started may require explicit cleanup or a fresh lifecycle after loss.

## Serial/reconnect and graceful shutdown

The port opens at115200 with nonblocking reads, a configurable write timeout, POSIX exclusive locking, and a2.5-second startup settling interval by default. Opening CDC can reset the board. Disconnect/open failure retries after the configured delay while expiring pending data. After each successful open, send a standalone newline to terminate any partial JSON left in the device input buffer. It may cause one malformed-line counter increment after a broken write, then restores framing.

Writes loop over partial positive counts within a monotonic deadline. A zero/invalid count, timeout or exception makes delivery ambiguous: the failed event is dropped without automatic retransmission, and its queued session suffix is invalidated. Reconnect then resumes independent pending sessions. No event ID or sequence is regenerated merely on reconnect. We do not call an indefinitely blocking serial drain/flush operation or read nonexistent firmware acknowledgements.

A full write can still be lost before reaching firmware, or can reach firmware without any host evidence. A failed write can also already have delivered an event. Deduplication is the unchanged bounded32-event firmware window, not exactly-once delivery. If reconnect resets the board, firmware loses all entity/dedup state: existing descendants may be rejected even if the host queue is intact. Start a fresh session lifecycle; automatic state replay is intentionally not claimed safe without acknowledgements. USB reset/reconnect recovery therefore needs owner physical review.

SIGINT/SIGTERM stops accepting clients, closes/cancels handlers, signals the worker, lets an in-progress bounded serial write finish/fail, closes the port and drops remaining queued records with counters. It does not send invented completion events or wait indefinitely to drain an offline backlog.

## Generic hook forwarder

The Python function `collector.forwarder.forward(metadata)` and `python -m collector send` accept one already-sanitized normalized event. They validate locally, connect once, send once and close, with a250ms shared connect/write deadline and no retries. The library function accepts a positive finite timeout up to1 second and numeric loopback addresses only, avoiding unbounded DNS lookup in the hook path. Failure returns a nonzero CLI status (the function raises a local validation/socket error). Future adapters can catch that failure so it never blocks agent activity for an extended period. Reading the supplied stdin line requires the caller to provide a complete line or EOF; this input wait is separate from network timeout. No real Claude Code or Codex hooks are configured at M06.

## Validation and troubleshooting

```sh
python -m unittest discover -s test/python -v
```

Tests use real ephemeral loopback sockets and mocked serial, plus the actual approved C++ parser for collector-normalized synthetic scenarios when its dependencies are installed. They cover identifiers/sequence/dedup keys, privacy, UTF-8 byte limits, concurrent/fragmented/malformed input, idle/oversize limits, queue loss/age, partial/stalled/timed writes, disconnect/reconnect, ambiguous delivery, dry run, SIGTERM, simulator TCP without pyserial, and both visual scenarios. They do not prove physical USB throughput or LCD acceptance.

For physical end-to-end review, leave the approved SERIAL firmware installed, list/select the actual port, start the collector, run galaxy-validation over TCP, and compare the LCD plus optional debug acceptance counters. Confirm the scenarios look as approved, then test disconnect/reconnect deliberately with fresh session lifecycles. No firmware upload is necessary for host-only M06.

If bind fails, choose an unused TCP port. If serial connect repeatedly fails, confirm pyserial is installed, the board/port is present and other serial owners are closed. If TCP succeeds but the LCD does not react, inspect queue drops, startup settling and firmware SERIAL mode/debug rejection counts; host write logs are not acceptance. If a manual simulator pauses past the idle timeout, increase that timeout or reconnect with fresh IDs. Stopping the collector preserves the physically approved firmware and artwork.

## M06 validation results

The complete Python suite passes25 tests (including the existing seven simulator tests), with no skips in this environment. It uses real loopback TCP and mocked serial, plus the actual native firmware parser. Collector-normalized visual-validation and galaxy-validation produce45/45 accepted lines, zero invalid events and zero EventEngine rejections. All three existing native suites pass again. CLI help and single-event dry-run checks pass.

`git diff abda943 -- src include platformio.ini` is empty: no approved firmware/config change and no rebuild or upload was needed for M06. Physical collector→USB→LCD, reset/reconnect recovery and sustained throughput still need owner review. MCU cadence, sprite allocation and quantitative flicker remain unmeasured.

## M07 optional observer

M06 end-to-end approval is owner-confirmed. M07 now provides optional Claude Code hooks; none are installed automatically. The additive forward_batch API accepts at most32 normalized events on one loopback connection with one short deadline, so structural initialization precedes its dependent event within the same TCP stream. Existing forward(event), queue, serial ownership and firmware behavior remain unchanged. See CLAUDE_CODE_INTEGRATION.md for privacy, ordering limitations and explicit installation/removal.

## M07 rapid-event accounting update

Collector.accounting() returns numeric collector/queue totals, queue depth and firmware_ack=false. Normalization, enqueue and USB-write totals are counted separately by verified event type. Add --diagnostics-interval 5 to collector run for periodic safe snapshots (0 disables); shutdown also logs a snapshot. Queue suffix/overflow/expiry counts are separate operations and can overlap. USB success is not parser/EventEngine acceptance. See EVENT_VISUAL_COVERAGE.md for comparison against firmware and hook counters.

## Antigravity provider adapter

The host provider layer now includes `integrations/antigravity/` alongside Claude Code and Codex. Its native hook worker calls the existing `collector.forwarder.forward_batch` path through the established hook transaction helper; it never opens serial. Sanitized events from all three providers share the bounded collector queue and the unchanged M05 parser/EventEngine capacities. A failed or ambiguous TCP send may drop a record, and a successful host write does not prove firmware acceptance. See [ANTIGRAVITY_INTEGRATION.md](ANTIGRAVITY_INTEGRATION.md) for native schema, privacy, lifecycle mapping and runtime limits.
