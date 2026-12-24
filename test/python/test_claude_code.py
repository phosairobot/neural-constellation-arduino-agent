import copy
import io
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch
from integrations.claude_code.adapter import process, opaque, CATEGORIES, HOOKS
from integrations.claude_code.hook import run
from integrations.claude_code.__main__ import merge, main as configure, MARKER
from collector.protocol import Normalizer, encode

FIXTURE=Path("test/fixtures/claude_hooks.json")

def hook(kind,session="test-session",**fields):
    return dict(hook_event_name=kind,session_id=session,**fields)


class AdapterTests(unittest.TestCase):
    def test_fixture_lifecycle_and_privacy(self):
        state={};events=[]
        for item in json.loads(FIXTURE.read_text()):
            dirty=dict(item,prompt="PRIVATE_CANARY",tool_input={"command":"PRIVATE_CANARY"},tool_response="PRIVATE_CANARY",cwd="PRIVATE_CANARY",transcript_path="PRIVATE_CANARY")
            events.extend(process(state,dirty))
        self.assertNotIn("PRIVATE_CANARY",json.dumps(state)+json.dumps(events))
        self.assertEqual(events[0]["event"],"session_start")
        self.assertEqual(events[-1]["event"],"session_complete")
        self.assertIn("tool_error",[e["event"] for e in events])
        normalizer=Normalizer()
        for e in events:
            self.assertEqual(e["agent"],"claude-code")
            self.assertLessEqual(len(encode(normalizer.normalize(e))),385)
        starts={e["tool_id"]:e for e in events if e["event"]=="tool_start"}
        for event in events:
            if event["event"] in ("tool_complete","tool_error"):
                self.assertEqual(starts[event["tool_id"]]["agent_id"],event["agent_id"])
        branches=[e for e in events if "parent_id" in e]
        self.assertEqual(len(branches),1)

    def test_identifiers_concurrency_duplicate_and_resume(self):
        state={};a=process(state,hook("SessionStart","a"*100));b=process(state,hook("SessionStart","b"*100))
        self.assertNotEqual(a[0]["session"],b[0]["session"])
        self.assertEqual(len(a[0]["session"]),32)
        self.assertEqual(process(state,hook("SessionStart","a"*100)),[])
        self.assertEqual(opaque("session","a"*100),opaque("session","a"*100))
        process(state,hook("SessionEnd","a"*100))
        resumed=process(state,hook("SessionStart","a"*100))
        self.assertNotEqual(resumed[0]["session"],a[0]["session"])
        process(state,hook("UserPromptSubmit","b"*100,prompt_id="p1"))
        stopped=process(state,hook("Stop","b"*100,prompt_id="p1"))
        self.assertEqual(stopped[0]["event"],"agent_complete")
        newer=process(state,hook("UserPromptSubmit","b"*100,prompt_id="p2"))
        self.assertEqual(newer[0]["event"],"agent_start")
        self.assertEqual(process(state,hook("Stop","b"*100,prompt_id="p1")),[])

    def test_tools_missing_unexpected_and_classification(self):
        state={}
        for payload in ({},hook("Invented"),hook("PreToolUse")):
            with self.assertRaises(ValueError):process(copy.deepcopy(state),payload)
        self.assertEqual(process({},hook("PostToolUse",tool_use_id="unknown")),[])
        for name,category in {**CATEGORIES,"unknown-secret-name":"other"}.items():
            state={}
            output=process(state,hook("PreToolUse",tool_use_id="tool",tool_name=name))
            self.assertEqual(output[-1]["tool"],category)
            self.assertEqual(process(state,hook("PreToolUse",tool_use_id="tool",tool_name=name)),[])
            ended=process(state,hook("PostToolUseFailure",tool_use_id="tool",tool_name=name))
            self.assertEqual(ended[0]["tool_id"],output[-1]["tool_id"])
            self.assertEqual(process(state,hook("PostToolUseFailure",tool_use_id="tool",tool_name=name)),[])

    def test_two_subagents_same_prompt(self):
        state={};process(state,hook("SessionStart"))
        for child in ("one","two"):
            process(state,hook("SubagentStart",agent_id=child,prompt_id="p"))
        for child in ("one","two"):
            self.assertEqual(process(state,hook("SubagentStop",agent_id=child,prompt_id="p"))[0]["event"],"agent_complete")
        self.assertEqual(process(state,hook("StopFailure"))[0]["event"],"agent_error")

    def test_store_failure_lock_and_private_metadata(self):
        with tempfile.TemporaryDirectory() as root:
            def unavailable(*args,**kwargs):raise OSError("private")
            with self.assertRaises(OSError):run(root,hook("SessionStart"),sender=unavailable)
            self.assertFalse((Path(root)/"metadata.json").exists())
            sent=[]
            run(root,hook("SessionStart"),sender=lambda events,**kw:sent.extend(events))
            run(root,hook("SessionStart"),sender=lambda events,**kw:sent.extend(events))
            self.assertEqual(len(sent),2)
            raw=(Path(root)/"metadata.json").read_text()
            self.assertNotIn("test-session",raw)
            self.assertLess(len(raw),262144)
            self.assertEqual((Path(root)/"metadata.json").stat().st_mode & 0o777,0o600)

    def test_lock_contention_and_bounded_sessions(self):
        import fcntl
        with tempfile.TemporaryDirectory() as root:
            with (Path(root)/"state.lock").open("a") as lock:
                fcntl.flock(lock,fcntl.LOCK_EX | fcntl.LOCK_NB)
                sender=unittest.mock.Mock()
                run(root,hook("SessionStart"),sender=sender)
                sender.assert_not_called()
        state={}
        for number in range(4):
            self.assertTrue(process(state,hook("SessionStart",str(number))))
        self.assertEqual(process(state,hook("SessionStart","fifth")),[])
        for number in range(70):
            process(state,hook("SessionEnd",str(number%4)))
            process(state,hook("SessionStart",str(number)))
            process(state,hook("SessionEnd",str(number)))
        self.assertLessEqual(len(state["sessions"]),64)

    def test_out_of_order_terminal_waits_for_real_start(self):
        state={};process(state,hook("SessionStart"))
        self.assertEqual(process(state,hook("PostToolUse",tool_use_id="late",tool_name="Read")),[])
        events=process(state,hook("PreToolUse",tool_use_id="late",tool_name="Read"))
        self.assertEqual([e["event"] for e in events],["tool_start","tool_complete"])
        self.assertEqual(events[0]["tool_id"],events[1]["tool_id"])
        self.assertFalse(state["pending_terminals"])

    def test_silent_executable_collector_unavailable(self):
        with tempfile.TemporaryDirectory() as root:
            result=subprocess.run([sys.executable,"integrations/claude_code/hook.py","--state-dir",root,"--port","1"],input=json.dumps(hook("SessionStart")),capture_output=True,text=True,timeout=2)
            self.assertEqual((result.returncode,result.stdout,result.stderr),(0,"",""))


