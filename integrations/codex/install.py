"""Codex standalone hooks.json editing, sharing M07's proven merge/write path."""
import json
import os
from pathlib import Path
from .adapter import HOOKS
from integrations.claude_code import __main__ as editor

MARKER="# neural-constellation:codex:v1"


def managed(handler):
    return isinstance(handler,dict) and handler.get("type")=="command" and isinstance(handler.get("command"),str) and handler["command"].endswith(MARKER)


def handlers(path):
    if not path.exists():return []
    data=json.loads(path.read_text())
    return [h for groups in data.get("hooks",{}).values() for group in groups for h in group["hooks"] if managed(h)]


def configure(action,settings,state,global_file,apply=False):
    from functools import partial
    args=[action,"--settings",str(settings),"--state-dir",str(state),"--scope","global" if settings==global_file else "project","--global-settings",str(global_file)]
    return editor.main(args+(["--apply"] if apply else []),hook_names=HOOKS,marker=MARKER,
                       merger=partial(editor.merge,ownership=managed,hook_names=HOOKS),
                       hook_script=Path(__file__).with_name("hook.py"),scope_style="codex")


def action(project,global_file,state,global_scope=False,uninstall=False,dry_run=False):
    target=global_file if global_scope else project/".codex/hooks.json"
    # Existing inline hooks remain untouched; refuse unknown duplicate Neural registrations.
    for config in (project/".codex/config.toml",global_file.parent/"config.toml"):
        if not uninstall and config.exists() and MARKER in config.read_text():
            raise ValueError("legacy_inline_neural_hooks_require_manual_migration")
    command="remove" if uninstall else "install"
    print("Codex anteprima:",target)
    if configure(command,target,state,global_file):return 1
    if dry_run:return 0
    try:answer=input("Confermi la modifica Codex e il backup privato? [y/N] ").strip().lower()
    except EOFError:answer=""
    if answer not in ("y","yes","s","si","sì"):
        print("Annullato: nessuna configurazione Codex modificata");return 1
    return configure(command,target,state,global_file,True)


def status(project,global_file):
    for file in (project/".codex/hooks.json",global_file):
        print(f"Codex {file}: {len(handlers(file))} hook Neural Constellation")
