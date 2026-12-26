"""Cases: a named goal script played from a hub or other segment, with a goal and save support."""
from __future__ import annotations

import re
from dataclasses import dataclass, field
from pathlib import Path

from . import rules
from .bot import Bot


@dataclass
class Case:
    name: str
    title: str
    start: str
    play: object                       # callable(bot), using go_to()/actions
    tags: list[str] = field(default_factory=list)
    goal: str | None = None            # dj condition that has to hold at some moment of the play
    check_start: bool = True
    extra: dict[str, str] = field(default_factory=dict)
    end: str = "settled"               # or "held" (ends mid-hold on purpose), "match-over"
    newcomers: bool = False            # a run-in is what the case shows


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


def settle(bot: Bot, case: Case, slots: set[int], timeout: int = 900) -> None:
    """Runs on with no input until the wrestlers in `slots` (those there at the start: a run-in goes on
    attacking) have rested for SETTLED_FRAMES, or the match has been over that long."""
    bot.release_all()
    since, start = None, bot.frame
    while since is None or bot.frame - since < rules.SETTLED_FRAMES:
        if case.end == "match-over":
            done = bool(bot.observe({"over": rules.MATCH_OVER})["over"])
        else:
            done = all(bot.w[s].state in rules.RESTING for s in slots)
        since = (bot.frame if since is None else since) if done else None
        if bot.frame - start > timeout:
            raise RuntimeError(f"not {case.end} after {timeout} frames: "
                               + ", ".join(f"P{s + 1} {w.state:#x}" for s, w in bot.w.items() if w.present))
        bot.run(1)


def run_case(dj, project: Path | str, bot: Bot, case: Case, start_id: str, save: bool) -> dict:
    """Plays a case, lets it settle, and saves it only when it keeps the rules in rules.py."""
    start_header = project_header(project, start_id)
    start_goal = start_header.get("nm-goal")
    bot.open(start_id, title=case.title)
    if case.check_start and start_goal:
        if not bool(bot.observe({"start_goal": start_goal})["start_goal"]):
            bot.close(keep=False)
            return {"case": case.name, "ok": False, "error": "start-goal", "detail": start_goal}
    bot.mark(case.title)
    start_frame, start_tick = bot.frame, bot.tick
    there = {s for s, w in bot.w.items() if w.present}
    bot.watch_for_proof(case.goal)
    kept = False
    try:
        result = case.play(bot)
        if isinstance(result, dict) and result.get("ok") is False:
            raise RuntimeError(result.get("detail", "case failed"))
        if case.end != "held":
            settle(bot, case, there)
        bot.release_all()
        problems = []
        if case.goal and bot.proof_frame is None:
            problems.append(f"the goal never held: {case.goal}")
        new = {s for s, w in bot.w.items() if w.present} - there
        if new and not case.newcomers:
            problems.append("a run-in: " + ", ".join(f"P{s + 1}" for s in sorted(new)))
        at_end = bool(bot.observe({"goal": case.goal})["goal"]) if case.goal else False
        out = {
            "case": case.name,
            "title": case.title,
            "start": start_id,
            "frames": [start_frame, bot.frame],
            "ticks": [start_tick, bot.tick],
        }
        bot.close(keep=True)
        kept = True
        draft = Path(project) / ".local" / "drafts" / f"{bot.draft}.segment"
        body = [ln for ln in draft.read_text().partition("\n---")[2].splitlines() if ln.strip()]
        parent_body = _segment_body(project, start_id)
        problems += rules.body_problems(body, bot.frame - start_frame, rules.held_at_end(parent_body))
        turns = rules.turns(body, bot.frame - start_frame)
        if turns:
            out["warning"] = turns
        out["ok"] = not problems
        if problems:
            out.update({"error": "rules", "detail": problems})
        if out["ok"] and save:
            extra = {"nm-case": case.name, **case.extra}
            if case.goal and at_end:
                extra["nm-goal"] = case.goal
            else:
                if case.goal:
                    extra["nm-proof"] = case.goal
                extra["nm-goal"] = rules.end_goal(bot.w, case.end == "match-over")
            tags = [*([] if "hub" in case.tags else ["gameplay"]), *(["poked"] if bot.poked else []), *case.tags]
            edit_draft(project, bot.draft, case.title, tags, extra, bot.events)
            out["draft"] = bot.draft
            out["segment"] = dj.call("save_draft", draft=bot.draft, title=case.title)["segment"]
        else:
            draft.unlink(missing_ok=True)
        return out
    except Exception as e:
        if not kept:
            try:
                bot.close(keep=False)
            except Exception:
                pass
        return {"case": case.name, "title": case.title, "ok": False, "error": "exception",
                "detail": f"{type(e).__name__}: {e}"}
    finally:
        bot.watch_for_proof(None)


def _segment_body(project: Path | str, id_: str) -> list[str]:
    for folder in ("segments", ".local/drafts"):
        p = Path(project) / folder / f"{id_}.segment"
        if p.exists():
            return p.read_text().partition("\n---")[2].splitlines()
    return []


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
    goal = project_header(project, seg).get("nm-goal")
    bot.open(seg, title=f"check {case.name}")
    try:
        ok = bool(bot.observe({"goal": goal})["goal"]) if goal else True
        out = {"case": case.name, "ok": ok, "segment": seg}
        if not ok:
            out.update({"error": "goal", "detail": goal})
        return out
    finally:
        bot.close(keep=False)
