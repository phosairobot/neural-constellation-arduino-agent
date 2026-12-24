"""Sanitized M07 concurrency/order regressions; no provider/configuration access."""
from concurrent.futures import ThreadPoolExecutor
import json
from pathlib import Path
import tempfile
import threading
import time
import unittest
from unittest.mock import patch
from integrations.claude_code.adapter import process
from integrations.claude_code.hook import run
from test_claude_code import hook


class ClaudeBurstTests(unittest.TestCase):
    def test_completion_first_unknown_session_and_subagent(self):
        for terminal in ("PostToolUse", "PostToolUseFailure"):
            state={}
            p=dict(tool_use_id="opaque-input",tool_name="Read",prompt="PRIVATE",tool_input={"x":"PRIVATE"})
            self.assertEqual(process(state,hook(terminal,**p)),[])
            self.assertEqual(process(state,hook(terminal,**p)),[])
            events=process(state,hook("PreToolUse",**p))
            self.assertEqual([e["event"] for e in events], ["session_start","agent_start","tool_start","tool_error" if terminal.endswith("Failure") else "tool_complete"])
            self.assertEqual(events[-1]["tool_id"],events[-2]["tool_id"])
            self.assertEqual(process(state,hook(terminal,**p)),[])
            self.assertEqual(process(state,hook("PreToolUse",**p)),[])
            self.assertNotIn("PRIVATE",json.dumps(state)+json.dumps(events))
            self.assertNotIn("opaque-input",json.dumps(state))
        state={}
        self.assertEqual(process(state,hook("SubagentStop",agent_id="child")),[])
        events=process(state,hook("SubagentStart",agent_id="child"))
        self.assertEqual([e["event"] for e in events],["session_start","agent_start","agent_start","agent_complete"])
        self.assertIn("parent_id",events[-2])
        # Real SubagentStart can arrive after a child tool initialized the branch.
        state={}
        process(state,hook("SubagentStop",agent_id="child"))
        process(state,hook("PreToolUse",agent_id="child",tool_use_id="t",tool_name="Read"))
        events=process(state,hook("SubagentStart",agent_id="child"))
        self.assertEqual([e["event"] for e in events],["agent_complete"])
        self.assertFalse(state["pending_terminals"])
        self.assertFalse(next(iter(state["sessions"].values()))["tools"])

    def test_pending_expiry_capacity_and_session_cleanup(self):
        state={}
        with patch("integrations.claude_code.adapter.time.monotonic",return_value=10):
            for i in range(40):
                process(state,hook("PostToolUse",tool_use_id=str(i)))
        self.assertEqual(len(state["pending_terminals"]),32)
        self.assertEqual(state["accounting"]["pending_capacity_rejected"],8)
        with patch("integrations.claude_code.adapter.time.monotonic",return_value=16):
            events=process(state,hook("PreToolUse",tool_use_id="0",tool_name="Read"))
        self.assertEqual(events[-1]["event"],"tool_start")
        self.assertEqual(state["accounting"]["pending_expired"],32)
        ended=process(state,hook("SessionEnd"))
        self.assertEqual([e["event"] for e in ended],["agent_complete","session_complete"])
        self.assertEqual(process(state,hook("PostToolUse",tool_use_id="0")),[])
        self.assertEqual(process(state,hook("PreToolUse",tool_use_id="late",tool_name="Read")),[])
        self.assertFalse(state["pending_terminals"])

    def test_concurrent_hook_transactions_preserve_tools(self):
        with tempfile.TemporaryDirectory() as root:
            sent=[]
            def sender(events,**kwargs):
                time.sleep(.005)
                sent.extend(events)
            run(root,hook("SessionStart"),sender=sender)
            def wave(kind):
                barrier=threading.Barrier(12)
                def invoke(number):
                    barrier.wait(timeout=3)
                    run(root,hook(kind,tool_use_id=str(number),tool_name="Read"),sender=sender)
                with ThreadPoolExecutor(max_workers=12) as executor:
                    list(executor.map(invoke,range(12)))
            wave("PreToolUse");wave("PostToolUse")
            starts=[e for e in sent if e["event"]=="tool_start"]
            finishes=[e for e in sent if e["event"]=="tool_complete"]
            self.assertEqual(len(starts),12)
            self.assertEqual({e["tool_id"] for e in starts},{e["tool_id"] for e in finishes})
            data=json.loads((Path(root)/"diagnostics.json").read_text())
            self.assertEqual(data["hook_invocations"],25)
            self.assertEqual(data["tcp_written_events"],26)
            self.assertEqual(data.get("lock_timeout",0),0)
            self.assertEqual((Path(root)/"diagnostics.json").stat().st_mode & 0o777,0o600)

    def test_bounded_lock_timeout_and_unavailable_accounted(self):
        import fcntl
        with tempfile.TemporaryDirectory() as root:
            with (Path(root)/"state.lock").open("a") as lock:
                fcntl.flock(lock,fcntl.LOCK_EX | fcntl.LOCK_NB)
                start=time.monotonic()
                run(root,hook("SessionStart"),sender=lambda *a,**k:self.fail("locked"))
                self.assertLess(time.monotonic()-start,1.1)
            def offline(*a,**k): raise OSError("PRIVATE")
            with self.assertRaises(OSError):run(root,hook("SessionStart"),sender=offline)
            data=json.loads((Path(root)/"diagnostics.json").read_text())
            self.assertEqual(data["lock_timeout"],1)
            self.assertEqual(data["io_or_delivery_failure"],1)
            self.assertNotIn("PRIVATE",json.dumps(data))
            self.assertFalse((Path(root)/"metadata.json").exists())

    def test_long_session_and_rapid_turns_are_bounded(self):
        state={};process(state,hook("SessionStart"))
        for number in range(1000):
            token=str(number)
            process(state,hook("UserPromptSubmit",prompt_id=token))
            process(state,hook("PreToolUse",tool_use_id=token,tool_name="Read",prompt_id=token))
            process(state,hook("PostToolUse",tool_use_id=token,prompt_id=token))
            process(state,hook("Stop",prompt_id=token))
        self.assertLess(len(json.dumps(state)),262144)
        session=next(iter(state["sessions"].values()))
        self.assertFalse(session["tools"])
        self.assertLessEqual(len(session["seen"]),64)
        self.assertEqual(state["accounting"]["normalized_tool_complete"],1000)
        self.assertLess(len(state["accounting"]),32)


