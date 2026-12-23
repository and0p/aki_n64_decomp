"""Static consistency checks for No Mercy: the binary, the symbol files, the enums and the decomp.

    py tools/decomp/static_checks.py                # summary of every check
    py tools/decomp/static_checks.py --detail       # every finding
    py tools/decomp/static_checks.py --graph OUT    # also write the state / AI-mode transition graphs (JSON)
    py tools/decomp/static_checks.py --gate         # exit 1 on a new hard finding (CTest case static_checks)
    py tools/decomp/static_checks.py --write-baseline   # accept the current hard findings
    py tools/decomp/static_checks.py --write-facts  # rewrite the gen_* keys in games/nomercy/symbols/*.toml
    py tools/decomp/static_checks.py --dossier games/nomercy/docs/state_graph.md

No emulator, no RAM: everything comes from the flat image (_local/ida_nomercy/nomercy_ovl_e.bin), the IDA
export (export.json: function bounds and call graph), games/nomercy/symbols/*.toml, the generated enums
and games/nomercy/src/*.cpp.

1. Setter calls in the binary. Every `jal` to a state setter, wrestler_set_anim or an ai_set_mode
   variant, with the argument register's value worked out by constant propagation over the
   function's basic blocks (a value that differs by path, or comes from memory, is "dynamic").
   This is the transition graph straight from the machine code: it does not depend on IDA's
   pseudocode or on anything anyone has written.
2. The same calls in the decomp: for each `// N64 0x...` function, the set_state / set_anim /
   ai_set_mode calls and their constant arguments (enum names resolved through nm_state_ids.h
   and nm_ai_mode_ids.h).
3. Checks: (a) decomp vs binary, per function: a constant the binary sets that the decomp never sets
   (missing branch, or behind NM_UNDECOMPILED), or one the decomp sets that the binary never does (a
   wrong transition); (b) "Entered through the state setters from:" lists in desc vs the binary's
   callers; (c) states / modes nothing sets; (d) a handler named state_XX that is not the handler
   of XX; (e) status "confirmed" next to hedging words or validated = "none"; (f) animations a
   state plays with no viewer tag in anim_tags.json, and animation numbers a desc mentions that
   the handler never plays; (g) IDA fragments; (h) protos against how callers use v0 / f0 and how
   the callee reads float argument registers; (i) field widths (field_check.py): each load / store
   through a typed pointer against the types.h field at that offset (width, past the end, padding,
   lwc1 on an integer, a 32-bit read over two fields, a typed pointer passed as another struct),
   plus advisory lists of fields read mostly with the other sign and of _unk bytes the code uses;
   (j) constants (const_check.py): a float literal, an address or a state / AI mode id in a decomp
   function that the original function (with its callees) never builds.
"""
import argparse
import glob
import json
import os
import re
import struct
import tomllib
from collections import defaultdict

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
IMAGE = os.path.join(REPO, "_local", "ida_nomercy", "nomercy_ovl_e.bin")
EXPORT = os.path.join(REPO, "_local", "ida_nomercy", "export.json")
SYMS = os.path.join(REPO, "games", "nomercy", "symbols")
SRC = os.path.join(REPO, "games", "nomercy", "src")
BASELINE = os.path.join(REPO, "tools", "decomp", "static_checks_baseline.txt")
TAGS = os.path.join(REPO, "games", "nomercy", "docs", "anim_tags.json")
BASE = 0x80000000
STATE_TABLE, STATE_COUNT = 0x80144CF0, 212
MODE_TABLE, MODE_COUNT = 0x80145A10, 145

# callee -> (kind, [argument registers that carry the ids])
CALLS = {
    0x800EB5E0: ("state", [5]), 0x800EB6D4: ("state", [5]), 0x800EB704: ("state", [5]),
    0x800EB730: ("state", [5]),
    0x800EB824: ("state", [5, 7]), 0x800EB77C: ("state", [5, 7]), 0x800EB7DC: ("state", [5, 7]),
    0x8012F848: ("anim", [5]),
    0x800FCFA4: ("modetable", [4]), 0x800FD040: ("modetable", [4]),
    0x800FCEB4: ("mode", [4]), 0x800FCF74: ("mode", [4]), 0x800FCEFC: ("mode", [4]), 0x800FD0F0: ("mode", [4]),
}
PORT_CALLS = {
    "state": re.compile(r"\b(?:wrestler_)?(?:pair_)?set_state(?:_free)?(?:_now|_move)?\s*\("),
    "anim": re.compile(r"\bwrestler_set_anim\s*\("),
    "mode": re.compile(r"\bai_set_mode(?:_if_new|_b|_arg)?\s*\("),
    "modetable": re.compile(r"\bai_pick_mode_weighted(?:_idle)?\s*\("),
}
PORT_ARGS = {"state": None, "anim": [1], "mode": [0], "modetable": [0]}
IMG = None  # the image, for the decomp side's table arguments  # state: [1] single, [1, 3] pair
HEDGES = re.compile(r"\b(unchecked|probably|maybe|perhaps|unsure|not sure|unclear|guess|seems?|I think)\b|\?", re.I)

DYN = "dyn"
ZERO = frozenset([0])


# ---------------------------------------------------------------- binary

class Image:
    def __init__(self):
        self.data = open(IMAGE, "rb").read()

    def u32(self, a):
        return struct.unpack_from(">I", self.data, a - BASE)[0]


def sx(v):
    return v - 0x10000 if v & 0x8000 else v


def is_likely(w):
    op, rs, rt = w >> 26, (w >> 21) & 31, (w >> 16) & 31
    return op in (20, 21, 22, 23) or (op == 1 and rt in (2, 3, 18, 19)) or (op == 17 and rs == 8 and (rt & 2))


