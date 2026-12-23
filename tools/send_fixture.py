#!/usr/bin/env python3
"""One-shot development sender for the M05 JSONL fixture (not a collector)."""

import argparse
from pathlib import Path
import time

import serial


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", help="USB CDC port, such as /dev/cu.usbmodemXXXX")
    parser.add_argument("fixture", nargs="?", default="test/fixtures/m05_events.jsonl")
    args = parser.parse_args()
    payload = Path(args.fixture).read_bytes()
    if not payload.endswith(b"\n"):
        raise SystemExit("fixture must end with a newline")
    with serial.Serial(args.port, 115200, timeout=0, write_timeout=2) as device:
        time.sleep(2)  # Allow a CDC-triggered board reset/startup to finish.
        device.write(payload)
        device.flush()


if __name__ == "__main__":
    main()
