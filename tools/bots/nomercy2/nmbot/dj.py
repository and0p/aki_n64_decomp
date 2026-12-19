"""Minimal decomp-dj MCP client."""
from __future__ import annotations

import json
import os
import subprocess
from pathlib import Path


class DjError(RuntimeError):
    pass


class Dj:
    def __init__(self, dj: str | os.PathLike, project: str | os.PathLike, allow: str = "draft",
                 log: str | os.PathLike | None = None):
        self._log = open(log, "a") if log else open(os.devnull, "w")
        self.proc = subprocess.Popen(
            [str(dj), "-C", str(project), "mcp", "--allow", allow],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=self._log, text=True,
        )
        self._id = 0
        self._rpc("initialize", {"protocolVersion": "2025-06-18", "capabilities": {},
                                 "clientInfo": {"name": "nmbot2", "version": "0.1"}})
        self._send({"jsonrpc": "2.0", "method": "notifications/initialized"})

    def _send(self, msg: dict) -> None:
        assert self.proc.stdin
        self.proc.stdin.write(json.dumps(msg) + "\n")
        self.proc.stdin.flush()

    def _rpc(self, method: str, params: dict) -> dict:
        self._id += 1
        self._send({"jsonrpc": "2.0", "id": self._id, "method": method, "params": params})
        assert self.proc.stdout
        while True:
            line = self.proc.stdout.readline()
            if not line:
                raise DjError("dj mcp exited")
            msg = json.loads(line)
            if msg.get("id") == self._id:
                if "error" in msg:
                    raise DjError(msg["error"].get("message", str(msg["error"])))
                return msg["result"]

    def call(self, tool: str, **args):
        args = {k: v for k, v in args.items() if v is not None}
        result = self._rpc("tools/call", {"name": tool, "arguments": args})
        texts = [c["text"] for c in result.get("content", []) if c.get("type") == "text"]
        if result.get("isError"):
            raise DjError(f"{tool}: {' '.join(texts)}")
        if not texts:
            return None
        try:
            return json.loads(texts[0])
        except json.JSONDecodeError:
            return texts[0]

    _rpc_call = _rpc

    def screenshot(self, session: str, path: str) -> str:
        import base64
        result = self._rpc_call("tools/call", {"name": "screenshot", "arguments": {"session": session}})
        if result.get("isError"):
            raise DjError("screenshot failed")
        for c in result.get("content", []):
            if c.get("type") == "image":
                Path(path).write_bytes(base64.b64decode(c["data"]))
                return path
        raise DjError("screenshot: no image")

    def close(self) -> None:
        if self.proc.poll() is None:
            assert self.proc.stdin
            self.proc.stdin.close()
            try:
                self.proc.wait(timeout=120)
            except subprocess.TimeoutExpired:
                self.proc.kill()
        self._log.close()

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()


def find_dj() -> Path:
    if os.environ.get("DJ"):
        return Path(os.environ["DJ"])
    here = Path(__file__).resolve()
    for parent in here.parents:
        cand = parent.parent / "decomp-dj" / "target" / "release" / "dj"
        if cand.exists():
            return cand
    return Path("dj")
