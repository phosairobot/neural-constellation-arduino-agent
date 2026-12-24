# Neural Constellation

Generative constellation artwork on Arduino Nano ESP32 and an ILI9341 LCD, driven by sanitized AI activity metadata. Approved visual firmware: `abda943`; owner-approved collector baseline: `01a4735`. M07 Claude Code activity reaches the LCD according to owner feedback; complete rapid-event visual coverage and the corrective candidate remain pending review. M08 is implemented with real Codex/hardware validation pending.

## Claude Code hooks

From this repository:

```sh
./install-hooks.sh
```

The menu installs into the current/another project or globally, shows status, and removes only Neural Constellation hooks. It previews first, asks for confirmation, and creates a private backup before each changed configuration. No change happens on cancellation or EOF. Repeating an unchanged installation does not rewrite files or create another backup.

Exact non-menu commands:

```sh
# Preview a project (no files changed).
./install-hooks.sh --project "$PWD" --dry-run

# Install here or in another project; both ask for confirmation.
./install-hooks.sh --project "$PWD"
./install-hooks.sh --project "/absolute/path/to/another-project"

# Global preview and installation for the current user.
./install-hooks.sh --global --dry-run
./install-hooks.sh --global

# Status includes this project and the configured user scope.
./install-hooks.sh --project "/absolute/path/to/project" --status

# Preview removal, then remove with confirmation.
./install-hooks.sh --project "/absolute/path/to/project" --uninstall --dry-run
./install-hooks.sh --project "/absolute/path/to/project" --uninstall
./install-hooks.sh --global --uninstall
```

You can invoke `/absolute/path/to/neural-constellation/install-hooks.sh` from the target project's directory. Relative project arguments are interpreted from that invocation directory. Python is selected from `NC_PYTHON` if set, then this repository's `.venv/bin/python`, then `python3`; Python3.11+ is required. Installed commands use absolute paths and work independently of Claude's working directory. Reinstall after moving the repository or interpreter.

Project installs use `.claude/settings.local.json`; user installs use `~/.claude/settings.json`, or the user configuration directory selected by `CLAUDE_CONFIG_DIR`. The utility preserves other settings and hooks. With updated hooks in both scopes, the project's hooks run and global callbacks skip that project. Previous unguarded global hooks take safety precedence until updated with `--global`; status reports these. Existing marked hooks in shared project `settings.json` require explicit project uninstall before migration to the local file. Do not mix the old unguarded low-level installer in both scopes.

Backups are sibling `settings*.json.nc-backup-<UTC>-<unique>.json` files with mode0600. They contain the complete previous configuration and may contain private settings: retain them privately and exclude them from version control in other projects too. For a newly created configuration, the backup contains `{}`. Uninstall retains unrelated configuration and private adapter state; it does not restore an entire older backup over newer unrelated settings.

[Claude integration and manual LCD procedure](docs/CLAUDE_CODE_INTEGRATION.md) · [Collector installation/commands](docs/COLLECTOR.md) · [Project state](docs/PROJECT_STATE.md) · [Firmware protocol](docs/EVENT_PROTOCOL.md).

The script manages hooks only; it does not start the collector, configure permissions, upload firmware or run a real Claude task.

## OpenAI Codex (M08)

The owner explicitly authorized M08 while M07 Claude physical validation remains pending. Codex integration uses official native hooks, targeting local CLI0.180.0; older IDE/desktop harnesses need separate validation. It does not replace the interactive client or scrape logs.

```sh
./install-hooks.sh --provider codex --project "$PWD" --dry-run
./install-hooks.sh --provider codex --project "$PWD"
./install-hooks.sh --provider codex --project "$PWD" --status
./install-hooks.sh --provider codex --project "$PWD" --uninstall
./install-hooks.sh --provider codex --global --dry-run
./install-hooks.sh --provider codex --global
./install-hooks.sh --provider codex --global --uninstall
./install-hooks.sh --provider both --project "/absolute/project" --dry-run
./install-hooks.sh --provider both --project "/absolute/project"
```

Claude remains the default provider; `--provider claude` explicitly selects the existing installer. Provider `both` confirms each provider independently. Codex settings go only into trusted-project `.codex/hooks.json` or `$CODEX_HOME/hooks.json` (default `~/.codex/hooks.json`), with preview, confirmation, private backups, idempotence and selective marker-based removal. No permissions/trust/notify values are modified; review hooks normally in Codex. Project/global guards prevent supported overlapping standalone installs from both sending.

Codex colors reflect observed metadata: Bash is shell, apply_patch is edit, unknown tools are other. No success/failure or read/search intent is inferred from commands/results. M08 real hardware validation and M07 real Claude validation remain pending. [Compatibility, limitations and manual procedure](docs/CODEX_INTEGRATION.md).

## Tests

```sh
python3 -m unittest discover -s test/python -v
```

Tests use temporary configurations and mocked serial. Existing collector tests require localhost sockets; native protocol compatibility requires the C++ compiler and installed `.pio` ArduinoJson dependency. See [test commands](test/README).

## Rapid Claude activity investigation

[Findings, event-to-visual matrix, counters, capacities and manual review](docs/EVENT_VISUAL_COVERAGE.md). The corrective candidate preserves visual/hardware parameters and protects the3s minimum during history reclamation. It has not been uploaded. To exercise the existing collector with fixed20/100/250/500/1000ms activity:

```sh
python3 tools/event_simulator.py --transport tcp --mode scenario --scenario burst-validation
```

The collector supports `--diagnostics-interval 5` for numeric per-stage/per-type snapshots; USB writes remain unacknowledged. SERIAL-debug adds firmware/graph/effect accounting, disabled in normal artwork. M08 remains separate.
