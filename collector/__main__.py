import argparse
import asyncio
import logging
import signal
import sys
from .config import Config
from .forwarder import forward
from .protocol import Normalizer, decode, encode
from .server import Collector


async def serve(config):
    service = Collector(config)
    stop = asyncio.Event()
    loop = asyncio.get_running_loop()
    for signum in (signal.SIGINT, signal.SIGTERM):
        loop.add_signal_handler(signum, stop.set)
    try:
        await service.start()
        await stop.wait()
    finally:
        await service.stop()


def main(argv=None):
    parser = argparse.ArgumentParser(description="Neural Constellation local metadata collector")
    parser.add_argument("command", choices=("run", "ports", "send"))
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--tcp-port", type=int, default=8765)
    parser.add_argument("--serial-port", default="")
    parser.add_argument("--queue-capacity", type=int, default=128)
    parser.add_argument("--max-age", type=float, default=30)
    parser.add_argument("--overflow", choices=("drop-session", "drop-newest"), default="drop-session")
    parser.add_argument("--log-level", choices=("DEBUG", "INFO", "WARNING", "ERROR"), default="INFO")
    parser.add_argument("--startup-delay", type=float, default=2.5)
    parser.add_argument("--write-timeout", type=float, default=1)
    parser.add_argument("--client-timeout", type=float, default=30)
    parser.add_argument("--max-clients", type=int, default=16)
    parser.add_argument("--reconnect-delay", type=float, default=1)
    parser.add_argument("--diagnostics-interval", type=float, default=0, help="numeric accounting log interval; 0 disables")
    parser.add_argument("--dry-run", action="store_true")
    args = parser.parse_args(argv)
    logging.basicConfig(level=args.log_level, format="%(levelname)s %(message)s")
    try:
        if args.command == "ports":
            from serial.tools import list_ports
            for port in list_ports.comports():
                print(port.device)
            return 0
        if args.command == "send":
            raw = sys.stdin.buffer.readline(386)
            metadata = decode(raw)
            if args.dry_run:
                encode(Normalizer().normalize(metadata))
                print("Metadata valid; no TCP or serial write")
                return 0
            forward(metadata, args.host, args.tcp_port)
            print("TCP write complete; collector/firmware acceptance unconfirmed")
            return 0
        config = Config(serial_port=args.serial_port, host=args.host, port=args.tcp_port,
                        queue_capacity=args.queue_capacity, max_age=args.max_age,
                        overflow=args.overflow, startup_delay=args.startup_delay,
                        write_timeout=args.write_timeout, client_timeout=args.client_timeout,
                        max_clients=args.max_clients, reconnect_delay=args.reconnect_delay,
                        dry_run=args.dry_run, diagnostics_interval=args.diagnostics_interval)
        if not config.dry_run:
            import serial  # Fail early with installation guidance when dependency is missing.
        asyncio.run(serve(config))
        return 0
    except (ValueError, OSError, ImportError):
        print("Collector operation failed; check sanitized metadata, configuration, dependency or connection", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
