#!/usr/bin/env python3
"""Run concurrent goal tasks for P1/P2 in a decomp-dj session.

    python3 run.py --from singles/neutral "P1 go_to 0 -480 allow=leave_ring,climb" "P2 go_to 68 -436 allow=leave_ring"
    python3 run.py --from singles/neutral --save --title "move both" "P1 go_to -90 0" "P2 go_to 90 0"
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import Bot, Dj, DjError, find_dj  # noqa: E402
from nmbot.case import edit_draft  # noqa: E402
from nmbot.tasks import parse_task  # noqa: E402
from refs import resolve  # noqa: E402

DEFAULT_PROJECT = Path(__file__).resolve().parents[3] / "games" / "nomercy" / "replays"


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("tasks", nargs="+")
    ap.add_argument("--from", dest="from_", required=True, help="segment/draft id, or config[/hub]")
    ap.add_argument("--frame", type=int)
    ap.add_argument("--project", default=str(DEFAULT_PROJECT))
    ap.add_argument("--dj", default=None)
    ap.add_argument("--log", default=None)
    ap.add_argument("--title", default=None)
    ap.add_argument("--save", action="store_true")
    ap.add_argument("--dry", action="store_true")
    ap.add_argument("--tags", default="")
    ap.add_argument("--goal", default=None, help="dj condition checked after the tasks")
    ap.add_argument("--keep", action="store_true")
    a = ap.parse_args()
    try:
        start = resolve(a.project, a.from_)
    except KeyError as e:
        print(str(e), file=sys.stderr)
        return 2
    save = bool(a.save and not a.dry)
    tags = a.tags.replace(",", " ").split() or (["gameplay"] if save else [])
    with Dj(a.dj or find_dj(), a.project, allow="save" if save else "draft", log=a.log) as dj:
        bot = Bot(dj)
        title = a.title or "bot: " + "; ".join(a.tasks)[:80]
        bot.open(start, a.frame, title)
        kept = False
        segment = None
        try:
            tasks = [t for t in (parse_task(bot, text) for text in a.tasks) if t is not None]
            out = bot.run_together(*tasks)
            print(json.dumps(out.as_dict(bot.me.summary(bot.names), {"port": bot.port, **bot.status()})))
            goal_ok = True
            if a.goal:
                goal_ok = bool(bot.observe({"goal": a.goal})["goal"])
                print(json.dumps({"goal": a.goal, "ok": goal_ok}))
            if save and goal_ok:
                bot.close(keep=True)
                kept = True
                extra = {"nm-goal": a.goal} if a.goal else {}
                save_tags = [*(["poked"] if bot.poked else []), *tags]
                edit_draft(a.project, bot.draft, title, save_tags, extra, bot.events)
                segment = dj.call("save_draft", draft=bot.draft, title=title)["segment"]
            elif a.keep:
                bot.close(keep=True)
                kept = True
            print(json.dumps({"end": bot.status(), "draft": bot.draft, "kept": kept, "saved": segment}))
        finally:
            if not kept:
                bot.close(keep=False)
    return 0 if goal_ok else 1


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (DjError, ValueError, KeyError) as e:
        print(f"{type(e).__name__}: {e}", file=sys.stderr)
        sys.exit(2)
