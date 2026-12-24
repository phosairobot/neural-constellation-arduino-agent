"""Strict metadata allowlist matching SerialProtocol.cpp; no payload logging."""
import json
import re
import time
import uuid

MAX_BYTES = 384
EVENTS = {"session_start", "session_complete", "agent_start", "agent_complete",
          "agent_error", "prompt_received", "tool_start", "tool_complete", "tool_error"}
TOOLS = {"read", "write", "edit", "shell", "search", "other"}
FIELDS = {"v", "seq", "event_id", "agent", "session", "agent_id", "parent_id",
          "event", "tool", "tool_id", "timestamp"}
IDENT = re.compile(r"[A-Za-z0-9._:-]{1,32}\Z", re.ASCII)
PROVIDER = re.compile(r"[a-z0-9._-]{1,24}\Z", re.ASCII)


class InvalidEvent(ValueError):
    """Contains only a fixed reason code, never input data."""


def _pairs(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise InvalidEvent("duplicate_key")
        result[key] = value
    return result


def decode(raw):
    if len(raw.rstrip(b"\r\n")) > MAX_BYTES:
        raise InvalidEvent("input_oversized")
    try:
        value = json.loads(raw.decode("utf-8"), object_pairs_hook=_pairs)
    except (ValueError, UnicodeError, RecursionError):
        raise InvalidEvent("malformed_json") from None
    if not isinstance(value, dict):
        raise InvalidEvent("object_required")
    return value


def integer(value, minimum, maximum):
    return type(value) is int and minimum <= value <= maximum


def encode(event):
    data = json.dumps(event, ensure_ascii=False, separators=(",", ":"), allow_nan=False).encode("utf-8")
    if len(data) > MAX_BYTES:
        raise InvalidEvent("encoded_oversized")
    return data + b"\n"


class Normalizer:
    def __init__(self):
        self.sequence = 0

    def normalize(self, data):
        if not isinstance(data, dict) or set(data) - FIELDS:
            raise InvalidEvent("unknown_metadata")
        event = dict(data)
        if not isinstance(event.get("event"), str) or event["event"] not in EVENTS:
            raise InvalidEvent("unknown_event")
        for name in ("session", "agent_id", "parent_id", "tool_id", "event_id"):
            if name in event and (not isinstance(event[name], str) or not IDENT.fullmatch(event[name])):
                raise InvalidEvent("invalid_identifier")
        if not isinstance(event.get("agent"), str) or not PROVIDER.fullmatch(event["agent"]):
            raise InvalidEvent("invalid_provider")
        if "session" not in event:
            raise InvalidEvent("missing_session")
        kind = event["event"]
        session_event = kind in ("session_start", "session_complete")
        tool_event = kind in ("tool_start", "tool_complete", "tool_error")
        if (session_event and any(k in event for k in ("agent_id", "parent_id", "tool_id", "tool")) or
                not session_event and "agent_id" not in event or
                tool_event != ("tool_id" in event) or
                "tool" in event and not tool_event or
                "parent_id" in event and kind != "agent_start"):
            raise InvalidEvent("invalid_event_fields")
        if "tool" in event and (not isinstance(event["tool"], str) or event["tool"] not in TOOLS):
            raise InvalidEvent("unknown_tool")
        if "v" in event and (type(event["v"]) is not int or event["v"] != 1):
            raise InvalidEvent("unsupported_version")
        if "seq" in event and not integer(event["seq"], 1, 0xFFFFFFFF):
            raise InvalidEvent("invalid_sequence")
        if "timestamp" in event and not integer(event["timestamp"], 0, 0xFFFFFFFFFFFFFFFF):
            raise InvalidEvent("invalid_timestamp")
        if self.sequence == 0xFFFFFFFF:
            raise InvalidEvent("sequence_exhausted")
        event.setdefault("event_id", uuid.uuid4().hex)
        event.setdefault("timestamp", time.time_ns() // 1_000_000)
        event["v"] = 1
        event["seq"] = self.sequence + 1
        encode(event)  # Size after generated fields, in encoded bytes.
        self.sequence += 1
        return event
