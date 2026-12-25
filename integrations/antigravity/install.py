"""Antigravity-native hooks.json editor and project/global overlap guard."""
import copy
import json
from pathlib import Path

from integrations.claude_code import __main__ as editor
from .adapter import HOOKS

HOOK_KEY = "neural-constellation-antigravity"
MARKER = "# neural-constellation:antigravity:v1"
TOOL_HOOKS = ("PreToolUse", "PostToolUse")


def _owned(item):
    return (isinstance(item, dict) and item.get("type", "command") == "command" and
            isinstance(item.get("command"), str) and item["command"].endswith(MARKER))


def _handlers(config):
    found = []
    if not isinstance(config, dict):
        raise ValueError("invalid_antigravity_hooks")
    for event in HOOKS:
        entries = config.get(event, [])
        if not isinstance(entries, list):
            raise ValueError("invalid_antigravity_hooks")
        if event in TOOL_HOOKS:
            for group in entries:
                if not isinstance(group, dict) or not isinstance(group.get("hooks"), list):
                    raise ValueError("invalid_antigravity_hooks")
                found.extend(item for item in group["hooks"] if _owned(item))
        else:
            found.extend(item for item in entries if _owned(item))
    return found


def handlers(path):
    path = Path(path)
    if not path.exists():
        return []
    data = json.loads(path.read_text())
    if not isinstance(data, dict):
        raise ValueError("invalid_antigravity_hooks")
    config = data.get(HOOK_KEY)
    if config is None:
        return []
    return _handlers(config)


def _remove_owned(config):
    result = copy.deepcopy(config)
    for event in HOOKS:
        entries = result.get(event, [])
        if event in TOOL_HOOKS:
            groups = []
            for group in entries:
                kept = [item for item in group["hooks"] if not _owned(item)]
                if kept:
                    updated = copy.deepcopy(group)
                    updated["hooks"] = kept
                    groups.append(updated)
            if groups:
                result[event] = groups
            else:
                result.pop(event, None)
        else:
            kept = [item for item in entries if not _owned(item)]
            if kept:
                result[event] = kept
            else:
                result.pop(event, None)
    return result


def merge(settings, command, remove=False):
    if not isinstance(settings, dict):
        raise ValueError("invalid_antigravity_hooks")
    result = copy.deepcopy(settings)
    current = result.get(HOOK_KEY)
    if current is None:
        if remove:
            return result
        current = {}
    if not isinstance(current, dict):
        raise ValueError("reserved_hook_name_collision")
    # Keep any existing non-Neural-Constellation handlers in the named hook
    # configuration and add ours alongside them. A non-object collision is
    # still rejected above because it cannot be merged without data loss.
    updated = _remove_owned(current)
    if not remove:
        handler = {"type": "command", "command": command, "timeout": 2}
        for event in HOOKS:
            if event in TOOL_HOOKS:
                updated.setdefault(event, []).append({"matcher": "*", "hooks": [copy.deepcopy(handler)]})
            else:
                updated.setdefault(event, []).append(copy.deepcopy(handler))
    if updated:
        result[HOOK_KEY] = updated
    else:
        result.pop(HOOK_KEY, None)
    return result


def configure(action, settings, state, global_file, apply=False, python=None,
              host="127.0.0.1", port=8765):
    args = [action, "--settings", str(settings), "--state-dir", str(state),
            "--host", host, "--port", str(port), "--scope",
            "global" if Path(settings).resolve() == Path(global_file).resolve() else "project",
            "--global-settings", str(global_file)]
    if python is not None:
        args.extend(["--python", str(python)])
    return editor.main(
        args + (["--apply"] if apply else []),
        hook_names=HOOKS,
        marker=MARKER,
        merger=merge,
        hook_script=Path(__file__).with_name("hook.py"),
        scope_style="antigravity",
        redirect_output=False,
    )


def permitted(own_settings, global_settings, payload):
    own = Path(own_settings).resolve()
    global_file = Path(global_settings).resolve()
    if not handlers(own_settings):
        return False
    cwd = payload.get("cwd") if isinstance(payload, dict) else None
    if isinstance(cwd, str) and cwd and Path(cwd).is_absolute():
        root = Path(cwd).resolve()
        for parent in [root, *list(root.parents)[:63]]:
            candidate = parent / ".agents" / "hooks.json"
            if candidate.resolve() == global_file:
                continue
            if handlers(candidate):
                return own == candidate.resolve()
    return own == global_file or not handlers(global_file)


def action(project, global_file, state, global_scope=False, uninstall=False, dry_run=False,
           python=None):
    target = Path(global_file) if global_scope else Path(project) / ".agents" / "hooks.json"
    operation = "remove" if uninstall else "install"
    print("Antigravity preview:", target)
    if configure(operation, target, state, global_file, python=python):
        return 1
    if dry_run:
        print("Dry run: no Antigravity configuration was changed")
        return 0
    try:
        answer = input("Apply the reviewed Antigravity configuration change and create a private backup? [y/N] ").strip().lower()
    except EOFError:
        answer = ""
    if answer not in ("y", "yes"):
        print("Cancelled: Antigravity configuration was not changed")
        return 1
    return configure(operation, target, state, global_file, apply=True, python=python)


def status(project, global_file):
    for target in (Path(project) / ".agents" / "hooks.json", Path(global_file)):
        print(f"Antigravity {target}: {len(handlers(target))} managed handlers")
