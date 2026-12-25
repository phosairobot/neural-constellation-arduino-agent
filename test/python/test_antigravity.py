import io
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
import unittest
from unittest.mock import patch

from collector.protocol import Normalizer, encode
from integrations.antigravity import adapter
from integrations.antigravity.hook import drain, enqueue, main as hook_main
from integrations.antigravity.install import HOOK_KEY, MARKER, configure, handlers, merge, permitted
from integrations.setup import dispatch


class AntigravityAdapterTests(unittest.TestCase):
    def test_sanitized_fixture_mapping_and_protocol(self):
        state = {}
        events = []
        fixture = json.loads(Path("test/fixtures/antigravity_hooks.json").read_text())
        for payload in fixture:
            events.extend(adapter.process(state, payload))
        serialized = json.dumps({"events": events, "state": state})
        for canary in ("PRIVATE_PROMPT_CANARY", "PRIVATE_PATH_CANARY", "PRIVATE_CONTENT_CANARY",
                       "PRIVATE_RESULT_CANARY", "PRIVATE_QUERY_CANARY", "PRIVATE_COMMAND_CANARY",
                       "PRIVATE_ERROR_CANARY"):
            self.assertNotIn(canary, serialized)
        kinds = [event["event"] for event in events]
        self.assertIn("session_start", kinds)
        self.assertIn("session_complete", kinds)
        self.assertIn("tool_error", kinds)
        self.assertNotIn("prompt_received", kinds)
        self.assertEqual({event["tool"] for event in events if "tool" in event},
                         {"read", "search", "write", "edit", "shell", "other"})
        child = next(event for event in events if event.get("parent_id"))
        self.assertEqual(child["agent"], "antigravity")
        normalizer = Normalizer()
        for event in events:
            wire = encode(normalizer.normalize(event))
            self.assertLessEqual(len(wire.rstrip(b"\n")), 384)
            self.assertEqual(len(normalizer.normalize(event)["event_id"]), 32)

    def test_fully_idle_resumption_and_child_lifecycle(self):
        state = {}
        root = {"hookEventName": "SessionStart", "conversationId": "root-id"}
        first = adapter.process(state, root)
        self.assertEqual([item["event"] for item in first], ["session_start", "agent_start"])
        child = {"hookEventName": "SessionStart", "conversationId": "child-id", "rootConversationId": "root-id"}
        child_events = adapter.process(state, child)
        self.assertEqual([item["event"] for item in child_events], ["agent_start"])
        self.assertEqual(child_events[0]["parent_id"], first[1]["agent_id"])
        active_stop = {"hookEventName": "Stop", "conversationId": "root-id", "fullyIdle": False}
        self.assertEqual(adapter.process(state, active_stop), [])
        completed_stop = dict(active_stop, fullyIdle=True)
        self.assertEqual([item["event"] for item in adapter.process(state, completed_stop)],
                         ["agent_complete", "agent_complete", "session_complete"])
        resumed = dict(root, hookEventName="PreInvocation")
        resumed_events = adapter.process(state, resumed)
        self.assertEqual([item["event"] for item in resumed_events], ["session_start", "agent_start"])
        self.assertNotEqual(resumed_events[0]["session"], first[0]["session"])

    def test_tool_pairing_duplicates_and_out_of_order(self):
        state = {}
        start = {"hookEventName": "PreToolUse", "conversationId": "root-id",
                 "toolCall": {"id": "call-id", "name": "run_command", "args": {"CommandLine": "secret"}}}
        terminal = {"hookEventName": "PostToolUse", "conversationId": "root-id",
                    "toolCall": {"id": "call-id", "name": "run_command"}, "result": "secret"}
        self.assertEqual(adapter.process(state, terminal), [])
        started = adapter.process(state, start)
        self.assertEqual([item["event"] for item in started], ["session_start", "agent_start", "tool_start"])
        self.assertEqual(adapter.process(state, start), [])
        finished = adapter.process(state, terminal)
        self.assertEqual([item["event"] for item in finished], ["tool_complete"])
        self.assertEqual(finished[0]["tool_id"], started[-1]["tool_id"])
        self.assertEqual(adapter.process(state, terminal), [])

    def test_validation_and_provider_isolation(self):
        for payload in ({}, {"hookEventName": "Unknown", "conversationId": "x"},
                        {"hookEventName": "SessionStart", "conversationId": ""},
                        {"hookEventName": "PreToolUse", "conversationId": "x"}):
            with self.assertRaises(ValueError):
                adapter.sanitize(payload)
        antigravity = adapter.process({}, {"hookEventName": "SessionStart", "conversationId": "same"})
        from integrations.claude_code.adapter import process as claude_process
        claude = claude_process({}, {"hook_event_name": "SessionStart", "session_id": "same"})
        self.assertNotEqual(antigravity[0]["session"], claude[0]["session"])


