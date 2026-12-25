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


def acquire(lock, seconds):
    deadline = time.monotonic() + seconds
    while True:
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
            return True
        except BlockingIOError:
            if time.monotonic() >= deadline:
                return False
            time.sleep(.005)


def atomic_json(folder, path, value):
    temporary = None
    try:
        with tempfile.NamedTemporaryFile(mode="w", dir=folder, delete=False) as stream:
            temporary = stream.name
            os.chmod(temporary, 0o600)
            json.dump(value, stream, separators=(",", ":"))
        os.replace(temporary, path)
    finally:
        if temporary and os.path.exists(temporary):
            os.unlink(temporary)


def diagnostics(folder, increments):
    """Best-effort numeric counters, separate from delivery-transaction state."""
    try:
        with (folder / "diagnostics.lock").open("a") as lock:
            os.chmod(lock.name, 0o600)
            if not acquire(lock, .05): return
            path = folder / "diagnostics.json"
            if path.exists() and path.stat().st_size > 8192: return
            data = json.loads(path.read_text()) if path.exists() else {}
            for key, value in increments.items(): data[key] = data.get(key, 0) + value
            atomic_json(folder, path, data)
    except (OSError, ValueError, TypeError):
        pass  # Diagnostics can never affect the provider or expose an exception.


def run(state_dir, payload, sender=forward_batch, host="127.0.0.1", port=8765, processor=process,
        lock_timeout=None, record_diagnostics=None):
    folder = Path(state_dir)
    folder.mkdir(mode=0o700, parents=True, exist_ok=True)
    claude = processor is process
    wait_for_lock = (.75 if claude else 0) if lock_timeout is None else lock_timeout
    keep_diagnostics = claude if record_diagnostics is None else record_diagnostics
    counts = {"hook_invocations": 1}
    try:
        with (folder / "state.lock").open("a") as lock:
            os.chmod(lock.name, 0o600)
            # Claude hooks are installed async. Serialize their short transactions
            # with a bounded wait instead of silently losing every overlap.
            # M08's injected processor retains its original nonwaiting behavior.
            if not acquire(lock, wait_for_lock):
                counts["lock_timeout"] = 1
                return
            path = folder / "metadata.json"
            if path.exists() and path.stat().st_size > 262144:
                counts["state_oversized"] = 1
                return
            state = json.loads(path.read_text()) if path.exists() else {}
            events = processor(state, payload)
            counts["hooks_processed"] = 1
            counts["normalized_events"] = len(events)
            for event in events:
                name = "normalized_" + event["event"]
                counts[name] = counts.get(name, 0) + 1
            if events:
                sender(events, host=host, port=port, timeout=0.15)
                counts["tcp_written_events"] = len(events)
            # Commit only after the send succeeds; TCP is still not an ACK.
            atomic_json(folder, path, state)
    except ValueError as error:
        reason = error.args[0] if error.args else None
        if not isinstance(reason, str) or reason not in ("tool_capacity", "agent_capacity"):
            reason = "invalid_metadata_or_state"
        counts["rejected_" + reason] = 1
        raise
    except OSError:
        counts["io_or_delivery_failure"] = 1
        raise
    finally:
        if keep_diagnostics: diagnostics(folder, counts)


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
        folder = Path(args.state_dir)
        folder.mkdir(mode=0o700, parents=True, exist_ok=True)
        diagnostics(folder, {"callback_entries": 1})
        # Provider input can contain sensitive content; keep it ephemeral, bounded and never log it.
        deadline = time.monotonic() + 0.15
        raw = bytearray()
        while len(raw) <= 1048576:
            remaining = deadline - time.monotonic()
            if remaining <= 0 or not select.select([sys.stdin.buffer], [], [], remaining)[0]:
                diagnostics(folder, {"stdin_timeout": 1})
                return 0
            chunk = os.read(sys.stdin.fileno(), min(65536, 1048577-len(raw)))
            if not chunk:
                break
            raw.extend(chunk)
        if len(raw) > 1048576:
            diagnostics(folder, {"stdin_oversized": 1})
            return 0
        payload=json.loads(raw)
        if args.scope:
            from integrations.claude_code.scope import permitted
            if not permitted(args.scope,args.settings_path,args.global_settings,payload):
                diagnostics(folder, {"scope_skipped": 1})
                return 0
        run(args.state_dir, payload, host=args.host, port=args.port)
    except BaseException:
        if "folder" in locals(): diagnostics(folder, {"callback_failure": 1})
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
