"""Compile the actual approved firmware parser against collector-generated wire data."""
import io
import json
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from unittest.mock import patch
from collector.protocol import Normalizer, encode
from test_event_simulator import simulator


class FirmwareContractTests(unittest.TestCase):
    @unittest.skipUnless(shutil.which("c++") and Path(".pio/libdeps/arduino_nano_esp32/ArduinoJson/src").is_dir(),
                         "requires native C++ compiler and installed firmware ArduinoJson dependency")
    def test_actual_m05_parser(self):
        with tempfile.TemporaryDirectory(prefix="nc-collector-contract-") as temporary:
            root=Path(temporary)
            wire=root/"events.jsonl"
            normalizer=Normalizer()
            with wire.open("wb") as stream:
                def write(payload):
                    stream.write(encode(normalizer.normalize(json.loads(payload))))
                    return len(payload)
                for name in ("visual-validation","galaxy-validation"):
                    sim=simulator.EventSimulator(write,summary=io.StringIO())
                    with patch.object(simulator.time,"sleep",return_value=None):
                        simulator.run_scenario(sim,name,0,0)
            from integrations.claude_code.adapter import process
            from integrations.codex.adapter import process as codex_process
            from integrations.antigravity.adapter import process as antigravity_process
            fixtures=[json.loads(Path("test/fixtures/claude_hooks.json").read_text()),
                      json.loads(Path("test/fixtures/codex_hooks.json").read_text()),
                      json.loads(Path("test/fixtures/antigravity_hooks.json").read_text())]
            adapters=[process,codex_process,antigravity_process]
            states=[{},{},{}]
            def select(index, event):
                return next(dict(item, **({"session_id":"shared-provider-session"}
                                          if index < 2 else {}))
                            for item in fixtures[index]
                            if item.get("hook_event_name", item.get("hookEventName")) == event)
            # Keep all three provider sessions live together, then interleave
            # one matched tool transaction per provider within existing limits.
            actions=[(0,select(0,"SessionStart")),(1,select(1,"SessionStart")),
                     (2,select(2,"SessionStart")),(0,select(0,"PreToolUse")),
                     (1,select(1,"PreToolUse")),(2,select(2,"PreToolUse")),
                     (0,select(0,"PostToolUse")),(1,select(1,"PostToolUse")),
                     (2,select(2,"PostToolUse")),(0,select(0,"SessionEnd")),
                     (1,select(1,"SessionEnd")),
                     (2,{"hookEventName":"Stop","conversationId":"conversation-root",
                         "rootConversationId":"conversation-root","fullyIdle":True,
                         "terminationReason":"NO_TOOL_CALL"})]
            accepted = 0
            with wire.open("ab") as stream:
                for provider,hook in actions:
                    for event in adapters[provider](states[provider],hook):
                        stream.write(encode(normalizer.normalize(event)))
                        accepted += 1
            executable=root/"parser"
            subprocess.run(["c++","-std=c++11","-O2","-Wall","-Wextra","-pedantic","-Iinclude",
                            "-I.pio/libdeps/arduino_nano_esp32/ArduinoJson/src",
                            "src/GraphEngine.cpp","src/PhysicsEngine.cpp","src/ConstellationEngine.cpp",
                            "src/EventEngine.cpp","src/SerialProtocol.cpp",
                            "test/native/test_collector_protocol.cpp","-o",str(executable)],
                           check=True,capture_output=True,timeout=60)
            result=subprocess.run([str(executable),str(wire)],capture_output=True,text=True,timeout=10)
            self.assertEqual(result.returncode,0,result.stdout+result.stderr)
            self.assertIn(f"{45 + accepted} accepted, {45 + accepted} lines, 0 invalid, 0 EventEngine rejected",result.stdout)
