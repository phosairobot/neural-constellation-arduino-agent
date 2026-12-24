"""Provider selection over existing hook setup; no daemon or permission changes."""
import argparse
import os
from pathlib import Path
from integrations.claude_code import setup as claude


def main(argv=None):
    parser=argparse.ArgumentParser(add_help=False)
    parser.add_argument("--provider",choices=("claude","codex","both"))
    parser.add_argument("--invocation-cwd",default=os.getcwd())
    options,remaining=parser.parse_known_args(argv)
    if options.provider is None:
        if "--help" in remaining or "-h" in remaining:print("Selezione provider: --provider claude | codex | both")
        if not remaining:print("Provider predefinito: Claude Code. Per altri: --provider codex oppure --provider both")
        return claude.main(["--invocation-cwd",options.invocation_cwd,*remaining])
    if options.provider=="claude":
        return claude.main(["--invocation-cwd",options.invocation_cwd,*remaining])
    selection=argparse.ArgumentParser(description="Installa hook osservativi per i provider selezionati")
    target=selection.add_mutually_exclusive_group()
    target.add_argument("--project",type=Path)
    target.add_argument("--global",dest="global_scope",action="store_true")
    selection.add_argument("--dry-run",action="store_true")
    selection.add_argument("--uninstall",action="store_true")
    selection.add_argument("--status",action="store_true")
    args=selection.parse_args(remaining)
    try:
        project=claude.project_root(args.project or options.invocation_cwd,options.invocation_cwd)
        codex_home=Path(os.environ.get("CODEX_HOME",str(Path.home()/".codex"))).expanduser()
        if not codex_home.is_absolute():codex_home=Path(options.invocation_cwd)/codex_home
        codex_home=codex_home.resolve()
        from integrations.codex import install
        if not remaining:
            print("1 Progetto corrente  2 Altro progetto  3 Globale  4 Stato  5 Disinstalla progetto  6 Disinstalla globale  7 Esci")
            try:choice=input("Scelta: ").strip()
            except EOFError:return 0
            if choice=="7":return 0
            if choice in ("2","5"):
                project=claude.project_root(input("Percorso progetto (vuoto = corrente): ").strip() or project,options.invocation_cwd)
            if choice not in ("1","2","3","4","5","6"):return 1
            args.global_scope=choice in ("3","6");args.uninstall=choice in ("5","6");args.status=choice=="4"
        if options.provider=="both":
            claude_args=["--project",str(project)] if not args.global_scope else ["--global"]
            for name in ("dry_run","uninstall","status"):
                if getattr(args,name):claude_args.append("--"+name.replace("_","-"))
            if claude.main(["--invocation-cwd",options.invocation_cwd,*claude_args]):return 1
        if args.status:
            install.status(project,codex_home/"hooks.json");return 0
        return install.action(project,codex_home/"hooks.json",Path.home()/".local/state/neural-constellation-codex",args.global_scope,args.uninstall,args.dry_run)
    except (ValueError,OSError,KeyError,TypeError):
        print("Configurazione Codex non valida o hook inline Neural Constellation da migrare; nessun contenuto stampato")
        return 1


if __name__=="__main__":raise SystemExit(main())
