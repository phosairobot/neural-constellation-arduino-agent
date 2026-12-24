"""Only this component opens serial. Successful writes are not firmware ACKs."""
import os
import time


def open_serial(config):
    import serial
    kwargs = dict(port=config.serial_port, baudrate=115200, timeout=0,
                  write_timeout=config.write_timeout)
    if os.name == "posix":
        kwargs["exclusive"] = True
    return serial.Serial(**kwargs)


class SerialTransport:
    def __init__(self, config, factory=open_serial):
        self.config, self.factory, self.device = config, factory, None

    def open(self):
        self.device = self.factory(self.config)

    def write(self, payload):
        deadline = time.monotonic() + self.config.write_timeout
        offset = 0
        while offset < len(payload):
            if time.monotonic() >= deadline:
                raise OSError("write_deadline")
            self.device.write_timeout = max(0.001, deadline - time.monotonic())
            count = self.device.write(payload[offset:])
            if type(count) is not int or count <= 0 or count > len(payload) - offset:
                raise OSError("write_stalled")
            offset += count
        return offset

    def close(self):
        device, self.device = self.device, None
        if device is not None:
            try:
                device.close()
            except Exception:
                pass  # Never log serial exception messages or data.
