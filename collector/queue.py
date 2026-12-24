"""Bounded volatile FIFO. Overflow/expiry can invalidate queued session suffixes."""
from collections import Counter, OrderedDict, deque
from dataclasses import dataclass
import time


@dataclass
class Pending:
    event: dict
    created: float

    @property
    def scope(self):
        return self.event["agent"], self.event["session"]


class EventQueue:
    def __init__(self, capacity, max_age, overflow="drop-session", clock=time.monotonic):
        self.capacity, self.max_age, self.overflow, self.clock = capacity, max_age, overflow, clock
        self.items = deque()
        self.blocked = OrderedDict()
        self.stats = Counter()

    def invalidate(self, scope, reason):
        self.blocked[scope] = None
        self.blocked.move_to_end(scope)
        while len(self.blocked) > self.capacity:
            self.blocked.popitem(last=False)
        kept = deque()
        for item in self.items:
            if item.scope == scope:
                self.stats[reason] += 1
            else:
                kept.append(item)
        self.items = kept

    def expire(self):
        expired = {p.scope for p in self.items if self.clock() - p.created >= self.max_age}
        for scope in expired:
            self.invalidate(scope, "expired")

    def put(self, event):
        self.expire()
        scope = event["agent"], event["session"]
        if event["event"] == "session_start":
            self.blocked.pop(scope, None)
        elif scope in self.blocked and event["event"] != "session_complete":
            self.stats["blocked"] += 1
            return False
        if len(self.items) >= self.capacity:
            self.stats["overflow"] += 1
            if self.overflow == "drop-session":
                self.invalidate(scope, "overflow_session")
            return False
        self.items.append(Pending(event, self.clock()))
        self.stats["queued"] += 1
        return True

    def pop(self):
        self.expire()
        return self.items.popleft() if self.items else None

    def clear(self):
        self.stats["shutdown_dropped"] += len(self.items)
        self.items.clear()
