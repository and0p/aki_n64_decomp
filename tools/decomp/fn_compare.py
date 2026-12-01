#!/usr/bin/env python3
"""Per-function execution: each ported function against the original machine code, on RAM snapshots.

    py tools/decomp/fn_compare.py TRACE.akt [TRACE2.akt ...] --exe _build/native/nm_fncall.exe
           [--rom "_roms/WWF No Mercy (USA) (Rev A).z64"] [--every 50] [--only NAME|ADDR ...]
           [--report OUT.md] [--json OUT.json] [--coverage OUT.json]

For every record K picked from the trace (every --every records), the RDRAM image of that record is
given to both sides: mips_exec.py runs the original function at its N64 address, nm_fncall runs the
port's function for that address (both start from the same bytes, and the port imports them with
state_import). Then every trace region is compared field by field with the rules of
tools/trace/fields.py (exact, bits; unknown and ignore do not fail), and so is the return value.

Arguments: the context pointer, each wrestler record (different records for different wrestler
parameters), each slot (an integer parameter named *slot*),
and for the other integer parameters the constants the original's own call sites pass (constant
propagation over the callers, as in static_checks.py). A function whose parameters cannot be filled
this way is listed as "no arguments". This needs no new recording: any trace with its RAM image works.

Only calls the game could make are run: the ai_ functions on records with a CPU (A_AI_SELF set), an
AI mode function only while the CPU's mode (the AI block's +0) is one the mode table maps to it, and a
state handler only while its wrestler (the argument, or the context's +0x2C) is in one of the states
the state table maps to it. A handler run in another state reads registers it never set in the
original (state_1F's move for a state other than 1F to 21) or indexes with -1 (state_9E's runner).

Results per function: calls that match, calls that differ (with the first differing fields), calls
that reach unported code in the port, and calls the original cannot run here (hardware, no ROM).
"""
import argparse
import itertools
import json
import os
import struct
import subprocess
import sys
from collections import defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "trace"))
import diff as difflib_  # noqa: E402  (tools/trace/diff.py: the field leaves and their rules)
import fields as fieldlib  # noqa: E402
import fncall_table  # noqa: E402
import mips_exec as mx  # noqa: E402
import static_checks as sc  # noqa: E402
import trace as tracelib  # noqa: E402

CTX = 0x80159080
AI_SELF = 0x8016B8E8
AI_BLOCK = 0x8015A6F0  # pointer to the CPU's AI block, whose word +0 is the AI mode
SET_STATE = 0x800EB5E0  # wrestler_set_state(w, state)
UPDATE = 0x800E5890  # wrestler_update(slot): the context, the per-frame clearing, the state's handler
AI_SET_MODE = 0x800FCEB4  # ai_set_mode(mode)
DOUBLE_TEAM_START = 0x80127214  # double_team_grapple_start(a, b, c, kind): states 0x83 / 0x84 / 0x85
POKE = 1  # nm_fncall's `+ 1 ADDR VALUE SIZE`: a word (half, byte) written into the state on both sides
POKE_ENTRY = (POKE, "poke", "v", [("u", "addr", "u32"), ("u", "value", "u32"), ("u", "size", "u32")],
              "void poke(u32 addr, u32 value, u32 size)")


def entry_steps(k, slot, state):
    """The steps that put wrestler `slot` into `state` as the game's own entry would: wrestler_set_state,
    plus what the move that leads in sets up for the handlers that read it."""
    w = WRESTLERS + 856 * slot
    if state == 0x83:  # the double team's lead: its partner and the victim set up by the start
        return [(k, DOUBLE_TEAM_START, (w, WRESTLERS + 856 * ((slot + 2) % 4), WRESTLERS + 856 * ((slot + 1) % 4),
                                        0x1000))]
    steps = [(k, SET_STATE, (w, state))]
    if state in (0x9E, 0x9F):  # leapfrog / dodge a runner: runner_slot (+0x10), set by input_leapfrog / run_collide
        steps.append((None, POKE, (w + 0x10, slot ^ 1, 4)))
    if state in (0x0D, 0x0F):  # the shove (0x0F onto a table or the steps): state_counter (+0x84) holds the place
        # lockup_place_move found (0x01 / 0x02 the ropes, 0x04 - 0x200 the other places)
        steps.append((None, POKE, (w + 0x84, ((1, 4, 8) if state == 0x0D else (0x40, 0x100, 0x20))[slot % 3], 2)))
    return steps
