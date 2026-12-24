#!/usr/bin/env python3
"""Interactive M05 USB CDC event simulator for physical validation (not a collector)."""

from __future__ import annotations

import argparse
import json
import random
import secrets
import sys
import time
from dataclasses import dataclass, field
from typing import Callable, Optional, TextIO

PROVIDER = "simulator"
MAX_LINE_BYTES = 384
MAX_SESSIONS, MAX_AGENTS, MAX_TOOLS = 4, 12, 16
EVENTS = {"session_start", "prompt_received", "agent_start", "agent_complete",
          "agent_error", "tool_start", "tool_complete", "tool_error", "session_complete"}
TOOLS = {"read", "write", "edit", "shell", "search", "other"}
IDENT_CHARS = set("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-:")


def valid_id(value: str) -> bool:
    return bool(value) and len(value) <= 32 and all(char in IDENT_CHARS for char in value)


@dataclass
class Agent:
    id: str
    parent: Optional[str] = None
    active: bool = True


@dataclass
class Session:
    id: str
    agents: dict[str, Agent] = field(default_factory=dict)
    active: bool = True


class EventSimulator:
    """Build and validate protocol events, then write one JSONL record per event."""

    def __init__(self, writer: Callable[[bytes], int], summary: TextIO = sys.stdout,
                 seed: Optional[int] = None, nonce: Optional[str] = None,
                 clock_ms: Callable[[], int] = lambda: int(time.time() * 1000)):
        self.writer, self.summary = writer, summary
        self.rng = random.Random(seed)
        self.nonce = nonce or secrets.token_hex(8)
        if not self.nonce.isalnum() or len(self.nonce) > 16:
            raise ValueError("nonce must be 1-16 alphanumeric characters")
        self.clock_ms = clock_ms
        self.sequence = 0
        self.entity_sequence = 0
        self.sessions: dict[str, Session] = {}
        self.tools: dict[str, tuple[str, str]] = {}
        self.previous: Optional[dict] = None
        self.events_written = 0

    def _new_id(self, prefix: str) -> str:
        self.entity_sequence += 1
        result = f"{prefix}-{self.nonce}-{self.entity_sequence:x}"
        if not valid_id(result):
            raise RuntimeError(f"generated identifier violates protocol limits: {result!r}")
        return result

    def active_sessions(self):
        return [s for s in self.sessions.values() if s.active]

    def active_agents(self, session: Session):
        return [a for a in session.agents.values() if a.active]

    def active_tools(self, session: Optional[Session] = None):
        items = [(tool_id, owner) for tool_id, owner in self.tools.items()
                 if owner[0] in self.sessions and self.sessions[owner[0]].active
                 and owner[1] in self.sessions[owner[0]].agents
                 and self.sessions[owner[0]].agents[owner[1]].active]
        return items if session is None else [(tid, o) for tid, o in items if o[0] == session.id]

    def emit(self, event: str, session: Session, agent: Optional[Agent] = None,
             parent: Optional[Agent] = None, tool_id: Optional[str] = None,
             tool: Optional[str] = None, remember: bool = True) -> dict:
        if event not in EVENTS:
            raise ValueError(f"unsupported firmware event: {event}")
        self.sequence += 1
        if self.sequence > 0xFFFFFFFF:
            raise RuntimeError("protocol sequence exhausted; start a fresh simulator invocation")
        data = {"v": 1, "seq": self.sequence, "event_id": self._new_id("evt"),
                "agent": PROVIDER, "session": session.id, "event": event,
                "timestamp": max(0, self.clock_ms())}
        if agent is not None:
            data["agent_id"] = agent.id
        if parent is not None:
            data["parent_id"] = parent.id
        if tool_id is not None:
            data["tool_id"] = tool_id
        if tool is not None:
            data["tool"] = tool
        payload = (json.dumps(data, separators=(",", ":")) + "\n").encode("utf-8")
        if len(payload.rstrip(b"\n")) > MAX_LINE_BYTES:
            raise ValueError("serialized event exceeds firmware's 384-byte JSON content limit")
        count = self.writer(payload)
        if count != len(payload):
            raise OSError(f"short serial write: wrote {count} of {len(payload)} bytes")
        self.events_written += 1
        if remember:
            self.previous = data.copy()
        color = {"read": "electric-blue", "search": "cyan", "write": "orange",
                 "edit": "orange", "shell": "yellow", "other": "violet"}.get(tool, "violet")
        operation = "pulse existing agent"
        if event == "session_start": color, operation = "cyan", "new independent session anchor"
        elif event == "agent_start": color, operation = ("magenta" if parent else "violet"), "new linked agent branch"
        elif event == "tool_start": operation = "new linked satellite and traveling packet"
        elif event.endswith("error"): color, operation = "red", "error pulse; retain semantic memory"
        elif event.endswith("complete"): color, operation = "white", "completion pulse; retain semantic memory"
        print(f"EXPECT {color}: {operation}", file=self.summary, flush=True)
        print(f"WRITE #{self.sequence} {event} session={session.id} "
              f"category={data.get('tool', '-')} agent={agent.id if agent else '-'} tool_id={tool_id or '-'} "
              f"event_id={data['event_id']} ({len(payload)-1} bytes; firmware acceptance unknown)",
              file=self.summary, flush=True)
        return data

    def start_session(self, session_id: Optional[str] = None) -> Session:
        if len(self.active_sessions()) >= MAX_SESSIONS:
            raise ValueError(f"firmware session capacity reached ({MAX_SESSIONS})")
        sid = session_id or self._new_id("sess")
        if not valid_id(sid) or sid in self.sessions:
            raise ValueError("session ID invalid or already used in this invocation")
        session = Session(sid)
        self.emit("session_start", session)
        self.sessions[sid] = session
        return session

    def start_agent(self, session: Session, parent: Optional[Agent] = None) -> Agent:
        if not session.active or len([a for s in self.active_sessions() for a in self.active_agents(s)]) >= MAX_AGENTS:
            raise ValueError(f"firmware agent capacity reached ({MAX_AGENTS}) or session is inactive")
        aid = self._new_id("agent")
        agent = Agent(aid, parent.id if parent else None)
        self.emit("agent_start", session, agent, parent)
        session.agents[aid] = agent
        return agent

    def prompt(self, session: Session, agent: Agent):
        self._require_agent(session, agent)
        self.emit("prompt_received", session, agent)

    def start_tool(self, session: Session, agent: Agent, category: str) -> str:
        self._require_agent(session, agent)
        if category not in TOOLS:
            raise ValueError("tool category must be read/write/edit/shell/search/other")
        if len(self.active_tools()) >= MAX_TOOLS:
            raise ValueError(f"firmware tool capacity reached ({MAX_TOOLS})")
        tid = self._new_id("tool")
        self.emit("tool_start", session, agent, tool_id=tid, tool=category)
        self.tools[tid] = (session.id, agent.id)
        return tid

    def finish_tool(self, tool_id: str, failed: bool = False):
        owner = self.tools.get(tool_id)
        if not owner:
            raise ValueError("tool is not active")
        session = self.sessions[owner[0]]
        agent = session.agents[owner[1]]
        self.emit("tool_error" if failed else "tool_complete", session, agent, tool_id=tool_id)
        del self.tools[tool_id]

    def finish_agent(self, session: Session, agent: Agent, failed: bool = False):
        self._require_agent(session, agent)
        if any(child.active and child.parent == agent.id for child in session.agents.values()):
            raise ValueError("complete active child agents before their parent")
        for tid, owner in list(self.active_tools()):
            if owner == (session.id, agent.id):
                self.finish_tool(tid)
        self.emit("agent_error" if failed else "agent_complete", session, agent)
        agent.active = False
        for child in session.agents.values():
            if child.active and child.parent == agent.id:
                child.active = False

    def idle(self, session: Session, agent: Agent):
        self._require_agent(session, agent)
        for tid, owner in list(self.active_tools()):
            if owner == (session.id, agent.id):
                self.finish_tool(tid)

    def interrupt_session(self, session: Session):
        if not session.active:
            raise ValueError("session is not active")
        # Reverse creation order completes descendants before their parents.
        for agent in reversed(list(session.agents.values())):
            if agent.active:
                self.finish_agent(session, agent, failed=True)
        self.finish_session(session)

    def finish_session(self, session: Session):
        if not session.active:
            raise ValueError("session is not active")
        self.emit("session_complete", session)
        session.active = False
        for agent in session.agents.values():
            agent.active = False
        for tid, owner in list(self.tools.items()):
            if owner[0] == session.id:
                del self.tools[tid]

    @staticmethod
    def _require_agent(session: Session, agent: Agent):
        if not session.active or not agent.active or session.agents.get(agent.id) is not agent:
            raise ValueError("agent/session is not active")

    def resend_previous(self):
        if self.previous is None:
            raise ValueError("there is no previous event")
        self.sequence += 1
        if self.sequence > 0xFFFFFFFF:
            raise RuntimeError("protocol sequence exhausted; start a fresh simulator invocation")
        duplicate = self.previous.copy()
        duplicate["seq"] = self.sequence
        duplicate["timestamp"] = max(0, self.clock_ms())
        data = json.dumps(duplicate, separators=(",", ":")).encode("utf-8") + b"\n"
        written = self.writer(data)
        if written != len(data):
            raise OSError("short serial write while intentionally resending previous event")
        self.events_written += 1
        print(f"WRITE DUPLICATE seq={self.sequence} event_id={self.previous['event_id']} "
              "(same event ID; firmware acceptance unknown)", file=self.summary, flush=True)


