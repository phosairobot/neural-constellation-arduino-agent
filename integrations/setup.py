"""Provider selection over existing preview/backup installers."""
import argparse
import os
from pathlib import Path

from integrations.claude_code import setup as claude


def _run_provider(name, project, global_scope, dry_run, uninstall, status, invocation_cwd):
    if name == "claude":
        flags = ["--global"] if global_scope else ["--project", str(project)]
        for key, value in (("dry-run", dry_run), ("uninstall", uninstall), ("status", status)):
            if value:
                flags.append("--" + key)
        return claude.main(["--invocation-cwd", invocation_cwd, *flags])

    codex_home = Path(os.environ.get("CODEX_HOME", str(Path.home() / ".codex"))).expanduser()
    if not codex_home.is_absolute():
        codex_home = Path(invocation_cwd) / codex_home
    codex_home = codex_home.resolve()
    if name == "codex":
        from integrations.codex import install
        if status:
            install.status(project, codex_home / "hooks.json")
            return 0
        return install.action(project, codex_home / "hooks.json",
                              Path.home() / ".local/state/neural-constellation-codex",
                              global_scope, uninstall, dry_run)

    if name == "antigravity":
        from integrations.antigravity import install
        global_file = Path.home() / ".gemini/config/hooks.json"
        if status:
            install.status(project, global_file)
            return 0
        return install.action(project, global_file,
                              Path.home() / ".local/state/neural-constellation-antigravity",
                              global_scope, uninstall, dry_run)
    raise ValueError("unsupported_provider")


def _interactive_scope(provider, invocation_cwd):
    print("\nSelect scope or action")
    print("1 Current project\n2 Another project\n3 Global installation\n4 Project status\n5 Uninstall from project\n6 Uninstall globally\n7 Exit")
    try:
        scope_choice = input("Scope/action: ").strip()
    except EOFError:
        return 0
    if scope_choice == "7":
        return 0
    if scope_choice not in {"1", "2", "3", "4", "5", "6"}:
        return 1
    project = claude.project_root(invocation_cwd, invocation_cwd)
    if scope_choice in {"2", "5"}:
        try:
            supplied = input("Project path: ").strip()
        except EOFError:
            return 0
        project = claude.project_root(supplied or invocation_cwd, invocation_cwd)
    global_scope = scope_choice in {"3", "6"}
    status = scope_choice == "4"
    uninstall = scope_choice in {"5", "6"}
    return dispatch(provider, project, global_scope, False, uninstall, status, invocation_cwd)


def _interactive(invocation_cwd):
    print("\nSelect providers")
    print("1 Claude Code\n2 OpenAI Codex\n3 Google Antigravity\n4 Claude Code and OpenAI Codex\n5 All providers\n6 Exit")
    try:
        choice = input("Provider: ").strip()
    except EOFError:
        return 0
    providers = {"1": "claude", "2": "codex", "3": "antigravity", "4": "both", "5": "all"}
    if choice == "6":
        return 0
    provider = providers.get(choice)
    return 1 if provider is None else _interactive_scope(provider, invocation_cwd)


def dispatch(provider, project, global_scope, dry_run, uninstall, status, invocation_cwd):
    names = ("claude", "codex") if provider == "both" else (
        ("claude", "codex", "antigravity") if provider == "all" else (provider,))
    for name in names:
        result = _run_provider(name, project, global_scope, dry_run, uninstall, status, invocation_cwd)
        if result:
            return result
    return 0


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--provider", choices=("claude", "codex", "antigravity", "both", "all"))
    parser.add_argument("--invocation-cwd", default=os.getcwd())
    target = parser.add_mutually_exclusive_group()
    target.add_argument("--project", type=Path)
    target.add_argument("--global", dest="global_scope", action="store_true")
    parser.add_argument("--dry-run", action="store_true")
    parser.add_argument("--uninstall", action="store_true")
    parser.add_argument("--status", action="store_true")
    args = parser.parse_args(argv)
    try:
        if args.provider is None and not (args.project or args.global_scope or args.dry_run or
                                          args.uninstall or args.status):
            return _interactive(args.invocation_cwd)
        provider = args.provider or "claude"
        if not (args.project or args.global_scope or args.dry_run or args.uninstall or args.status):
            return _interactive_scope(provider, args.invocation_cwd)
        project = claude.project_root(args.project or args.invocation_cwd, args.invocation_cwd)
        return dispatch(provider, project, args.global_scope, args.dry_run,
                        args.uninstall, args.status, args.invocation_cwd)
    except (ValueError, OSError, KeyError, TypeError):
        print("Provider configuration is invalid or unavailable; no payload content was printed")
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
