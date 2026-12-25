"""Fail-open native hook entry point with a private bounded async spool."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
import argparse
import fcntl
import json
import os
import select
import subprocess
import tempfile
import time

from integrations.antigravity.adapter import HOOKS, process, sanitize
from integrations.claude_code.hook import SilentParser, diagnostics
from integrations.claude_code.hook import run as store_and_forward

MAX_INPUT = 1_048_576
MAX_PENDING = 64
MAX_SPOOL_BYTES = 32_768
INPUT_TIMEOUT = 0.15
QUEUE_LOCK_TIMEOUT = 0.05
DISPATCH_LOCK_TIMEOUT = 1.0
STATE_LOCK_TIMEOUT = 0.20


def acquire(lock, seconds):
    deadline = time.monotonic() + seconds
    while True:
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
            return True
        except BlockingIOError:
            if time.monotonic() >= deadline:
                return False
            time.sleep(0.002)


def neutral(hook):
    if hook == "PreToolUse":
        return {"decision": "allow"}
    if hook == "Stop":
        return {"decision": "stop"}
    if hook in ("PreInvocation", "PostInvocation"):
        return {"injectSteps": [], "terminationBehavior": ""}
    return {}


def _read_payload():
    deadline = time.monotonic() + INPUT_TIMEOUT
    raw = bytearray()
    while len(raw) <= MAX_INPUT:
        remaining = deadline - time.monotonic()
        if remaining <= 0 or not select.select([sys.stdin.buffer], [], [], remaining)[0]:
            raise ValueError("input_timeout")
        chunk = os.read(sys.stdin.fileno(), min(65_536, MAX_INPUT + 1 - len(raw)))
        if not chunk:
            break
        raw.extend(chunk)
    if len(raw) > MAX_INPUT:
        raise ValueError("input_oversized")
    return json.loads(raw)


def enqueue(folder, payload):
    folder.mkdir(mode=0o700, parents=True, exist_ok=True)
    spool = folder / "pending.jsonl"
    with (folder / "pending.lock").open("a") as lock:
        os.chmod(lock.name, 0o600)
        if not acquire(lock, QUEUE_LOCK_TIMEOUT):
            return False
        if spool.exists() and spool.stat().st_size > MAX_SPOOL_BYTES:
            return False
        current = spool.read_bytes() if spool.exists() else b""
        records = [line for line in current.splitlines() if line]
        encoded = json.dumps(payload, separators=(",", ":"), ensure_ascii=True).encode("ascii") + b"\n"
        if len(records) >= MAX_PENDING or len(current) + len(encoded) > MAX_SPOOL_BYTES:
            return False
        descriptor = os.open(spool, os.O_WRONLY | os.O_CREAT | os.O_APPEND, 0o600)
        with os.fdopen(descriptor, "ab") as stream:
            stream.write(encoded)
            stream.flush()
        return True


def _pop(folder):
    spool = folder / "pending.jsonl"
    with (folder / "pending.lock").open("a") as lock:
        os.chmod(lock.name, 0o600)
        if not acquire(lock, QUEUE_LOCK_TIMEOUT):
            return None
        if not spool.exists():
            return None
        raw = spool.read_bytes()
        if len(raw) > MAX_SPOOL_BYTES:
            spool.write_bytes(b"")
            return None
        lines = [line for line in raw.splitlines() if line]
        if not lines:
            spool.write_bytes(b"")
            return None
        first = lines.pop(0)
        replacement = b"".join(line + b"\n" for line in lines)
        descriptor, name = tempfile.mkstemp(prefix=".pending-", dir=folder)
        try:
            os.fchmod(descriptor, 0o600)
            with os.fdopen(descriptor, "wb") as stream:
                stream.write(replacement)
            os.replace(name, spool)
        finally:
            if os.path.exists(name):
                os.unlink(name)
        try:
            return json.loads(first)
        except (ValueError, UnicodeError):
            return {}


def drain(state_dir, host="127.0.0.1", port=8765, sender=None):
    """Drain accepted sanitized records in append order; failed sends are dropped."""
    from collector.forwarder import forward_batch

    folder = Path(state_dir)
    folder.mkdir(mode=0o700, parents=True, exist_ok=True)
    with (folder / "dispatch.lock").open("a") as lock:
        os.chmod(lock.name, 0o600)
        if not acquire(lock, DISPATCH_LOCK_TIMEOUT):
            return
        while True:
            payload = _pop(folder)
            if payload is None:
                return
            if not payload:
                diagnostics(folder, {"spool_record_invalid": 1})
                continue
            try:
                store_and_forward(
                    folder,
                    payload,
                    sender=sender or forward_batch,
                    host=host,
                    port=port,
                    processor=process,
                    lock_timeout=STATE_LOCK_TIMEOUT,
                    record_diagnostics=True,
                )
                diagnostics(folder, {"spool_records_dispatched": 1})
            except BaseException:
                # The record was removed before delivery; ambiguous writes are not replayed.
                diagnostics(folder, {"spool_records_dropped": 1})


def _start_worker(state_dir, host, port):
    script = str(Path(__file__).resolve())
    child = subprocess.Popen(
        [sys.executable, script, "--drain", "--state-dir", str(Path(state_dir).absolute()),
         "--host", host, "--port", str(port)],
        stdin=subprocess.DEVNULL,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
        close_fds=True,
        start_new_session=True,
    )
    return child


def main(argv=None):
    parser = SilentParser(add_help=False)
    parser.add_argument("--state-dir", required=True)
    parser.add_argument("--settings-path")
    parser.add_argument("--global-settings")
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8765)
    parser.add_argument("--drain", action="store_true")
    try:
        args = parser.parse_args(argv)
        if args.drain:
            drain(args.state_dir, args.host, args.port)
            return 0
        if not args.settings_path or not args.global_settings:
            raise ValueError("missing_scope_configuration")
        if not 1 <= args.port <= 65535 or args.host != "127.0.0.1":
            raise ValueError("invalid_endpoint")
        raw = _read_payload()
        safe = sanitize(raw)
        response = neutral(safe["hookEventName"])
        from integrations.antigravity.install import permitted
        if not permitted(args.settings_path, args.global_settings, raw):
            diagnostics(Path(args.state_dir), {"scope_skipped": 1})
            print(json.dumps(response, separators=(",", ":")))
            return 0
        if safe["hookEventName"] == "PostInvocation":
            print(json.dumps(response, separators=(",", ":")))
            return 0
        if safe["hookEventName"] == "Stop" and safe.get("fullyIdle") is not True:
            print(json.dumps(response, separators=(",", ":")))
            return 0
        if not enqueue(Path(args.state_dir), safe):
            diagnostics(Path(args.state_dir), {"spool_enqueue_dropped": 1})
            print(json.dumps(response, separators=(",", ":")))
            return 0
        try:
            _start_worker(args.state_dir, args.host, args.port)
            diagnostics(Path(args.state_dir), {"spool_records_enqueued": 1})
        except BaseException:
            diagnostics(Path(args.state_dir), {"spool_worker_start_failed": 1})
        print(json.dumps(response, separators=(",", ":")))
    except BaseException:
        # Native hooks are observational. Invalid input or local failures must
        # never produce a policy decision that changes provider behavior.
        hook = None
        if "raw" in locals() and isinstance(raw, dict):
            hook = raw.get("hookEventName")
        print(json.dumps(neutral(hook), separators=(",", ":")))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
