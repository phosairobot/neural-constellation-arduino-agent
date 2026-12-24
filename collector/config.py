from dataclasses import dataclass
import ipaddress
import math


@dataclass(frozen=True)
class Config:
    serial_port: str = ""
    host: str = "127.0.0.1"
    port: int = 8765
    queue_capacity: int = 128
    max_age: float = 30.0
    overflow: str = "drop-session"
    client_timeout: float = 30.0
    max_clients: int = 16
    write_timeout: float = 1.0
    startup_delay: float = 2.5
    reconnect_delay: float = 1.0
    dry_run: bool = False
    diagnostics_interval: float = 0

    def __post_init__(self):
        if not ipaddress.ip_address(self.host).is_loopback:
            raise ValueError("host_must_be_loopback")
        if not 0 <= self.port <= 65535:
            raise ValueError("invalid_port")
        if not 1 <= self.queue_capacity <= 4096 or not 1 <= self.max_clients <= 128:
            raise ValueError("invalid_capacity")
        for value in (self.max_age, self.client_timeout, self.write_timeout, self.reconnect_delay):
            if not math.isfinite(value) or value <= 0:
                raise ValueError("invalid_timeout")
        if not math.isfinite(self.startup_delay) or self.startup_delay < 0:
            raise ValueError("invalid_startup_delay")
        if not math.isfinite(self.diagnostics_interval) or self.diagnostics_interval < 0:
            raise ValueError("invalid_diagnostics_interval")
        if self.overflow not in ("drop-session", "drop-newest"):
            raise ValueError("invalid_overflow")
        if not self.dry_run and not self.serial_port:
            raise ValueError("serial_port_required")
