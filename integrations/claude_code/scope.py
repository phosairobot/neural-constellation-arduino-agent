"""Configuration-only scope selection. cwd is never forwarded or persisted."""
import json
from pathlib import Path
import subprocess
from .__main__ import managed


def handlers(path):
    if not path.is_file():
        return []
    data=json.loads(path.read_text())
    if not isinstance(data,dict) or not isinstance(data.get("hooks",{}),dict):
        raise ValueError("invalid_settings")
    result=[]
    for groups in data.get("hooks",{}).values():
        if not isinstance(groups,list):
            raise ValueError("invalid_settings")
        for group in groups:
            if not isinstance(group,dict) or not isinstance(group.get("hooks"),list):
                raise ValueError("invalid_settings")
            result.extend(h for h in group["hooks"] if managed(h))
    return result


def project_candidates(cwd):
    if not isinstance(cwd,str) or not Path(cwd).is_absolute():
        return []
    root=Path(cwd).resolve()
    candidates=[]
    # A bounded git lookup also resolves the main checkout's local settings for worktrees.
    try:
        common=subprocess.run(["git","-C",str(root),"rev-parse","--path-format=absolute","--git-common-dir"],
                              capture_output=True,text=True,timeout=.05,check=True).stdout.strip()
        git_dir=Path(common)
        if git_dir.is_absolute() and git_dir.name==".git":
            candidates.append(git_dir.parent/".claude"/"settings.local.json")
    except (OSError,subprocess.SubprocessError):
        pass
    for folder in [root,*list(root.parents)[:63]]:
        candidates.extend([folder/".claude"/"settings.local.json",folder/".claude"/"settings.json"])
    return list(dict.fromkeys(candidates))


def permitted(scope, own_settings, global_settings, payload):
    if not handlers(Path(own_settings)):
        return False
    global_handlers=handlers(Path(global_settings))
    global_legacy=any("--scope global" not in h["command"] for h in global_handlers)
    candidates=project_candidates(payload.get("cwd")) if isinstance(payload,dict) else []
    excluded={Path(global_settings).resolve(),(Path.home()/".claude"/"settings.json").resolve()}
    configured=[path for path in candidates if path.resolve() not in excluded and handlers(path)]
    if scope=="global":
        return not configured
    if global_legacy:
        return False  # A legacy global callback cannot suppress itself; let only it run.
    if configured:
        # Prefer an old unguarded project callback over introducing a second sender.
        legacy=[p for p in configured if any("--scope project" not in h["command"] for h in handlers(p))]
        winner=(legacy or configured)[0]
        return winner.resolve()==Path(own_settings).resolve()
    return not global_handlers  # Missing cwd: global is the sole fallback when present.
