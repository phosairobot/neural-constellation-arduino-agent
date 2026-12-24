"""Read only allowlisted hook metadata; never inspect transcripts or tool content."""
import hashlib
import json
import uuid
import time

HOOKS = ("SessionStart", "SessionEnd", "UserPromptSubmit", "PreToolUse", "PostToolUse",
         "PostToolUseFailure", "SubagentStart", "SubagentStop", "Stop", "StopFailure")
ALLOW = {"hook_event_name", "session_id", "agent_id", "tool_use_id", "tool_name", "prompt_id"}
CATEGORIES = {"Read": "read", "Write": "write", "Edit": "edit", "MultiEdit": "edit",
              "NotebookEdit": "edit", "Bash": "shell", "PowerShell": "shell",
              "Grep": "search", "Glob": "search", "WebSearch": "search", "WebFetch": "read"}


def opaque(*parts):
    return hashlib.sha256(json.dumps(parts, ensure_ascii=True, separators=(",", ":")).encode()).hexdigest()[:32]


def metadata(payload):
    if not isinstance(payload, dict):
        raise ValueError("invalid_metadata")
    result = {}
    for key in ALLOW:
        if key in payload:
            value = payload[key]
            if not isinstance(value, str) or not 1 <= len(value) <= 512:
                raise ValueError("invalid_metadata")
            result[key] = value
    if result.get("hook_event_name") not in HOOKS or "session_id" not in result:
        raise ValueError("unsupported_or_missing_metadata")
    return result


def process(state, payload, provider="claude-code", categories=None):
    # Keep M08's existing processor unchanged. Reconcile only Claude callbacks.
    if provider != "claude-code":
        return _process(state, payload, provider, categories)
    p = metadata(payload)
    counts = state.setdefault("accounting", {})
    def count(name): counts[name] = counts.get(name, 0) + 1
    count("hooks_processed")
    pending = state.setdefault("pending_terminals", {})
    now = time.monotonic()
    for key, value in list(pending.items()):
        if not 0 <= now - value["at"] < 5:
            del pending[key]; count("pending_expired")
    sid = opaque("session", p["session_id"])
    s = state.get("sessions", {}).get(sid)
    kind = p["hook_event_name"]
    if not s and kind in ("SessionStart", "UserPromptSubmit", "PreToolUse", "SubagentStart"):
        if sum(not value["closed"] for value in state.get("sessions", {}).values()) >= 4:
            count("session_capacity_rejected")
    agent = opaque("subagent", sid, p["agent_id"]) if "agent_id" in p else None
    tool = opaque("tool", sid, agent or "main", p["tool_use_id"]) if "tool_use_id" in p else None
    key = opaque(sid, "tool" if tool else "agent", tool or agent or "missing")
    terminal = kind in ("PostToolUse", "PostToolUseFailure", "SubagentStop")
    if kind in ("PostToolUse", "PostToolUseFailure") and tool is None:
        raise ValueError("missing_tool_metadata")
    already_seen = s and opaque(kind, sid, s["session_generation"], agent or "main", tool or agent) in s["seen"]
    known = s and (tool in s["tools"] if tool else agent in s["agents"])
    if terminal and (tool or agent) and not known and not already_seen and not (s and s["closed"]):
        # Preserve only opaque identity and a verified terminal kind. Never
        # fabricate an unobserved start; a matching real start must follow.
        if key in pending:
            count("duplicate_pending")
        elif len(pending) < 32:
            pending[key] = dict(at=now, kind=kind, session=sid)
            count("terminal_deferred")
        else:
            count("pending_capacity_rejected")
        return []
    output = _process(state, p, provider, categories)
    if kind in ("PreToolUse", "SubagentStart") and key in pending:
        # A child tool may already have structurally initialized its agent.
        # The real SubagentStart still resolves the deferred stop in that case.
        current = state.get("sessions", {}).get(sid)
        active = current and (tool in current["tools"] if tool else agent in current["agents"])
        if active:
            delayed = pending.pop(key)
            output += _process(state, dict(p, hook_event_name=delayed["kind"]), provider, categories)
            count("terminal_reconciled")
    if kind == "SessionEnd":
        for key in [k for k, v in pending.items() if v["session"] == sid]:
            del pending[key]; count("pending_closed")
    if not output: count("no_normalized_events")
    for event in output: count("normalized_" + event["event"])
    return output