def decode(w, pc):
    """-> (writes reg or None, value function of known regs, branch targets, is_call target, ends block)"""
    op, rs, rt, rd, fn = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31, w & 63
    imm, simm = w & 0xFFFF, sx(w & 0xFFFF)
    if op == 3:  # jal
        return ("call", (pc & 0xF0000000) | ((w & 0x3FFFFFF) << 2))
    if op == 2:
        return ("jump", (pc & 0xF0000000) | ((w & 0x3FFFFFF) << 2))
    if op == 0 and fn == 8:
        return ("jr", None)
    if op == 0 and fn == 9:
        return ("callr", None)
    if op in (4, 5, 6, 7, 20, 21, 22, 23) or (op == 1 and rt in (0, 1, 2, 3, 16, 17, 18, 19)):
        return ("branch", pc + 4 + (simm << 2))
    if op == 17 and rs == 8:  # bc1f / bc1t (+likely)
        return ("branch", pc + 4 + (simm << 2))
    if op == 9:  # addiu
        return ("set", rt, lambda R: lift(lambda x: (x + simm) & 0xFFFFFFFF, R.get(rs, DYN)))
    if op == 13:  # ori
        return ("set", rt, lambda R: lift(lambda x: x | imm, R.get(rs, DYN)))
    if op == 15:  # lui
        return ("set", rt, lambda R: frozenset([(imm << 16) & 0xFFFFFFFF]))
    if op == 0 and fn in (0x21, 0x25, 0x2D):  # addu / or / daddu (move)
        return ("set", rd, lambda R: lift2((lambda x, y: x | y) if fn == 0x25 else (lambda x, y: (x + y) & 0xFFFFFFFF),
                                           R.get(rs, DYN), R.get(rt, DYN)))
    if op in (10, 11):  # slti / sltiu: 0 or 1 whatever the input
        return ("set", rt, lambda R: frozenset([0, 1]))
    if op == 0 and fn in (0x2A, 0x2B):  # slt / sltu
        return ("set", rd, lambda R: frozenset([0, 1]))
    if op == 12:  # andi
        return ("set", rt, lambda R: lift(lambda x: x & imm, R.get(rs, DYN)))
    if op == 14:  # xori
        return ("set", rt, lambda R: lift(lambda x: x ^ imm, R.get(rs, DYN)))
    if op == 0 and fn in (0x23, 0x2F):  # subu / dsubu (negu)
        return ("set", rd, lambda R: lift2(lambda x, y: (x - y) & 0xFFFFFFFF, R.get(rs, DYN), R.get(rt, DYN)))
    if op == 0 and fn in (0x24, 0x26):  # and / xor
        return ("set", rd, lambda R: lift2((lambda x, y: x & y) if fn == 0x24 else (lambda x, y: x ^ y),
                                           R.get(rs, DYN), R.get(rt, DYN)))
    if op == 0 and fn in (0, 2, 3) and rs == 0:  # sll / srl / sra by a constant
        sa = (w >> 6) & 31
        f = {0: lambda x: (x << sa) & 0xFFFFFFFF, 2: lambda x: x >> sa,
             3: lambda x: ((x - (1 << 32) if x & 0x80000000 else x) >> sa) & 0xFFFFFFFF}[fn]
        return ("set", rd, lambda R: lift(f, R.get(rt, DYN)))
    if op in (43, 41) and rs == 29:  # sw / sh to the stack: a spill
        return ("spill", simm, rt)
    if op in (35, 33, 37) and rs == 29:  # lw / lh / lhu from the stack: a reload
        return ("set", rt, lambda R: R.get(("sp", simm), DYN))
    # anything else that writes a GPR: rd for SPECIAL, rt for I-type loads / ALU
    if op == 0 and fn not in (8, 0x18, 0x19, 0x1A, 0x1B, 0x11, 0x13, 0x0C, 0x0D):
        return ("clobber", rd)
    if op in (8, 10, 11, 12, 14, 24, 25, 26, 27, 32, 33, 34, 35, 36, 37, 38, 39, 55):
        return ("clobber", rt)
    if op == 17 and rs in (0, 1, 2):  # mfc1 / dmfc1 / cfc1
        return ("clobber", rt)
    return ("other", None)


CAP = 24  # a register with more possible values than this is "dynamic"


def lift(f, v):
    return DYN if v == DYN else frozenset(f(x) for x in v)


def lift2(f, a, b):
    if a == DYN or b == DYN or len(a) * len(b) > CAP:
        return DYN
    return frozenset(f(x, y) for x in a for y in b)


def join(x, y):
    if x == DYN or y == DYN:
        return DYN
    u = x | y
    return DYN if len(u) > CAP else u


def meet(a, b):
    """Values per register over both paths: the union of the possible constants."""
    if a is None:
        return dict(b)
    return {r: join(v, b.get(r, DYN)) for r, v in a.items() if r in b}


def zero_test(w):
    """beq / bne (+likely) of a register against zero -> (register, whether taken means zero), else None."""
    op, rs, rt = w >> 26, (w >> 21) & 31, (w >> 16) & 31
    if op not in (4, 5, 20, 21) or (rs == 0) == (rt == 0):
        return None
    return rs or rt, op in (4, 20)


def after_zero_test(R, reg, is_zero):
    """The register values on one side of a zero test of `reg`."""
    v = R.get(reg, DYN)
    if is_zero:
        v = ZERO if v == DYN else v & ZERO
    elif v != DYN:
        v = v - ZERO
    return {**R, reg: v}


