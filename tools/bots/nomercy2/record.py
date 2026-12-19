#!/usr/bin/env python3
"""Play, check and record the bot's cases.

    python3 record.py --list
    python3 record.py --dry
    python3 record.py --only table --save
    python3 record.py --check
"""
from __future__ import annotations

import argparse
import importlib.util
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from nmbot import Bot, Dj, find_dj  # noqa: E402
from nmbot.case import Case, check_case, run_case  # noqa: E402
from refs import resolve  # noqa: E402

HERE = Path(__file__).resolve().parent
DEFAULT_CASES = HERE / "cases.py"
DEFAULT_PROJECT = HERE.parents[2] / "games" / "nomercy" / "replays"


def load_cases(path: Path) -> list[Case]:
    spec = importlib.util.spec_from_file_location("nomercy2_cases", path)
    if spec is None or spec.loader is None:
        raise SystemExit(f"can't load cases from {path}")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return list(mod.CASES)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--project", default=str(DEFAULT_PROJECT))
    ap.add_argument("--cases", default=str(DEFAULT_CASES))
    ap.add_argument("--dj", default=None)
    ap.add_argument("--log", default=None)
    ap.add_argument("--only", action="append", default=[])
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--save", action="store_true")
    ap.add_argument("--dry", action="store_true")
    a = ap.parse_args()

    cases = load_cases(Path(a.cases))
    if a.only:
        cases = [c for c in cases if any(c.name == o or c.name.startswith(o) for o in a.only)]
    if a.list:
        for c in cases:
            print(f"{c.name:24} {c.start:24} {c.title}")
        return 0
    save = bool(a.save and not a.dry and not a.check)
    with Dj(a.dj or find_dj(), a.project, allow="save" if save else "draft", log=a.log) as dj:
        bot = Bot(dj)
        failed = 0
        if a.check:
            for c in cases:
                r = check_case(dj, a.project, bot, c)
                print(json.dumps(r))
                failed += 0 if r.get("ok") else 1
        else:
            for c in cases:
                try:
                    start = resolve(a.project, c.start)
                except KeyError as e:
                    print(json.dumps({"case": c.name, "ok": False, "error": "start", "detail": str(e)}))
                    failed += 1
                    continue
                r = run_case(dj, a.project, bot, c, start, save=save)
                print(json.dumps(r))
                sys.stdout.flush()
                failed += 0 if r.get("ok") else 1
    return 1 if failed else 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except Exception as e:
        print(f"{type(e).__name__}: {e}", file=sys.stderr)
        sys.exit(2)