class SettingsTests(unittest.TestCase):
    def test_merge_idempotence_and_removal(self):
        original={"permissions":{"allow":["Read"]},"hooks":{"PreToolUse":[{"matcher":"Read","hooks":[{"type":"command","command":"existing"}]}]}}
        command="/absolute/python /absolute/hook.py "+MARKER
        merged=merge(original,command)
        self.assertEqual(merge(merged,command),merged)
        self.assertEqual(merge(merged,command,remove=True),original)
        self.assertEqual(len(merged["hooks"]),len(HOOKS))
        self.assertTrue(all(h["async"] for groups in merged["hooks"].values() for group in groups for h in group["hooks"] if h["command"]==command))

    def test_preview_install_remove_temp_only(self):
        with tempfile.TemporaryDirectory() as root:
            path=Path(root)/"settings.json"
            args=["install","--settings",str(path),"--state-dir",str(Path(root)/"state")]
            with patch("sys.stdout",new=io.StringIO()):
                self.assertEqual(configure(args),0)
                self.assertFalse(path.exists())
                self.assertEqual(configure(args+["--apply"]),0)
                first=json.loads(path.read_text())
                self.assertEqual(configure(args+["--apply"]),0)
                self.assertEqual(json.loads(path.read_text()),first)
                self.assertEqual(configure(["remove"]+args[1:]+["--apply"]),0)
                self.assertEqual(json.loads(path.read_text()),{})
