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


def forward_batch(events, host="127.0.0.1", port=8765, timeout=0.25):
    """Send a bounded dependency-ordered batch on one connection, without ACK claims."""
    if not ipaddress.ip_address(host).is_loopback or not 0 < timeout <= 1:
        raise ValueError("invalid_forward_configuration")
    if not 1 <= len(events) <= 32:
        raise ValueError("invalid_batch_size")
    normalizer = Normalizer()
    payload = b"".join(encode(normalizer.normalize(event)) for event in events)
    import time
    deadline = time.monotonic() + timeout
    with socket.create_connection((host, port), timeout=timeout) as connection:
        remaining = deadline - time.monotonic()
        if remaining <= 0:
            raise TimeoutError("forward_deadline")
        connection.settimeout(remaining)
        connection.sendall(payload)
    return len(payload)