def scan_function(img, start, size):
    """[(pc, callee, {reg: value or DYN})] for each jal in the function."""
    end = start + size
    insns = {}
    targets = {start}
    for pc in range(start, end, 4):
        insns[pc] = decode(img.u32(pc), pc)
    for pc, d in insns.items():
        if d[0] in ("branch", "jump") and start <= d[1] < end:
            targets.add(d[1])
        if d[0] in ("branch", "jump", "jr"):
            targets.add(pc + 8)
    # basic blocks: [leader, ... up to and including a control insn's delay slot]
    leaders = sorted(t for t in targets if start <= t < end)
    succ, blocks = defaultdict(list), {}
    for i, lead in enumerate(leaders):
        stop = leaders[i + 1] if i + 1 < len(leaders) else end
        blocks[lead] = list(range(lead, stop, 4))
        last = blocks[lead][-2] if len(blocks[lead]) >= 2 else blocks[lead][-1]
        d = insns[last]
        if d[0] == "branch":
            if start <= d[1] < end:
                succ[lead].append(d[1])
            if stop < end:
                succ[lead].append(stop)
        elif d[0] == "jump":
            if start <= d[1] < end:
                succ[lead].append(d[1])
        elif d[0] == "jr":
            pass
        elif stop < end:
            succ[lead].append(stop)
    entry = {lead: None for lead in blocks}
    # callee-saved registers hold the caller's values at entry: "no value of this function's", the
    # empty set, so a path that reads one unset (an unhandled switch default) adds nothing
    entry[start] = {0: ZERO, **{r: frozenset() for r in (16, 17, 18, 19, 20, 21, 22, 23, 30)}}
    work = [start]
    calls = {}
    seen_iter = 0
    pending = sorted(blocks)
    while (work or pending) and seen_iter < 50000:
        if not work:
            # blocks reached only through a jump table (switch on the step): start them with nothing known
            lead = pending.pop(0)
            if entry[lead] is not None:
                continue
            entry[lead] = {0: ZERO}
            work.append(lead)
        seen_iter += 1
        lead = work.pop()
        R = dict(entry[lead] or {})
        R[0] = ZERO
        pend = None
        before_delay = None
        tail = blocks[lead][-2] if len(blocks[lead]) >= 2 else None
        likely = tail is not None and insns[tail][0] == "branch" and is_likely(img.u32(tail))
        for pc in blocks[lead]:
            d = insns[pc]
            if likely and pc == blocks[lead][-1]:
                before_delay = dict(R)  # a branch-likely's delay slot runs only when it is taken
            if d[0] == "set":
                v = d[2](R)
                if d[1]:
                    R[d[1]] = v
            elif d[0] == "clobber" and d[1]:
                R[d[1]] = DYN
            elif d[0] == "spill":
                R[("sp", d[1])] = R.get(d[2], DYN)
            if pend is not None:  # this was the call's delay slot: the call happens now
                calls[pend[0]] = (pend[1], dict(R)) if pend[0] not in calls else \
                    (pend[1], meet(calls[pend[0]][1], R))
                for r in list(R):
                    if r in (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 24, 25, 31):
                        R[r] = DYN
                pend = None
            if d[0] == "call":
                pend = (pc, d[1])
            elif d[0] == "callr":
                pend = (pc, None)
        test = zero_test(img.u32(tail)) if tail is not None else None
        for s in set(succ[lead]):
            out = R
            if before_delay is not None and s == blocks[lead][-1] + 4:
                out = meet(before_delay, R) if s == insns[tail][1] else before_delay
            if test and insns[tail][1] != blocks[lead][-1] + 4:  # each side knows how the test came out
                delay = insns[blocks[lead][-1]]
                if out is before_delay or delay[0] not in ("set", "clobber") or delay[1] != test[0]:
                    out = after_zero_test(out, test[0], (s == insns[tail][1]) == test[1])
            new = meet(entry[s], out)
            if new != entry[s]:
                entry[s] = new
                work.append(s)
    return [(pc, callee, regs) for pc, (callee, regs) in sorted(calls.items())]



def is_flow(w, pc):
    """-> branch / jump target or None, and whether control can fall through after the delay slot."""
    op, rs, rt = w >> 26, (w >> 21) & 31, (w >> 16) & 31
    if op == 2:
        return (pc & 0xF0000000) | ((w & 0x3FFFFFF) << 2), False
    if op == 0 and (w & 63) == 8:
        return None, False
    if op in (4, 5, 6, 7, 20, 21, 22, 23) or (op == 1 and rt in (0, 1, 2, 3, 16, 17, 18, 19)) or (op == 17 and rs == 8):
        return pc + 4 + (sx(w & 0xFFFF) << 2), True
    return None, True


def true_regions(img, funcs):
    """IDA sometimes ends a function early and makes the rest a function of its own (a switch case
    reached by a branch, or code the function falls into). Merge such pieces into the function they
    belong to. -> ({start: end}, {piece start: owner start})"""
    fs = sorted((f["addr"], f["addr"] + f["size"]) for f in funcs if f["size"] > 0)
    ovl = [a for a, _ in fs if a >= 0x800E0000]
    jal = defaultdict(int)
    words = defaultdict(int)
    for a, e in fs:
        for pc in range(a, e, 4):
            w = img.u32(pc)
            if w >> 26 == 3 and a >= 0x800E0000:  # only calls from the same overlay count
                jal[(pc & 0xF0000000) | ((w & 0x3FFFFFF) << 2)] += 1
    for i in range(0, len(img.data) - 3, 4):
        w = struct.unpack_from(">I", img.data, i)[0]
        if w >= 0x800E0000:
            words[w] += 1
    end = dict(fs)
    owner = {}
    starts = [a for a, _ in fs]
    changed = True
    while changed:
        changed = False
        for i, a in enumerate(starts):
            if a not in end or a in owner:
                continue
            e = end[a]
            nxt = next((b for b in starts[i + 1:] if b not in owner), None)
            if nxt is None or nxt != e or a < 0x800E0000:
                continue
            if jal[nxt] or words[nxt]:
                continue  # called or in a table: a real function
            reaches = False
            for pc in range(a, e, 4):
                t, _ = is_flow(img.u32(pc), pc)
                if t is not None and nxt <= t < end[nxt]:
                    reaches = True
            last_t, falls = is_flow(img.u32(e - 8), e - 8)
            if reaches or falls:
                owner[nxt] = a
                end[a] = end[nxt]
                del end[nxt]
                changed = True
    for k in list(owner):
        r = owner[k]
        while r in owner:
            r = owner[r]
        owner[k] = r
    return end, owner

def parse_mode_table(img, t):
    """The modes of a (threshold, mode, flags) s16 triple list (ended by threshold -1, or in practice by an
    entry at 1000 that every draw reaches), or None when the
    words at t are not such a list (thresholds rising within 0-1000, modes within the table)."""
    modes, last = set(), -1
    for _ in range(40):
        if not (BASE <= t < BASE + len(img.data) - 6):
            return None
        thr, mode = struct.unpack_from(">hh", img.data, t - BASE)
        if not (0 <= mode < MODE_COUNT):
            return None
        modes.add(mode)
        if thr == -1 or thr >= 999:  # the random draw is 0-999: an entry at 999+ always ends the walk
            return modes
        if not (last <= thr <= 1000):
            return None
        last = thr
        t += 6
    return None


def binary_facts(img, regions):
    """{func addr: {"state": set, "anim": set, "mode": set, "dyn": {kind: n}}}"""
    out = {}
    for a, e in regions.items():
        size = e - a
        if not (0x80000400 <= a < BASE + len(img.data)) or size <= 0:
            continue
        facts = {"state": set(), "anim": set(), "mode": set(), "dyn": defaultdict(int)}
        for pc, callee, regs in scan_function(img, a, size):
            if callee not in CALLS:
                continue
            kind, args = CALLS[callee]
            if kind == "modetable":
                # (threshold, mode, flags) s16 triples ended by threshold -1, whose mode is the fallback
                v = regs.get(args[0], DYN)
                if v == DYN:
                    facts["dyn"]["mode"] += 1
                    continue
                for t in v:
                    table = parse_mode_table(img, t)
                    if table is None:
                        facts["dyn"]["mode"] += 1
                        continue
                    facts["mode"] |= table
                    facts.setdefault("tables", set()).add(t)
                continue
            for r in args:
                v = regs.get(r, DYN)
                if v == DYN:
                    facts["dyn"][kind] += 1
                else:
                    for x in v:
                        facts[kind].add(x if x < 0x80000000 else x - 0x100000000)
        if any(facts[k] for k in ("state", "anim", "mode")) or facts["dyn"]:
            out[a] = facts
    return out



