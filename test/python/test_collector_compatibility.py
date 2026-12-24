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
            from itertools import zip_longest
            fixtures=[json.loads(Path("test/fixtures/claude_hooks.json").read_text()),json.loads(Path("test/fixtures/codex_hooks.json").read_text())]
            states=[{},{}];tools=[{},{}]
            with wire.open("ab") as stream:
                for pair in zip_longest(*fixtures):
                    for provider,hook in enumerate(pair):
                        if hook is None:continue
                        hook=dict(hook,session_id="shared-provider-session")
                        if "agent_id" in hook:hook["agent_id"]="shared-child"
                        if "tool_use_id" in hook:
                            mapping=tools[provider]
                            mapping.setdefault(hook["tool_use_id"],"shared-tool-"+str(len(mapping)))
                            hook["tool_use_id"]=mapping[hook["tool_use_id"]]
                        for event in (process if provider==0 else codex_process)(states[provider],hook):
                            stream.write(encode(normalizer.normalize(event)))
            executable=root/"parser"
            subprocess.run(["c++","-std=c++11","-O2","-Wall","-Wextra","-pedantic","-Iinclude",
                            "-I.pio/libdeps/arduino_nano_esp32/ArduinoJson/src",
                            "src/GraphEngine.cpp","src/PhysicsEngine.cpp","src/ConstellationEngine.cpp",
                            "src/EventEngine.cpp","src/SerialProtocol.cpp",
                            "test/native/test_collector_protocol.cpp","-o",str(executable)],
                           check=True,capture_output=True,timeout=60)
            result=subprocess.run([str(executable),str(wire)],check=True,capture_output=True,text=True,timeout=10)
            self.assertIn("71 accepted, 71 lines, 0 invalid, 0 EventEngine rejected",result.stdout)