class AntigravityHookTests(unittest.TestCase):
    def test_private_bounded_spool_and_fifo_drain(self):
        with tempfile.TemporaryDirectory() as temporary:
            folder = Path(temporary) / "state"
            first = adapter.sanitize({"hookEventName": "SessionStart", "conversationId": "secret-id"})
            second = adapter.sanitize({"hookEventName": "PreInvocation", "conversationId": "secret-id",
                                       "lastUserInput": "PRIVATE_CANARY"})
            self.assertTrue(enqueue(folder, first))
            self.assertTrue(enqueue(folder, second))
            self.assertTrue(enqueue(folder, second))  # queue remains bounded but can accept another item
            data = (folder / "pending.jsonl").read_text()
            self.assertNotIn("secret-id", data)
            self.assertNotIn("PRIVATE_CANARY", data)
            seen = []
            def sender(events, **kwargs):
                seen.extend(events)
            drain(folder, sender=sender)
            self.assertEqual([event["event"] for event in seen], ["session_start", "agent_start"])
            self.assertEqual((folder / "pending.jsonl").read_bytes(), b"")
            self.assertEqual((folder / "pending.jsonl").stat().st_mode & 0o777, 0o600)

    def test_concurrent_enqueue_is_complete_and_bounded(self):
        with tempfile.TemporaryDirectory() as temporary:
            folder = Path(temporary) / "state"
            records = [adapter.sanitize({"hookEventName":"PreInvocation",
                                         "conversationId":f"conversation-{index}"})
                       for index in range(48)]
            with ThreadPoolExecutor(max_workers=12) as pool:
                accepted = list(pool.map(lambda item: enqueue(folder, item), records))
            self.assertTrue(all(accepted))
            lines = (folder / "pending.jsonl").read_text().splitlines()
            self.assertEqual(len(lines), 48)
            self.assertTrue(all(json.loads(line)["hookEventName"] == "PreInvocation" for line in lines))

    def test_collector_unavailable_drops_sanitized_record_without_retry(self):
        with tempfile.TemporaryDirectory() as temporary:
            folder = Path(temporary) / "state"
            item = adapter.sanitize({"hookEventName":"SessionStart","conversationId":"offline-id"})
            self.assertTrue(enqueue(folder, item))
            def unavailable(*args, **kwargs):
                raise OSError("private transport detail")
            drain(folder, sender=unavailable)
            self.assertEqual((folder / "pending.jsonl").read_bytes(), b"")
            self.assertFalse((folder / "metadata.json").exists())
            self.assertNotIn("offline-id", (folder / "diagnostics.json").read_text())

    def test_noop_hook_contract_and_fail_open(self):
        from integrations.antigravity.hook import neutral
        self.assertEqual(neutral("PreToolUse"), {"decision": "allow"})
        self.assertEqual(neutral("Stop"), {"decision": "stop"})
        self.assertEqual(neutral("PostToolUse"), {})
        output = io.StringIO()
        with patch("sys.stdout", new=output), patch("integrations.antigravity.hook._read_payload",
                                                     side_effect=ValueError("invalid")):
            result = hook_main(["--state-dir", "/tmp/nc-antigravity-hook-test", "--settings-path",
                                "/tmp/no-hooks", "--global-settings", "/tmp/no-global"])
            self.assertEqual(result, 0)
            self.assertEqual(json.loads(output.getvalue()), {})

    def test_detached_worker_entry_point(self):
        with patch("integrations.antigravity.hook.drain") as worker:
            self.assertEqual(hook_main(["--drain", "--state-dir", "/tmp/nc-antigravity-drain-test"]), 0)
            worker.assert_called_once_with("/tmp/nc-antigravity-drain-test", "127.0.0.1", 8765)


