"""Thin interactive front end to the M07 configuration editor."""
import argparse
import os
import json
from pathlib import Path
import subprocess
import sys
from .__main__ import main as configure
from .scope import handlers


def project_root(path, base=None):
    root=Path(path).expanduser()
    if not root.is_absolute():
        root=Path(base or os.getcwd())/root
    root=root.resolve()
    if not root.is_dir():
        raise ValueError("Il progetto deve essere una directory esistente")
    try:
        top=subprocess.run(["git","-C",str(root),"rev-parse","--show-toplevel"],capture_output=True,text=True,check=True,timeout=2).stdout.strip()
        root=Path(top)
    except (OSError,subprocess.SubprocessError):
        pass
    return root


def settings_paths(project):
    local_root=project
    try:
        common=Path(subprocess.run(["git","-C",str(project),"rev-parse","--path-format=absolute","--git-common-dir"],capture_output=True,text=True,check=True,timeout=2).stdout.strip())
        if common.is_absolute() and common.name==".git":
            local_root=common.parent
    except (OSError,subprocess.SubprocessError):
        pass
    return local_root/".claude"/"settings.local.json",project/".claude"/"settings.json"


def status(project, global_file):
    paths=[*settings_paths(project),global_file]
    for path in dict.fromkeys(paths):
        owned=handlers(path)
        legacy=sum("--scope " not in h["command"] for h in owned)
        print(f"{path}: {'installato' if owned else 'assente'}; {len(owned)} hook Neural Constellation; precedenti senza guardia: {legacy}")
    if handlers(global_file) and any(handlers(path) for path in paths[:2]):
        print("Ambiti sovrapposti: progetto prioritario con hook aggiornati; globale precedente ha priorità di sicurezza. Aggiornare gli hook precedenti.")


def action(project, global_file, state, global_scope=False, uninstall=False, dry_run=False):
    scope="global" if global_scope else "project"
    local,shared=settings_paths(project)
    if not global_scope and not uninstall and handlers(shared):
        raise ValueError("Hook presenti in settings.json condiviso: rimuovi prima gli hook del progetto con --uninstall; le altre impostazioni saranno conservate")
    targets=[global_file] if global_scope else ([p for p in (local,shared) if handlers(p)] if uninstall else [local])
    if not targets:
        print("Nessun hook Neural Constellation da rimuovere")
        return 0
    requests=[]
    for target in targets:
        args=["remove" if uninstall else "install","--settings",str(target),"--state-dir",str(state),"--scope",scope,"--global-settings",str(global_file)]
        print("Anteprima:",target)
        if configure(args):
            return 1
        requests.append(args)
    if not uninstall and not global_scope and any("--scope global" not in h["command"] for h in handlers(global_file)):
        print("ATTENZIONE: hook globali precedenti hanno priorità; aggiorna anche --global per attivare la precedenza di progetto.")
    if dry_run:
        print("Dry run: nessun file modificato")
        return 0
    try:
        answer=input("Confermi la modifica delle impostazioni mostrate e la creazione del backup? [y/N] ").strip().lower()
    except EOFError:
        answer=""
    if answer not in ("y","yes","s","si","sì"):
        print("Annullato: nessuna configurazione modificata")
        return 1
    for args in requests:
        if configure(args+["--apply"]):
            return 1
    return 0


def main(argv=None):
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--invocation-cwd",default=os.getcwd())
    selection=parser.add_mutually_exclusive_group()
    selection.add_argument("--project",type=Path)
    selection.add_argument("--global",dest="global_scope",action="store_true")
    parser.add_argument("--dry-run",action="store_true")
    parser.add_argument("--uninstall",action="store_true")
    parser.add_argument("--status",action="store_true")
    args=parser.parse_args(argv)
    try:
        project=project_root(args.project or args.invocation_cwd,args.invocation_cwd)
        config_dir=Path(os.environ.get("CLAUDE_CONFIG_DIR",str(Path.home()/".claude"))).expanduser().resolve()
        global_file=config_dir/"settings.json"
        state=Path.home()/".local"/"state"/"neural-constellation-claude"
        if args.status:
            status(project,global_file)
            return 0
        if args.project or args.global_scope or args.dry_run or args.uninstall:
            return action(project,global_file,state,args.global_scope,args.uninstall,args.dry_run)
        while True:
            print("\n1 Installa nel progetto corrente\n2 Installa in un altro progetto\n3 Installa globalmente per l'utente\n4 Stato installazione\n5 Disinstalla da un progetto\n6 Disinstalla globale\n7 Esci")
            try:
                choice=input("Scelta: ").strip()
            except EOFError:
                return 0
            if choice=="7":return 0
            if choice=="4":status(project,global_file)
            elif choice in ("1","2","3","5","6"):
                target=project
                if choice in ("2","5"):
                    target=project_root(input("Percorso progetto (vuoto = corrente): ").strip() or project,args.invocation_cwd)
                action(target,global_file,state,choice in ("3","6"),choice in ("5","6"))
            else:print("Scelta non valida")
    except json.JSONDecodeError:
        print("Configurazione JSON non valida: correggere il file prima di procedere; nessun contenuto stampato.",file=sys.stderr)
        return 1
    except (ValueError,OSError) as error:
        safe={"Il progetto deve essere una directory esistente", "Hook presenti in settings.json condiviso: rimuovi prima gli hook del progetto con --uninstall; le altre impostazioni saranno conservate"}
        print(str(error) if str(error) in safe else "Operazione non riuscita: verifica directory, permessi o struttura hooks delle impostazioni.",file=sys.stderr)
        return 1


if __name__=="__main__":
    raise SystemExit(main())