def regs_used(w):
    """-> (GPRs read, GPRs written, FPRs read, FPRs written) for the instructions the game's C code uses."""
    op, rs, rt, rd, fn = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31, w & 63
    ft, fs, fd = (w >> 16) & 31, (w >> 11) & 31, (w >> 6) & 31
    gr, gw, fr, fw = set(), set(), set(), set()
    if op == 0:
        if fn in (8, 9):
            gr |= {rs}
        else:
            gr |= {rs, rt}
            gw |= {rd}
    elif op in (2, 3):
        pass
    elif op in (4, 5, 20, 21, 40, 41, 43, 63, 44, 45, 46, 47):
        gr |= {rs, rt}
    elif op in (6, 7, 22, 23, 1):
        gr |= {rs}
    elif op in (57, 61):
        gr |= {rs}
        fr |= {ft}
    elif op in (49, 53):
        gr |= {rs}
        fw |= {ft}
    elif op == 17:
        if rs in (0, 1, 2):
            gw |= {rt}
            fr |= {fs}
        elif rs in (4, 5, 6):
            gr |= {rt}
            fw |= {fs}
        elif rs != 8:
            f = w & 63
            if f >= 48 or f in (0, 1, 2, 3):
                fr |= {fs, ft}
            else:
                fr |= {fs}
            if f < 48:
                fw |= {fd}
    else:
        gr |= {rs}
        gw |= {rt}
    return gr, gw, fr, fw


def return_use(img, regions):
    """{callee: [calls, calls after which v0 is read before written, ... f0 ...]}: a 'void' function
    whose callers read v0 (or f0) returns something (IDA on MIPS often misses this)."""
    out = defaultdict(lambda: [0, 0, 0])
    for a, e in regions.items():
        for pc in range(a, e, 4):
            w = img.u32(pc)
            if w >> 26 != 3:
                continue
            t = (pc & 0xF0000000) | ((w & 0x3FFFFFF) << 2)
            out[t][0] += 1
            v0 = f0 = None
            for q in range(pc + 8, min(e, pc + 8 + 64), 4):
                x = img.u32(q)
                gr, gw, fr, fw = regs_used(x)
                if v0 is None and 2 in gr:
                    v0 = True
                if v0 is None and 2 in gw:
                    v0 = False
                if f0 is None and 0 in fr:
                    f0 = True
                if f0 is None and 0 in fw:
                    f0 = False
                if x >> 26 in (2, 3) or (x >> 26 == 0 and (x & 63) in (8, 9)):
                    break
            out[t][1] += bool(v0)
            out[t][2] += bool(f0)
    return out


def float_params_read(img, a, e):
    """The float argument registers (f12 / f14) a function reads before writing them."""
    written, out = set(), set()
    for pc in range(a, min(e, a + 160), 4):
        x = img.u32(pc)
        gr, gw, fr, fw = regs_used(x)
        out |= {r for r in (12, 14) if r in fr and r not in written}
        written |= fw
        if x >> 26 == 2 or (x >> 26 == 0 and (x & 63) == 8):
            break
    return out


# ---------------------------------------------------------------- symbols, enums, decomp

def load_symbols():
    syms = {}
    for path in sorted(glob.glob(os.path.join(SYMS, "*.toml"))):
        try:
            data = tomllib.load(open(path, "rb"))
        except Exception as e:  # noqa: BLE001
            print("!! %s does not parse: %s" % (os.path.basename(path), e))
            continue
        for f in data.get("func", []):
            f["_file"] = os.path.basename(path)
            syms[f["addr"]] = f
    return syms


def load_enum(header):
    ids = {}
    for name, val in re.findall(r"^\s+(\w+) = (0x[0-9A-Fa-f]+|\d+),", open(os.path.join(SRC, header)).read(), re.M):
        ids[name] = int(val, 0)
    return ids


def split_args(s):
    depth, cur, out = 0, "", []
    for ch in s:
        if ch == "(":
            depth += 1
        elif ch == ")":
            if depth == 0:
                out.append(cur)
                return out
            depth -= 1
        if ch == "," and depth == 0:
            out.append(cur)
            cur = ""
        else:
            cur += ch
    return out


DEF = re.compile(r"^(?:static\s+|inline\s+)*[A-Za-z_][\w:<>]*(?:\s*\*)?\s+\**([A-Za-z_]\w*)\(([^;{)]*)\)\s*\{", re.M)


def port_functions():
    """[(file, name, n64 addr or None, body)] for every function definition in games/nomercy/src/*.cpp."""
    out = []
    for path in sorted(glob.glob(os.path.join(SRC, "*.cpp"))):
        if re.match(r"nm_ovl[a-d]_", os.path.basename(path)):
            continue  # the menu-side overlays: other code at the match overlay's addresses
        text = open(path, encoding="utf-8").read()
        for m in DEF.finditer(text):
            # body by brace matching
            i, depth = m.end() - 1, 0
            while i < len(text):
                if text[i] == "{":
                    depth += 1
                elif text[i] == "}":
                    depth -= 1
                    if depth == 0:
                        break
                i += 1
            before = text[:m.start()].rstrip().split("\n")
            addr = None
            # the tag is in the comment block right above
            for line in reversed(before[-60:]):
                t = re.match(r"// N64 (0x[0-9A-Fa-f]{8})", line)
                if t:
                    addr = int(t.group(1), 16)
                    break
                if not line.startswith("//"):
                    break
            body = re.sub(r"//[^\n]*", "", text[m.end():i])
            out.append((os.path.basename(path), m.group(1), addr, body))
    return out


def strip_parens(e):
    e = e.strip()
    while e.startswith("(") and e.endswith(")"):
        depth = 0
        for i, ch in enumerate(e):
            depth += ch == "("
            depth -= ch == ")"
            if depth == 0 and i < len(e) - 1:
                return e
        e = e[1:-1].strip()
    return e