WRESTLERS = 0x80159990
MAX_COMBOS = 8


def call_site_constants(img, regions, targets):
    """{callee: {arg reg: set of constants}} from every jal in the binary (dynamic values left out)."""
    out = defaultdict(lambda: defaultdict(set))
    for start, end in regions.items():
        if end <= start:
            continue
        for pc, callee, regs in sc.scan_function(img, start, end - start):
            if callee in targets:
                for r in (4, 5, 6, 7):
                    v = regs.get(r, sc.DYN)
                    if v != sc.DYN:
                        out[callee][r] |= set(v)
    return out


def arg_lists(params, consts):
    """[[values of param 0], [values of param 1], ...] or None when a parameter has no values."""
    lists = []
    for i, (kind, name, ctype) in enumerate(params):
        if kind == "c":
            lists.append([CTX])
        elif kind == "w":
            lists.append([WRESTLERS + 856 * s for s in range(4)])
        elif kind in ("i", "u") and "slot" in name.lower():
            lists.append([0, 1, 2, 3])
        elif kind in ("i", "u") and i < 4 and consts.get(4 + i):
            lists.append(sorted(consts[4 + i])[:6])
        else:
            return None
    return lists


def o32(params, args):
    """Integer registers / stack words and the f12 / f14 floats for an o32 call."""
    ints, floats = [], {}
    for i, ((kind, _, _), v) in enumerate(zip(params, args)):
        if kind == "f" and i < 2 and all(k == "f" for k, _, _ in params[:i + 1]):
            floats[12 + 2 * i] = mx.f32_of(v)
            ints.append(0)
        else:
            ints.append(v)
    return ints, floats


def ret_mask(sig):
    t = sig.split()[0]
    return {"u8": 0xFF, "s8": 0xFF, "u16": 0xFFFF, "s16": 0xFFFF}.get(t, 0xFFFFFFFF)


class Port:
    """nm_fncall as a coprocess; restarted when a call crashes it."""

    def __init__(self, exe, trace_path, rom, out_path, frame_size):
        # absolute: Windows does not resolve a relative path with forward slashes for CreateProcess
        self.cmd = [os.path.abspath(exe), trace_path, out_path] + (["--rom", rom] if rom else [])
        self.out_path, self.frame_size = out_path, frame_size

    def run(self, commands):
        """[(k, addr, args)] -> [("OK", ret, bytes) | ("UNPORTED", why, None) | ("CRASH", why, None) | ("NOFUNC", ...)]"""
        results = []
        todo = list(commands)
        while todo:
            text = "".join("%s %x %s\n" % ("+" if k is None else "%x" % k, a, " ".join("%x" % x for x in args))
                           for k, a, args in todo)
            p = subprocess.run(self.cmd, input=text, capture_output=True, text=True)
            lines = p.stdout.splitlines()
            data = open(self.out_path, "rb").read() if os.path.exists(self.out_path) else b""
            pos = 0
            for line in lines:
                if line.startswith("OK "):
                    results.append(("OK", int(line[3:], 16), data[pos:pos + self.frame_size]))
                    pos += self.frame_size
                elif line.startswith("UNPORTED "):
                    results.append(("UNPORTED", line[9:], None))
                else:
                    results.append(("NOFUNC", line, None))
            done = len(lines)
            if done < len(todo):  # it crashed on todo[done]
                results.append(("CRASH", (p.stderr or "exit %d" % p.returncode).strip()[-200:], None))
                done += 1
            todo = todo[done:]
        return results


