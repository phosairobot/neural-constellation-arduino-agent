import io
import json
import unittest
from unittest.mock import patch

from tools import event_simulator as simulator


class MockSerial:
    def __init__(self):
        self.payloads = []

    def __call__(self, payload):
        self.payloads.append(payload)
        return len(payload)


class EventSimulatorTests(unittest.TestCase):
    def make_sim(self, nonce="testnonce"):
        mock = MockSerial()
        sim = simulator.EventSimulator(mock, io.StringIO(), nonce=nonce, clock_ms=lambda: 1234)
        return sim, mock

    @staticmethod
    def decoded(mock):
        return [json.loads(payload) for payload in mock.payloads]

    def assert_protocol_event(self, event):
        allowed = {"v", "seq", "event_id", "agent", "session", "agent_id", "parent_id",
                   "event", "tool", "tool_id", "timestamp"}
        self.assertTrue(set(event).issubset(allowed))
        self.assertEqual(event["v"], 1)
        self.assertGreaterEqual(event["seq"], 1)
        self.assertLessEqual(event["seq"], 0xFFFFFFFF)
        self.assertEqual(event["agent"], simulator.PROVIDER)
        self.assertIn(event["event"], simulator.EVENTS)
        self.assertGreaterEqual(event["timestamp"], 0)
        self.assertLessEqual(event["timestamp"], 0xFFFFFFFFFFFFFFFF)
        for field in ("event_id", "session", "agent_id", "parent_id", "tool_id"):
            if field in event:
                self.assertTrue(simulator.valid_id(event[field]), field)
        if "tool" in event:
            self.assertIn(event["tool"], simulator.TOOLS)

    def test_ids_are_unique_and_restart_is_fresh(self):
        first, wire1 = self.make_sim("firstnonce")
        s = first.start_session(); a = first.start_agent(s); first.prompt(s, a)
        messages = self.decoded(wire1)
        self.assertEqual([m["seq"] for m in messages], [1, 2, 3])
        self.assertEqual(len({m["event_id"] for m in messages}), 3)
        second, wire2 = self.make_sim("secondnonce")
        second.start_session()
        self.assertEqual(self.decoded(wire2)[0]["seq"], 1)
        self.assertNotEqual(messages[0]["session"], self.decoded(wire2)[0]["session"])

    def test_lifecycle_and_parallel_tool_consistency(self):
        sim, wire = self.make_sim()
        session = sim.start_session(); agent = sim.start_agent(session); sim.prompt(session, agent)
        first = sim.start_tool(session, agent, "read")
        second = sim.start_tool(session, agent, "search")
        self.assertNotEqual(first, second)
        sim.finish_tool(first); sim.finish_tool(second, failed=True); sim.finish_session(session)
        messages = self.decoded(wire)
        self.assertEqual([m["event"] for m in messages], ["session_start", "agent_start",
            "prompt_received", "tool_start", "tool_start", "tool_complete", "tool_error", "session_complete"])
        self.assertEqual(len({m["event_id"] for m in messages}), len(messages))
        self.assertFalse(sim.active_sessions())
        self.assertFalse(sim.active_tools())

    def test_agent_hierarchy_and_parent_completion_guard(self):
        sim, wire = self.make_sim()
        session = sim.start_session(); root = sim.start_agent(session)
        child = sim.start_agent(session, root)
        self.assertEqual(self.decoded(wire)[2]["parent_id"], root.id)
        with self.assertRaisesRegex(ValueError, "active child"):
            sim.finish_agent(session, root)
        sim.finish_agent(session, child); sim.finish_agent(session, root)

    def test_interruption_closes_agents_before_session(self):
        sim, wire = self.make_sim()
        session = sim.start_session(); root = sim.start_agent(session)
        sim.start_agent(session, root)
        sim.interrupt_session(session)
        events = [m["event"] for m in self.decoded(wire)]
        self.assertEqual(events[-3:], ["agent_error", "agent_error", "session_complete"])
        self.assertFalse(sim.active_sessions())

    def test_intentional_duplicate_resends_same_event_id(self):
        sim, wire = self.make_sim()
        sim.start_session(); sim.resend_previous()
        self.assertEqual(len(wire.payloads), 2)
        original, duplicate = map(json.loads, wire.payloads)
        self.assertEqual(original["event_id"], duplicate["event_id"])
        self.assertEqual(duplicate["seq"], original["seq"] + 1)
        self.assert_protocol_event(original)
        self.assert_protocol_event(duplicate)

    def test_scenarios_emit_valid_bounded_protocol_lines(self):
        for scenario in simulator.scenarios():
            with self.subTest(scenario=scenario):
                sim, wire = self.make_sim()
                with patch.object(simulator.time, "sleep", return_value=None):
                    simulator.run_scenario(sim, scenario, 0, 0)
                if scenario == "galaxy-validation":
                    events = [json.loads(payload) for payload in wire.payloads]
                    starts = [i for i,e in enumerate(events) if e["event"] == "session_start"]
                    ends = [i for i,e in enumerate(events) if e["event"] == "session_complete"]
                    self.assertEqual(len(starts), 2)
                    self.assertLess(starts[1], ends[0])
                    self.assertEqual({e["tool"] for e in events if e["event"] == "tool_start"}, {"read","search","write","shell","edit"})
                if scenario == "visual-validation":
                    events = [json.loads(payload) for payload in wire.payloads]
                    self.assertEqual({e["event"] for e in events}, simulator.EVENTS)
                    self.assertEqual({e["tool"] for e in events if "tool" in e}, simulator.TOOLS)
                self.assertGreater(len(wire.payloads), 4)
                self.assertFalse(sim.active_sessions())
                self.assertFalse(sim.active_tools())
                for payload in wire.payloads:
                    self.assertLessEqual(len(payload.rstrip(b"\n")), simulator.MAX_LINE_BYTES)
                    self.assert_protocol_event(json.loads(payload))

    def test_randomized_run_is_reproducible_with_seed(self):
        outputs = []
        for _ in range(2):
            sim, wire = self.make_sim()
            sim.rng.seed(99)
            ticks = iter(range(20))
            with patch.object(simulator.time, "monotonic", side_effect=lambda: next(ticks)), \
                    patch.object(simulator.time, "sleep", return_value=None):
                simulator.randomized(sim, 0, 0, 3, 0.05, 0.15, 2)
            messages = self.decoded(wire)
            for payload in wire.payloads:
                self.assertLessEqual(len(payload.rstrip(b"\n")), simulator.MAX_LINE_BYTES)
            for event in messages:
                self.assert_protocol_event(event)
            outputs.append([(m["event"], m.get("agent_id"), m.get("tool_id")) for m in messages])
        self.assertEqual(outputs[0], outputs[1])


if __name__ == "__main__":
    unittest.main()
