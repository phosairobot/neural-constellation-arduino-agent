"""Settings editor: preview by default; --apply is an explicit manual action."""
import argparse
import copy
import json
import ipaddress
import os
from pathlib import Path
import shlex
import sys
import tempfile
from .adapter import HOOKS

MARKER = "# neural-constellation:claude-code:v1"


def managed(handler):
    return isinstance(handler, dict) and handler.get("type") == "command" and isinstance(handler.get("command"), str) and handler["command"].endswith(MARKER)


def merge(settings, command, remove=False):
    result=copy.deepcopy(settings)
    hooks=result.setdefault("hooks", {})
    if not isinstance(hooks,dict):
        raise ValueError("invalid_settings")
    for event in list(hooks):
        groups=[]
        if not isinstance(hooks[event],list):
            raise ValueError("invalid_settings")
        for group in hooks[event]:
            if not isinstance(group,dict) or not isinstance(group.get("hooks"),list):
                raise ValueError("invalid_settings")
            owned=any(managed(item) for item in group["hooks"])
            if not owned:
                groups.append(group)
            else:
                group["hooks"]=[item for item in group["hooks"] if not managed(item)]
                if group["hooks"]:
                    groups.append(group)
        if groups:
            hooks[event]=groups
        else:
            del hooks[event]
    if not remove:
        for event in HOOKS:
            hooks.setdefault(event,[]).append(dict(hooks=[dict(type="command", command=command, async_=True)]))
            hooks[event][-1]["hooks"][0]["async"]=hooks[event][-1]["hooks"][0].pop("async_")
    if not hooks:
        result.pop("hooks",None)
    return result


def main(argv=None):
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action",choices=("install","remove"))
    parser.add_argument("--settings",type=Path,required=True)
    parser.add_argument("--state-dir",type=Path,required=True)
    parser.add_argument("--python",type=Path,default=Path(sys.executable))
    parser.add_argument("--host",default="127.0.0.1")
    parser.add_argument("--port",type=int,default=8765)
    parser.add_argument("--apply",action="store_true")
    args=parser.parse_args(argv)
    try:
        if not ipaddress.ip_address(args.host).is_loopback or not 1 <= args.port <= 65535:
            raise ValueError("invalid_endpoint")
        executable=args.python.absolute()
        if not executable.is_file() or not os.access(executable,os.X_OK):
            raise ValueError("python_executable_required")
        script=Path(__file__).with_name("hook.py").resolve()
        command=shlex.join([str(executable),str(script),"--state-dir",str(args.state_dir.absolute()),"--host",args.host,"--port",str(args.port)])+" >/dev/null 2>&1 "+MARKER
        original=args.settings.read_bytes() if args.settings.exists() else b"{}"
        settings=json.loads(original)
        if not isinstance(settings,dict):
            raise ValueError("invalid_settings")
        updated=merge(settings,command,args.action=="remove")
        if not args.apply:
            # Never print unrelated settings, environment values, or hook commands.
            print(json.dumps({"action":args.action,"applied":False,"managed_hooks":0 if args.action=="remove" else len(HOOKS),"command":command if args.action=="install" else None},indent=2))
            return 0
        if updated == settings:
            print("Neural Constellation settings already match; no changes")
            return 0
        args.settings.parent.mkdir(parents=True,exist_ok=True)
        with tempfile.NamedTemporaryFile(mode="w",dir=args.settings.parent,delete=False) as file:
            os.chmod(file.name,args.settings.stat().st_mode & 0o777 if args.settings.exists() else 0o600)
            json.dump(updated,file,indent=2);file.write("\n")
        if (args.settings.read_bytes() if args.settings.exists() else b"{}") != original:
            os.unlink(file.name)
            raise ValueError("settings_changed_during_edit")
        os.replace(file.name,args.settings)
        print("Neural Constellation settings update applied")
        return 0
    except (ValueError,OSError):
        print("Settings update failed; verify paths and JSON structure",file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
