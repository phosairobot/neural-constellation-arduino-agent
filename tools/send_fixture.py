#!/usr/bin/env python3
"""One-shot development sender for the M05 JSONL fixture (not a collector)."""

import argparse
import json
from pathlib import Path
import secrets
import time

import serial


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", help="USB CDC port, such as /dev/cu.usbmodemXXXX")
    parser.add_argument("fixture", nargs="?", default="test/fixtures/m05_minimal_events.jsonl")
    parser.add_argument("--interval", type=float, default=0.0,
                        help="seconds to wait after each event (default: 0)")
    parser.add_argument("--fresh-session", action="store_true",
                        help="replace session, event, agent, parent and tool IDs consistently")
    parser.add_argument("--startup-wait", type=float, default=2.5,
                        help="seconds to wait after opening CDC (default: 2.5)")
    args = parser.parse_args()
    if args.interval < 0 or args.startup_wait < 0:
        raise SystemExit("interval and startup-wait must be non-negative")
    try:
        lines = Path(args.fixture).read_text(encoding="utf-8").splitlines()
    except OSError as error:
        raise SystemExit(f"cannot read fixture {args.fixture}: {error}")
    messages = []
    for number, line in enumerate(lines, 1):
        if not line.strip():
            continue
        try:
            message = json.loads(line)
        except json.JSONDecodeError as error:
            raise SystemExit(f"invalid JSON on fixture line {number}: {error}")
        if not isinstance(message, dict):
            raise SystemExit(f"fixture line {number} is not a JSON object")
        messages.append(message)
    if not messages:
        raise SystemExit("fixture contains no events")
    if args.fresh_session:
        suffix = secrets.token_hex(8)
        session_map, agent_map, tool_map = {}, {}, {}
        for item in messages:
            if "session" in item:
                session_map.setdefault(item["session"], f"session-{suffix}")
            if "agent_id" in item:
                agent_map.setdefault(item["agent_id"], f"agent-{suffix}-{len(agent_map) + 1}")
            if "tool_id" in item:
                tool_map.setdefault(item["tool_id"], f"tool-{suffix}-{len(tool_map) + 1}")
        for index, item in enumerate(messages, 1):
            item["event_id"] = f"evt-{suffix}-{index}"
            if "session" in item: item["session"] = session_map[item["session"]]
            if "agent_id" in item: item["agent_id"] = agent_map[item["agent_id"]]
            if "parent_id" in item: item["parent_id"] = agent_map[item["parent_id"]]
            if "tool_id" in item: item["tool_id"] = tool_map[item["tool_id"]]
    try:
        with serial.Serial(args.port, 115200, timeout=0, write_timeout=2) as device:
            time.sleep(args.startup_wait)  # Opening CDC can reset the board; allow setup to finish.
            for index, message in enumerate(messages):
                payload = (json.dumps(message, separators=(",", ":")) + "\n").encode("utf-8")
                written = 0
                while written < len(payload):
                    count = device.write(payload[written:])
                    if count is None or count <= 0:
                        raise SystemExit(f"serial write stopped after {written}/{len(payload)} bytes of event {index + 1}")
                    written += count
                device.flush()
                if args.interval and index + 1 < len(messages):
                    time.sleep(args.interval)
    except serial.SerialException as error:
        raise SystemExit(f"cannot open/write USB CDC port {args.port}: {error}")


if __name__ == "__main__":
    main()