def entered_jobs(a, t, word, is_wrestler, targets, by_addr):
    """Sequences that put a wrestler (or the CPU) into a handler's state (mode) the way the game does and
    run its frames: for a state handler wrestler_set_state(w, S), then wrestler_update(slot) once a frame
    (the context filled and the handler dispatched as in the game); for an AI mode ai_set_mode(M), then
    the mode function once a frame. Every step is compared; a sequence stops at its first difference, or
    on the frame after the wrestler leaves the state (the CPU the mode). The rest of the record (the
    opponent, the pads) is whatever the trace holds, so a handler that needs a partner set up by the
    move that leads into it can still see an unlikely one."""
    def u32(cpu, addr):
        return struct.unpack_from(">I", cpu.ram, addr & 0x7FFFFF)[0]

    jobs = []
    for k in range(0, len(t.frames), a.enter_every):
        for addr, name, kind, values in targets:
            for v in sorted(values)[:3]:
                if kind == "state":
                    for slot in range(4):
                        w = WRESTLERS + 856 * slot
                        if (word(k, w + 0xA0) >> 16) == 0xFFFF:  # roster_id -1: an empty slot
                            continue
                        if v in (0x0D, 0x0F):  # the shove needs the place wall lockup_place_move found (zone_info +0x348,
                            # its +0x28 0x80); without one both sides read through a null pointer
                            z = word(k, w + 0x348)
                            if not 0x80000000 <= z < 0x80800000 or not (word(k, z + 0x28) >> 16) & 0x80:
                                continue
                        steps = entry_steps(k, slot, v) + [(None, UPDATE, (slot,))] * a.enter_frames
                        jobs.append(dict(target=name + " (entered)", steps=steps,
                                         stop=lambda cpu, w=w, v=v: mx.s32(u32(cpu, w + 0x14)) != v))
                else:
                    blk = word(k, AI_BLOCK)
                    if not is_wrestler(word(k, AI_SELF)) or not 0x80000000 <= blk < 0x80800000:
                        continue
                    steps = [(k, AI_SET_MODE, (v,))] + [(None, addr, ())] * a.enter_frames
                    jobs.append(dict(target=name + " (entered)", steps=steps,
                                     stop=lambda cpu, blk=blk, v=v: mx.s32(u32(cpu, blk)) != v))
    missing = {SET_STATE, UPDATE, AI_SET_MODE, DOUBLE_TEAM_START} - set(by_addr)
    if missing:
        sys.exit("fn_compare: not in the port's table: " + ", ".join("0x%08X" % m for m in missing))
    return jobs


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("traces", nargs="+")
    ap.add_argument("--exe", required=True, help="the nm_fncall executable")
    ap.add_argument("--rom", help="the ROM (.z64): the animation stream's DMAs need it on both sides")
    ap.add_argument("--every", type=int, default=50, help="use every Nth record of each trace")
    ap.add_argument("--only", nargs="*", help="function names or hex addresses")
    ap.add_argument("--report", help="write a Markdown summary here")
    ap.add_argument("--json", help="write every result here")
    ap.add_argument("--coverage", help="write here, as JSON, every original function that ran inside a matching "
                    "call: {address: [matching calls, of them calls that changed the regions]}")
    ap.add_argument("--budget", type=int, default=3_000_000, help="instructions per original call")
    ap.add_argument("--enter", nargs="*", help="state handlers / AI mode functions (names or hex addresses) to "
                    "also run by entering their state (mode): see entered_jobs. Implies --only of the same")
    ap.add_argument("--enter-every", type=int, default=100, help="enter from every Nth record")
    ap.add_argument("--enter-frames", type=int, default=30, help="frames to run after entering")
    a = ap.parse_args()

    img = sc.Image()
    export = json.load(open(sc.EXPORT))
    regions, _ = sc.true_regions(img, export["funcs"])
    syms = sc.load_symbols()
    rom = open(a.rom, "rb").read() if a.rom else None
    stubs = mx.default_stubs(syms, rom)
    fns, _ = fncall_table.functions()
    by_addr = {f[0]: f for f in fns}
    by_addr[POKE] = POKE_ENTRY
    if a.enter and not a.only:
        a.only = a.enter
    if a.only:
        want = {x.lower() for x in a.only}
        fns = [f for f in fns if f[1].lower() in want or ("%08x" % f[0]) in want or ("0x%08x" % f[0]) in want]
    consts = call_site_constants(img, regions, {f[0] for f in fns})
    plan = {}
    no_args = []
    for addr, name, rk, params, sig in fns:
        lists = arg_lists(params, consts.get(addr, {}))
        if lists is None:
            no_args.append(name)
            continue
        wi = [i for i, (kind, _, _) in enumerate(params) if kind == "w"]
        # two wrestler parameters are two different wrestlers in the game's calls: one record passed as
        # both only shows the order of the stores (double_team_grapple_start with a == b)
        combos = (c for c in itertools.product(*lists) if len({c[i] for i in wi}) == len(wi))
        plan[addr] = list(itertools.islice(combos, MAX_COMBOS))
    handler_states, mode_modes = defaultdict(set), defaultdict(set)
    for i in range(sc.STATE_COUNT):
        h = img.u32(sc.STATE_TABLE + 4 * i)
        if h >= 0x80000000:
            handler_states[h].add(i)
    for i in range(sc.MODE_COUNT):
        h = img.u32(sc.MODE_TABLE + 4 * i)
        if h >= 0x80000000:
            mode_modes[h].add(i)
    enter_targets = []
    for x in a.enter or []:
        f = next((f for f in by_addr.values() if f[1].lower() == x.lower() or "%08x" % f[0] == x.lower().replace("0x", "")), None)
        if f is None or not (f[0] in handler_states or f[0] in mode_modes):
            sys.exit("fn_compare: --enter %s: not a state handler or AI mode function in the port's table" % x)
        if f[0] in handler_states:
            enter_targets.append((f[0], f[1], "state", handler_states[f[0]]))
        else:
            enter_targets.append((f[0], f[1], "mode", mode_modes[f[0]]))
    stats = defaultdict(lambda: defaultdict(int))
    # every function the original ran inside a call that matched (the callees too, through jal / jalr):
    # [matching calls, of them calls that changed the regions]
    executed = defaultdict(lambda: [0, 0])
    first_diff = {}
    records = []
    field_regions = fieldlib.field_list("nomercy")["regions"]
    for tpath in a.traces:
        t = tracelib.read(tpath)
        by_name = {r["name"]: r for r in t.regions}
        regs = [dict(r, frame_off=by_name[r["name"]]["frame_off"]) for r in field_regions if r["name"] in by_name]
        leaves = [l for l in difflib_.leaves(regs) if l[4] in ("exact", "bits")]
        ks = list(range(0, len(t.frames), a.every))
        names = {f[0]: f[1] for f in fns}

        def word(k, addr):
            """The u32 at addr in record k: from the record's regions, else from the RAM image."""
            for r in t.regions:
                if r["addr"] <= addr < r["addr"] + r["size"] - 3:
                    return struct.unpack_from(">I", t.frames[k][2], r["frame_off"] + addr - r["addr"])[0]
            return struct.unpack_from(">I", t.image, addr & 0x7FFFFF)[0]

        def is_wrestler(v):
            return WRESTLERS <= v < WRESTLERS + 4 * 856 and (v - WRESTLERS) % 856 == 0

        def natural(k, addr, args):
            """Whether the call is one the game could make: the AI functions need a CPU (A_AI_SELF set by
            ai_update), an AI mode function needs the CPU in one of its modes, and a state handler needs
            its wrestler (the argument, or the context's +0x2C) in one of its states. Other calls (an
            index of -1, an unset move) read whatever the registers hold in the original and are not
            worth comparing."""
            if names[addr].startswith("ai_") and not is_wrestler(word(k, AI_SELF)):
                return False
            if addr in mode_modes:
                blk = word(k, AI_BLOCK)
                if not 0x80000000 <= blk < 0x80800000 or mx.s32(word(k, blk)) not in mode_modes[addr]:
                    return False
            if addr in handler_states:
                kinds = next(f[3] for f in fns if f[0] == addr)
                w = None
                for (kind, _, _), v in zip(kinds, args):
                    if kind == "c":
                        w = word(k, CTX + 0x2C)
                    elif kind == "w":
                        w = v
                if w is None or not is_wrestler(w) or mx.s32(word(k, w + 0x14)) not in handler_states[addr]:
                    return False
            return True

        jobs = [dict(target=names[addr], steps=[(k, addr, args)])
                for k in ks for addr in plan for args in plan[addr] if natural(k, addr, args)]
        if a.enter:
            jobs += entered_jobs(a, t, word, is_wrestler, enter_targets, by_addr)
        commands = [st for j in jobs for st in j["steps"]]
        print("%s: %d records, %d jobs, %d calls" % (os.path.basename(tpath), len(ks), len(jobs), len(commands)),
              flush=True)
        port = Port(a.exe, tpath, a.rom, tpath + ".fncall.bin", t.header["frame_size"])
        presults = iter(port.run(commands))
        base = {}

        def compare(mine, data, rk, sig, ret, val, cpu):
            bad = []
            for reg, fname, off, typ, rule in leaves:
                x, y = difflib_.value(mine, off, typ), difflib_.value(data, off, typ)
                if typ == "f32" and rule == "bits":
                    x, y = mine[off:off + 4], data[off:off + 4]
                if x != y:
                    bad.append("%s: original %s, port %s" % (fname, difflib_.show(difflib_.value(mine, off, typ), typ),
                                                             difflib_.show(difflib_.value(data, off, typ), typ)))
            if rk == "f":
                if cpu.f[0] != val:
                    bad.insert(0, "return: original %r, port %r" % (mx.f32_of(cpu.f[0]), mx.f32_of(val)))
            elif rk != "v":
                m = ret_mask(sig)
                if (ret & m) != (val & m):
                    bad.insert(0, "return: original %d, port %d" % (mx.s32(ret & m), mx.s32(val & m)))
            return bad

        for job in jobs:
            name = job["target"]
            st = stats[name]
            cpu = None
            k0 = job["steps"][0][0]
            live = True  # the sequence goes on while both sides ran every step and the stop rule has not hit
            for n, (k, addr, args) in enumerate(job["steps"]):
                status, val, data = next(presults)
                if not live:
                    continue
                fn = by_addr[addr]
                rk, params, sig = fn[2], fn[3], fn[4]
                where = "" if len(job["steps"]) == 1 else " (step %d, %s)" % (n, fn[1])
                if status != "OK":
                    st[status.lower()] += 1
                    if status == "CRASH":
                        first_diff.setdefault(name, "port crashed%s: %s" % (where, val))
                    elif status == "UNPORTED":
                        first_diff.setdefault(name + " (unported)", "%s: %s" % (where.strip(" ()") or "call", val))
                    live = False
                    continue
                if cpu is None:
                    if k0 not in base:
                        ram = bytearray(t.image)
                        for r in t.regions:
                            o = r["frame_off"]
                            ram[r["addr"] & 0x7FFFFF:(r["addr"] & 0x7FFFFF) + r["size"]] = t.frames[k0][2][o:o + r["size"]]
                        base[k0] = bytes(ram)
                    cpu = mx.Cpu(bytearray(base[k0]), stubs, budget=a.budget)
                    before = t.frames[k0][2]
                ints, floats = o32(params, args)
                n_calls = len(cpu.calls)
                try:
                    if addr == POKE:
                        fmt = {1: ">B", 2: ">H"}.get(args[2], ">I")
                        struct.pack_into(fmt, cpu.ram, args[0] & 0x7FFFFF, args[1] & {1: 0xFF, 2: 0xFFFF}.get(args[2], 0xFFFFFFFF))
                        ret = 0
                    else:
                        ret = cpu.call(addr, ints, floats)
                except (mx.Hardware, mx.NeedRom, mx.Budget) as e:
                    st["original cannot run"] += 1
                    first_diff.setdefault(name + " (original)", "%s%s" % (e, where))
                    live = False
                    continue
                mine = bytearray()
                for r in t.regions:
                    mine += cpu.ram[r["addr"] & 0x7FFFFF:(r["addr"] & 0x7FFFFF) + r["size"]]
                bad = compare(mine, data, rk, sig, ret, val, cpu)
                changed = bytes(mine) != before
                if changed:
                    st["changed"] += 1  # the call wrote something the regions hold: the match means something
                before = bytes(mine)
                if not bad and addr != POKE:
                    for c in {addr} | set(cpu.calls[n_calls:]):
                        executed[c][0] += 1
                        executed[c][1] += changed
                if bad:
                    st["differ"] += 1
                    first_diff.setdefault(name, "record %d of %s%s, args %s: %s" % (
                        k0, os.path.basename(tpath), where, " ".join("%X" % x for x in args), "; ".join(bad[:6])))
                    live = False  # later steps would only carry the difference on
                else:
                    st["match"] += 1
                records.append(dict(trace=os.path.basename(tpath), record=k0, fn=fn[1], target=name, step=n,
                                    addr="0x%08X" % addr, args=["0x%X" % x for x in args], diffs=bad[:20]))
                if live and job.get("stop") and job["stop"](cpu):
                    live = False
    # summary
    order = ("match", "differ", "unported", "original cannot run", "crash", "nofunc", "changed")
    rows = sorted(stats.items(), key=lambda kv: (-kv[1]["differ"], kv[0]))
    tot = defaultdict(int)
    for _, st in rows:
        for k in order:
            tot[k] += st[k]
    lines = ["# Per-function execution: port against the original", "",
             "Traces: %s; every %d records. %d functions called, %d left out (no argument values)." % (
                 ", ".join(os.path.basename(x) for x in a.traces), a.every, len(rows), len(no_args)), "",
             "Calls: " + ", ".join("%d %s" % (tot[k], k) for k in order if tot[k]), "",
             "(changed: calls that wrote into the compared regions; a match of a call that changed nothing only "
             "says both sides left the state alone.)", "",
             "| function | match | differ | unported | original cannot run | crash | changed |",
             "|---|---|---|---|---|---|---|"]
    for name, st in rows:
        lines.append("| %s | %d | %d | %d | %d | %d | %d |" % (name, st["match"], st["differ"], st["unported"],
                                                            st["original cannot run"], st["crash"], st["changed"]))
    lines += ["", "## First difference per function", ""]
    for name, st in rows:
        for key in (name, name + " (unported)", name + " (original)"):
            if key in first_diff:
                lines.append("- **%s**: %s" % (key, first_diff[key]))
    lines += ["", "## Left out (a parameter with no values to try)", "", ", ".join(sorted(no_args))]
    text = "\n".join(lines) + "\n"
    print("\n".join(lines[:6]))
    bad_fns = [n for n, st in rows if st["differ"] or st["crash"]]
    print("%d functions differ or crash: %s" % (len(bad_fns), ", ".join(bad_fns[:40])))
    if a.report:
        open(a.report, "w", encoding="utf-8", newline="\n").write(text)
        print("wrote", a.report)
    if a.json:
        json.dump(records, open(a.json, "w"), indent=0)
    if a.coverage:
        json.dump({"0x%08X" % k: v for k, v in sorted(executed.items())}, open(a.coverage, "w"), indent=0)
        print("wrote", a.coverage, "(%d functions ran)" % len(executed))


if __name__ == "__main__":
    main()
