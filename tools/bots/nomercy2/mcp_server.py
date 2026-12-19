#!/usr/bin/env python3
"""Goal-based No Mercy bot as an MCP server (stdio).

Tools: open, run, status, check, save, close. `run` takes task lines such as
`P1 go_to 0 -480 allow=leave_ring,climb` and runs one task per port in the same frames.
"""
from __future__ import annotations

import argparse
import json
import sys
import traceback
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import Bot, Dj, DjError, find_dj  # noqa: E402
from nmbot.case import edit_draft  # noqa: E402
from nmbot.tasks import parse_task  # noqa: E402
from refs import resolve  # noqa: E402

DEFAULT_PROJECT = Path(__file__).resolve().parents[3] / "games" / "nomercy" / "replays"
PROTOCOL = "2025-06-18"


def schema(props: dict, required: list[str] = ()) -> dict:
    return {"type": "object", "properties": props, "required": list(required)}


TOOLS = [
    {"name": "open", "description": "Start a bot session from a segment id or name (config or config/hub; frame optional).",
     "inputSchema": schema({"from": {"type": "string"}, "frame": {"type": "integer"},
                            "title": {"type": "string"}}, ["from"])},
    {"name": "run", "description": "Run one task per port in the same frames. Task lines: go_to X Z [place=] [allow=] | strike [weak|strong] | grapple_move [A|B|LIFT|CARRY] [direction] | wait TICKS | press BUTTONS.",
     "inputSchema": schema({"tasks": {"type": "array", "items": {"type": "string"}},
                            "goal": {"type": "string"}}, ["tasks"])},
    {"name": "status", "description": "Both wrestlers now, the frame, tick and active port.",
     "inputSchema": schema({})},
    {"name": "check", "description": "Evaluate a dj condition now.",
     "inputSchema": schema({"condition": {"type": "string"}}, ["condition"])},
    {"name": "save", "description": "Save the open draft as a gameplay segment (closes the session).",
     "inputSchema": schema({"title": {"type": "string"}, "tags": {"type": "array", "items": {"type": "string"}},
                            "goal": {"type": "string"}})},
    {"name": "close", "description": "End the session; keep keeps the draft.",
     "inputSchema": schema({"keep": {"type": "boolean"}}, ["keep"])},
]


class Server:
    def __init__(self, project: str, dj: str | None, log: str | None):
        self.project, self.dj_path, self.log = project, dj, log
        self.dj: Dj | None = None
        self.bot: Bot | None = None
        self.markers: list[tuple[int, str]] = []

    def need_bot(self) -> Bot:
        if not self.bot:
            raise ValueError("no session: call open first")
        return self.bot

    def t_open(self, a: dict):
        if self.bot:
            self.t_close({"keep": False})
        if not self.dj:
            self.dj = Dj(self.dj_path or find_dj(), self.project, allow="save", log=self.log)
        start = resolve(self.project, a["from"])
        bot = Bot(self.dj)
        bot.open(start, a.get("frame"), a.get("title") or "bot (MCP)")
        self.bot = bot
        return {"draft": bot.draft, **bot.status()}

    def t_run(self, a: dict):
        bot = self.need_bot()
        tasks = [t for t in (parse_task(bot, text) for text in a["tasks"]) if t is not None]
        out = bot.run_together(*tasks)
        result = out.as_dict(bot.me.summary(bot.names), {"port": bot.port, **bot.status()})
        if a.get("goal"):
            result["goal"] = {"condition": a["goal"], "ok": bool(bot.observe({"goal": a["goal"]})["goal"])}
        return result

    def t_status(self, a: dict):
        bot = self.need_bot()
        bot.read()
        return {"draft": bot.draft, **bot.status()}

    def t_check(self, a: dict):
        bot = self.need_bot()
        return {"condition": a["condition"], "ok": bool(bot.observe({"condition": a["condition"]})["condition"])}

    def t_save(self, a: dict):
        bot = self.need_bot()
        goal = a.get("goal")
        if goal and not bool(bot.observe({"goal": goal})["goal"]):
            return {"ok": False, "error": "goal", "detail": goal}
        title = a.get("title") or "bot gameplay"
        tags = list(a.get("tags") or [])
        draft = bot.draft
        try:
            bot.close(keep=True)
        finally:
            self.bot = None
        extra = {"nm-goal": goal} if goal else {}
        save_tags = ["gameplay", *(["poked"] if bot.poked else []), *tags]
        edit_draft(self.project, draft, title, save_tags, extra, bot.events)
        assert self.dj
        seg = self.dj.call("save_draft", draft=draft, title=title)["segment"]
        return {"ok": True, "draft": draft, "segment": seg}

    def t_close(self, a: dict):
        bot = self.need_bot()
        keep = bool(a.get("keep"))
        draft = bot.draft
        try:
            bot.close(keep=keep)
        finally:
            self.bot = None
        return {"draft": draft, "kept": keep}

    def handle(self, msg: dict) -> dict | None:
        method, mid = msg.get("method"), msg.get("id")
        if mid is None:
            return None
        if method == "initialize":
            return self.ok(mid, {"protocolVersion": msg.get("params", {}).get("protocolVersion", PROTOCOL),
                                 "capabilities": {"tools": {}},
                                 "serverInfo": {"name": "nomercy2-bot", "version": "0.1"}})
        if method == "ping":
            return self.ok(mid, {})
        if method == "tools/list":
            return self.ok(mid, {"tools": TOOLS})
        if method == "tools/call":
            p = msg.get("params", {})
            fn = getattr(self, "t_" + str(p.get("name")), None)
            if not fn:
                return self.err(mid, -32602, f"no tool {p.get('name')}")
            try:
                result = fn(p.get("arguments") or {})
                return self.ok(mid, {"content": [{"type": "text", "text": json.dumps(result)}]})
            except Exception as e:
                traceback.print_exc(file=sys.stderr)
                return self.ok(mid, {"content": [{"type": "text", "text": f"{type(e).__name__}: {e}"}],
                                     "isError": True})
        return self.err(mid, -32601, f"no method {method}")

    @staticmethod
    def ok(mid, result):
        return {"jsonrpc": "2.0", "id": mid, "result": result}

    @staticmethod
    def err(mid, code, message):
        return {"jsonrpc": "2.0", "id": mid, "error": {"code": code, "message": message}}

    def shutdown(self) -> None:
        if self.bot:
            try:
                self.bot.close(keep=False)
            except DjError:
                pass
        if self.dj:
            self.dj.close()


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--project", default=str(DEFAULT_PROJECT))
    ap.add_argument("--dj", default=None)
    ap.add_argument("--log", default=None)
    a = ap.parse_args()
    server = Server(a.project, a.dj, a.log)
    try:
        for line in sys.stdin:
            if not line.strip():
                continue
            try:
                msg = json.loads(line)
            except json.JSONDecodeError:
                reply = Server.err(None, -32700, "not JSON")
            else:
                reply = server.handle(msg)
            if reply is not None:
                sys.stdout.write(json.dumps(reply) + "\n")
                sys.stdout.flush()
    finally:
        server.shutdown()
    return 0


if __name__ == "__main__":
    sys.exit(main())
