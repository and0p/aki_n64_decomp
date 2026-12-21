#!/usr/bin/env python3
"""Collect call evidence for the dynamic annotation pass: real calls of each batched function, from
instruction traces of the game's decomp-dj replays, aiming for every block the replays run.

    py tools/decomp/dj_evidence.py [--game nomercy] [--batches b01,b03] [--places 3] [--per-frame 2]
                                   [--jobs 3] [--max-frames N] [--plan] [--report] [--dj PATH]

Reads _local/annot/<id>/batches.json (from dj_batches.py), each function's basic blocks (decomp-dj's
`function` query, kept in _local/annot/<id>/blocks.json) and the replay project's coverage. What it wants:

  every block of a function that a match frame runs, from some call (blocks only setup frames or no
  frame runs are left to static review; a call that runs a block no call before it did is kept even
  when no plan wanted it), and
  calls from --places places per function (a segment and frame where its entry runs), in different
  groups where it can, so each function is seen in more than one situation.

A place is a game state: a segment's frames before its first input or write play as its parent's
continuation, so siblings' early frames are one place, in the parent's group (Coverage.same_state).
Frames are picked greedily, the one adding the most still-wanted blocks and places first (from the frame
where each block's first instruction first runs, per segment), and each is traced once through `dj mcp`
(its `trace` tool, which plays with recording off: no coverage or snapshots are stored). The trace file
is read for every batched function in it and deleted as soon as it has been read. A run that is killed
can leave the file of a frame it was tracing: the next run deletes those (listed in inflight.json).

A call is read as decomp-dj's `calls` reads one: from its entry to the first time the instruction at its
return address runs with its stack pointer, with the registers on entry (a0-a3, sp, ra, f12, f14) and on
return (v0, v1, f0; an FPU register is shown as the trace last showed it, a single, a double or bits),
the memory it read before writing and what it wrote, leaving out its own stack (below its entry sp);
calls it makes and interrupts taken inside it count with it, but not other threads' code that runs
between its entry and return (told apart by the stack: an instruction counts for a call while sp is at
or below its entry sp by less than THREAD_SPAN), and `blocks` lists the function's own blocks it ran. A call still running at the frame's end is kept with returned=false; one already running
when the frame starts (or entered past its entry) is kept with partial=true, no entry registers, and
ends after its function's `jr ra`, or at the `eret` of the exception it ran in. In a frame, a function's first --per-frame calls are kept, and any
later one that runs a block none before it did. Addresses are named from the symbol files: the global or
the struct field (types.h) they fall in; entry registers that point at one are named too.

Writes, in _local/annot/<id>/evidence/ (appended, so a stopped run resumes where it was):
  calls.jsonl     one call per line: function, segment, frame, state (the place it counts as), group,
                  caller, entry, exit, blocks, reads, writes
  frames.jsonl    one traced frame per line: segment, frame, state, seconds, functions it gave calls for
  coverage.json   per function: blocks, blocks run in match frames (planned or found), blocks with
                  evidence, places, the planned blocks still missed and the blocks only static review
                  can check (also written by --report, which traces nothing)
--plan prints the frames the greedy pick would trace first and what each adds, and traces nothing.
dj comes from --dj, $DJ or the PATH.
"""
import argparse
import bisect
import collections
import concurrent.futures as cf
import glob
import heapq
import json
import os
import shutil
import sqlite3
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(ROOT, "tools", "sym"))
import dj_batches  # noqa: E402
import fields  # noqa: E402

ENTRY_REGS = ("a0", "a1", "a2", "a3", "sp", "ra", "f12", "f14")
EXIT_REGS = ("v0", "v1", "f0")
MAX_RUNS = 512          # memory runs kept per call, each way
MAX_OPEN = 64           # calls of one function followed in one frame
STACK_SPAN = 0x10000    # below the entry sp by less than this: the call's own stack (as dj's calls)
THREAD_SPAN = 0x2000    # a call runs while sp is at most this far below its entry sp: other threads'
                        # code (on their own stacks) between a call's entry and return isn't counted


# ---- naming addresses ----

