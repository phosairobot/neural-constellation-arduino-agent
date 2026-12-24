"""Silent, fail-open command hook. No stdout/stderr and no direct serial access."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
import argparse
import fcntl
import json
import os
import select
import tempfile
import time
from collector.forwarder import forward_batch
from integrations.claude_code.adapter import process


def run(state_dir, payload, sender=forward_batch, host="127.0.0.1", port=8765, processor=process):
    folder = Path(state_dir)
    folder.mkdir(mode=0o700, parents=True, exist_ok=True)
    with (folder / "state.lock").open("a") as lock:
        os.chmod(lock.name, 0o600)
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            return  # Do not wait behind another hook.
        path = folder / "metadata.json"
        if path.exists() and path.stat().st_size > 262144:
            return
        state = json.loads(path.read_text()) if path.exists() else {}
        events = processor(state, payload)
        if events:
            sender(events, host=host, port=port, timeout=0.15)
        # Commit only after the send succeeds; no raw input is ever written.
        with tempfile.NamedTemporaryFile(mode="w", dir=folder, delete=False) as temporary:
            os.chmod(temporary.name, 0o600)
            json.dump(state, temporary, separators=(",", ":"))
        os.replace(temporary.name, path)


class SilentParser(argparse.ArgumentParser):
    def error(self, message):
        raise ValueError("invalid_configuration")


def main():
    try:
        parser = SilentParser(add_help=False)
        parser.add_argument("--state-dir", required=True)
        parser.add_argument("--host", default="127.0.0.1")
        parser.add_argument("--port", type=int, default=8765)
        parser.add_argument("--scope",choices=("project","global"))
        parser.add_argument("--settings-path")
        parser.add_argument("--global-settings")
        args = parser.parse_args()
        # Provider input can contain sensitive content; keep it ephemeral, bounded and never log it.
        deadline = time.monotonic() + 0.15
        raw = bytearray()
        while len(raw) <= 1048576:
            remaining = deadline - time.monotonic()
            if remaining <= 0 or not select.select([sys.stdin.buffer], [], [], remaining)[0]:
                return 0
            chunk = os.read(sys.stdin.fileno(), min(65536, 1048577-len(raw)))
            if not chunk:
                break
            raw.extend(chunk)
        if len(raw) > 1048576:
            return 0
        payload=json.loads(raw)
        if args.scope:
            from integrations.claude_code.scope import permitted
            if not permitted(args.scope,args.settings_path,args.global_settings,payload):
                return 0
        run(args.state_dir, payload, host=args.host, port=args.port)
    except BaseException:
        pass
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