def ternary_values(e):
    """The values an argument can take: both arms of a top-level `c ? a : b`, recursively; casts dropped."""
    e = strip_parens(re.sub(r"^\((?:s32|s16|u16|u32)\)\s*", "", strip_parens(e)))
    depth, q = 0, -1
    for i, ch in enumerate(e):
        if ch in "([":
            depth += 1
        elif ch in ")]":
            depth -= 1
        elif ch == "?" and depth == 0:
            q = i
            break
    if q < 0:
        return [e]
    depth, nest = 0, 0
    for i in range(q + 1, len(e)):
        ch = e[i]
        if ch in "([":
            depth += 1
        elif ch in ")]":
            depth -= 1
        elif ch == "?" and depth == 0:
            nest += 1
        elif ch == ":" and depth == 0 and e[i - 1] != ":" and (i + 1 >= len(e) or e[i + 1] != ":"):
            if nest == 0:
                return ternary_values(e[q + 1:i]) + ternary_values(e[i + 1:])
            nest -= 1
    return [e]


def body_facts(body, states, modes):
    f = {"state": set(), "anim": set(), "mode": set(), "modetable": set(), "dyn": defaultdict(int), "raw": [],
         "undecompiled": "NM_UNDECOMPILED" in body}
    for kind, rx in PORT_CALLS.items():
        for c in rx.finditer(body):
            args = split_args(body[c.end():])
            name = body[c.start():c.end()]
            idx = ([1, 3] if "pair" in name else [1]) if kind == "state" else PORT_ARGS[kind]
            for k in idx:
                if k >= len(args):
                    continue
                for a2 in ternary_values(args[k]):
                    if kind == "modetable":
                        t = int(a2, 0) if re.fullmatch(r"0x[0-9A-Fa-f]+", a2) else None
                        table = parse_mode_table(IMG, t) if t is not None and IMG else None
                        if table is None:
                            f["dyn"]["mode"] += 1
                        else:
                            f["mode"] |= table
                        continue
                    mm = re.fullmatch(r"(?:state|ai_mode)::(\w+)", a2)
                    if mm:
                        table = states if kind == "state" else modes
                        if mm.group(1) in table:
                            f[kind].add(table[mm.group(1)])
                        else:
                            f["dyn"][kind] += 1
                    elif re.fullmatch(r"-?(0x[0-9A-Fa-f]+|\d+)", a2):
                        f[kind].add(int(a2, 0))
                        if kind != "anim":
                            f["raw"].append(a2)
                    else:
                        f["dyn"][kind] += 1
    return f


def port_facts(states, modes):
    """{addr: facts}: each tagged function with what it sets, including what the untagged helpers it
    calls set (helpers the decomp factored out of the original's code have no N64 address)."""
    fns = port_functions()
    helpers = {name: body for _, name, addr, body in fns if addr is None}
    out = {}
    for file, name, addr, body in fns:
        if addr is None:
            continue
        f = body_facts(body, states, modes)
        seen, todo = set(), [body]
        while todo:
            b = todo.pop()
            for h in re.findall(r"\b([A-Za-z_]\w*)\s*\(", b):
                if h in helpers and h not in seen and h != name:
                    seen.add(h)
                    hf = body_facts(helpers[h], states, modes)
                    for k in ("state", "anim", "mode"):
                        f[k] |= hf[k]
                        f["dyn"][k] += hf["dyn"][k]
                    f["raw"] += hf["raw"]
                    f["undecompiled"] |= hf["undecompiled"]
                    todo.append(helpers[h])
        f["file"] = file
        if addr in out:
            for k in ("state", "anim", "mode"):
                out[addr][k] |= f[k]
            out[addr]["undecompiled"] |= f["undecompiled"]
        else:
            out[addr] = f
    return out