def _process(state, payload, provider="claude-code", categories=None):
    p = metadata(payload)
    hook = p["hook_event_name"]
    sid = opaque("session", p["session_id"]) if provider == "claude-code" else opaque(provider, "session", p["session_id"])
    sessions = state.setdefault("sessions", {})
    s = sessions.get(sid)
    if s is None:
        if hook in ("SessionEnd", "Stop", "StopFailure", "SubagentStop", "PostToolUse", "PostToolUseFailure"):
            return []
        if len(sessions) >= 64:
            closed = next((key for key, value in sessions.items() if value["closed"]), None)
            if closed is None:
                return []
            del sessions[closed]
        if sum(not value["closed"] for value in sessions.values()) >= 4:
            return []
        s = dict(main=None, generation=0, agents={}, tools={}, seen=[], closed=False)
        sessions[sid] = s
        fresh = True
    else:
        fresh = False
    if s["closed"]:
        # SessionStart can explicitly resume the provider session; use a new wire generation.
        if hook != "SessionStart":
            return []
        s.update(main=None, agents={}, tools={}, closed=False, seen=[])
        s["generation"] += 1
        fresh = True
    wire_session = opaque(sid, "wire", s.get("session_generation", 0))
    if fresh:
        s["session_generation"] = s.get("session_generation", 0) + 1
        wire_session = opaque(sid, "wire", s["session_generation"])
    aid = opaque("subagent", sid, p["agent_id"]) if "agent_id" in p else None
    tool = opaque("tool", sid, aid or "main", p["tool_use_id"]) if "tool_use_id" in p else None
    # Prompt IDs identify turns without reading prompt text. Without one, prompt dedup is unavailable.
    token = tool or p.get("prompt_id") or (aid if aid else str(s["generation"]))
    if hook == "UserPromptSubmit" and "prompt_id" not in p:
        token = uuid.uuid4().hex
    key = opaque(hook, sid, s["session_generation"], aid or "main", token)
    if key in s["seen"]:
        return []
    if hook == "UserPromptSubmit" and "prompt_id" in p:
        s["current_prompt"] = opaque("prompt", p["prompt_id"])
    elif aid is None and hook not in ("SessionStart", "SessionEnd") and "prompt_id" in p and s.get("current_prompt") and s["current_prompt"] != opaque("prompt", p["prompt_id"]):
        return []  # Never close/reassign a newer main-agent turn for a late old callback.
    output = []

    def emit(kind, **fields):
        output.append(dict(agent=provider, session=wire_session, event=kind,
                           event_id=opaque(key, kind, len(output)), **fields))

    def main():
        if s["main"] is None:
            if sum(bool(value["main"]) + len(value["agents"]) for value in sessions.values()) >= 12:
                raise ValueError("agent_capacity")
            s["generation"] += 1
            s["main"] = opaque("main", sid, s["session_generation"], s["generation"])
            emit("agent_start", agent_id=s["main"])
        return s["main"]

    def actor():
        if aid is None:
            return main()
        if aid not in s["agents"]:
            if sum(bool(value["main"]) + len(value["agents"]) for value in sessions.values()) >= 12:
                raise ValueError("agent_capacity")
            s["agents"][aid] = opaque(aid, s["session_generation"], s["generation"])
            emit("agent_start", agent_id=s["agents"][aid], parent_id=main())
        return s["agents"][aid]

    if fresh:
        emit("session_start")
    if hook == "SessionStart":
        main()
    elif hook == "UserPromptSubmit":
        emit("prompt_received", agent_id=main())
    elif hook in ("SubagentStart", "PreToolUse"):
        if hook == "SubagentStart" and aid is None:
            raise ValueError("missing_agent_id")
        if hook == "PreToolUse":
            if tool is None or "tool_name" not in p:
                raise ValueError("missing_tool_metadata")
            terminal_seen = any(opaque(h, sid, s["session_generation"], aid or "main", tool) in s["seen"] for h in ("PostToolUse", "PostToolUseFailure"))
            if terminal_seen or tool in s["tools"]:
                return []
            if sum(len(value["tools"]) for value in sessions.values()) >= 16:
                raise ValueError("tool_capacity")
            owner = actor()
            category = (CATEGORIES if categories is None else categories).get(p["tool_name"], "other")
            s["tools"][tool] = dict(agent_id=owner, tool=category)
            emit("tool_start", agent_id=owner, tool_id=tool, tool=category)
        else:
            actor()
    elif hook in ("PostToolUse", "PostToolUseFailure"):
        record = s["tools"].pop(tool, None)
        if record:
            emit("tool_error" if hook == "PostToolUseFailure" else "tool_complete", tool_id=tool, **record)
    elif hook in ("SubagentStop", "Stop", "StopFailure"):
        owner = s["agents"].pop(aid, None) if hook == "SubagentStop" else s["main"]
        if owner:
            emit("agent_error" if hook == "StopFailure" else "agent_complete", agent_id=owner)
            s["tools"] = {key: value for key, value in s["tools"].items() if value["agent_id"] != owner}
        if hook in ("Stop", "StopFailure"):
            s["main"] = None
    elif hook == "SessionEnd":
        for owner in list(s["agents"].values()) + ([s["main"]] if s["main"] else []):
            emit("agent_complete", agent_id=owner)
        emit("session_complete")
        s.update(main=None, agents={}, tools={}, closed=True)
    s["seen"] = (s["seen"] + [key])[-64:]
    return output
