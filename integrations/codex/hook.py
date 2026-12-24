"""Fail-open observer; SessionEnd delegates to a detached sanitized worker."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[2]))
import json
import os
import select
import subprocess
import time
from collector.forwarder import forward_batch
from integrations.claude_code.hook import SilentParser
from integrations.codex.adapter import process,sanitize


def run(state_dir,payload,sender=forward_batch,host="127.0.0.1",port=8765):
    from integrations.claude_code.hook import run as store_and_forward
    return store_and_forward(state_dir,payload,sender=sender,host=host,port=port,processor=process)


def permitted(own,global_file,payload):
    from integrations.codex.install import handlers
    if not handlers(Path(own)):return False
    cwd=payload.get("cwd") if isinstance(payload,dict) else None
    candidates=[]
    if isinstance(cwd,str) and Path(cwd).is_absolute():
        root=Path(cwd).resolve()
        for parent in [root,*list(root.parents)[:63]]:
            path=parent/".codex/hooks.json"
            if path.resolve() not in {Path(global_file).resolve(),(Path.home()/".codex/hooks.json").resolve()} and handlers(path):candidates.append(path)
    if candidates:return Path(own).resolve()==candidates[0].resolve()
    return Path(own).resolve()==Path(global_file).resolve() or not handlers(Path(global_file))


def main():
    try:
        parser=SilentParser(add_help=False)
        parser.add_argument("--state-dir",required=True)
        parser.add_argument("--settings-path",required=True)
        parser.add_argument("--global-settings",required=True)
        parser.add_argument("--host",default="127.0.0.1")
        parser.add_argument("--port",type=int,default=8765)
        parser.add_argument("--deliver",action="store_true")
        args=parser.parse_args()
        deadline=time.monotonic()+.15;raw=bytearray()
        while len(raw)<=1048576:
            remaining=deadline-time.monotonic()
            if remaining<=0 or not select.select([sys.stdin.buffer],[],[],remaining)[0]:return 0
            chunk=os.read(sys.stdin.fileno(),min(65536,1048577-len(raw)))
            if not chunk:break
            raw.extend(chunk)
        if len(raw)>1048576:return 0
        payload=json.loads(raw)
        if not args.deliver and not permitted(args.settings_path,args.global_settings,payload):return 0
        clean=sanitize(payload)
        if clean["hook_event_name"]=="SessionEnd" and not args.deliver:
            # Never wait for collector/network in the provider's synchronous end callback.
            child=subprocess.Popen([sys.executable,str(Path(__file__).resolve()),*sys.argv[1:],"--deliver"],stdin=subprocess.PIPE,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,start_new_session=True)
            child.stdin.write(json.dumps(clean,separators=(",",":"),ensure_ascii=True).encode());child.stdin.close()
            return 0
        run(args.state_dir,clean,host=args.host,port=args.port)
    except BaseException:pass
    return 0


if __name__=="__main__":raise SystemExit(main())
