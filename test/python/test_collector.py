import asyncio
import io
import json
import logging
import time
import unittest
from unittest.mock import patch

from collector.config import Config
from collector.protocol import InvalidEvent, Normalizer, decode, encode
from collector.queue import EventQueue
from collector.serial_transport import SerialTransport
from collector.server import Collector
from collector.forwarder import forward, forward_batch
from test_event_simulator import simulator


def event(kind="session_start", session="s", **extra):
    return dict(dict(agent="test", session=session, event=kind), **extra)


async def until(predicate, timeout=3):
    async def poll():
        while not predicate():
            await asyncio.sleep(.005)
    await asyncio.wait_for(poll(), timeout)


class ProtocolTests(unittest.TestCase):
    def test_defaults_identity_and_sequence(self):
        normalizer = Normalizer()
        first = normalizer.normalize(event())
        second = normalizer.normalize(event("agent_start", agent_id="a"))
        self.assertEqual((first["seq"], second["seq"]), (1, 2))
        self.assertNotEqual(first["event_id"], second["event_id"])
        retry = normalizer.normalize(dict(first, seq=99))
        self.assertEqual(retry["event_id"], first["event_id"])
        self.assertEqual(retry["session"], second["session"])
        self.assertEqual(retry["seq"], 3)

    def test_privacy_types_fields_identifiers(self):
        invalid = [event(prompt="secret"), event(session="x"*33), event(session="é"),
                   event(agent="UPPER"), event(v=True), event(seq=False),
                   event(timestamp=-1), event(tool="read"), event("future"),
                   event("agent_start"), event("tool_start", agent_id="a"),
                   event("agent_complete", agent_id="a", parent_id="b"),
                   event("tool_start", agent_id="a", tool_id="t", tool="terminal"),
                   event(event=[]), event("tool_start", agent_id="a", tool_id="t", tool={})]
        for item in invalid:
            with self.subTest(item=item), self.assertRaises(InvalidEvent):
                Normalizer().normalize(item)
        with self.assertRaises(InvalidEvent):
            decode(b'{"v":1,"v":1}')
        with self.assertRaises(InvalidEvent):
            decode('{"session":"s"}'.encode("utf-16"))

    def test_encoded_byte_limits(self):
        # Serializer counts UTF-8 bytes even for values rejected earlier by validation.
        text = {"x": "é" * 190}
        self.assertLess(len(json.dumps(text, ensure_ascii=False)), 384)
        with self.assertRaises(InvalidEvent):
            encode(text)
        with self.assertRaises(InvalidEvent):
            decode(b" "*385)
        largest = event("tool_start", session="s"*32, agent="a"*24, agent_id="a"*32,
                        tool_id="t"*32, event_id="e"*32, tool="search", timestamp=2**64-1)
        self.assertLessEqual(len(encode(Normalizer().normalize(largest)).rstrip(b"\n")),384)

    def test_queue_overflow_expiry_and_recovery(self):
        clock = [0]
        queue = EventQueue(2, 5, clock=lambda: clock[0])
        self.assertTrue(queue.put(event()))
        self.assertTrue(queue.put(event("agent_start", agent_id="a")))
        self.assertFalse(queue.put(event("prompt_received", agent_id="a")))
        self.assertEqual(len(queue.items), 0)
        self.assertFalse(queue.put(event("agent_complete", agent_id="a")))
        self.assertTrue(queue.put(event("session_complete")))
        queue.pop()
        self.assertTrue(queue.put(event(session="fresh")))
        clock[0] = 6
        self.assertIsNone(queue.pop())
        self.assertEqual(queue.stats["expired"], 1)
        self.assertTrue(queue.put(event(session="fresh")))
        queue.clear()
        self.assertEqual(queue.stats["shutdown_dropped"], 1)
        newest = EventQueue(1, 5, "drop-newest")
        self.assertTrue(newest.put(event()))
        self.assertFalse(newest.put(event(session="b")))
        self.assertEqual(len(newest.items), 1)
        for i in range(10):
            newest.invalidate(("test",str(i)), "test")
        self.assertLessEqual(len(newest.blocked), 1)

    def test_forwarder_failure_and_no_dns(self):
        with patch("collector.forwarder.socket.create_connection",side_effect=TimeoutError), self.assertRaises(TimeoutError):
            forward(event())
        for host in ("example.com","192.0.2.1"):
            with self.assertRaises(ValueError):
                forward(event(),host=host)
        with self.assertRaises(ValueError):
            forward(event(),timeout=2)

    def test_config(self):
        self.assertGreater(Config(dry_run=True).client_timeout, 8)
        for kwargs in (dict(host="0.0.0.0"),dict(max_age=float("nan")),dict(queue_capacity=0),dict(write_timeout=0)):
            with self.assertRaises(ValueError):
                Config(dry_run=True, **kwargs)


class FakeSerial:
    def __init__(self, fail=False):
        self.data = bytearray()
        self.fail = fail
        self.closed = False

    def write(self, payload):
        if self.fail and payload != b"\n":
            self.data.extend(payload[:3])
            raise OSError("secret serial exception must not be logged")
        count = min(7, len(payload))
        self.data.extend(payload[:count])
        return count

    def close(self):
        self.closed = True