class DryWriter:
    def __init__(self, output: TextIO):
        self.output = output

    def __call__(self, payload: bytes) -> int:
        print("DRY-RUN " + payload.decode("utf-8").rstrip(), file=self.output)
        return len(payload)


def choose(items, label: str):
    if not items:
        print(f"No active {label}.")
        return None
    for i, item in enumerate(items, 1):
        print(f"{i}. {item}")
    try:
        index = int(input(f"Select {label}: ")) - 1
        return items[index] if 0 <= index < len(items) else None
    except (ValueError, EOFError):
        return None


def manual(sim: EventSimulator):
    while True:
        print("\n1 Start session  2 Prompt\n5 Start read tool"
              "  6 Start search tool  7 Start write/edit tool  8 Start terminal tool"
              "\n9 Complete tool  10 Tool error  11 Start subagent  12 Complete agent/subagent"
              "\n13 Set session idle  14 Interrupt session  15 End session"
              "\n16 New independent session  17 Resend previous event  0 Exit")
        choice = input("> ").strip()
        if choice == "0": return
        try:
            if choice in {"1", "16"}:
                session = sim.start_session(); sim.start_agent(session)
            elif choice == "17": sim.resend_previous()
            elif choice in {"2", "5", "6", "7", "8", "11", "12", "13", "14", "15"}:
                sessions = sim.active_sessions()
                session = choose(sessions, "session")
                if session is None: continue
                agents = sim.active_agents(session)
                if choice in {"2", "5", "6", "7", "8", "12", "13"}:
                    agent = choose(agents, "agent")
                    if agent is None: continue
                if choice == "2": sim.prompt(session, agent)
                elif choice in {"5", "6", "7", "8"}:
                    category = {"5":"read", "6":"search", "8":"shell"}.get(choice)
                    if choice == "7":
                        selected = input("Tool type [w]rite or [e]dit: ").strip().lower()
                        category = {"w": "write", "e": "edit"}.get(selected)
                        if category is None:
                            print("Choose write or edit."); continue
                    sim.start_tool(session, agent, category)
                elif choice == "11":
                    parent = choose(agents, "parent agent");
                    if parent: sim.start_agent(session, parent)
                elif choice == "12": sim.finish_agent(session, agent)
                elif choice == "13": sim.idle(session, agent)
                elif choice == "14": sim.interrupt_session(session)
                elif choice == "15": sim.finish_session(session)
            elif choice in {"9", "10"}:
                active = [tid for tid, _ in sim.active_tools()]
                tid = choose(active, "tool execution")
                if tid: sim.finish_tool(tid, failed=choice == "10")
            else: print("Unknown menu choice.")
        except (ValueError, OSError) as error:
            print(f"Cannot send event: {error}")


