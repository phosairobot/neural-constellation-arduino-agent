"""Codex 0.180 documented hook metadata only; no tool input/result inspection."""
from integrations.claude_code.adapter import process as lifecycle

HOOKS=("SessionStart","UserPromptSubmit","PreToolUse","PostToolUse","SubagentStart","SubagentStop","Stop","Interrupt","SessionEnd")
FIELDS={"session_id","turn_id","agent_id","tool_name","tool_use_id","hook_event_name"}
CATEGORIES={"Bash":"shell","apply_patch":"edit"}


def sanitize(payload):
    if not isinstance(payload,dict):
        raise ValueError("invalid_metadata")
    output={}
    for key in FIELDS:
        value=payload.get(key)
        if value is None:
            continue
        if not isinstance(value,str) or not 1<=len(value)<=512:
            raise ValueError("invalid_metadata")
        output[key]=value
    if output.get("hook_event_name") not in HOOKS or "session_id" not in output:
        raise ValueError("unsupported_metadata")
    return output


def process(state,payload):
    p=sanitize(payload)
    if "turn_id" in p:
        p["prompt_id"]=p.pop("turn_id")
    # Interrupt is a known stopped main turn, not an invented model/tool failure.
    if p["hook_event_name"]=="Interrupt":
        p["hook_event_name"]="Stop"
    return lifecycle(state,p,provider="codex",categories=CATEGORIES)