class SerialTests(unittest.TestCase):
    def test_partial_writes_and_stalls(self):
        config = Config(serial_port="mock", startup_delay=0)
        fake = FakeSerial()
        transport = SerialTransport(config, lambda _: fake)
        transport.open()
        self.assertEqual(transport.write(b"abcdefghijklmnopqrstuvwxyz\n"),27)
        self.assertEqual(fake.data,b"abcdefghijklmnopqrstuvwxyz\n")
        with patch.object(fake,"write",return_value=0), self.assertRaises(OSError):
            transport.write(b"x")
        with patch("collector.serial_transport.time.monotonic",side_effect=[0,2]), self.assertRaises(OSError):
            transport.write(b"x")
        transport.close()
        self.assertTrue(fake.closed)


class IntegrationTests(unittest.IsolatedAsyncioTestCase):
    async def asyncSetUp(self):
        self.devices = []
        self.config = Config(serial_port="mock", port=0, startup_delay=0,
                             reconnect_delay=.01, client_timeout=.1)
        def factory(_):
            fake = FakeSerial()
            self.devices.append(fake)
            return fake
        self.service = Collector(self.config, SerialTransport(self.config,factory))
        await self.service.start()
        self.port = self.service.server.sockets[0].getsockname()[1]

    async def asyncTearDown(self):
        await self.service.stop()

    async def send(self, payload, fragmented=False):
        _, writer = await asyncio.open_connection("127.0.0.1", self.port)
        if fragmented:
            for i in range(0,len(payload),3):
                writer.write(payload[i:i+3])
                await writer.drain()
                await asyncio.sleep(0)
        else:
            writer.write(payload)
            await writer.drain()
        writer.close()
        await writer.wait_closed()

    def wire(self):
        return [json.loads(line) for device in self.devices for line in bytes(device.data).splitlines() if line.startswith(b"{")]

    async def test_concurrent_fragmented_and_malformed_privacy(self):
        stream = io.StringIO()
        handler = logging.StreamHandler(stream)
        logger = logging.getLogger("neural_collector")
        logger.addHandler(handler)
        try:
            await asyncio.gather(*(self.send(json.dumps(event(session=str(i))).encode()+b"\n",True) for i in range(8)))
            await self.send(b'{bad}\n'+json.dumps(event(prompt="PRIVATE_SECRET")).encode()+b"\n")
            await until(lambda: self.service.stats["written"]==8 and self.service.stats["invalid"]==2)
            records=self.wire()
            self.assertEqual(len({r["seq"] for r in records}),8)
            self.assertEqual(len({r["session"] for r in records}),8)
            self.assertNotIn("PRIVATE_SECRET",stream.getvalue())
            self.assertNotIn("{bad}",stream.getvalue())
            snapshot=self.service.accounting()
            self.assertEqual(snapshot["collector"]["normalized"],8)
            self.assertEqual(snapshot["collector"]["queued_session_start"],8)
            self.assertEqual(snapshot["collector"]["written_session_start"],8)
            self.assertFalse(snapshot["firmware_ack"])
            self.assertNotIn("PRIVATE_SECRET",json.dumps(snapshot))
        finally:
            logger.removeHandler(handler)

    async def test_timeout_oversize_and_shutdown(self):
        _, idle = await asyncio.open_connection("127.0.0.1",self.port)
        await self.send(b"x"*500+b"\n")
        await until(lambda:self.service.stats["framing_dropped"]>=2)
        idle.close(); await idle.wait_closed()
        await self.send(b'{"v":1}')
        await until(lambda:self.service.stats["incomplete_dropped"]==1)
        await self.service.stop()
        self.assertFalse(self.service.clients)
        self.assertTrue(self.service.worker.done())
        self.assertTrue(all(d.closed for d in self.devices))

    async def test_simulator_tcp_synthetic_scenarios(self):
        for scenario in ("visual-validation","galaxy-validation"):
            def run():
                writer = simulator.TCPWriter("127.0.0.1",self.port)
                sim=simulator.EventSimulator(writer,summary=io.StringIO())
                try:
                    with patch.object(simulator.time,"sleep",return_value=None):
                        simulator.run_scenario(sim,scenario,0,0)
                finally:
                    writer.close()
                return sim.events_written
            expected=self.service.stats["written"]+await asyncio.to_thread(run)
            await until(lambda:self.service.stats["written"]==expected)
        records=self.wire()
        self.assertTrue(records)
        self.assertEqual(len({r["event_id"] for r in records}),len(records))
        self.assertEqual([r["seq"] for r in records],list(range(1,len(records)+1)))
        self.assertTrue(all(len(encode(r).rstrip(b"\n"))<=384 for r in records))

    async def test_simulator_tcp_cli_never_opens_serial(self):
        args=["--transport","tcp","--tcp-port",str(self.port),"--mode","scenario","--scenario","coding","--min-interval","0","--max-interval","0"]
        with patch.dict("sys.modules", {"serial": None}):
            with patch("sys.stdout",new=io.StringIO()):
                await asyncio.to_thread(simulator.main,args)
        await until(lambda:self.service.stats["written"]>=6)

    async def test_dry_run_never_opens_serial(self):
        await self.service.stop()
        config=Config(dry_run=True,port=0)
        factory=unittest.mock.Mock(side_effect=AssertionError("must not open serial"))
        self.service=Collector(config,SerialTransport(config,factory))
        await self.service.start()
        self.port=self.service.server.sockets[0].getsockname()[1]
        await self.send(json.dumps(event()).encode()+b"\n")
        await until(lambda:self.service.stats["dry_run"]==1)
        factory.assert_not_called()
        self.assertEqual(self.service.stats["written"],0)

    async def test_client_limit(self):
        await self.service.stop()
        config=Config(dry_run=True,port=0,max_clients=1,client_timeout=1)
        self.service=Collector(config)
        await self.service.start()
        self.port=self.service.server.sockets[0].getsockname()[1]
        _,first=await asyncio.open_connection("127.0.0.1",self.port)
        await until(lambda:len(self.service.clients)==1)
        _,second=await asyncio.open_connection("127.0.0.1",self.port)
        await until(lambda:self.service.stats["client_limit"]==1)
        first.close();second.close()
        await first.wait_closed();await second.wait_closed()

    async def test_cli_sigterm_shutdown(self):
        import sys
        process=await asyncio.create_subprocess_exec(sys.executable,"-m","collector","run","--dry-run","--tcp-port","0",
                    stdout=asyncio.subprocess.PIPE,stderr=asyncio.subprocess.PIPE)
        try:
            line=await asyncio.wait_for(process.stderr.readline(),3)
            self.assertIn(b"collector_started",line)
            process.terminate()
            _,errors=await asyncio.wait_for(process.communicate(),3)
            self.assertEqual(process.returncode,0)
            self.assertIn(b"collector_stopped",errors)
        finally:
            if process.returncode is None:
                process.kill();await process.wait()

    async def test_concurrent_provider_batches(self):
        from integrations.codex.adapter import process as codex
        from integrations.claude_code.adapter import process as claude
        def scenario(adapter):
            state={};events=[]
            for kind in ("SessionStart","SessionEnd"):
                events.extend(adapter(state,dict(hook_event_name=kind,session_id="same-raw-session")))
            return events
        first,second=scenario(claude),scenario(codex)
        await asyncio.gather(asyncio.to_thread(forward_batch,first,"127.0.0.1",self.port),asyncio.to_thread(forward_batch,second,"127.0.0.1",self.port))
        await until(lambda:self.service.stats["written"]==len(first)+len(second))
        records=self.wire()
        self.assertEqual({e["agent"] for e in records},{"claude-code","codex"})
        self.assertEqual(len({e["session"] for e in records}),2)
        for provider in ("claude-code","codex"):
            kinds=[e["event"] for e in records if e["agent"]==provider]
            self.assertEqual(kinds,["session_start","agent_start","agent_complete","session_complete"])

    async def test_forwarder(self):
        await asyncio.to_thread(forward,event(),"127.0.0.1",self.port)
        await until(lambda:self.service.stats["written"]==1)
        self.assertEqual(self.wire()[0]["session"],"s")
        await asyncio.to_thread(forward_batch,[event(session="b"),event("agent_start",session="b",agent_id="a")],"127.0.0.1",self.port)
        await until(lambda:self.service.stats["written"]==3)
        self.assertEqual([e["event"] for e in self.wire()[-2:]],["session_start","agent_start"])

    async def test_reconnect_ambiguous_drop_and_resync(self):
        await self.service.stop()
        failed=FakeSerial(True); recovered=FakeSerial(); attempts=[0]
        def factory(_):
            attempts[0]+=1
            if attempts[0]==1:
                raise OSError("PRIVATE_SECRET")
            return failed if attempts[0]==2 else recovered
        service=Collector(self.config,SerialTransport(self.config,factory))
        self.service=service
        await service.start()
        self.port=service.server.sockets[0].getsockname()[1]
        await self.send(json.dumps(event()).encode()+b"\n")
        await until(lambda:service.stats["ambiguous_dropped"]==1 and service.stats["connections"]>=2)
        self.assertTrue(failed.closed)
        self.assertTrue(recovered.data.startswith(b"\n"))
        await self.send(json.dumps(event(session="fresh")).encode()+b"\n")
        await until(lambda:service.stats["written"]==1)
        self.assertEqual(service.stats["connect_failures"],1)
        self.assertEqual(service.stats["ambiguous_dropped"],1)

    async def test_offline_expiry(self):
        await self.service.stop()
        def offline(_):
            raise OSError("offline")
        config=Config(serial_port="mock",port=0,max_age=.03,startup_delay=0,reconnect_delay=.01)
        self.service=Collector(config,SerialTransport(config,offline))
        await self.service.start()
        self.port=self.service.server.sockets[0].getsockname()[1]
        await self.send(json.dumps(event()).encode()+b"\n")
        await until(lambda:self.service.queue.stats["expired"]==1)
        self.assertFalse(self.service.queue.items)