# ---------------------------------------------------------------- checks

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--detail", action="store_true")
    ap.add_argument("--graph", help="write the state / AI-mode graphs as JSON")
    ap.add_argument("--gate", action="store_true",
                    help="exit 1 on a hard finding (a, d, g, h, i, j) that is not in the baseline; 77 when the image is missing")
    ap.add_argument("--write-baseline", action="store_true", help="accept the current hard findings")
    ap.add_argument("--write-facts", action="store_true",
                    help="write the gen_* keys into the symbol files and drop the hand-written setter lists")
    ap.add_argument("--dossier", help="write the per-state / per-mode dossier (Markdown) to this path")
    a = ap.parse_args()
    if not (os.path.exists(IMAGE) and os.path.exists(EXPORT)):
        print("no %s or %s: run the IDA build (py tools/sym/build.py --game nomercy --ida)" % (IMAGE, EXPORT))
        raise SystemExit(77 if a.gate else 1)

    global IMG
    img = IMG = Image()
    export = json.load(open(EXPORT))
    funcs = export["funcs"]
    callers = {f["addr"]: f["callers"] for f in funcs}
    syms = load_symbols()
    states, modes = load_enum("nm_state_ids.h"), load_enum("nm_ai_mode_ids.h")
    sname = {v: k for k, v in states.items()}
    mname = {v: k for k, v in modes.items()}
    tags = json.load(open(TAGS)) if os.path.exists(TAGS) else {}

    def nm(addr):
        s = syms.get(addr)
        return s["name"] if s else "sub_%08X" % addr

    handler = {i: img.u32(STATE_TABLE + 4 * i) for i in range(STATE_COUNT)}
    handler = {i: (h if h >= 0x80000000 else 0) for i, h in handler.items()}
    mode_fn = {i: img.u32(MODE_TABLE + 4 * i) for i in range(MODE_COUNT)}
    handler_states = defaultdict(list)
    for s, h in handler.items():
        if h:
            handler_states[h].append(s)

    report = defaultdict(list)
    regions, pieces = true_regions(img, funcs)
    B = binary_facts(img, regions)
    for piece, own in sorted(pieces.items()):
        s = syms.get(piece)
        report["g. IDA function that is really part of another (its TOML entry describes a fragment)"].append(
            "%08X %s is inside %s%s" % (piece, nm(piece), nm(own), "" if s else " (no TOML entry)"))
    P = port_facts(states, modes)

    # (a) decomp vs binary
    for addr, p in sorted(P.items()):
        b = B.get(addr, {"state": set(), "anim": set(), "mode": set(), "dyn": {}})
        for kind in ("state", "mode", "anim"):
            only_b = b[kind] - p[kind]
            only_p = p[kind] - b[kind]
            fmt = (lambda v: "0x%02X %s" % (v, sname.get(v, "?"))) if kind == "state" else \
                  (lambda v: "%d %s" % (v, mname.get(v, "?"))) if kind == "mode" else str
            if only_p and b["dyn"].get(kind):
                report["a'. decomp constant the binary only reaches through a computed value (check by hand)"].append(
                    "%s %08X %s %s: %s" % (p["file"], addr, nm(addr), kind, ", ".join(fmt(v) for v in sorted(only_p))))
            if only_b and p["dyn"].get(kind):
                report["a'. binary constant the decomp only reaches through a computed value (check by hand)"].append(
                    "%s %08X %s %s: %s" % (p["file"], addr, nm(addr), kind, ", ".join(fmt(v) for v in sorted(only_b))))
            if only_p and not b["dyn"].get(kind):
                report["a. decomp sets a %s the binary never sets" % kind].append(
                    "%s %08X %s: %s" % (p["file"], addr, nm(addr), ", ".join(fmt(v) for v in sorted(only_p))))
            if only_b and not p["dyn"].get(kind):
                key = "a. binary sets a %s the decomp does not%s" % (kind, " (function has NM_UNDECOMPILED)" if p["undecompiled"] else "")
                report[key].append("%s %08X %s: %s" % (p["file"], addr, nm(addr), ", ".join(fmt(v) for v in sorted(only_b))))
        for raw in sorted(set(p.get("raw", []))):
            report["a. raw number instead of an enum name in a set_state / ai_set_mode call"].append(
                "%s %08X %s: %s" % (p["file"], addr, nm(addr), raw))

    # graph: for each state, the states its handler (and its callees, depth 2, not shared with other handlers) sets
    into = defaultdict(set)
    for addr, f in B.items():
        for s in f["state"]:
            into[s].add(addr)
    mode_into = defaultdict(set)
    for addr, f in B.items():
        for m in f["mode"]:
            mode_into[m].add(addr)

    # (b) desc "Entered through the state setters from:" vs binary
    rx = re.compile(r"Entered through the state setters from: ([^.]*)\.")
    by_name = {s["name"]: addr for addr, s in syms.items()}
    for h, ss in sorted(handler_states.items()):
        s = syms.get(h)
        if not s:
            continue
        m = rx.search(s.get("desc", ""))
        if not m:
            continue
        claimed = {x.strip() for x in m.group(1).split(",")}
        actual = {nm(x) for st in ss for x in into[st]}
        # a setter can live in a helper; compare by name only where the claimed name resolves
        def same(c, x):
            mc, mx = re.match(r"state_([0-9A-Fa-f]{2})", c), re.match(r"state_([0-9A-Fa-f]{2})", x)
            if mc and mx:
                return mc.group(1).upper() == mx.group(1).upper()
            return c == x or x.startswith(c + "_") or c.startswith(x + "_")
        stale = sorted(c for c in claimed if c not in by_name)
        missing = sorted(c for c in claimed if not any(same(c, x) for x in actual))
        extra = sorted(x for x in actual if not any(same(c, x) for c in claimed))
        if stale:
            report["b. desc's setter list uses names that no longer exist"].append(
                "%s: %s" % (nm(h), ", ".join(stale)))
        if missing or extra:
            report["b. desc's setter list disagrees with the binary"].append(
                "%s (states %s): named but no constant set there: %s; not named: %s" % (
                    nm(h), "/".join("0x%02X" % x for x in ss), missing or "-", extra or "-"))

    # (c) states / modes nothing sets
    for st in sorted(handler):
        if handler[st] and st not in into and st not in (0x00,):
            report["c. state no function sets with a constant (only dynamic setters, or dead)"].append(
                "0x%02X %s (handler %s)" % (st, sname.get(st, "?"), nm(handler[st])))
    for m in sorted(mode_fn):
        if mode_fn[m] and m not in mode_into and m != 0:
            report["c. AI mode no function sets with a constant (table pick or dead)"].append(
                "%d %s (%s)" % (m, mname.get(m, "?"), nm(mode_fn[m])))

    # (d) name number vs table
    for h, ss in sorted(handler_states.items()):
        mm = re.match(r"state_([0-9A-Fa-f]{2})_", nm(h))
        if mm and int(mm.group(1), 16) not in ss:
            report["d. handler named for a state it does not handle"].append(
                "%s handles %s" % (nm(h), "/".join("0x%02X" % x for x in ss)))
    for st, n in sname.items():
        if st not in handler or not handler[st]:
            report["d. enum entry for a state with no handler"].append("0x%02X %s" % (st, n))

    # (e) status vs hedges
    for addr, s in sorted(syms.items()):
        st, desc, notes = s.get("status", ""), s.get("desc", ""), s.get("notes", "")
        if st == "confirmed" and s.get("validated") == "none":
            report["e. confirmed but validated = none (not checked against a recording)"].append("%s %s" % (s["_file"], s["name"]))
        elif st == "confirmed" and HEDGES.search(desc):
            w = HEDGES.search(desc).group(0)
            report["e. confirmed but the desc hedges"].append("%s %s: '%s'" % (s["_file"], s["name"], w))
        nb = s.get("name_basis") or []
        if st == "confirmed" and nb and not (set(nb) & {"code", "tag", "recording"}):
            report["e. confirmed, but the name rests only on %s" % "/".join(nb)].append("%s %s" % (s["_file"], s["name"]))
        if "Earlier notes:" in desc:
            report["e. desc carries superseded 'Earlier notes' (history, not description)"].append(
                "%s %s" % (s["_file"], s["name"]))

    # (f) animations
    all_anims = set()
    for st in sorted(handler):
        h = handler[st]
        if not h:
            continue
        an = set(B.get(h, {}).get("anim", set()))
        all_anims |= an
        untagged = sorted(x for x in an if str(x) not in tags and x > 255)
        if untagged:
            report["f. animations a state handler plays with no viewer tag"].append(
                "0x%02X %s: %s" % (st, sname.get(st, "?"), " ".join(map(str, untagged))))
    every_anim = set()
    for f in B.values():
        every_anim |= f["anim"]
    for h, ss in sorted(handler_states.items()):
        s = syms.get(h)
        if not s:
            continue
        # tree: the handler and its callees two deep
        reach, frontier = {h}, {h}
        cmap = {f["addr"]: f["callees"] for f in funcs}
        for _ in range(2):
            frontier = {c for x in frontier for c in cmap.get(x, [])} - reach
            reach |= frontier
        played = set()
        for x in reach:
            played |= B.get(x, {}).get("anim", set())
        named = {int(n) for n in re.findall(r"\b(1[0-3]\d{3})\b", s.get("desc", ""))}
        bad = sorted(n for n in named if n not in played and n in every_anim)
        if bad:
            report["f. desc names an animation its handler (2 calls deep) never plays"].append(
                "%s: %s" % (s["name"], " ".join(map(str, bad))))


    # (h) prototypes against the calling convention: IDA's dropped float arguments and hidden returns
    ru = return_use(img, regions)
    for addr, s in sorted(syms.items()):
        p = s.get("proto")
        if not p or addr not in regions or "(" not in p:
            continue
        ret = p.split("(")[0].rsplit(" ", 1)[0].strip()
        calls, v0, f0 = ru.get(addr, [0, 0, 0])
        if ret == "void" and (v0 >= 2 or (calls and v0 == calls)):
            report["h. proto returns void but callers use v0"].append(
                "%s: v0 read after %d of %d calls (%s)" % (s["name"], v0, calls, s["_file"]))
        if ret == "void" and (f0 >= 2 or (calls and f0 == calls)):
            report["h. proto returns void but callers use f0"].append(
                "%s: f0 read after %d of %d calls (%s)" % (s["name"], f0, calls, s["_file"]))
        args = p[p.index("(") + 1:p.rindex(")")]
        nf = len(re.findall(r"\b(?:f32|f64|float|double)\b", args))
        need = len(float_params_read(img, addr, regions[addr]))
        if need > nf:
            report["h. callee reads more float argument registers than its proto has float params"].append(
                "%s: %s" % (s["name"], p))

    # i. field widths: loads and stores against types.h (field_check.py)
    import field_check
    fnd, unnamed, _ = field_check.check(img, regions, syms)
    titles = {
        "i. width": "i. width: a load / store of another size than the types.h field at that offset",
        "i. outside": "i. outside: an offset past the end of the struct the pointer has",
        "i. padding": "i. padding: an access where types.h has no field",
        "i. float": "i. float: lwc1 / swc1 on an integer field",
        "i. argument": "i. argument: a typed pointer passed where the callee's proto wants another struct",
        "i. sign": "i. sign (advisory): a field loaded mostly with the other signedness",
        "i. spans": "i. spans: one 32-bit load over two or more types.h fields (flags read as a word, or a field too narrow)",
    }
    for cat, rows in fnd.items():
        for _, line in rows:
            report[titles.get(cat, cat)].append(re.sub(r"in ([0-9A-F]{8})", lambda m: "in " + nm(int(m.group(1), 16)), line))
    for (st, off), kinds in sorted(unnamed.items()):
        report["i. unnamed (advisory): fields read or written inside _unk / _pad bytes, candidates to name"].append(
            "%s+0x%X: %s (%d functions)" % (st, off, ", ".join(sorted("%s%d%s" % (k, z * 8, g if g in ("s", "u", "f") else "")
                                                                    for k, z, g in kinds)),
                                            len(set().union(*kinds.values()))))
    print("binary: %d of %d loads / stores (not through sp) have a typed base" % (
        field_check.STATS["typed"], field_check.STATS["memory"]))

    # j. constants: the decomp's floats, addresses and state / mode ids against the original's (const_check.py)
    import const_check
    titles = {
        "j. float": "j. float: a float literal in the decomp that the original function never loads",
        "j. address": "j. address: an address in the decomp that the original function never touches",
        "j. enum": "j. enum: a state / AI mode id in the decomp that the original function never uses",
    }
    for cat, rows in const_check.check(img, regions, syms).items():
        report[titles[cat]].extend(rows)

    # coverage numbers
    total_b_state = sum(1 for f in B.values() if f["state"])
    dyn_state = sum(f["dyn"].get("state", 0) for f in B.values())
    const_state = sum(len(f["state"]) for f in B.values())
    print("binary: %d functions call a state setter: %d distinct constant targets, %d dynamic arguments" %
          (total_b_state, const_state, dyn_state))
    print("binary: %d animations started with a constant id, %d of them tagged in anim_tags.json" %
          (len(every_anim), sum(1 for x in every_anim if str(x) in tags)))
    print("decomp: %d tagged functions" % len(P))
    print()
    for k in sorted(report):
        print("%-90s %4d" % (k, len(report[k])))
        if a.detail:
            for line in report[k]:
                print("    " + line)

    if a.graph:
        g = {"states": {}, "modes": {}}
        for st in sorted(handler):
            if not handler[st]:
                continue
            g["states"]["0x%02X" % st] = {
                "name": sname.get(st), "handler": nm(handler[st]),
                "set_by": sorted(nm(x) for x in into[st]),
                "handler_sets": ["0x%02X" % x for x in sorted(B.get(handler[st], {}).get("state", set()))],
                "handler_anims": sorted(B.get(handler[st], {}).get("anim", set())),
            }
        for m in sorted(mode_fn):
            g["modes"][str(m)] = {"name": mname.get(m), "func": nm(mode_fn[m]),
                                  "set_by": sorted(nm(x) for x in mode_into[m]),
                                  "sets": sorted(B.get(mode_fn[m], {}).get("mode", set()))}
        json.dump(g, open(a.graph, "w"), indent=1)
        print("\nwrote", a.graph)

    hard = sorted("%s :: %s" % (k.split(" ")[0], line) for k in report if is_hard(k) for line in report[k])
    if a.write_baseline:
        with open(BASELINE, "w", encoding="utf-8", newline="\n") as f:
            f.write("# Accepted hard findings of static_checks.py --gate (one per line). Regenerate with --write-baseline\n"
                    "# after checking each new one; delete a line when its finding is fixed.\n")
            f.write("\n".join(hard) + "\n")
        print("wrote %d accepted findings to %s" % (len(hard), BASELINE))
    if a.write_facts:
        write_facts(syms, B, handler_states, mode_fn, into, mode_into, sname, mname, nm)
    if a.dossier:
        write_dossier(a.dossier, handler, mode_fn, B, into, mode_into, sname, mname, nm, syms, tags)
    if a.gate:
        accepted = set()
        if os.path.exists(BASELINE):
            accepted = {l.rstrip("\n") for l in open(BASELINE, encoding="utf-8") if l.strip() and not l.startswith("#")}
        new = [h for h in hard if h not in accepted]
        gone = sorted(accepted - set(hard))
        for h in new:
            print("NEW  " + h)
        for h in gone:
            print("FIXED (remove from the baseline)  " + h)
        print("gate: %d new hard findings, %d accepted, %d fixed" % (len(new), len(accepted) - len(gone), len(gone)))
        raise SystemExit(1 if new else 0)