def pause(sim: EventSimulator, minimum: float, maximum: float):
    time.sleep(sim.rng.uniform(minimum, maximum))


def scenarios():
    """Names are kept here for argparse and help output."""
    return ("coding", "parallel-tools", "multi-agent", "error-recovery", "two-sessions",
            "idle-resume", "visual-validation", "galaxy-validation", "burst-validation")


def run_scenario(sim: EventSimulator, name: str, minimum: float, maximum: float):
    def wait(): pause(sim, 4.0, 4.0) if name in ("visual-validation", "galaxy-validation") else pause(sim, minimum, maximum)
    if name == "burst-validation":
        print("BURST: fixed 20/100/250/500/1000 ms coding activity", file=sim.summary, flush=True)
        session = sim.start_session(); root = sim.start_agent(session)
        categories = ("read", "search", "edit", "shell", "write", "other")
        for cycle in range(3):
            for interval in (.02, .1, .25, .5, 1.0):
                sim.prompt(session, root); time.sleep(interval)
                for category in categories:
                    tool = sim.start_tool(session, root, category)
                    time.sleep(interval)
                    sim.finish_tool(tool, failed=category == "shell" and cycle == 1)
                    time.sleep(interval)
                child = sim.start_agent(session, root); time.sleep(interval)
                tools = [sim.start_tool(session, actor, "read" if actor is root else "search")
                         for actor in (root, child, root, child)]
                time.sleep(interval)
                for tool in reversed(tools): sim.finish_tool(tool)
                time.sleep(interval)
                sim.finish_agent(session, child)
        # Session closure itself cleans up unfinished work; no fictitious tool result.
        sim.start_tool(session, root, "shell")
        sim.finish_session(session)
        print("BURST DONE: wait >=55s for natural memory/fade", file=sim.summary, flush=True)
        return
    if name == "galaxy-validation":
        print("AMBIENT ONLY: 6s", file=sim.summary, flush=True)
        time.sleep(6)
        first = sim.start_session(); wait()
        main = sim.start_agent(first); wait()
        sim.prompt(first, main); wait()
        read = sim.start_tool(first, main, "read"); wait()
        search = sim.start_tool(first, main, "search"); wait()
        write = sim.start_tool(first, main, "write"); wait()
        terminal = sim.start_tool(first, main, "shell"); wait()
        child = sim.start_agent(first, main); wait()
        second = sim.start_session(); wait()
        other = sim.start_agent(second); wait()
        edit = sim.start_tool(second, other, "edit"); wait()
        sim.finish_tool(read); wait()
        sim.finish_tool(terminal, failed=True); wait()
        sim.prompt(first, main); wait()
        recovery = sim.start_tool(first, child, "write"); wait()
        sim.finish_tool(recovery); wait()
        sim.finish_tool(search); wait()
        sim.finish_tool(write); wait()
        sim.finish_tool(edit); wait()
        sim.finish_agent(first, child); wait()
        sim.finish_agent(first, main); wait()
        sim.finish_session(first); wait()
        sim.finish_agent(second, other); wait()
        sim.finish_session(second)
        print("MEMORY: wait at least 55s for the slow natural fade", file=sim.summary, flush=True)
        return
    if name == "visual-validation":
        idle_seconds = max(6.0, maximum * 2.0)
        print(f"INITIAL AMBIENT IDLE for {idle_seconds:.1f}s", file=sim.summary, flush=True)
        time.sleep(idle_seconds)
        session = sim.start_session(); wait()
        root = sim.start_agent(session); wait()
        sim.prompt(session, root); wait()
        for category in ("read", "search", "write", "edit", "shell", "other"):
            tool = sim.start_tool(session, root, category); wait()
            sim.finish_tool(tool, failed=category == "shell"); wait()
        child = sim.start_agent(session, root); wait()
        sim.finish_agent(session, child, failed=True); wait()
        child = sim.start_agent(session, root); wait()
        sim.finish_agent(session, child); wait()
        sim.finish_agent(session, root); wait()
        sim.finish_session(session)
        print("RETURN TO AMBIENT IDLE: operational entities are fading", file=sim.summary, flush=True)
        return
    s = sim.start_session(); a = sim.start_agent(s); wait(); sim.prompt(s, a); wait()
    if name == "coding":
        t = sim.start_tool(s, a, "read"); wait(); sim.finish_tool(t); wait()
        t = sim.start_tool(s, a, "edit"); wait(); sim.finish_tool(t)
    elif name == "parallel-tools":
        x = sim.start_tool(s, a, "read"); wait(); y = sim.start_tool(s, a, "search"); wait()
        sim.finish_tool(x); wait(); sim.finish_tool(y)
    elif name == "multi-agent":
        child = sim.start_agent(s, a); wait(); t = sim.start_tool(s, child, "shell"); wait()
        sim.finish_tool(t); wait(); sim.finish_agent(s, child)
    elif name == "error-recovery":
        t = sim.start_tool(s, a, "shell"); wait(); sim.finish_tool(t, failed=True); wait()
        sim.prompt(s, a); wait(); t = sim.start_tool(s, a, "write"); wait(); sim.finish_tool(t)
    elif name == "idle-resume":
        t = sim.start_tool(s, a, "read"); wait(); sim.finish_tool(t); wait()
        print("IDLE: pausing for an observable 2× interval", file=sim.summary, flush=True)
        time.sleep(maximum * 2); sim.prompt(s, a); wait(); t = sim.start_tool(s, a, "edit"); wait(); sim.finish_tool(t)
    elif name == "two-sessions":
        s2 = sim.start_session(); a2 = sim.start_agent(s2); wait(); sim.prompt(s2, a2)
        t1 = sim.start_tool(s, a, "read"); wait(); t2 = sim.start_tool(s2, a2, "search"); wait()
        sim.finish_tool(t1); wait(); sim.finish_tool(t2); wait(); sim.finish_session(s); wait(); sim.finish_session(s2)
        return
    wait(); sim.finish_session(s)


