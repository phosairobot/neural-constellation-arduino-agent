# M07 Claude Code observational adapter

M06 is owner-approved end to end at `01a4735`; visual/firmware baseline is `abda943`. M07 implementation and sanitized automated validation do not establish real Claude→collector→USB→LCD approval. No active Claude settings have been changed and no firmware uploaded. M08 is not started.

## Verified sources and version

Research date:2026-12-24. Installed CLI: `/Users/francescoazzola/.local/bin/claude`, version2.1.353. The implementation targets that version's documented schema; earlier versions are not certified. Recheck after upgrades.

Official references: [hook input/events and async execution](https://code.claude.com/docs/en/hooks), [settings locations](https://code.claude.com/docs/en/settings), [tool names/availability](https://code.claude.com/docs/en/tools-reference). Command hooks receive JSON on stdin. Common correlation fields include session_id, optional prompt_id and agent_id; tool hooks add tool_use_id/tool_name. Project-local `.claude/settings.local.json`, shared `.claude/settings.json`, and user `~/.claude/settings.json` are supported scopes. Async command hooks run without holding up Claude. Async teardown can cancel unfinished callbacks. No hook reveals hidden model reasoning.

## Adapter mapping (implementation policy)

| Verified hook | Normalized operation |
|---|---|
| SessionStart | Ensure session_start and structural main agent_start |
| UserPromptSubmit | Ensure current main agent; prompt_received |
| PreToolUse | Ensure actor; tool_start |
| PostToolUse | tool_complete for a previously observed matching start |
| PostToolUseFailure | tool_error for a matching start |
| SubagentStart | Connected agent_start branch |
| SubagentStop | agent_complete for known branch |
| Stop | agent_complete for known main turn; session remains open |
| StopFailure | agent_error for the known main turn |
| SessionEnd | Complete known agents, then session_complete |

Provider is always `claude-code`. Starts created solely to satisfy the firmware hierarchy are structural initialization, not invented tool/model observations. Tools are never synthesized from a completion alone. The payload allowlist is hook_event_name, session_id, prompt_id, agent_id, tool_use_id, tool_name. Required: supported hook plus session_id; PreToolUse also requires tool_use_id/tool_name, SubagentStart requires agent_id. Terminal tool hooks need tool_use_id to resolve an existing record. Other official fields are deliberately ignored, including source/reason, agent_type, transcripts, model output and error text.

Classification policy: Read/WebFetch→read; Write→write; Edit/NotebookEdit and legacy MultiEdit→edit; Bash/PowerShell→shell; Grep/Glob/WebSearch→search. Unknown names (including unspecified MCP tools and Agent itself)→other. No tool arguments or output are examined. Permission denial/cancellation need not produce a matching tool failure hook; any leftover record is cleared when its agent/session ends. SubagentStop is not interpreted as success/failure of hidden reasoning. There is no inferred model-start/end, nested-parent field, or reliable universal cancellation/completion signal beyond the subscribed callbacks.

## Correlation, ordering and bounded state

Identifiers use the first128 bits (32 lowercase hex characters) of SHA-256 over domain-separated canonical JSON tuples. This is an explicit opaque mapping, not truncation of provider text. Session, subagent, tool, wire-session generation, main-turn generation and event namespaces are separate. Raw provider identifiers can be up to512 characters; oversized/malformed metadata is dropped. Distinct session IDs stay independent; concurrent processes resuming the same provider session share one correlation namespace, not independent LCD sessions.

A small private metadata file connects separate hook invocations. It contains only opaque IDs, counters, tool categories and closed/active flags, never raw payloads or provider names beyond the fixed normalized provider. Limits:64 session records (at most4 open),12 active agents and16 active tools globally,64 recent hook fingerprints per session,262144-byte state read cap. Closed records are reclaimed before new records; at capacity the hook drops telemetry. Existing collector/firmware may still reject events, including contention with other providers, because no ACK exists.

A new main turn after Stop gets a fresh main-agent ID while retaining its session. prompt_id supports duplicate suppression and rejection of late callbacks from an older main turn. Without prompt_id, repeated prompt deliveries cannot be distinguished without reading content, so they receive fresh event IDs. Duplicate protection is bounded; it is not exactly-once delivery. Resuming an already-open session preserves its graph identity; reopening after a recorded SessionEnd creates a new wire-session generation to avoid firmware duplicate-ID reuse. Repeated same-agent resumes within the same prompt can be indistinguishable from duplicated callbacks and may be suppressed.

Subagent identity comes from agent_id. The verified payload does not provide an unambiguous immediate parent for every nested spawn: branches attach to the main agent rather than guessing nested ancestry from tool arguments. Observed tool hooks with an unregistered agent_id can structurally initialize that branch. Tools are matched by session, actor and tool_use_id. A terminal tool callback arriving before its start is dropped and remembered within the bounded fingerprint window so a late start does not create an orphan. Unsupported/missing metadata is silently dropped.

Hooks run asynchronously and can race: state uses a nonwaiting advisory file lock. A busy state file drops that callback instead of waiting; arrival order cannot be assumed causal. State is committed atomically only after the ordered normalized batch is written to TCP. The additive `collector.forwarder.forward_batch` interface sends at most32 events on one connection with one150ms network deadline, preserving dependencies inside initialization/cleanup batches. The existing single-event forwarder, collector service and firmware are unchanged in behavior.

Collector failure or partial TCP delivery remains ambiguous; no blocking retry/replay is attempted. State is not advanced after a failed send. Subsequent structural initialization can consequently be rejected as a duplicate while later activity proceeds. For clean recovery after lost hooks, firmware reset or missing SessionEnd, use a fresh Claude session and a running collector. Do not clear active adapter state casually: it is not an authoritative firmware-state reconstruction mechanism. Four abandoned open sessions can exhaust the local session cap; after ending/resetting the associated visible activity, use a fresh private state directory for the next validation. No real-time age/throughput or stress guarantees are claimed.

## Privacy and execution behavior

Raw hook JSON exists only in transient process memory while parsed, with a1MiB input cap and150ms stdin deadline. It is never logged, persisted or sent to TCP. No transcripts, files, prompt text, responses, tool_input/output, commands, environment variables, credentials or provider error messages are inspected for mapping. Generated normalized metadata is validated again by the collector. Allowed IDs should themselves be opaque provider identifiers; hashing is not permission to collect additional content.

The executable is silent and exits0 even on failure. Installed command output is also redirected to `/dev/null`. It emits no permission decisions, rewritten input, context, prompts, tool results or instructions. The adapter never opens serial; the collector remains the owner. Normalized batch sends use numeric loopback only. State files are mode0600 under a private directory; local filesystem/process latency is not a hard real-time guarantee, but async hooks do not suspend Claude operations. Noninteractive Claude teardown can drop final callbacks.

## Preview, installation and removal

These commands are provided for an explicit owner installation decision. Only temporary settings were modified during tests; the owner's active Claude settings remain untouched. Use macOS/Linux Python3.11+ (the hook itself needs only standard-library dependencies); installation reuses the repository/venv from COLLECTOR.md.

From the repository root, preview project-local settings:

```sh
source .venv/bin/activate
python -m integrations.claude_code install --settings "$PWD/.claude/settings.local.json" --state-dir "$PWD/.neural-constellation-state"
```

Preview prints only the generated managed command/action, never unrelated existing settings. It writes nothing. The command contains absolute executable/script/state paths and only async command entries. Review it, then apply manually when approved:

```sh
python -m integrations.claude_code install --settings "$PWD/.claude/settings.local.json" --state-dir "$PWD/.neural-constellation-state" --apply
```

Use `--python /absolute/path/to/python` if the intended interpreter differs, and `--host 127.0.0.1 --port 8766` if the collector uses another port. Do not move the repo/interpreter without regenerating the entries. Existing settings/hooks are retained; repeated installation replaces only our marked handlers without duplicates. Mixed groups retain unrelated handlers. Malformed structures abort rather than overwrite; a read-before-replace comparison aborts if the settings changed during editing. Atomic replacement preserves existing file mode. The script does not merge managed organization policy or grant permissions.

Removal preview and apply:

```sh
python -m integrations.claude_code remove --settings "$PWD/.claude/settings.local.json" --state-dir "$PWD/.neural-constellation-state"
python -m integrations.claude_code remove --settings "$PWD/.claude/settings.local.json" --state-dir "$PWD/.neural-constellation-state" --apply
```

Only command handlers ending with the reserved `# neural-constellation:claude-code:v1` marker are removed. State remains private on disk for deliberate recovery; it contains no raw payload. The settings file is not deleted. The marker is reserved for these hooks, not arbitrary user handlers.

Optional user-level scope (choose this OR project scope to avoid double observation):

```sh
python -m integrations.claude_code install --settings "$HOME/.claude/settings.json" --state-dir "$HOME/.local/state/neural-constellation-claude"
# Add --apply only after reviewing and deciding to change user settings.
```

Use the same path pair with `remove` for removal. No installer is run automatically by importing the package. Changes to active settings require the owner's explicit approval; this implementation task does not install them.

## Exact manual validation procedure

1. Keep the approved SERIAL firmware installed. In terminal1, from the repository root:

```sh
source .venv/bin/activate
python -m collector ports
python -m collector run --serial-port /dev/cu.usbmodemXXXX
```

2. In terminal2 create a disposable task folder, then preview and deliberately install project-local hooks into it (run installer commands while still in this repository):

```sh
DEMO_PROJECT=/tmp/neural-constellation-claude-demo
mkdir -p "$DEMO_PROJECT"
printf '%s\n' '# Demo' 'TODO: add a tiny calculator' > "$DEMO_PROJECT/README.md"
python -m integrations.claude_code install --settings "$DEMO_PROJECT/.claude/settings.local.json" --state-dir "$DEMO_PROJECT/.neural-constellation-state"
# When approved:
python -m integrations.claude_code install --settings "$DEMO_PROJECT/.claude/settings.local.json" --state-dir "$DEMO_PROJECT/.neural-constellation-state" --apply
cd "$DEMO_PROJECT"
claude
```

3. Review the normal Claude trust/configuration interface. Ask: “In this disposable folder, read README.md, find TODO using an available search tool, create a tiny Python calculator, edit it to add subtraction, and run a harmless test with the shell.” Review its ordinary permission prompts normally; this integration grants nothing. Observe violet activity, category satellites and moving links/packets. Grep/Glob availability varies; a search executed through Bash is correctly shell-colored, not reclassified by examining its command. If the named search tools are unavailable, verify search color with the existing simulator; do not claim a real search hook occurred.

4. Ask: “Use an available Agent subagent to independently read and review only the demo calculator, then report back.” Observe a magenta branch and completion if those hooks are delivered. Do not infer hidden reasoning or force unsafe tool permissions. Exit the session normally; review completion/memory/fade. Optionally compare SERIAL-debug accepted counters, but host writes are not ACKs.

5. Back in the repository terminal, preview/remove using the same DEMO_PROJECT settings/state paths above. Restart Claude without these hooks and stop the collector with Ctrl+C. Optional user-level integration remains a separate explicit choice.

Real activity is not considered validated until the owner confirms this path. No real Claude development task was executed by the implementation agent.

## Tests and troubleshooting

Run `python3 -m unittest discover -s test/python -v`. Sanitized fixtures cover mapping, content exclusion, IDs across invocations, bounded dedup, resume, actor/tool relationships, failures, unavailable collectors and settings merge/removal in temporary directories. The native compatibility test feeds adapter-normalized fixture events through actual approved SerialProtocol.cpp. Existing Python/native suites remain required.

If nothing appears: first verify collector scenario TCP behavior, installed absolute command paths, state-directory writability, actual hook availability and normal Claude workspace trust. This adapter intentionally prints no raw debug payload. Missing callback/order/lock drops are telemetry loss, not agent failure. Never enable raw stdin logging or read transcripts to debug it. When a collector/board resets, fresh correlated session lifecycles are safer than replay. Large outputs, short noninteractive sessions and overloaded concurrent hooks can lose observations. Final physical approval, latency, throughput and reconnect stress remain pending.

## M07 validation results

Complete Python suite:35 tests PASS, no skips. All three existing native suites PASS. Native contract coverage now includes45 collector scenario lines plus13 Claude-adapter fixture events, with all58 accepted by the actual M05 parser and no invalid/EventEngine rejections. Fixtures are sanitized; this is not a real Claude hook session or hardware validation. Settings --apply tests used temporary directories only. CLI help, silent unavailable-collector behavior, configuration preview/idempotence/removal, lock/capacity policies and whitespace checks passed.

Approved firmware/configuration remains unchanged (`git diff abda943 -- src include platformio.ini` is empty). Collector baseline01a4735 remains preserved; only an additive ordered batch forwarder was needed, with its original single-event API untouched. No upload or active hook installation. M07 physical approval is pending; M08 is not started.
