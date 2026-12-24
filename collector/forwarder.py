"""One sanitized event, one short TCP connection; no provider hook setup."""
import socket
import ipaddress
import math
from .protocol import Normalizer, encode


def forward(event, host="127.0.0.1", port=8765, timeout=0.25):
    if not ipaddress.ip_address(host).is_loopback:
        raise ValueError("host_must_be_loopback")
    if not math.isfinite(timeout) or not 0 < timeout <= 1:
        raise ValueError("invalid_forward_timeout")
    payload = encode(Normalizer().normalize(event))
    # One shared deadline bounds connect plus write, rather than retrying indefinitely.
    import time
    deadline = time.monotonic() + timeout
    with socket.create_connection((host, port), timeout=timeout) as connection:
        remaining = deadline - time.monotonic()
        if remaining <= 0:
            raise TimeoutError("forward_deadline")
        connection.settimeout(remaining)
        connection.sendall(payload)
    return len(payload)
