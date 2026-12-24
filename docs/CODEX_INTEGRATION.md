# M08 OpenAI Codex observational integration

M01–M07 are completed. The owner now reports that real Codex activity produced visible LCD states. The owner did not identify the client surface or version, so this is recorded as an integrated Codex activity result without attributing it to a particular CLI, IDE or desktop build. Concurrent-provider, multi-agent and runtime-performance checks remain unverified. No active Codex/Claude settings were changed by M09 work.

## Research and compatibility

Checked2026-12-24: installed CLI `codex-cli 0.180.0`; its `features list` reports hooks stable/enabled. VS Code extension `openai.chatgpt26.1117.31558` bundles `0.171.0-alpha.13`, also reporting hooks stable/enabled. Desktop version was not identified at `/Applications/Codex.app`; this does not establish that no desktop client exists elsewhere. No real model task or hook installation was run during research. Inspecting CLI help/schema generation starts no conversation.

Official sources:

- [Codex hooks](https://learn.chatgpt.com/docs/hooks): supported lifecycle/tool callbacks, JSON stdin, asynchronous handlers, source discovery and trust review.
- [Release0.180 hook serialization](https://github.com/openai/codex/tree/rust-v0.180.0/codex-rs/hooks/src/events) and [runtime](https://github.com/openai/codex/blob/rust-v0.180.0/codex-rs/core/src/hook_runtime.rs): pinned field construction, optional subagent metadata and empty-output success behavior.
- [Configuration reference](https://learn.chatgpt.com/docs/config-file/config-reference): local/cloud scope distinctions and notify configuration.
- [App-server](https://learn.chatgpt.com/docs/app-server), [SDK](https://learn.chatgpt.com/docs/codex-sdk), [exec JSON](https://learn.chatgpt.com/docs/non-interactive-mode): alternative controlled-client/event interfaces.

Native hooks are selected. Files are trusted-project `.codex/hooks.json` and user `$CODEX_HOME/hooks.json` (default `~/.codex/hooks.json`). Hook sources merge, so callback guards handle overlap. Codex requires normal hook trust review. `SessionEnd` is synchronous even with async enabled. Tool callbacks expose names/IDs; completion is not a uniform success flag. Hosted WebSearch lacks this tool-hook path. These capabilities are release-dependent; hooks do not reveal hidden reasoning.

| Surface | M08 compatibility and boundary |
|---|---|
| Normal interactive CLI0.180.0 | Primary supported target: native hooks observe the normal trusted/reloaded workflow, not a wrapper client. The owner-reported LCD test did not specify whether this surface/version was used. |
| Desktop, local orchestration | Current official docs expose hook review UI; the local compatible harness can load hooks. Installed desktop build was not verified. Restart/review hooks and confirm on that build; no claim that an already-running session was observed. |
| VS Code extension26.1117.31558 | Bundled0.171.0-alpha.13 has hook capability, but its payload/runtime behavior was not certified against0.180. Treat as conditional/experimental pending real validation. Other IDE versions are not certified. |
| Programmatic local exec/SDK/app-server | Can use hooks when that launched/resumed harness loads/trusts them. The adapter does not launch sessions. JSON streams/SDK are useful for clients you own, not assumed taps into arbitrary existing interactive sessions. |
| Cloud/remote orchestration | Local command-hook coverage is not guaranteed; cloud orchestration does not support these local-config command hooks. No remote observer is implemented. |

App-server provides client event subscriptions and thread control, but no universal passive tap across every app/IDE/server was demonstrated. SDK/exec would shift the user to sessions controlled by a custom client if used as the primary mechanism, so neither is required. Legacy notify is a turn-complete notification with content-bearing fields; it is not used or reconfigured. No transcript/database/log scraping, hidden app sockets or undocumented APIs are used.

## Event and tool mapping (adapter policy)

| Hook | Required metadata | Normalized operation / visible effect |
|---|---|---|
| SessionStart | session_id | Structural session_start + main agent_start: cyan marker, violet focus |
| UserPromptSubmit | session_id; turn_id when supplied | Structural main turn as needed; prompt_received violet pulse |
| PreToolUse | session_id, tool_use_id, tool_name; optional turn_id/agent_id | Connected tool_start satellite/packet |
| PostToolUse | session_id, matching tool_use_id/actor | tool_complete: white completion ring then semantic memory; means execution returned, not verified success |
| SubagentStart | session_id, agent_id | Connected agent_start, magenta branch |
| SubagentStop | session_id, known agent_id | agent_complete for that branch |
| Stop | session_id, turn_id when supplied | Complete known main agent; session remains |
| Interrupt | session_id, turn_id when supplied | Complete the known interrupted main turn, without pretending an error |
| SessionEnd | session_id | Agent cleanup then session_complete with slow visual memory/fade |

Only provider `codex` and existing M05 event names are emitted. Codex has no subscribed `PostToolUseFailure`/`StopFailure` equivalent here. Shell exit status and arbitrary result text are intentionally not inspected: tool_error and agent_error are unavailable from this implementation. A failed model request may be retried, so it is not falsely mapped to final agent failure. No model-start or hidden-reasoning events are invented.

Classification reads only canonical `tool_name`: Bash→shell; apply_patch→edit; every other local function/MCP tool→other. The patch body is not examined to distinguish file creation/write from edit. Shell read/search commands remain shell; hosted search does not create fictitious search activity. Read/search/write-specific telemetry therefore remains unavailable unless a future separately verified structured tool mapping is added. Ordinary spawn_agent tool calls are still tools (other); only actual SubagentStart callbacks create agent branches.

## Identity, parallelism and state

The dedicated adapter sanitizes exactly hook_event_name, session_id, turn_id, optional agent_id, tool_use_id and tool_name. Null optional values are omitted; non-string/empty/over512-character allowlisted fields reject the callback. Other payload fields are ignored. turn_id maps to the lifecycle core's prompt/turn token; no prompt text is read.

M07's bounded lifecycle/state implementation is reused with provider/domain `codex` and a separate category map. Its default Claude behavior and identifiers are unchanged. Domain-separated opaque SHA-256 mappings produce32-character ASCII IDs; even identical raw Claude/Codex session/agent/tool IDs cannot alias their normalized namespace. Stable event fingerprints suppress bounded duplicates. Distinct Codex sessions remain independent; resumes of open sessions preserve identity, while a recorded closed session gets a new wire generation.

Release0.180 serializes agent_id/type context for normal hooks inside spawned subagents. The adapter uses only agent_id; lifecycle callbacks use the parent session namespace. No reliable immediate nested-parent field is used, so observed branches attach to the main agent rather than guessing ancestry or treating parent_tool_use_id as an agent. Older IDE harnesses lacking those fields cannot be assumed to correlate child tools correctly. Concurrent tool IDs stay distinct and terminals must match an observed start. Unexpected terminals are dropped, not converted into invented tool starts. Async callbacks can arrive out of order or be dropped under lock contention.

The shared state manager is invoked with a Codex processor and a separate user directory `~/.local/state/neural-constellation-codex`. It stores opaque IDs/categories/counters only, mode0600, with the same64-session/4-open/12-agent/16-tool/64-fingerprint and262144-byte limits as M07. It takes a nonwaiting lock, commits after TCP write and never opens USB. Ordered batches reuse collector.forwarder.forward_batch, maximum32 events/150ms deadline. The collector/firmware remain authoritative; TCP is not an ACK. Cross-provider combined loads still share firmware's4 sessions/12 agents/16 tools and40 operational node slots. Adapter-local caps do not reserve cross-provider quotas; excessive combined activity can be rejected safely by firmware. Use one session per provider for the first physical test.

No prompt, response, reasoning, source, paths, command text, arguments, results, errors, credentials, complete payload or environment data is transmitted/logged/persisted. Raw input is transient with the existing1MiB/150ms stdin limits. cwd is used only to discover configuration scope, never event classification or storage. State and configuration paths are user-selected installation data.

## Non-intrusive shutdown and limitations

Normal callbacks run async, return0 and print nothing; release0.180 accepts empty successful output, including Stop. No permission decisions, rewritten prompts/tools, approval-policy changes, instructions or result modifications are returned. The collector remains the sole serial owner.

For SessionEnd, the command reads/sanitizes bounded metadata and starts a detached worker with only that sanitized JSON on stdin. The synchronous callback does not wait for collector/network delivery. The worker uses the same bounded network/state path. OS/process startup and local file operations are not hard real-time guarantees; shutdown can still lose callbacks. Model operations are never retried, blocked or controlled by this telemetry code. Missing collector/ambiguous TCP delivery drops observation; no raw payload debug file or blind replay is created. After reset/loss, use fresh session lifecycles as documented for M06/M07.

## Installation/status/removal

From this repository, with the collector environment available:

```sh
./install-hooks.sh --provider codex --project "$PWD" --dry-run
./install-hooks.sh --provider codex --project "$PWD"
./install-hooks.sh --provider codex --project "$PWD" --status
./install-hooks.sh --provider codex --project "$PWD" --uninstall
```

Global and both-provider examples:

```sh
./install-hooks.sh --provider codex --global --dry-run
./install-hooks.sh --provider codex --global
./install-hooks.sh --provider codex --global --uninstall
./install-hooks.sh --provider both --project "/absolute/project" --dry-run
./install-hooks.sh --provider both --project "/absolute/project"
./install-hooks.sh --provider claude --project "/absolute/project" --status
```

`--provider claude` preserves the old behavior and remains the default. Explicit `--provider codex`/`both` without further flags opens a seven-action scope menu. Both scopes/providers request separate confirmations; cancelling the second does not roll back an already confirmed first provider. Status/explicit selective uninstall show/recover partial choices. No --yes option is added.

The Codex backend reuses the M07 editor's merge, preview, private exact-byte backup, atomic replacement and removal implementation through injected ownership/event/command parameters. It writes only marked command handlers in hooks.json and never changes config.toml, notify, feature flags, approvals or trust. Unrelated hooks/settings and the Claude marker are preserved. Repeated unchanged installs do not rewrite or create another backup. Removal deletes only commands ending with reserved `# neural-constellation:codex:v1`. Existing inline TOML Neural entries require explicit manual migration before installation; arbitrary inline hooks remain untouched.

User directory honors CODEX_HOME; project installation is trusted-project `.codex/hooks.json`. In overlapping standalone scopes, the nearest configured project scope runs and the global callback skips it; state is shared within Codex across scopes. Removing own entries suppresses stale callbacks. Custom/managed/plugin/inline duplicates outside this utility cannot be universally certified; do not install this same observer in extra sources. Configuration lookup failure drops telemetry instead of disrupting Codex. Project trust and normal hook review remain the owner's responsibility. Never use a hook-trust bypass flag to validate this integration.

After an explicit installation decision, start or reload a trusted local session. CLI: review with `/hooks`; current desktop local harness: use its normal hook-review interface if available. Installing does not prove a running session reloaded sources, nor does it attach to an existing app-server. No active settings were changed by implementation tests; --apply was used only on temporary files.

## Manual validation

1. Keep the approved SERIAL firmware installed. Start the existing collector:

```sh
source .venv/bin/activate
python -m collector ports
python -m collector run --serial-port /dev/cu.usbmodemXXXX
```

2. In another terminal, create an owned disposable project and preview its hooks from this repository:

```sh
DEMO_PROJECT=/tmp/neural-constellation-codex-demo
mkdir -p "$DEMO_PROJECT"
printf '%s\n' '# Codex demo' 'Add a tiny calculator and test.' > "$DEMO_PROJECT/README.md"
./install-hooks.sh --provider codex --project "$DEMO_PROJECT" --dry-run
# Only after review and an explicit installation decision:
./install-hooks.sh --provider codex --project "$DEMO_PROJECT"
cd "$DEMO_PROJECT"
codex
```

3. Use normal project trust and `/hooks` review. Ask for a harmless README read, small calculator implementation/edit and shell test. Expect shell/edit/other activity; do not infer read/search from private shell strings. If multi-agent support is available, ask for a separate reviewer subagent and observe actual magenta branches. Test another independent session only within hardware capacities. Do not change permission policies to force a test.

4. Repeat in the owner's normal local desktop/IDE workflow only when its hook/version support is confirmed. No new custom client is needed. Observe prompt activity, links, packets, retained semantic memory and slow fade; optional SERIAL-debug counters distinguish accepted/rejected events. End/archive normally and allow delayed SessionEnd delivery. Host writes alone are not firmware acceptance.

5. Optionally install/validate Claude separately only when the owner can do so. M07 is completed; Codex results validate M08 independently. For a first concurrent-provider check, keep one small session per provider, distinct provider labels and bounded tool concurrency. Then remove only Codex hooks with the command above and stop the collector. The owner-reported LCD result is not expanded into claims for unreported client surfaces.

## Automated boundary

`python3 -m unittest discover -s test/python -v` covers sanitized Codex metadata, tool correlation, subagents, provider isolation, ordered concurrent TCP clients, silent collector failure, detached sanitized SessionEnd, temporary configuration preview/confirmation/backups/idempotence/selective removal, and the actual firmware parser. Native compatibility interleaves Claude/Codex fixtures with deliberately shared raw IDs. No active owner settings, private logs, hidden interfaces or USB device is accessed by these automated checks. The owner's separate integrated LCD report does not certify individual surfaces or unverified concurrent-provider, multi-agent and runtime-performance behavior.

Final automated M08 validation (2026-12-24): 54 Python tests PASS/no skips; all three then-existing native suites PASS (graph/physics, EventEngine, SerialProtocol). Actual firmware-parser compatibility accepts 71/71 interleaved scenario/provider events, zero invalid/rejected. The owner separately reports real Codex activity producing visible LCD states; exact surface/version was not specified. CLI 0.180.0, IDE 0.171.0-alpha.13, desktop, concurrent-provider, multi-agent and runtime-performance behavior are not individually certified by that report.