def randomized(sim: EventSimulator, minimum: float, maximum: float, duration: Optional[float],
               tool_error: float, subagent: float, max_sessions: int):
    deadline = None if duration is None else time.monotonic() + duration
    try:
        while deadline is None or time.monotonic() < deadline:
            pause(sim, minimum, maximum)
            sessions = sim.active_sessions()
            agents = [(s, a) for s in sessions for a in sim.active_agents(s)]
            active_tools = sim.active_tools()
            if not sessions or (len(sessions) < max_sessions and sim.rng.random() < 0.12):
                s = sim.start_session(); sim.start_agent(s); continue
            if agents and sim.rng.random() < 0.16:
                s, a = sim.rng.choice(agents); sim.prompt(s, a); continue
            if agents and len(active_tools) < MAX_TOOLS and sim.rng.random() < 0.52:
                s, a = sim.rng.choice(agents); sim.start_tool(s, a, sim.rng.choice(sorted(TOOLS - {"other"}))); continue
            if active_tools:
                tid, _ = sim.rng.choice(active_tools)
                sim.finish_tool(tid, failed=sim.rng.random() < tool_error); continue
            if agents and sim.rng.random() < subagent:
                s, parent = sim.rng.choice(agents)
                if sum(len(sim.active_agents(x)) for x in sessions) < MAX_AGENTS:
                    sim.start_agent(s, parent); continue
            if len(sessions) > 1 or (agents and sim.rng.random() < 0.12):
                s = sim.rng.choice(sessions); sim.finish_session(s)
            elif agents:
                s, a = sim.rng.choice(agents); sim.idle(s, a)
                idle_for = sim.rng.uniform(maximum, maximum * 2) if maximum else 0
                if deadline is not None:
                    idle_for = min(idle_for, max(0.0, deadline - time.monotonic()))
                print(f"IDLE for {idle_for:.1f}s (no protocol idle event)", file=sim.summary, flush=True)
                if idle_for:
                    time.sleep(idle_for)
    finally:
        # Leave firmware entity slots reusable after Ctrl+C or a duration limit.
        for session in sim.active_sessions():
            try:
                sim.finish_session(session)
            except OSError as error:
                print(f"Could not send session completion during shutdown: {error}",
                      file=sim.summary, flush=True)


