# Google Antigravity integration

## Scope and compatibility

Neural Constellation observes Google Antigravity through its native command-hook mechanism. The adapter uses only documented lifecycle and tool metadata, then sends normalized events to the existing loopback Python Event Collector. It does not replace the Antigravity client, access its transcript, or open USB serial.

Official documentation consulted:

- [Antigravity Hooks](https://antigravity.google/docs/hooks/) — native schema, hook locations, supported events, payloads, response behavior and failure handling.
- [Antigravity CLI settings](https://antigravity.google/docs/settings/?app=cli) — CLI configuration context.
- [Antigravity ACP integrations](https://antigravity.google/docs/ide/extensions/acp/) — IDE clients that use the Antigravity CLI/ACP execution model.

Google documents native hooks for the Antigravity App, Antigravity CLI, standalone Antigravity IDE, and ACP-based IDE integrations. Workspace configuration is `.agents/hooks.json`; global configuration is `~/.gemini/config/hooks.json`. The CLI `/hooks` command and IDE Customizations > Hooks view expose active hooks. Workspace hooks can depend on workspace trust. This installer does not change trust or provider security settings.

No Antigravity executable or installed client version was available in the implementation environment. The implementation therefore targets the documented native schema and does not claim a tested minimum client version or runtime compatibility for an individual surface. The documentation does not establish a minimum version for this integration; validate the installed client with its hook-management UI or CLI.

The hook process uses POSIX file locking and detached subprocess behavior. The implemented runtime target is macOS/Linux; Windows execution has not been validated.

## Hook configuration

The installer adds one named hook definition, `neural-constellation-antigravity`, to the selected native `hooks.json`. It installs six command handlers. `PreToolUse` and `PostToolUse` use the documented `*` matcher. Handler commands contain absolute paths to the chosen Python interpreter and this repository, so the provider’s working directory does not determine how the script is found.

The hook command has a two-second Antigravity timeout. It reads a bounded stdin payload, allowlists metadata, appends the sanitized record to a private bounded spool, starts a detached worker and returns a neutral response. Command-hook execution itself is synchronous in the documented native model; Python startup, bounded input parsing, queue locking, enqueue and worker launch still have a small synchronous cost. Network forwarding runs in the worker with a short deadline. If enqueue or worker launch fails, the hook returns a neutral response and records only numeric local diagnostics.

The installer previews by default and requires an explicit confirmation before applying. It makes a mode-0600 backup before replacing configuration, is idempotent, and removes only entries marked for Neural Constellation. Other named hook definitions and unrelated handlers under the Neural Constellation hook name are preserved. A non-object collision at that reserved name is rejected. Project hooks take precedence over a global Neural Constellation installation for a workspace when both configurations are present, preventing duplicate forwarding.

Project install path:

```text
<project>/.agents/hooks.json
```

Global install path:

```text
~/.gemini/config/hooks.json
```

## Event mapping

| Antigravity hook | Normalized behavior |
|---|---|
| `SessionStart` | `session_start`, then primary `agent_start`; a subagent conversation joins its root session and creates a child agent. |
| `PreToolUse` | `tool_start`, with `toolCall.id` used for correlation. If lifecycle start metadata is missing, the adapter may synthesize only the structurally necessary session and primary/child agent starts. |
| `PostToolUse` | `tool_complete`; if the documented `error` field is non-empty, `tool_error`. Only error presence is retained. |
| `PreInvocation` | No prompt event. It can reopen a visual lifecycle after a completed root `Stop`, based on observed lifecycle metadata. |
| `PostInvocation` | No event. It is not treated as user input. |
| `Stop` | No close while `fullyIdle` is false. When `fullyIdle` is true, the root agent completes (or errors for `terminationReason: ERROR`) and the visual session completes. A child conversation completes its child agent only. |

The native schema does not expose a dedicated user prompt-submission event. `PreInvocation` and `PostInvocation` are model invocation boundaries, so no `prompt_received` event is fabricated. A root `Stop` can precede another execution turn in the same conversation. A fully idle root stop closes the current visual generation; later observed activity opens a new generation with opaque IDs. A non-idle stop leaves active background work represented. Child identity and root relationship use documented `conversationId` and `rootConversationId`. The native hook contract does not expose a complete nested-parent chain, so child branches attach to the root primary agent; no missing intermediate parent is inferred.

## Tool names and categories

The tool name comes only from documented `toolCall.name`. Tool arguments, paths, commands, results and query contents are ignored.

| Documented tool names | Category |
|---|---|
| `read_file` | `read` |
| `write_file` | `write` |
| `edit_file` | `edit` |
| `search_web` | `search` |
| `run_command` | `shell` |
| Other names, including MCP and collaboration tools | `other` |

An event can be dropped if a terminal callback arrives without its matching observed start. The adapter never invents a tool start. `toolCall.id` is stable between documented pre/post tool callbacks and is combined with opaque root/child identity for correlation.

## Identifiers, state and privacy

Conversation and tool-call IDs are transformed with the existing domain-separated opaque-ID helper. Root session identity is stable within a visual generation; resumed generations receive a new wire session ID. Agent and tool identities remain stable across callbacks and do not collide with Claude Code or Codex namespaces. IDs fit the firmware’s 32-character entity/event limits; provider `antigravity` is lowercase ASCII and within the 24-character limit. The adapter uses the existing normalizer and 384-byte JSON Lines protocol.

The hook reads only `hookEventName`, `conversationId`, `rootConversationId`, `toolCall.id`, `toolCall.name`, `error` presence, and the documented stop fields `fullyIdle` and enum-valued `terminationReason`. It does not read transcript files. Raw prompt, arguments, result, path, command, query, response, error message, workspace path or environment data are never queued, forwarded, logged or written to state. The raw payload exists only in process memory while the hook validates it.

The state directory defaults to `~/.local/state/neural-constellation-antigravity` and contains mode-0600 files beneath a mode-0700 directory. The private spool is limited to 64 records and 32 KiB. Queue and state lock waits are bounded. Worker dispatch preserves spool order. Failed or ambiguous sends are dropped rather than automatically retried; protocol v1 has no firmware acknowledgement. TCP/USB write success is not proof of firmware acceptance. Existing firmware session, agent, tool and graph capacities apply unchanged across providers.

## Installation and removal

Run these commands from the repository root. They do not edit the selected configuration during preview:

```sh
./install-hooks.sh --provider antigravity --project "$PWD" --dry-run
./install-hooks.sh --provider antigravity --project "$PWD"
./install-hooks.sh --provider antigravity --project "$PWD" --status
./install-hooks.sh --provider antigravity --project "$PWD" --uninstall --dry-run
./install-hooks.sh --provider antigravity --project "$PWD" --uninstall
```

Use `--global` instead of `--project "$PWD"` to preview, install, inspect or remove the global configuration. `--provider both` retains the existing Claude Code + Codex meaning. `--provider all` selects Claude Code, Codex and Antigravity.

No active Antigravity project or user settings were changed during implementation. Installation should be performed only after reviewing the preview and choosing the intended project or global scope.

## Failure behavior and troubleshooting

The hook is observational. `PreToolUse` returns `{"decision":"allow"}` to preserve normal tool permission checks. `Stop` allows the loop to remain stopped; it never asks Antigravity to continue. Invocation hooks return empty injection/termination behavior, and post-tool/session hooks return empty objects. No hook modifies arguments, permissions, prompts, tool results or model responses.

Google documents user/workspace hook execution failures as fail-open. The adapter also catches local failures and emits the event-specific neutral response when possible. Collector unavailability or invalid metadata can lose an observation, but does not intentionally block provider work. If the collector is stopped, start it with the existing serial owner before testing again. Inspect `~/.gemini/config/hooks.json` or the project `.agents/hooks.json`, then use the provider’s `/hooks` command or IDE hook-management view to confirm the installed entries. If duplicate activity appears, check whether both project and global configurations contain another independently installed integration.

To exercise the actual sanitizer, state processor, spool and normalized-event path without Antigravity, run the sanitized fixture tests:

```sh
python3 -m unittest discover -s test/python -p 'test_antigravity.py' -v
python3 -m unittest discover -s test/python -p 'test_collector_compatibility.py' -v
```

These are synthetic replays, not evidence of real Antigravity activity. The second test passes normalized events through the actual firmware parser. Protocol v1 has no acknowledgement from firmware.

## Manual LCD and LED validation

Physical validation is pending. With the current approved firmware and eight-pixel strip wiring already in place, use this procedure:

1. Connect the Nano ESP32 and select its actual serial device with `python -m collector ports`.
2. Start the existing collector: `python -m collector run --serial-port <device>`.
3. Preview project installation: `./install-hooks.sh --provider antigravity --project "$PWD" --dry-run`.
4. Review the paths and command, then install into that selected development project: `./install-hooks.sh --provider antigravity --project "$PWD"` and confirm the prompt.
5. In Antigravity, check `/hooks` in the CLI or the Hooks view in the IDE. Confirm the six Neural Constellation handlers are active. For the App, confirm the project is trusted as required by its normal workspace-trust flow.
6. Start a new Antigravity conversation in that project. Ask it to inspect a project file, search for a symbol, create or edit a harmless temporary development file, run a harmless command, and run a test. Keep prompts and private project content out of bug reports and test artifacts.
7. Observe the LCD for a violet primary agent, semantic tool activity, completion and gradual fading. Check that the generative ambient layer remains visible.
8. Observe the optional LED strip for ambient energy, semantic packets and completion behavior. The strip is eight pixels, D7/GPIO10 data, VUSB (OUT) power and common GND; verify its actual electrical requirements against the USB source and shared board load.
9. Continue the same conversation for another turn and confirm the resumed visual lifecycle appears as a distinct generation.
10. Stop the collector and repeat a harmless Antigravity action. Provider work should continue; the observation may be dropped. Restart the collector afterward.
11. Where practical, perform a short concurrent activity test with Claude Code and Codex through the same collector, watching for separate session constellations. Do not infer firmware acceptance solely from host write output.
12. Remove the project hook after testing: `./install-hooks.sh --provider antigravity --project "$PWD" --uninstall`, then confirm removal in `/hooks` or the IDE Hooks view. Use `--global --uninstall` only if a global installation was selected.

Record Antigravity client surface/version, observed hook events, collector evidence and display behavior separately. Do not report automated fixture results as physical validation.
