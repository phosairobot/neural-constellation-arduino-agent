"""Translate documented Antigravity hook metadata to protocol-v1 events."""
from integrations.claude_code.adapter import opaque
from integrations.claude_code.adapter import process as lifecycle

PROVIDER = "antigravity"
HOOKS = ("SessionStart", "PreToolUse", "PostToolUse", "PreInvocation", "PostInvocation", "Stop")
TERMINATIONS = {
    "NO_TOOL_CALL", "MAX_INVOCATIONS", "MAX_FORCED_INVOCATIONS", "MAX_TOKEN_BUDGET_EXCEEDED",
    "ERROR", "USER_CANCELED", "TERMINAL_STEP_TYPE", "TERMINAL_CUSTOM_HOOK", "INJECTED_RESPONSE",
}
TOOL_CATEGORIES = {
    "read_file": "read",
    "write_file": "write",
    "edit_file": "edit",
    "search_web": "search",
    "run_command": "shell",
}
CANONICAL_NAMES = {category: "nc_" + category for category in
                   ("read", "write", "edit", "search", "shell", "other")}
CATEGORIES = {name: category for category, name in CANONICAL_NAMES.items()}
TOOL_CATEGORIES.update(CATEGORIES)


def _text(value):
    if not isinstance(value, str) or not 1 <= len(value) <= 512:
        raise ValueError("invalid_metadata")
    return value


def sanitize(payload):
    """Keep only opaque identity, documented lifecycle, tool name and error presence."""
    if not isinstance(payload, dict):
        raise ValueError("invalid_metadata")
    hook = payload.get("hookEventName")
    if hook not in HOOKS:
        raise ValueError("unsupported_hook")
    conversation = _text(payload.get("conversationId"))
    root = payload.get("rootConversationId", conversation)
    root = _text(root)
    result = {
        "hookEventName": hook,
        "conversationId": opaque("antigravity-conversation", conversation),
        "rootConversationId": opaque("antigravity-conversation", root),
    }
    tool_call = payload.get("toolCall")
    if hook in ("PreToolUse", "PostToolUse"):
        if not isinstance(tool_call, dict):
            raise ValueError("invalid_tool_metadata")
        call_id = _text(tool_call.get("id"))
        name = _text(tool_call.get("name"))
        category = TOOL_CATEGORIES.get(name, "other")
        result["toolCall"] = {
            "id": opaque("antigravity-tool-call", root, conversation, call_id),
            "name": CANONICAL_NAMES[category],
        }
    if hook == "PostToolUse":
        error = payload.get("error", "")
        if not isinstance(error, str):
            raise ValueError("invalid_error_metadata")
        # Preserve only whether Antigravity reported a tool error, never its text.
        result["error"] = "reported" if error else ""
    if hook == "Stop":
        fully_idle = payload.get("fullyIdle")
        if type(fully_idle) is bool:
            result["fullyIdle"] = fully_idle
        termination = payload.get("terminationReason")
        if isinstance(termination, str) and termination in TERMINATIONS:
            result["terminationReason"] = termination
    return result


def _mapped(payload, hook, *, child=False):
    result = {
        "hook_event_name": hook,
        "session_id": payload["rootConversationId"],
    }
    if child:
        result["agent_id"] = payload["conversationId"]
    call = payload.get("toolCall")
    if call:
        result["tool_use_id"] = call["id"]
        result["tool_name"] = call["name"]
    return result


def process(state, payload):
    """Use the shared bounded lifecycle core; no prompt or tool content is read."""
    p = sanitize(payload)
    kind = p["hookEventName"]
    child = p["conversationId"] != p["rootConversationId"]
    root = p["rootConversationId"]
    core_session = opaque(PROVIDER, "session", root)
    sessions = state.get("sessions", {})
    current = sessions.get(core_session)
    closed = current is None or current.get("closed", False)
    output = []

    # SessionStart is per conversation. A child conversation joins the root
    # session and is attached to its main agent using documented root metadata.
    if kind == "SessionStart":
        if closed:
            output.extend(lifecycle(state, _mapped(p, "SessionStart"), provider=PROVIDER,
                                    categories=CATEGORIES))
        if child:
            output.extend(lifecycle(state, _mapped(p, "SubagentStart", child=True), provider=PROVIDER,
                                    categories=CATEGORIES))
        return output

    if kind in ("PreInvocation", "PreToolUse") and closed:
        # These callbacks prove activity but do not reveal a submitted prompt.
        # Reopen a visual generation after a completed Stop without inventing
        # prompt_received or provider session events.
        output.extend(lifecycle(state, _mapped(p, "SessionStart"), provider=PROVIDER,
                                categories=CATEGORIES))
        if child:
            output.extend(lifecycle(state, _mapped(p, "SubagentStart", child=True), provider=PROVIDER,
                                    categories=CATEGORIES))

    if kind == "PreInvocation" or kind == "PostInvocation":
        return output
    if kind == "PreToolUse":
        output.extend(lifecycle(state, _mapped(p, "PreToolUse", child=child), provider=PROVIDER,
                                categories=CATEGORIES))
        return output
    if kind == "PostToolUse":
        mapped = _mapped(p, "PostToolUse", child=child)
        if p.get("error"):
            mapped["hook_event_name"] = "PostToolUseFailure"
        output.extend(lifecycle(state, mapped, provider=PROVIDER, categories=CATEGORIES))
        return output
    if kind == "Stop":
        if p.get("fullyIdle") is not True:
            return output
        if child:
            output.extend(lifecycle(state, _mapped(p, "SubagentStop", child=True), provider=PROVIDER,
                                    categories=CATEGORIES))
            return output
        stop_kind = "StopFailure" if p.get("terminationReason") == "ERROR" else "Stop"
        output.extend(lifecycle(state, _mapped(p, stop_kind), provider=PROVIDER,
                                categories=CATEGORIES))
        output.extend(lifecycle(state, _mapped(p, "SessionEnd"), provider=PROVIDER,
                                categories=CATEGORIES))
        return output
    return output