class AntigravityInstallerTests(unittest.TestCase):
    def test_native_merge_idempotence_and_selective_removal(self):
        original = {"other": {"SessionStart": [{"type": "command", "command": "keep"}]},
                    HOOK_KEY: {"PreToolUse": [{"matcher": "run_command", "hooks": [
                        {"type": "command", "command": "other-hook"}]}]}}
        command = f"/usr/bin/python3 /repo/integrations/antigravity/hook.py {MARKER}"
        first = merge(original, command)
        second = merge(first, command)
        self.assertEqual(first, second)
        self.assertEqual(first["other"], original["other"])
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "hooks.json"
            path.write_text(json.dumps(first))
            self.assertEqual(len(handlers(path)), 6)
        removed = merge(first, command, remove=True)
        self.assertEqual(removed, original)

    def test_configure_preview_backup_uninstall_and_scope_guard(self):
        with tempfile.TemporaryDirectory() as temporary, patch("sys.stdout", new=io.StringIO()):
            root = Path(temporary); project = root / "project"; project.mkdir()
            local = project / ".agents/hooks.json"; global_file = root / ".gemini/config/hooks.json"
            state = root / "state"
            local.parent.mkdir(parents=True)
            original = {"unrelated": {"enabled": False}}
            local.write_text(json.dumps(original))
            before = local.read_bytes()
            self.assertEqual(configure("install", local, state, global_file), 0)
            self.assertEqual(local.read_bytes(), before)
            self.assertEqual(configure("install", global_file, state, global_file, apply=True), 0)
            self.assertTrue(permitted(global_file, global_file, {"cwd": str(project)}))
            self.assertEqual(configure("install", local, state, global_file, apply=True), 0)
            self.assertEqual(len(handlers(local)), 6)
            self.assertTrue(permitted(local, global_file, {"cwd": str(project)}))
            self.assertFalse(permitted(global_file, global_file, {"cwd": str(project)}))
            self.assertEqual(configure("install", local, state, global_file, apply=True), 0)
            self.assertEqual(len(list(local.parent.glob("*.nc-backup-*"))), 1)
            self.assertEqual(configure("remove", local, state, global_file, apply=True), 0)
            self.assertEqual(json.loads(local.read_text()), original)
            self.assertTrue(permitted(global_file, global_file, {"cwd": str(project)}))
            self.assertEqual(configure("remove", global_file, state, global_file, apply=True), 0)
            self.assertEqual(handlers(global_file), [])

    def test_provider_selection_keeps_both_and_adds_all(self):
        calls = []
        def fake(name, *args):
            calls.append(name)
            return 0
        with patch("integrations.setup._run_provider", side_effect=fake):
            dispatch("both", Path("/tmp/project"), False, True, False, False, "/tmp")
            self.assertEqual(calls, ["claude", "codex"])
            calls.clear()
            dispatch("all", Path("/tmp/project"), False, True, False, False, "/tmp")
            self.assertEqual(calls, ["claude", "codex", "antigravity"])


if __name__ == "__main__":
    unittest.main()