class Names:
    """Address -> the global or struct field it falls in, from the symbol files and types.h."""

    def __init__(self, game, funcs):
        syms, structs, cfg = fields.load(game)
        leaves = {}
        self.struct_at = {}   # the start of each struct element in the globals: a pointer to it
        for e in sorted(syms.data, key=lambda e: e["addr"]):
            t = e.get("type") or "u32"
            if fields.known_type(structs, t):
                base, count, esize = fields.type_size(structs, t)
                if base in structs:
                    for i in range(count):
                        self.struct_at.setdefault(e["addr"] + i * esize, e["name"] + (f"[{i}]" if count > 1 else ""))
                out = []
                fields.flatten(structs, base, count, e["name"], e["addr"], {}, out)
                for f in out:
                    leaves.setdefault(f["off"], f)
            else:
                leaves.setdefault(e["addr"], dict(name=e["name"], off=e["addr"], type="u8", count=4))
        for r in fields.region_fields(game, syms, structs, cfg):
            for f in r["fields"]:
                if f["key"]:
                    leaves.setdefault(r["addr"] + f["off"], dict(f, off=r["addr"] + f["off"]))
        self.items = []
        for start, f in sorted(leaves.items()):
            t = f["type"]
            esize = structs[t]["size"] if t in structs else fields.BASE.get(t, (1,))[0]
            self.items.append((start, start + esize * f["count"], esize, f["count"], f["name"]))
        self.starts = [it[0] for it in self.items]
        self.funcs = [(0x80000000 + fn["offset"], fn["size"], fn["name"]) for fn in funcs]
        self.func_starts = [f[0] for f in self.funcs]

    def pointer(self, a):
        """A register's value named as a pointer: &struct element, else the field it falls in."""
        if a in self.struct_at:
            return "&" + self.struct_at[a]
        n = self.data(a)
        return "&" + n if n else None

    def data(self, a):
        k = bisect.bisect_right(self.starts, a) - 1
        if k < 0:
            return None
        start, end, esize, count, name = self.items[k]
        if a >= end:
            return None
        rel = a - start
        if count > 1:
            name += f"[{rel // esize}]"
            rel %= esize
        return name + (f"+{rel:X}" if rel else "")

    def code(self, a):
        k = bisect.bisect_right(self.func_starts, a) - 1
        if k >= 0 and a < self.funcs[k][0] + self.funcs[k][1]:
            rel = a - self.funcs[k][0]
            return self.funcs[k][2] + (f"+0x{rel:X}" if rel else "")
        return None


# ---- reading a trace file ----

def runs(mem, names):
    """{byte addr: value} -> [{addr, hex, name}], bytes next to each other in one word as one run."""
    out = []
    for a in sorted(mem):
        if out and a % 4 and out[-1][0] + len(out[-1][1]) // 2 == a:
            out[-1][1] += f"{mem[a]:02X}"
        else:
            out.append([a, f"{mem[a]:02X}"])
    shown = [{"addr": f"{a:08X}", "hex": h, "name": names.data(a)} for a, h in out[:MAX_RUNS]]
    return shown, len(out)



def new_call(fn, entry, partial, sp_now):
    ra = int(entry["ra"], 16) if entry and entry.get("ra") else None
    sp0 = int(entry["sp"], 16) if entry and entry.get("sp") else None
    # A partial call's entry sp isn't known: its frame is near the sp it was first seen with.
    return {"ctx": sp0 if sp0 is not None else (sp_now + 0x400 if sp_now is not None else None),"fn": fn, "entry": entry, "ra": ra, "sp": entry.get("sp") if entry else None, "sp0": sp0,
            "partial": partial, "blocks": set(), "reads": {}, "writes": {}, "n": 0, "returned": False,
            "exit": None, "close_after": None}


