#!/usr/bin/env python3
"""Which ported functions per-function execution has not tested, grouped by what it takes to reach them.

    py tools/decomp/coverage_plan.py COVERAGE.json [COVERAGE2.json ...] [--out OUT.md] [--thin 10]

COVERAGE.json is fn_compare.py's --coverage output: every original function that ran inside a call
that matched (callees too), with the number of those calls and of the ones that changed the compared
regions. Several files (runs on different traces, or with --enter) are added together.

A ported function counts as tested when it ran in at least --thin matching calls that changed the
regions (or, for a function nm_fncall calls directly that returns a value, in --thin matching calls:
the return value is compared); ran-but-thin when it ran in fewer; not run otherwise.

The not-run ones are grouped by the nearest way in, from the binary's call graph (jal, and j to the
start of another function) plus the state and AI mode tables:
  - a caller that runs but never took the path to it: the inputs (state, flags, a second wrestler) are
    what is missing, so more traces or pokes in front of that caller;
  - a state handler or AI mode function that never runs (its own, or the nearest one above it): an
    --enter entry for that state or mode;
  - no caller the call graph sees (called through another pointer table, or only from code that is
    not ported): look at the binary.
Each group says how many of its functions nm_fncall can call directly; the others are only reached
through their callers (static, file-local, or a parameter kind fn_compare cannot fill).
"""
import argparse
import json
import os
import sys
from collections import defaultdict, deque

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import static_checks as sc  # noqa: E402
import fncall_table  # noqa: E402