def is_hard(key):
    """Categories that are wrong by definition (the rest are review lists)."""
    return key.startswith(("a. decomp sets", "a. binary sets", "a. raw", "d.", "g.", "h.", "i. width", "i. outside",
                           "i. padding", "i. float", "i. argument", "i. spans", "j."))


def fmt_state(v, sname):
    return "0x%02X %s" % (v, sname.get(v, "?"))


def fmt_mode(v, mname):
    return "%d %s" % (v, mname.get(v, "?"))


def toml_list(items):
    return "[" + ", ".join(('"%s"' % x) if isinstance(x, str) else str(x) for x in items) + "]"


SETTER_LIST = re.compile(r" ?Entered through the state setters from: [^.\"]*\.")


def write_facts(syms, B, handler_states, mode_fn, into, mode_into, sname, mname, nm):
    """The gen_* keys of every [[func]] entry, from the machine code (rewritten on every run; never edit
    them by hand): gen_sets_states, gen_sets_modes, gen_plays_anims, gen_computed (the kinds set through a
    value the analysis cannot resolve) and, for a state handler or mode function, gen_entered_from."""
    entered = defaultdict(set)
    for h, ss in handler_states.items():
        for st in ss:
            entered[h] |= {nm(x) for x in into[st]}
    for m, fn in mode_fn.items():
        if fn:
            entered[fn] |= {nm(x) for x in mode_into[m]}
    changed_files = 0
    for path in sorted(glob.glob(os.path.join(SYMS, "*.toml"))):
        text = open(path, encoding="utf-8", newline="").read()
        eol = "\r\n" if "\r\n" in text else "\n"  # keep the file's line endings
        lines = text.split(eol)
        out, i = [], 0
        while i < len(lines):
            if lines[i].strip() != "[[func]]":
                out.append(lines[i])
                i += 1
                continue
            j = i + 1
            while j < len(lines) and lines[j].strip() and not lines[j].startswith("[["):
                j += 1
            block = [l for l in lines[i:j] if not l.startswith("gen_")]
            addr = None
            for b in block:
                m = re.match(r"addr\s*=\s*(0x[0-9A-Fa-f]+)", b)
                if m:
                    addr = int(m.group(1), 16)
            block = [SETTER_LIST.sub("", b) if b.startswith("desc =") else b for b in block]
            f = B.get(addr)
            if f:
                if f["state"]:
                    block.append("gen_sets_states = " + toml_list([fmt_state(v, sname) for v in sorted(f["state"])]))
                if f["mode"]:
                    block.append("gen_sets_modes = " + toml_list([fmt_mode(v, mname) for v in sorted(f["mode"])]))
                if f["anim"]:
                    block.append("gen_plays_anims = " + toml_list(sorted(f["anim"])))
                dyn = sorted(k for k, n in f["dyn"].items() if n)
                if dyn:
                    block.append("gen_computed = " + toml_list(dyn))
            if addr in entered and entered[addr]:
                block.append("gen_entered_from = " + toml_list(sorted(entered[addr])))
            out += block
            i = j
        new = eol.join(out)
        if new != text:
            open(path, "w", encoding="utf-8", newline="").write(new)
            changed_files += 1
    print("gen_* keys written; %d symbol files changed" % changed_files)


