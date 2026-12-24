import asyncio
import logging
import json
from collections import Counter
from .protocol import InvalidEvent, MAX_BYTES, Normalizer, decode, encode
from .queue import EventQueue
from .serial_transport import SerialTransport

LOG = logging.getLogger("neural_collector")


class Collector:
    def __init__(self, config, transport=None):
        self.config = config
        self.normalizer = Normalizer()
        self.queue = EventQueue(config.queue_capacity, config.max_age, config.overflow)
        self.transport = transport or SerialTransport(config)
        self.stats = Counter()
        self.clients = set()
        self.stop_event = asyncio.Event()
        self.server = self.worker = self.reporter = None

    async def start(self):
        self.server = await asyncio.start_server(self.handle, self.config.host, self.config.port,
                                                 limit=MAX_BYTES + 2)
        self.worker = asyncio.create_task(self.deliver())
        if self.config.diagnostics_interval:
            self.reporter = asyncio.create_task(self.report())
        LOG.info("collector_started no_firmware_acknowledgements")

    async def handle(self, reader, writer):
        task = asyncio.current_task()
        if len(self.clients) >= self.config.max_clients:
            self.stats["client_limit"] += 1
            writer.close()
            return
        self.clients.add(task)
        try:
            while not self.stop_event.is_set():
                try:
                    raw = await asyncio.wait_for(reader.readline(), self.config.client_timeout)
                except (ValueError, asyncio.TimeoutError):
                    self.stats["framing_dropped"] += 1
                    LOG.warning("client_framing_or_timeout")
                    break
                if not raw:
                    break
                if not raw.endswith(b"\n"):
                    self.stats["incomplete_dropped"] += 1
                    break
                if not raw.strip():
                    continue
                try:
                    event = self.normalizer.normalize(decode(raw))
                except (InvalidEvent, TypeError):
                    self.stats["invalid"] += 1
                    LOG.warning("invalid_metadata_dropped")
                    continue
                self.stats["normalized"] += 1
                self.stats["normalized_" + event["event"]] += 1
                if self.queue.put(event):
                    self.stats["queued"] += 1
                    self.stats["queued_" + event["event"]] += 1
                    LOG.debug("event_queued")
                else:
                    self.stats["queue_dropped"] += 1
                    LOG.warning("queue_event_dropped")
        except (ConnectionError, OSError):
            self.stats["client_disconnected"] += 1
        finally:
            self.clients.discard(task)
            writer.close()
            try:
                await writer.wait_closed()
            except (ConnectionError, OSError):
                pass

    def accounting(self):
        return {"collector": dict(self.stats), "queue": dict(self.queue.stats),
                "queue_depth": len(self.queue.items), "firmware_ack": False}

    async def report(self):
        while not self.stop_event.is_set():
            await self.pause(self.config.diagnostics_interval)
            if not self.stop_event.is_set():
                LOG.info("accounting %s", json.dumps(self.accounting(), sort_keys=True))

    async def pause(self, seconds):
        try:
            await asyncio.wait_for(self.stop_event.wait(), seconds)
        except asyncio.TimeoutError:
            pass

    async def deliver(self):
        connected = False
        try:
            while not self.stop_event.is_set():
                previous_expired = self.queue.stats["expired"]
                self.queue.expire()
                if self.queue.stats["expired"] > previous_expired:
                    LOG.warning("expired_queue_events_dropped")
                if not connected and not self.config.dry_run:
                    try:
                        await asyncio.to_thread(self.transport.open)
                        await self.pause(self.config.startup_delay)
                        if self.stop_event.is_set():
                            break
                        # End a potentially partial line left by a previous connection.
                        await asyncio.to_thread(self.transport.write, b"\n")
                        connected = True
                        self.stats["connections"] += 1
                        LOG.info("serial_connected delivery_unconfirmed")
                    except Exception:
                        await asyncio.to_thread(self.transport.close)
                        self.stats["connect_failures"] += 1
                        LOG.warning("serial_connect_failed")
                        await self.pause(self.config.reconnect_delay)
                        continue
                item = self.queue.pop()
                if item is None:
                    await self.pause(0.02)
                    continue
                if self.config.dry_run:
                    self.stats["dry_run"] += 1
                    LOG.info("dry_run_event no_serial_write")
                    continue
                try:
                    await asyncio.to_thread(self.transport.write, encode(item.event))
                    self.stats["written"] += 1
                    self.stats["written_" + item.event["event"]] += 1
                    LOG.info("serial_write_complete firmware_acceptance_unknown")
                except Exception:
                    self.stats["ambiguous_dropped"] += 1
                    self.queue.invalidate(item.scope, "ambiguous_session")
                    LOG.warning("ambiguous_delivery session_suffix_dropped")
                    connected = False
                    await asyncio.to_thread(self.transport.close)
                    await self.pause(self.config.reconnect_delay)
        finally:
            await asyncio.to_thread(self.transport.close)

    async def stop(self):
        self.stop_event.set()
        if self.server:
            self.server.close()
            await self.server.wait_closed()
        tasks = list(self.clients)
        for task in tasks:
            task.cancel()
        if tasks:
            await asyncio.gather(*tasks, return_exceptions=True)
        if self.worker:
            await self.worker  # Writes have bounded pyserial timeouts; do not close mid-write.
        if self.reporter:
            await self.reporter
        self.queue.clear()
        LOG.info("collector_stopped %s", json.dumps(self.accounting(), sort_keys=True))
