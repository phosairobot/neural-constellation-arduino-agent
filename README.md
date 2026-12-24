# Neural Constellation

Generative constellation artwork on Arduino Nano ESP32 and an ILI9341 LCD, driven by sanitized AI activity metadata. Approved visual firmware: `abda943`; owner-approved collector baseline: `01a4735`. M07 Claude Code integration is implemented; real-session/LCD approval remains pending. M08 is not started.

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

## Tests

```sh
python3 -m unittest discover -s test/python -v
```

Tests use temporary configurations and mocked serial. Existing collector tests require localhost sockets; native protocol compatibility requires the C++ compiler and installed `.pio` ArduinoJson dependency. See [test commands](test/README).