def call_graph(img, regions, owner):
    """{caller: set(callees)} from jal and from j to another function's start."""
    starts = set(regions)
    calls = defaultdict(set)
    for a, e in regions.items():
        for pc in range(a, e, 4):
            w = img.u32(pc)
            op = w >> 26
            if op not in (2, 3):
                continue
            t = (pc & 0xF0000000) | ((w & 0x3FFFFFF) << 2)
            t = owner.get(t, t)
            if op == 3 or (t in starts and not a <= t < e):
                calls[a].add(t)
    return calls


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("coverage", nargs="+")
    ap.add_argument("--out", help="write the Markdown plan here (default: print it)")
    ap.add_argument("--thin", type=int, default=10, help="changing matching calls needed to count as tested")
    a = ap.parse_args()

    img = sc.Image()
    regions, owner = sc.true_regions(img, json.load(open(sc.EXPORT))["funcs"])
    syms = sc.load_symbols()
    ported = {}
    for f, name, addr, _ in sc.port_functions():
        if addr and addr not in ported:
            ported[addr] = (name, f)
    fns = fncall_table.functions()[0]
    callable_ = {f[0] for f in fns}
    returns = {f[0] for f in fns if f[2] != "v"}  # the return value is compared on each direct call

    ran = defaultdict(lambda: [0, 0])
    for path in a.coverage:
        for k, (n, ch) in json.load(open(path)).items():
            k = int(k, 16)
            k = owner.get(k, k)
            ran[k][0] += n
            ran[k][1] += ch

    handler_states, mode_modes = defaultdict(set), defaultdict(set)
    for i in range(sc.STATE_COUNT):
        h = img.u32(sc.STATE_TABLE + 4 * i)
        if h >= 0x80000000:
            handler_states[h].add(i)
    for i in range(sc.MODE_COUNT):
        h = img.u32(sc.MODE_TABLE + 4 * i)
        if h >= 0x80000000:
            mode_modes[h].add(i)

    calls = call_graph(img, regions, owner)
    callers = defaultdict(set)
    for c, ts in calls.items():
        for t in ts:
            callers[t].add(c)

    def name(x):
        if x in ported:
            return ported[x][0]
        return syms.get(x, {}).get("name") or "fn_%08X" % x

    def status(x):
        n, ch = ran.get(x, (0, 0))
        if ch >= a.thin or (x in returns and n >= a.thin):
            return "tested"
        return "thin" if n else "not run"

    def entry(x):
        if x in handler_states:
            return "state " + ", ".join("0x%02X" % s for s in sorted(handler_states[x]))
        if x in mode_modes:
            return "AI mode " + ", ".join(str(m) for m in sorted(mode_modes[x]))
        return None

    def way_in(x):
        """(kind, key) of the nearest way in: a caller that runs, a table entry that never runs, or none."""
        if entry(x):
            return ("enter", x)
        seen, q = {x}, deque([x])
        while q:
            y = q.popleft()
            ups = sorted(callers.get(y, ()))
            run_ups = [u for u in ups if ran.get(u, (0, 0))[0]]
            if run_ups:
                # the caller of the nearest level that runs most often
                return ("caller", max(run_ups, key=lambda u: ran[u][0]))
            for u in ups:
                if u in seen:
                    continue
                if entry(u):
                    return ("enter", u)
                seen.add(u)
                q.append(u)
        return ("none", None)

    rows = {x: status(x) for x in ported}
    counts = defaultdict(int)
    for s in rows.values():
        counts[s] += 1
    groups = defaultdict(list)
    for x, s in rows.items():
        if s == "not run":
            groups[way_in(x)].append(x)

    L = ["# Per-function execution: what is not tested yet", "",
         "Coverage: %s. A function counts as tested when the original ran it inside at least %d matching "
         "calls that changed the compared regions, or returned a compared value (callees included)." % (
             ", ".join(os.path.basename(p) for p in a.coverage), a.thin), "",
         "| ported functions | tested | ran, thin | not run |", "|---|---|---|---|",
         "| %d | %d | %d | %d |" % (len(rows), counts["tested"], counts["thin"], counts["not run"]), "",
         "Directly callable by nm_fncall: %d of %d; the others are only reached through a caller." % (
             len(callable_ & set(rows)), len(rows)), ""]

    def fn_list(xs):
        return ", ".join("%s%s" % (name(x), "" if x in callable_ else "*") for x in sorted(xs, key=name))

    enter = sorted(((k, v) for k, v in groups.items() if k[0] == "enter"), key=lambda kv: -len(kv[1]))
    caller = sorted(((k, v) for k, v in groups.items() if k[0] == "caller"), key=lambda kv: -len(kv[1]))
    none = groups.get(("none", None), [])
    L += ["## 1. Behind a state or AI mode that never runs: %d functions, %d entry points" % (
              sum(len(v) for _, v in enter), len(enter)), "",
          "An --enter entry for the state (mode) reaches the handler and what it calls. `*`: not directly "
          "callable.", "",
          "| entry point | way in | functions |", "|---|---|---|"]
    for (_, k), v in enter:
        L.append("| %s | %s | %d: %s |" % (name(k), entry(k), len(v), fn_list(v)))
    L += ["", "## 2. Under a caller that runs but never took the path: %d functions, %d callers" % (
              sum(len(v) for _, v in caller), len(caller)), "",
          "The caller ran (in a matching call) without reaching these: the missing piece is the input "
          "(a state, a flag, a partner, an object), so a trace or a poke in front of the caller.", "",
          "| caller (matching calls) | functions |", "|---|---|"]
    for (_, k), v in caller:
        L.append("| %s (%d) | %d: %s |" % (name(k), ran[k][0], len(v), fn_list(v)))
    L += ["", "## 3. No way in the call graph sees: %d functions" % len(none), "",
          "Called through another pointer table or only from code the call graph does not reach.", "",
          fn_list(none) or "(none)", ""]
    thin = sorted((x for x, s in rows.items() if s == "thin"), key=lambda x: (-ran[x][0], name(x)))
    L += ["## 4. Ran, but thin: %d functions" % len(thin), "",
          "Ran in matching calls, but in fewer than %d that changed the regions (matching calls / changing):" % a.thin,
          "", ", ".join("%s (%d / %d)" % (name(x), ran[x][0], ran[x][1]) for x in thin), ""]
    text = "\n".join(L) + "\n"
    if a.out:
        open(a.out, "w", encoding="utf-8", newline="\n").write(text)
        print("wrote", a.out)
    else:
        print(text)


if __name__ == "__main__":
    main()