def parse_trace(path, funcs, per_frame, names):
    """The calls of the functions in `funcs` ({entry address: (size, set of block leaders)}) in a trace
    file: per function its first per_frame calls and any later one that runs a block none before did."""
    starts = sorted(funcs)
    regs = {}
    open_calls = []
    done = []
    opened = collections.Counter()
    exc = 0       # exception depth: the vector at 0x80000180 enters one, eret leaves it
    with open(path) as f:
        for line in f:
            if line[0] != "$" and not line.startswith(">>> "):
                continue
            if line[0] == ">":
                line = line[4:]
            addr = int(line[1:9], 16)
            toks = line[9:].split()
            # Register tokens before "->" are the values the instruction read, after it what it wrote;
            # r$ / w$ tokens are memory. The disassembly before them has no "=" in it.
            reads, writes, mem, after = [], [], [], False
            for t in toks:
                if t == "->":
                    after = True
                elif t.startswith(("r$", "w$")) and "=" in t:
                    mem.append(t)
                elif "=" in t:
                    (writes if after else reads).append(t)
            for t in reads:
                k, v = t.split("=", 1)
                regs[k] = v
            spv = int(regs["sp"], 16) if regs.get("sp") else None

            def here(c):
                """Whether this instruction runs in call c: on its stack (its thread), not another's."""
                return c["ctx"] is None or spv is None or c["ctx"] - THREAD_SPAN < spv <= c["ctx"]

            if addr == 0x80000180:
                exc += 1
            # A call returns when the instruction at its return address runs with its stack pointer.
            if open_calls:
                sp = regs.get("sp")
                for c in [c for c in open_calls if not c["partial"] and c["ra"] == addr and c["sp"] == sp]:
                    open_calls.remove(c)
                    c["returned"] = True
                    c["exit"] = {r: regs.get(r) for r in EXIT_REGS}
                    done.append(c)
            # Which batched function's code this is.
            k = bisect.bisect_right(starts, addr) - 1
            fn = starts[k] if k >= 0 and addr < starts[k] + funcs[starts[k]][0] else None
            if fn is not None:
                mine = [c for c in open_calls if c["fn"] == fn and here(c)]
                if addr == fn:
                    for c in mine:
                        if c["partial"]:      # its end went unseen: it is over
                            open_calls.remove(c)
                            done.append(c)
                    mine = [c for c in mine if not c["partial"]]
                    if not mine and opened[fn] < MAX_OPEN:
                        opened[fn] += 1
                        c = new_call(fn, {r: regs.get(r) for r in ENTRY_REGS}, False, spv)
                        c["order"], c["exc"] = sum(opened.values()), exc
                        open_calls.append(c)
                        mine = [c]
                elif not mine and opened[fn] < MAX_OPEN:
                    opened[fn] += 1
                    c = new_call(fn, None, True, spv)
                    c["order"], c["exc"] = sum(opened.values()), exc
                    open_calls.append(c)
                    mine = [c]
                if addr in funcs[fn][1]:
                    for c in mine:
                        c["blocks"].add(addr)
                if toks[:2] == ["jr", "ra"]:
                    for c in mine:
                        if c["partial"]:
                            c["close_after"] = 2       # this instruction and its delay slot
            live = [c for c in open_calls if here(c)]
            for c in live:
                c["n"] += 1
            if mem and live:
                for t in mem:
                    a = int(t[2:10], 16)
                    hexv = t[11:]
                    for c in live:
                        sp0 = c["sp0"]
                        for j in range(len(hexv) // 2):
                            b = a + j
                            if sp0 is not None and b < sp0 and sp0 - b < STACK_SPAN:
                                continue
                            if t[0] == "w":
                                c["writes"][b] = int(hexv[2 * j:2 * j + 2], 16)
                            elif b not in c["writes"]:
                                c["reads"].setdefault(b, int(hexv[2 * j:2 * j + 2], 16))
            for t in writes:
                k2, v = t.split("=", 1)
                regs[k2] = v
            # The end of an exception: what was entered inside it (at its depth or deeper) is over. A
            # function the exception interrupted was entered outside it and goes on.
            if toks[:1] == ["eret"]:
                for c in open_calls:
                    if c["exc"] >= exc:
                        c["close_after"] = 1
                exc = max(0, exc - 1)
            for c in [c for c in open_calls if c["close_after"] is not None]:
                c["close_after"] -= 1
                if c["close_after"] == 0:
                    open_calls.remove(c)
                    c["returned"] = True
                    c["exit"] = {r: regs.get(r) for r in EXIT_REGS}
                    done.append(c)
    done.extend(open_calls)

    # Per function: the first per_frame calls, then those that run a block none before them did.
    kept, seen_blocks, count = [], collections.defaultdict(set), collections.Counter()
    for c in sorted(done, key=lambda c: c["order"]):     # in the order they were entered
        new = c["blocks"] - seen_blocks[c["fn"]]
        if count[c["fn"]] < per_frame or new:
            count[c["fn"]] += 1
            seen_blocks[c["fn"]] |= c["blocks"]
            kept.append(c)
    out = []
    for c in kept:
        r_runs, r_total = runs(c["reads"], names)
        w_runs, w_total = runs(c["writes"], names)
        entry_names = {}
        for r in ("a0", "a1", "a2", "a3"):
            v = (c["entry"] or {}).get(r)
            if v and len(v) == 8:
                n = names.pointer(int(v, 16))
                if n:
                    entry_names[r] = n
        caller = c["ra"] - 8 if c["ra"] else None
        out.append({"fn": c["fn"], "partial": c["partial"], "entry": c["entry"], "entry_names": entry_names,
                    "exit": c["exit"], "returned": c["returned"], "instructions": c["n"],
                    "caller": (names.code(caller) or f"{caller:08X}") if caller else None,
                    "blocks": [f"{b:08X}" for b in sorted(c["blocks"])],
                    "reads": r_runs, "reads_total": r_total, "writes": w_runs, "writes_total": w_total})
    return out


# ---- dj mcp ----

class Mcp:
    def __init__(self, dj, proj):
        self.p = subprocess.Popen([dj, "-C", proj, "mcp"], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                  stderr=subprocess.DEVNULL, text=True)
        self.n = 0
        self.call("initialize", {"protocolVersion": "2024-11-05", "capabilities": {},
                                 "clientInfo": {"name": "dj_evidence", "version": "1"}})
        self.p.stdin.write(json.dumps({"jsonrpc": "2.0", "method": "notifications/initialized"}) + "\n")
        self.p.stdin.flush()

    def call(self, method, params):
        self.n += 1
        self.p.stdin.write(json.dumps({"jsonrpc": "2.0", "id": self.n, "method": method, "params": params}) + "\n")
        self.p.stdin.flush()
        while True:
            line = self.p.stdout.readline()
            if not line:
                raise RuntimeError("dj mcp exited")
            r = json.loads(line)
            if r.get("id") == self.n:
                return r

    def tool(self, name, args):
        r = self.call("tools/call", {"name": name, "arguments": args})
        res = r.get("result") or {}
        text = "".join(c.get("text", "") for c in res.get("content", []))
        if "error" in r or res.get("isError"):
            raise RuntimeError(text or json.dumps(r.get("error")))
        return json.loads(text)


_worker = {}


def worker_init(game, dj, funcs, per_frame):
    proj = os.path.join(ROOT, "games", game, "replays")
    _worker["mcp"] = Mcp(dj, proj)
    _worker["funcs"] = {fn: (size, set(leaders)) for fn, (size, leaders) in funcs.items()}
    _worker["per_frame"] = per_frame
    _worker["names"] = Names(game, dj_batches.read_functions(os.path.join(proj, "symbols.csv"),
                                                             os.path.join(ROOT, "games", game, "symbols")))


def trace_frame(seg, frame, addr):
    """Traces one frame, reads the batched functions' calls out of it, deletes the file."""
    t0 = time.time()
    res = _worker["mcp"].tool("trace", {"addr": f"0x{addr:08X}", "segment": seg, "frame": frame,
                                        "before": 0, "after": 0})
    path = res["trace"].get("file")
    try:
        calls = parse_trace(path, _worker["funcs"], _worker["per_frame"], _worker["names"]) if path else []
    finally:
        if path and os.path.exists(path):
            os.remove(path)
    return seg, frame, calls, round(time.time() - t0, 1)


# ---- blocks and where they run ----

def load_blocks(annot, fns, cov, index, dj):
    """{fn: [block leaders]} from decomp-dj's `function`, cached in blocks.json by function and size."""
    path = os.path.join(annot, "blocks.json")
    cache = json.load(open(path)) if os.path.exists(path) else {}
    want = [fn for fn in fns if cache.get(f"{fn:08X}", {}).get("size") != cov.funcs[index[fn]]["size"]]
    if want:
        if not dj:
            sys.exit("no dj to read the functions' blocks with: pass --dj, set $DJ or put dj on the PATH")
        print(f"reading the blocks of {len(want)} functions from dj", file=sys.stderr)
        m = Mcp(dj, cov.proj)
        for k, fn in enumerate(want):
            d = m.tool("function", {"addr": f"0x{fn:08X}"})
            cache[f"{fn:08X}"] = {"name": d["name"], "size": d["size"],
                                  "blocks": [[int(b["cpu"].lstrip("$"), 16), b["instructions"]] for b in d["blocks"]]}
            if k % 100 == 99:
                json.dump(cache, open(path, "w"))
        m.p.stdin.close()
        json.dump(cache, open(path, "w"))
    return {fn: [b[0] for b in cache[f"{fn:08X}"]["blocks"]] for fn in fns}


def block_places(cov, leaders):
    """{leader: {segment: first frame it ran}} for the given leaders (CPU addresses), from the database."""
    offs = {a - 0x80000000: a for a in leaders}
    out = collections.defaultdict(dict)
    db = sqlite3.connect(f"file:{os.path.join(cov.proj, '.local', 'cache.db')}?mode=ro", uri=True)
    for sid, off, frame in db.execute("SELECT segment_id, rom_offset, frame FROM v_first_hits "
                                      "WHERE region = 'RDRAM' AND status = 'clean'"):
        a = offs.get(off)
        if a is not None:
            seen = out[a]
            seen[sid] = min(frame, seen.get(sid, frame))
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--game", default="nomercy")
    ap.add_argument("--batches", help="comma-separated batch ids (default: all)")
    ap.add_argument("--places", type=int, default=3, help="places to want calls from, per function")
    ap.add_argument("--per-frame", type=int, default=2, help="calls kept per function in one frame, past those "
                                                             "that run new blocks")
    ap.add_argument("--jobs", type=int, default=3, help="dj mcp servers tracing at once")
    ap.add_argument("--max-frames", type=int, help="stop after tracing this many frames")
    ap.add_argument("--plan", action="store_true", help="print the plan, trace nothing")
    ap.add_argument("--report", action="store_true", help="write coverage.json, trace nothing")
    ap.add_argument("--dj", default=os.environ.get("DJ") or shutil.which("dj"))
    a = ap.parse_args()

    annot = os.path.join(ROOT, "_local", "annot", a.game)
    out_dir = os.path.join(annot, "evidence")
    os.makedirs(out_dir, exist_ok=True)
    calls_path, frames_path = os.path.join(out_dir, "calls.jsonl"), os.path.join(out_dir, "frames.jsonl")
    inflight_path = os.path.join(out_dir, "inflight.json")
    with open(os.path.join(annot, "batches.json")) as f:
        batches = json.load(f)
    pick = set(a.batches.split(",")) if a.batches else None
    batch_of = {}
    for b in batches:
        if pick is None or b["id"] in pick:
            for r in b["functions"]:
                batch_of[int(r["addr"], 16)] = b["id"]
    cov = dj_batches.Coverage(a.game)
    index = {0x80000000 + fn["offset"]: i for i, fn in enumerate(cov.funcs)}
    leaders = load_blocks(annot, sorted(batch_of), cov, index, a.dj)
    leader_fn = {b: fn for fn, bs in leaders.items() for b in bs}

    # A killed run can leave the trace files of the frames it was tracing.
    if os.path.exists(inflight_path):
        traces = os.path.join(cov.proj, ".local", "traces")
        for seg, fr in json.load(open(inflight_path)):
            for p in glob.glob(os.path.join(traces, f"{seg[:8]}-f{fr}-*.txt")):
                os.remove(p)
        os.remove(inflight_path)

    # Where each block runs in a match, by game state (Coverage.same_state), and so which blocks are
    # wanted: those some match frame runs. Places are keyed by state too.
    places = {}   # state -> {"at": (segment, frame) to trace, "fns": {fn: group}, "blocks": {fn: {leader}}}

    def place(key, seg, fr):
        ent = places.setdefault(key, {"at": (seg, fr), "fns": {}, "blocks": collections.defaultdict(set)})
        if (cov.place[seg][2], fr) < (cov.place[ent["at"][0]][2], ent["at"][1]):
            ent["at"] = (seg, fr)   # the shallowest segment that has it: the shortest replay
        return ent

    target = collections.defaultdict(set)   # fn -> blocks a match frame runs
    for leader, seen in block_places(cov, leader_fn).items():
        fn = leader_fn[leader]
        for seg, fr in seen.items():
            key = cov.same_state(seg, fr)
            if cov.group_of(key[0]) is None:
                continue
            target[fn].add(leader)
            place(key, seg, fr)["blocks"][fn].add(leader)
    for fn in batch_of:
        for seg, fr, _ in cov.entry_places(index[fn]):
            key = cov.same_state(seg, fr)
            g = cov.group_of(key[0])
            if g is not None:
                place(key, seg, fr)["fns"][fn] = g

    # What earlier runs collected: confirmed evidence. `promised` is what frames being traced should give.
    have = collections.defaultdict(set)          # fn -> states it has a whole call from
    have_groups = collections.defaultdict(set)
    have_blocks = collections.defaultdict(set)
    calls_n = collections.Counter()
    done = set()
    if os.path.exists(frames_path):
        for line in open(frames_path):
            done.add(tuple(json.loads(line)["state"]))
    if os.path.exists(calls_path):
        for line in open(calls_path):
            r = json.loads(line)
            fn = int(r["fn"], 16)
            calls_n[fn] += 1
            have_blocks[fn] |= {int(b, 16) for b in r.get("blocks", [])}
            if not r.get("partial"):
                have[fn].add(tuple(r["state"]))
                have_groups[fn].add(r["group_id"])
    for key in done:
        places.pop(key, None)
    promised_places = collections.defaultdict(set)
    promised_groups = collections.defaultdict(set)
    promised_blocks = collections.defaultdict(set)

    def wants(fn, key):
        return len(have[fn] | promised_places[fn]) < a.places and key not in have[fn] | promised_places[fn]

    def gain(key):
        """What tracing a state adds: 1 per wanted block it runs first there, and for a function's place,
        2 when it is the function's first in that group, else 1."""
        ent, score = places[key], 0
        for fn, bs in ent["blocks"].items():
            score += len(bs - have_blocks[fn] - promised_blocks[fn])
        for fn, g in ent["fns"].items():
            if wants(fn, key):
                score += 1 if g in have_groups[fn] | promised_groups[fn] else 2
        return score

    heap = [(-gain(k), cov.place[v["at"][0]][2], v["at"][1], k) for k, v in places.items()]
    heapq.heapify(heap)

    def next_place():
        while heap:
            neg, d, fr, key = heapq.heappop(heap)
            g = gain(key)
            if g == 0:
                continue
            if heap and -g > heap[0][0]:
                heapq.heappush(heap, (-g, d, fr, key))   # its score went down: compare again
                continue
            return key, g
        return None, 0

    def promise(key):
        ent = places[key]
        for fn, bs in ent["blocks"].items():
            promised_blocks[fn] |= bs
        for fn, g in ent["fns"].items():
            if wants(fn, key):
                promised_places[fn].add(key)
                promised_groups[fn].add(g)

    def unpromise(key):
        ent = places[key]
        for fn, bs in ent["blocks"].items():
            promised_blocks[fn] -= bs
        for fn in ent["fns"]:
            promised_places[fn].discard(key)

    def report():
        rows, tot = {}, collections.Counter()
        for fn in sorted(batch_of):
            n_all = len(leaders[fn])
            ran = target[fn] | have_blocks[fn]
            n_run = len(ran)
            n_ev = len(have_blocks[fn])
            rows[f"{fn:08X}"] = {"name": cov.funcs[index[fn]]["name"], "batch": batch_of[fn], "blocks": n_all,
                                 "blocks_run": n_run, "blocks_evidence": n_ev, "calls": calls_n[fn],
                                 "places": len(have[fn]), "groups": len(have_groups[fn]),
                                 "static_only": [f"{b:08X}" for b in sorted(set(leaders[fn]) - ran)],
                                 "missed": [f"{b:08X}" for b in sorted(target[fn] - have_blocks[fn])]}
            tot.update(blocks=n_all, run=n_run, evidence=n_ev, fns=1, fns_whole=int(n_run > 0 and n_ev == n_run))
        with open(os.path.join(out_dir, "coverage.json"), "w") as f:
            json.dump(rows, f, indent=1)
        print(f"{tot['fns']} functions, {tot['blocks']} blocks: {tot['run']} run in match frames, "
              f"{tot['evidence']} with evidence; {tot['fns_whole']} functions with every block they run evidenced",
              file=sys.stderr)

    print(f"{len(batch_of)} functions in {len(pick) if pick else len(batches)} batches; "
          f"{sum(len(v) for v in target.values())} of {sum(len(v) for v in leaders.values())} blocks run in "
          f"match frames; {len(places)} states to choose from; {len(done)} frames traced before", file=sys.stderr)

    if a.report:
        report()
        return
    if a.plan:
        shown = 0
        while shown < (a.max_frames or 40):
            key, g = next_place()
            if key is None:
                break
            seg, fr = places[key]["at"]
            print(f"{seg[:8]} f{fr:<5} {cov.segs[seg]['title'][:40]:40} adds {g}")
            promise(key)
            shown += 1
        left = sum(len(target[fn] - have_blocks[fn] - promised_blocks[fn]) for fn in batch_of)
        print(f"after {shown} frames, {left} blocks would still want evidence", file=sys.stderr)
        return

    if not a.dj:
        sys.exit("no dj: pass --dj, set $DJ or put dj on the PATH")
    funcs = {fn: (cov.funcs[index[fn]]["size"], leaders[fn]) for fn in batch_of}
    traced = 0
    t_start = time.time()
    running = {}

    def save_inflight():
        with open(inflight_path, "w") as f:
            json.dump([places[k]["at"] for k in running.values()], f)

    with open(calls_path, "a") as calls_f, open(frames_path, "a") as frames_f, \
            cf.ProcessPoolExecutor(a.jobs, initializer=worker_init,
                                   initargs=(a.game, a.dj, funcs, a.per_frame)) as pool:

        def submit():
            if a.max_frames is not None and traced + len(running) >= a.max_frames:
                return False
            key, g = next_place()
            if key is None:
                return False
            promise(key)
            seg, fr = places[key]["at"]
            fn0 = next(iter(places[key]["fns"] or places[key]["blocks"]))
            running[pool.submit(trace_frame, seg, fr, fn0)] = key
            save_inflight()
            return True

        while len(running) < a.jobs and submit():
            pass
        while running:
            fut = next(cf.as_completed(running))
            key = running.pop(fut)
            save_inflight()
            unpromise(key)
            try:
                seg, frame, calls, secs = fut.result()
            except Exception as e:   # one frame failing doesn't stop the rest
                print(f"{places[key]['at'][0][:8]} f{places[key]['at'][1]}: {e}", file=sys.stderr)
                places.pop(key, None)
                continue
            group = cov.group_of(key[0])
            got = collections.Counter()
            for c in calls:
                fn = c["fn"]
                blocks = {int(b, 16) for b in c["blocks"]}
                # Any block not seen before counts, wanted or not.
                new_blocks = blocks - have_blocks[fn]
                place_ok = not c["partial"] and len(have[fn]) < a.places and key not in have[fn]
                if not new_blocks and not place_ok:
                    continue
                rec = {"fn": f"{fn:08X}", "name": cov.funcs[index[fn]]["name"], "batch": batch_of.get(fn),
                       "segment": seg, "title": cov.segs[seg]["title"], "frame": frame,
                       "state": list(key), "group_id": group, "group": cov.title(group),
                       **{k: v for k, v in c.items() if k != "fn"}}
                calls_f.write(json.dumps(rec) + "\n")
                calls_n[fn] += 1
                have_blocks[fn] |= blocks
                if not c["partial"]:
                    have[fn].add(key)
                    have_groups[fn].add(group)
                got[fn] += 1
            frames_f.write(json.dumps({"segment": seg, "frame": frame, "state": list(key), "seconds": secs,
                                       "functions": len(got), "calls": sum(got.values())}) + "\n")
            calls_f.flush()
            frames_f.flush()
            places.pop(key, None)
            traced += 1
            left = sum(len(target[fn] - have_blocks[fn]) for fn in batch_of)
            print(f"[{traced}] {seg[:8]} f{frame:<5} {secs:5.1f}s  {len(got):3} functions  "
                  f"({left} blocks still wanted, {time.time() - t_start:.0f}s)", file=sys.stderr)
            while len(running) < a.jobs and submit():
                pass
    if os.path.exists(inflight_path) and not running:
        os.remove(inflight_path)
    report()


if __name__ == "__main__":
    main()