class TCPWriter:
    """One persistent TCP connection; no serial import or port access."""
    def __init__(self, host, port, timeout=0.25):
        import socket
        self.connection = socket.create_connection((host, port), timeout=timeout)
        self.connection.settimeout(timeout)

    def __call__(self, payload):
        self.connection.sendall(payload)
        return len(payload)

    def close(self):
        self.connection.close()


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", help="USB CDC serial port (direct development mode)")
    parser.add_argument("--transport", choices=("serial", "tcp"), default="serial")
    parser.add_argument("--tcp-host", default="127.0.0.1")
    parser.add_argument("--tcp-port", type=int, default=8765)
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--mode", choices=("manual", "random", "scenario"), default="manual")
    parser.add_argument("--scenario", choices=scenarios(), default="coding")
    parser.add_argument("--min-interval", type=float, default=1.0)
    parser.add_argument("--max-interval", type=float, default=4.0)
    parser.add_argument("--duration", type=float)
    parser.add_argument("--seed", type=int)
    parser.add_argument("--startup-wait", type=float, default=2.5,
                        help="seconds to wait after opening CDC (default: 2.5)")
    parser.add_argument("--tool-error-probability", type=float, default=0.05)
    parser.add_argument("--subagent-probability", type=float, default=0.15)
    parser.add_argument("--max-sessions", type=int, default=2)
    parser.add_argument("--dry-run", action="store_true")
    args = parser.parse_args(argv)
    if args.min_interval < 0 or args.max_interval < args.min_interval:
        parser.error("intervals must satisfy 0 <= min-interval <= max-interval")
    if args.duration is not None and args.duration <= 0: parser.error("duration must be positive")
    if args.startup_wait < 0: parser.error("startup-wait must be non-negative")
    if not 1 <= args.max_sessions <= MAX_SESSIONS: parser.error(f"max-sessions must be 1..{MAX_SESSIONS}")
    if not 0 <= args.tool_error_probability <= 1 or not 0 <= args.subagent_probability <= 1:
        parser.error("probabilities must be between 0 and 1")
    if args.baud <= 0: parser.error("baud must be positive")
    device = None
    try:
        if args.dry_run:
            writer = DryWriter(sys.stdout)
        elif args.transport == "tcp":
            if args.port: parser.error("--port cannot be used with TCP transport")
            device = TCPWriter(args.tcp_host, args.tcp_port)
            writer = device
        else:
            if not args.port: parser.error("--port is required unless --dry-run is set")
            try: import serial
            except ImportError: parser.error("install pyserial: python3 -m pip install pyserial")
            device = serial.Serial(args.port, args.baud, timeout=0, write_timeout=2)
            def writer(payload):
                count = 0
                while count < len(payload):
                    written = device.write(payload[count:])
                    if written is None or written <= 0:
                        raise OSError(f"serial write stopped after {count}/{len(payload)} bytes")
                    count += written
                device.flush()
                return len(payload)
            if args.startup_wait:
                print(f"Waiting {args.startup_wait:g}s for USB CDC startup.")
                time.sleep(args.startup_wait)
        sim = EventSimulator(writer, seed=args.seed)
        print("Transport writes are reported; collector/firmware acceptance is unknown without acknowledgements.")
        if args.mode == "manual": manual(sim)
        elif args.mode == "scenario": run_scenario(sim, args.scenario, args.min_interval, args.max_interval)
        else: randomized(sim, args.min_interval, args.max_interval, args.duration,
                         args.tool_error_probability, args.subagent_probability, args.max_sessions)
    except KeyboardInterrupt:
        print("\nSimulator stopped by user.")
    finally:
        if device is not None: device.close()


if __name__ == "__main__":
    main()