def write_dossier(path, handler, mode_fn, B, into, mode_into, sname, mname, nm, syms, tags):
    """One section per state and per AI mode: its function, where it is entered from, what it moves to,
    the animations it starts with their viewer tags, and the name's basis and status."""
    def head(fn):
        s = syms.get(fn, {})
        bits = [s.get("status", "undocumented")]
        if s.get("name_basis"):
            bits.append("name from " + "+".join(s["name_basis"]) if isinstance(s["name_basis"], list) else s["name_basis"])
        if s.get("validated"):
            bits.append("validated: " + s["validated"])
        return ", ".join(bits)
    L = ["# No Mercy states and AI modes (generated)", "",
         "Written by `py tools/decomp/static_checks.py --dossier`. Do not edit: the facts come from the machine",
         "code (the state setters, ai_set_mode and the weighted pick tables, wrestler_set_anim), the names from",
         "`state_enum.toml` / `ai_mode_enum.toml`, the tags from `anim_tags.json`. A list ends in *computed* when",
         "the function also sets a value the analysis cannot resolve.", "", "## States", ""]
    for st in sorted(handler):
        h = handler[st]
        if not h:
            continue
        f = B.get(h, {"state": set(), "anim": set(), "dyn": {}})
        L.append("### 0x%02X %s" % (st, sname.get(st, "?")))
        L.append("")
        L.append("- Handler `%s` (%s)" % (nm(h), head(h)))
        L.append("- Entered from: " + (", ".join("`%s`" % x for x in sorted(nm(x) for x in into[st])) or "nothing with a constant"))
        ex = ", ".join(fmt_state(v, sname) for v in sorted(f["state"]))
        if f["dyn"].get("state"):
            ex = (ex + ", " if ex else "") + "*computed*"
        L.append("- Moves to (in the handler itself): " + (ex or "-"))
        an = sorted(f["anim"])
        if an:
            L.append("- Animations:")
            for x in an:
                L.append("  - %d%s" % (x, (": " + tags[str(x)]) if str(x) in tags else " (untagged)"))
        L.append("")
    L += ["## AI modes", ""]
    for m in sorted(mode_fn):
        fn = mode_fn[m]
        if not fn:
            continue
        f = B.get(fn, {"mode": set(), "dyn": {}})
        L.append("### %d %s" % (m, mname.get(m, "?")))
        L.append("")
        L.append("- Function `%s` (%s)" % (nm(fn), head(fn)))
        L.append("- Entered from: " + (", ".join("`%s`" % x for x in sorted(nm(x) for x in mode_into[m])) or "nothing with a constant"))
        ex = ", ".join(fmt_mode(v, mname) for v in sorted(f["mode"]))
        if f["dyn"].get("mode"):
            ex = (ex + ", " if ex else "") + "*computed*"
        L.append("- Moves to: " + (ex or "-"))
        L.append("")
    open(path, "w", encoding="utf-8", newline="\n").write("\n".join(L))
    print("wrote", path)


if __name__ == "__main__":
    main()
