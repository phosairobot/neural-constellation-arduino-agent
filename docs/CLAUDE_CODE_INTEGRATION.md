# M07 Claude Code observational adapter

M06 is owner-approved end to end at `01a4735`; approved appearance reference is `abda943`. The owner reports physically testing the corrected Claude Code integration at `5619be4` and that it appears to work correctly. M07 is COMPLETED. Unverified stress and performance limits are listed below. M08 remains implemented and separately pending real Codex validation. See [rapid-event findings and counters](EVENT_VISUAL_COVERAGE.md).

## Simple installer (recommended)

Use the root `install-hooks.sh` menu or the exact commands in [README.md](../README.md#claude-code-hooks). It calls this existing M07 editor; merge/removal is not reimplemented. `--project PATH`, `--global`, `--dry-run`, `--uninstall` and `--status` are supported. Mutating actions always preview and request confirmation; there is deliberately no --yes bypass. Without interactive stdin, use --dry-run/status or explicitly supply a confirmation yourself. Normal cancellation writes nothing.

The editor now backs up the previous bytes before atomic replacement, mode0600 with a unique UTC filename, even when called through the low-level interface. A new file has an empty-object backup. Idempotent edits create no new backups. JSON/type/symlink errors fail without replacing configuration. A multi-file project uninstall previews/confirms both local/shared files and backs up each changed file; it is not an all-or-nothing transaction across files. Inspect status and retry if a later file fails. Never commit backups containing unrelated private settings.

Scope policy is implemented by our callbacks, not assumed from Claude's list merging: updated project-local hooks win over global hooks in that project. Shared/local marked hooks are both visible in status; installing local hooks while shared hooks remain is refused, with an explicit project uninstall/migration path that preserves unrelated entries. The global callback detects an existing legacy project hook and skips itself. A guarded project callback defers to legacy global hooks that cannot suppress themselves; update --global to switch to normal project precedence. Legacy duplicate installs in multiple old unguarded scopes must be explicitly cleaned up/upgraded; status reports them, and this utility does not silently edit another scope. Arbitrary external/manual configurations cannot be certified automatically.

Generated commands contain scope and settings paths. The hook reads `cwd` solely for bounded configuration discovery (ancestor settings, plus a git worktree lookup with a50ms timeout); it never forwards, logs or persists that path. The default user settings path is excluded from project candidates, including when CLAUDE_CONFIG_DIR selects a different user directory. Without a discoverable cwd, a configured global scope is the sole fallback; project-only callbacks still work. Missing own marked entries suppress stale callbacks after uninstall. Malformed scope configuration fails open by dropping telemetry, never blocking Claude.

All new script installs share the current user's private adapter state directory `~/.local/state/neural-constellation-claude`. This preserves correlation when the winning scope changes; session IDs still separate projects/Claude processes. Existing legacy state remains untouched. Stop/restart the affected Claude sessions after configuration changes to avoid cached legacy handlers, and test the actual LCD path when reviewing or reinstalling the integration.

For project selection, relative paths are based on the directory from which the shell script was called, not the Neural Constellation repository. In a git repository it resolves the root, using the main checkout's local settings location for worktrees. Status prints the resolved settings paths; check them before confirming. The executable/script paths remain absolute, including through script symlinks and spaces. NC_PYTHON is an optional interpreter-selection configuration, never activity metadata.

Official configuration scopes were rechecked against [Claude settings documentation](https://code.claude.com/docs/en/settings). Project local is `.claude/settings.local.json`; shared project is `.claude/settings.json`; user scope is `~/.claude/settings.json` (or CLAUDE_CONFIG_DIR). The old low-level examples below are retained for advanced use; do not install unguarded hooks into overlapping scopes. Prefer the wrapper for new installations.

## Verified sources and version

Research date:2026-12-24. Installed CLI: `/Users/francescoazzola/.local/bin/claude`, version2.1.353. The implementation targets that version's documented schema; earlier versions are not certified. Recheck after upgrades.

Official references: [hook input/events and async execution](https://code.claude.com/docs/en/hooks), [settings locations](https://code.claude.com/docs/en/settings), [tool names/availability](https://code.claude.com/docs/en/tools-reference). Command hooks receive JSON on stdin. Common correlation fields include session_id, optional prompt_id and agent_id; tool hooks add tool_use_id/tool_name. Project-local `.claude/settings.local.json`, shared `.claude/settings.json`, and user `~/.claude/settings.json` are supported scopes. Async command hooks run without holding up Claude. Async teardown can cancel unfinished callbacks. No hook reveals hidden model reasoning.

## Adapter mapping (implementation policy)

| Verified hook      | Normalized operation                                     |
| ------------------ | -------------------------------------------------------- |
| SessionStart       | Ensure session_start and structural main agent_start     |
| UserPromptSubmit   | Ensure current main agent; prompt_received               |
| PreToolUse         | Ensure actor; tool_start                                 |
| PostToolUse        | tool_complete for a previously observed matching start   |
| PostToolUseFailure | tool_error for a matching start                          |
| SubagentStart      | Connected agent_start branch                             |
| SubagentStop       | agent_complete for known branch                          |
| Stop               | agent_complete for known main turn; session remains open |
| StopFailure        | agent_error for the known main turn                      |
| SessionEnd         | Complete known agents, then session_complete             |

Provider is always `claude-code`. Starts created solely to satisfy the firmware hierarchy are structural initialization, not invented tool/model observations. Tools are never synthesized from a completion alone. The payload allowlist is hook_event_name, session_id, prompt_id, agent_id, tool_use_id, tool_name. Required: supported hook plus session_id; PreToolUse also requires tool_use_id/tool_name, SubagentStart requires agent_id. Terminal tool hooks need tool_use_id to resolve an existing record. Other official fields are deliberately ignored, including source/reason, agent_type, transcripts, model output and error text.

Classification policy: Read/WebFetch→read; Write→write; Edit/NotebookEdit and legacy MultiEdit→edit; Bash/PowerShell→shell; Grep/Glob/WebSearch→search. Unknown names (including unspecified MCP tools and Agent itself)→other. No tool arguments or output are examined. Permission denial/cancellation need not produce a matching tool failure hook; any leftover record is cleared when its agent/session ends. SubagentStop is not interpreted as success/failure of hidden reasoning. There is no inferred model-start/end, nested-parent field, or reliable universal cancellation/completion signal beyond the subscribed callbacks.

## Correlation, ordering and bounded state

Identifiers use the first128 bits (32 lowercase hex characters) of SHA-256 over domain-separated canonical JSON tuples. This is an explicit opaque mapping, not truncation of provider text. Session, subagent, tool, wire-session generation, main-turn generation and event namespaces are separate. Raw provider identifiers can be up to512 characters; oversized/malformed metadata is dropped. Distinct session IDs stay independent; concurrent processes resuming the same provider session share one correlation namespace, not independent LCD sessions.

A small private metadata file connects separate hook invocations. It contains only opaque IDs, counters, tool categories and closed/active flags, never raw payloads or provider names beyond the fixed normalized provider. Limits:64 session records (at most4 open),12 active agents and16 active tools globally,64 recent hook fingerprints per session,262144-byte state read cap. Closed records are reclaimed before new records; at capacity the hook drops telemetry. Existing collector/firmware may still reject events, including contention with other providers, because no ACK exists.

A new main turn after Stop gets a fresh main-agent ID while retaining its session. prompt_id supports duplicate suppression and rejection of late callbacks from an older main turn. Without prompt_id, repeated prompt deliveries cannot be distinguished without reading content, so they receive fresh event IDs. Duplicate protection is bounded; it is not exactly-once delivery. Resuming an already-open session preserves its graph identity; reopening after a recorded SessionEnd creates a new wire-session generation to avoid firmware duplicate-ID reuse. Repeated same-agent resumes within the same prompt can be indistinguishable from duplicated callbacks and may be suppressed.

Subagent identity comes from agent_id. The verified payload does not provide an unambiguous immediate parent for every nested spawn: branches attach to the main agent rather than guessing nested ancestry from tool arguments. Observed tool hooks with an unregistered agent_id can structurally initialize that branch. Tools are matched by session, actor and tool_use_id. A terminal callback arriving before its tool/subagent start is retained as opaque metadata in a32-entry/5s reconciliation map. Only a matching observed real start emits start then terminal; expiration/capacity is counted, and an unmatched terminal never invents activity. Unsupported/missing metadata is silently dropped.

Hooks run asynchronously and can race: M07 state uses a bounded750ms advisory-lock retry in its async callback. Exhaustion drops/counts that callback; arrival order cannot be assumed causal. Numeric diagnostics use a separate short-lived lock and remain best effort. State is committed atomically only after the ordered normalized batch is written to TCP. The additive `collector.forwarder.forward_batch` interface sends at most32 events on one connection with one150ms network deadline, preserving dependencies inside initialization/cleanup batches. The existing single-event forwarder, collector service and firmware are unchanged in behavior.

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

At the initial M07 adapter implementation, the approved firmware/configuration remained unchanged and collector baseline `01a4735` was preserved; that snapshot predates the corrective changes in `5619be4`. The ordered batch forwarder kept the original single-event API. The owner-reported physical validation now covers the corrected baseline; M08 remains separately pending real Codex validation.

## Hook utility validation results

Complete Python suite:45 tests PASS, no skips. This includes the existing collector/adapter tests and actual M05 parser compatibility (58 accepted fixture/scenario events), plus temporary-only installer tests for confirmation, exact-byte private backups, idempotence, backup failure preservation/cleanup, removal, scope overlap/legacy handling, stale callbacks, custom configuration directories, relative/space/symlink paths, Python resolution and git worktree locations. `bash -n install-hooks.sh` and `git diff --check` pass.

Historical installer validation used temporary configurations only; no active owner configuration was changed. This predates M08 and the M07 correction at `5619be4`. M07 is completed on the owner report recorded above; M08 remains pending real Codex validation. Quantitative performance and reconnect stress remain unverified.

## M08 gate exception

Owner authorized Codex M08 before M07 physical validation; the later M07 owner report now marks M07 completed. Its default lifecycle, identifiers, installer commands, private state and forwarder behavior are preserved; reusable editor/state functions now accept explicit Codex parameters. `--provider claude` remains the default; `--provider both` makes separate confirmed changes. Codex installation/removal does not remove Claude markers or settings.

## Rapid-event corrective validation (current)

Owner report (2026-12-24): the corrected integration at `5619be4` was physically tested and appears to work correctly. M07 is COMPLETED against its documented acceptance criteria. The report is positive physical validation of the corrected path; it does not establish untested stress or performance results.60 Python tests and three existing native suites pass. A timed actual-parser harness accepts349/349 mixed burst events; the interleaved provider regression remains71/71. Protecting the3s minimum can explicitly reject starts when all40 graph nodes are active/young: no capacity or graphic tuning was increased to mask that limit. Use EVENT_VISUAL_COVERAGE.md for every-event effect expectations, diagnostic commands, counters, build sizes and physical retest. The owner-reported test did exercise the real Claude integration and display path. The implementation task itself did not upload firmware.
a
