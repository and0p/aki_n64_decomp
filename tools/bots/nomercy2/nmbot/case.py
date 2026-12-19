"""Cases: a named goal script played from a hub or other segment, with a goal and save support."""
from __future__ import annotations

import re
from dataclasses import dataclass, field
from pathlib import Path

from .bot import Bot


@dataclass
class Case:
    name: str
    title: str
    start: str
    play: object                       # callable(bot), using go_to()/actions
    tags: list[str] = field(default_factory=list)
    goal: str | None = None            # dj condition checked at the end
    check_start: bool = True
    extra: dict[str, str] = field(default_factory=dict)


def project_header(project: Path | str, id_: str) -> dict[str, str]:
    project = Path(project)
    for folder in (project / "segments", project / ".local" / "drafts"):
        p = folder / f"{id_}.segment"
        if p.exists():
            h: dict[str, str] = {}
            for line in p.read_text().split("\n---", 1)[0].splitlines()[1:]:
                if ":" in line:
                    k, v = line.split(":", 1)
                    h.setdefault(k.strip(), v.strip())
            return h
    raise KeyError(f"no segment {id_}")


def _merge_events(body: str, events: list[tuple[int, str]]) -> str:
    lines = body.lstrip("\n").splitlines()
    items: list[tuple[int | None, str]] = []
    for line in lines:
        m = re.match(r"\s*(\d+)\b", line)
        items.append((int(m.group(1)) if m else None, line))
    events = sorted(events, key=lambda e: e[0])
    ei, out = 0, []
    for frame, line in items:
        if frame is None:
            out.append(line)
            continue
        while ei < len(events) and events[ei][0] <= frame:
            out.append(f"{events[ei][0]} [EVENT] {events[ei][1]}")
            ei += 1
        out.append(line)
    while ei < len(events):
        out.append(f"{events[ei][0]} [EVENT] {events[ei][1]}")
        ei += 1
    return "\n".join(out) + ("\n" if out else "")


def edit_draft(project: Path | str, draft: str, title: str, tags: list[str],
               extra: dict[str, str], events: list[tuple[int, str]]) -> None:
    p = Path(project) / ".local" / "drafts" / f"{draft}.segment"
    head, sep, body = p.read_text().partition("\n---")
    replace = {"title", "tags", *extra.keys()}
    out = []
    for line in head.splitlines():
        k = line.split(":", 1)[0].strip()
        if k in replace:
            continue
        out.append(line)
    out.append(f"title: {title}")
    if tags:
        out.append("tags: " + " ".join(tags))
    for k, v in extra.items():
        out.append(f"{k}: {v}")
    p.write_text("\n".join(out) + sep + "\n" + _merge_events(body, events))


def run_case(dj, project: Path | str, bot: Bot, case: Case, start_id: str, save: bool) -> dict:
    start_header = project_header(project, start_id)
    start_goal = start_header.get("nm-goal")
    bot.open(start_id, title=case.title)
    if case.check_start and start_goal:
        if not bool(bot.observe({"start_goal": start_goal})["start_goal"]):
            bot.close(keep=False)
            return {"case": case.name, "ok": False, "error": "start-goal", "detail": start_goal}
    bot.mark(case.title)
    start_frame, start_tick = bot.frame, bot.tick
    try:
        result = case.play(bot)
        if isinstance(result, dict) and result.get("ok") is False:
            raise RuntimeError(result.get("detail", "case failed"))
        goal_ok = True
        if case.goal:
            goal_ok = bool(bot.observe({"goal": case.goal})["goal"])
        out = {
            "case": case.name,
            "title": case.title,
            "start": start_id,
            "ok": goal_ok,
            "frames": [start_frame, bot.frame],
            "ticks": [start_tick, bot.tick],
        }
        if not goal_ok:
            out.update({"error": "goal", "detail": case.goal})
        if out["ok"] and save:
            bot.close(keep=True)
            extra = {"nm-case": case.name, **case.extra}
            if case.goal:
                extra["nm-goal"] = case.goal
            tags = ["gameplay", *(["poked"] if bot.poked else []), *case.tags]
            edit_draft(project, bot.draft, case.title, tags, extra, bot.events)
            out["draft"] = bot.draft
            out["segment"] = dj.call("save_draft", draft=bot.draft, title=case.title)["segment"]
        else:
            bot.close(keep=False)
        return out
    except Exception as e:
        try:
            bot.close(keep=False)
        except Exception:
            pass
        return {"case": case.name, "title": case.title, "ok": False, "error": "exception",
                "detail": f"{type(e).__name__}: {e}"}


def find_saved(project: Path | str, name: str) -> str | None:
    project = Path(project)
    for p in sorted((project / "segments").glob("*.segment")):
        head = p.read_text().split("\n---", 1)[0].splitlines()
        if f"nm-case: {name}" in head:
            for line in head:
                if line.startswith("id:"):
                    return line.split(":", 1)[1].strip()
    return None


def check_case(dj, project: Path | str, bot: Bot, case: Case) -> dict:
    seg = find_saved(project, case.name)
    if not seg:
        return {"case": case.name, "ok": False, "error": "not-saved"}
    bot.open(seg, title=f"check {case.name}")
    try:
        ok = True
        if case.goal:
            ok = bool(bot.observe({"goal": case.goal})["goal"])
        out = {"case": case.name, "ok": ok, "segment": seg}
        if not ok and case.goal:
            out.update({"error": "goal", "detail": case.goal})
        return out
    finally:
        bot.close(keep=False)