class TimedFirmwareBurstTests(unittest.TestCase):
    def test_simulator_burst_through_actual_parser(self):
        import io
        import shutil
        import subprocess
        from tools import event_simulator as simulator
        if not shutil.which("c++") or not Path(".pio/libdeps/arduino_nano_esp32/ArduinoJson/src").is_dir():
            self.skipTest("requires C++ compiler and installed ArduinoJson")
        with tempfile.TemporaryDirectory() as root:
            wire=Path(root)/"burst.jsonl";elapsed=[0.0];intervals=[]
            def wait(seconds):
                intervals.append(seconds);elapsed[0]+=seconds
            with wire.open("wb") as stream:
                sim=simulator.EventSimulator(stream.write,summary=io.StringIO(),nonce="bursttest",clock_ms=lambda:round(elapsed[0]*1000))
                with patch.object(simulator.time,"sleep",side_effect=wait):
                    simulator.run_scenario(sim,"burst-validation",0,0)
            self.assertEqual(set(intervals),{.02,.1,.25,.5,1.0})
            executable=Path(root)/"burst"
            subprocess.run(["c++","-std=c++11","-O2","-Wall","-Wextra","-pedantic","-Iinclude",
                            "-I.pio/libdeps/arduino_nano_esp32/ArduinoJson/src",
                            "src/GraphEngine.cpp","src/PhysicsEngine.cpp","src/ConstellationEngine.cpp",
                            "src/EventEngine.cpp","src/SerialProtocol.cpp","test/native/test_burst_pipeline.cpp",
                            "-o",str(executable)],check=True,capture_output=True,timeout=60)
            result=subprocess.run([str(executable),str(wire)],check=True,capture_output=True,text=True,timeout=30)
            self.assertIn("minimum lifetime, graph mutations, effects and cleanup passed",result.stdout)
            self.assertIn("349 accepted",result.stdout)
            self.assertEqual(len(wire.read_text().splitlines()),349)
            print(result.stdout.strip())
