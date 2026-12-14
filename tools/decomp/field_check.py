#!/usr/bin/env python3
"""Field widths: check the original code's loads and stores against the struct layouts in
games/nomercy/symbols/types.h (and the [[data]] globals' types in the symbol files).

A wrong width, sign or float type in types.h does not stay a documentation slip: tools/decomp/fields.py
generates games/nomercy/src/nm_types.h from it, and nm_layout.cpp converts the N64 RAM image with those
field tables, so the decomp would read the wrong bytes on every state import.

How a pointer's type is known, per function (a forward pass over the control-flow graph):
  - the proto's parameters (struct X *a0 ...), and a callee's return type after a jal;
  - a load from a pointer field (WrestlerCtx.self -> struct Wrestler *);
  - a constant address inside a typed global (g_wrestlers + i * 0x358, g_wrestler_ctx);
  - addiu / addu with a constant (a field inside the struct), moves, and stack spills.
Then each lb / lbu / lh / lhu / lw / lwc1 / ld / sb / sh / sw / swc1 / sd through a typed base is
compared with the field at that offset. Run on its own for the full list:

    py tools/decomp/field_check.py [--detail]

static_checks.py imports check() for its category i.
"""
import os
import re
import sys
from collections import defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import static_checks as sc  # noqa: E402

TYPES_H = os.path.join(sc.SYMS, "types.h")
PRIM = {"u8": ("u", 1), "s8": ("s", 1), "char": ("s", 1), "u16": ("u", 2), "s16": ("s", 2),
        "u32": ("u", 4), "s32": ("s", 4), "int": ("s", 4), "f32": ("f", 4), "float": ("f", 4),
        "u64": ("u", 8), "s64": ("s", 8), "f64": ("f", 8), "double": ("f", 8)}
# opcode -> (kind of access, bytes, signedness: s / u / f / None for a store)
MEM = {32: ("load", 1, "s"), 36: ("load", 1, "u"), 33: ("load", 2, "s"), 37: ("load", 2, "u"),
       35: ("load", 4, "i"), 39: ("load", 4, "u"), 55: ("load", 8, "i"), 49: ("load", 4, "f"), 53: ("load", 8, "f"),
       40: ("store", 1, None), 41: ("store", 2, None), 43: ("store", 4, "i"), 63: ("store", 8, "i"),
       57: ("store", 4, "f"), 61: ("store", 8, "f")}


# ---- layouts --------------------------------------------------------------------------------------

def parse_type(t):
    """'struct Vec3[22]' / 'u16[10]' / 'struct Wrestler *' -> (base, pointer target or None, dims)"""
    t = t.strip()
    m = re.match(r"^(?:struct\s+)?(\w+)\s*(\*?)\s*((?:\[[^\]]+\])*)$", t)
    if not m:
        return None
    base, star, dims = m.groups()
    dims = [int(d, 0) for d in re.findall(r"\[([^\]]+)\]", dims)]
    return base, bool(star), dims


def struct_layouts(path=TYPES_H):
    """{struct: (size, [(offset, type string, field name)])}: the layout tools/decomp/fields.py computes
    (the N64's natural alignment), the same one games/nomercy/src/nm_types.h is generated from."""
    sys.path.insert(0, os.path.join(sc.REPO, "tools", "decomp"))
    import fields  # noqa: E402
    out = {}
    for name, st in fields.parse_types(open(path, encoding="utf-8").read()).items():
        rows = []
        for f in st["fields"]:
            t = f["type"]
            dims = "".join("[%d]" % d for d in f["dims"])
            if t.startswith("ptr:"):
                t = "%s *" % t[4:]
            rows.append((f["off"], t + dims, f["name"]))
        out[name] = (st["size"], rows)
    return out


class Layouts:
    def __init__(self, raw):
        self.raw = raw
        self.leaves = {}   # struct -> {offset: (size, kind, name, pointee)}
        self.starts = {}   # struct -> {offset: {nested struct names starting there}}
        for s in raw:
            L, st = {}, defaultdict(set)
            self._flat(s, 0, s, L, st)
            self.leaves[s], self.starts[s] = L, st

    def size(self, base, ptr=False):
        if ptr:
            return 4
        if base in PRIM:
            return PRIM[base][1]
        return self.raw[base][0] if base in self.raw else None

    def _flat(self, s, at, path, L, st):
        st[at].add(s)
        for off, t, name in self.raw[s][1]:
            p = parse_type(t)
            if not p:
                continue
            base, ptr, dims = p
            esz = self.size(base, ptr)
            if esz is None:
                continue
            n = 1
            for d in dims:
                n *= d
            for i in range(n):
                o = at + off + i * esz
                nm = "%s.%s%s" % (path, name, "[%d]" % i if n > 1 else "")
                if ptr:
                    L[o] = (4, "p", nm, base if base in self.raw else None)
                elif base in PRIM:
                    k, sz = PRIM[base]
                    L[o] = (sz, k, nm, None)
                else:
                    self._flat(base, o, nm, L, st)

    def at(self, s, off):
        """-> (leaf offset, leaf) covering off in struct s, or None (padding, or past the end)"""
        L = self.leaves[s]
        if off in L:
            return off, L[off]
        for o in range(off - 1, max(off - 8, -1), -1):
            if o in L and o + L[o][0] > off:
                return o, L[o]
        return None


def proto_types(proto, layouts):
    """'struct Wrestler *f(struct WrestlerCtx *ctx, s32 n)' -> (return struct or None, {arg reg: struct})"""
    m = re.match(r"^\s*(.*?)\b(\w+)\s*\((.*)\)\s*$", proto or "")
    if not m:
        return None, {}
    ret, _, args = m.groups()
    def ptr_of(t):
        mm = re.match(r"^(?:const\s+)?(?:struct\s+)?(\w+)\s*\*\s*\w*$", t.strip())
        return mm.group(1) if mm and mm.group(1) in layouts.raw else None
    regs = {}
    if args.strip() not in ("", "void"):
        for i, a in enumerate(sc.split_args(args + ")")[:4]):
            s = ptr_of(a)
            if s:
                regs[4 + i] = s
    return ptr_of(ret + " x"), regs


def data_globals(layouts):
    """[(start, end, element type: struct name or prim base, element size, name)] from the [[data]] entries"""
    import tomllib
    out = []
    for path in sorted(os.listdir(sc.SYMS)):
        if not path.endswith(".toml"):
            continue
        for d in tomllib.load(open(os.path.join(sc.SYMS, path), "rb")).get("data", []):
            p = parse_type(d.get("type", ""))
            if not p:
                continue
            base, ptr, dims = p
            esz = layouts.size(base, ptr)
            if esz is None or ptr:
                continue
            n = 1
            for x in dims:
                n *= x
            out.append((d["addr"], d["addr"] + n * esz, base, esz, d["name"]))
    return out


# ---- the pass -------------------------------------------------------------------------------------
# a register's value: ("p", struct, delta) a pointer delta bytes into a struct; ("a", struct, delta) the
# same with an unknown array index (offsets taken modulo the struct's size); ("c", value) a constant

def cfg(img, start, end):
    insns = {pc: sc.decode(img.u32(pc), pc) for pc in range(start, end, 4)}
    targets = {start}
    for pc, d in insns.items():
        if d[0] in ("branch", "jump") and start <= d[1] < end:
            targets.add(d[1])
        if d[0] in ("branch", "jump", "jr"):
            targets.add(pc + 8)
    leaders = sorted(t for t in targets if start <= t < end)
    blocks, succ = {}, defaultdict(list)
    for i, lead in enumerate(leaders):
        stop = leaders[i + 1] if i + 1 < len(leaders) else end
        blocks[lead] = list(range(lead, stop, 4))
        last = blocks[lead][-2] if len(blocks[lead]) >= 2 else blocks[lead][-1]
        d = insns[last]
        if d[0] in ("branch", "jump") and start <= d[1] < end:
            succ[lead].append(d[1])
        if d[0] not in ("jump", "jr") and stop < end:
            succ[lead].append(stop)
    return blocks, succ


def merge(a, b):
    if a is None:
        return dict(b)
    return {r: v for r, v in a.items() if b.get(r) == v}


def check(img, regions, syms, detail=False):
    """-> {category: [(addr, line)]} and the unnamed-field reads {(struct, offset): {(size, sign)}}"""
    L = Layouts(struct_layouts())
    G = data_globals(L)
    protos = {a: proto_types(s.get("proto"), L) for a, s in syms.items()}
    found = defaultdict(list)
    unnamed = defaultdict(lambda: defaultdict(set))
    usage = defaultdict(lambda: defaultdict(int))  # (struct, offset) -> {(kind, size, sign): count}

    def glob(c):
        for a, e, base, esz, name in G:
            if a <= c < e:
                return base, esz, (c - a) % esz, name
        return None

    declared = {a for a, sy in syms.items() if sy.get("proto")}
    for rnd in range(3):
        # parameters of functions without a proto: the one pointer type every typed call passes
        obs = defaultdict(lambda: defaultdict(set))
        found = defaultdict(list)
        unnamed = defaultdict(lambda: defaultdict(set))
        usage = defaultdict(lambda: defaultdict(int))
        STATS.clear()
        for start, end in sorted(regions.items()):
            if end <= start:
                continue
            blocks, succ = cfg(img, start, end)
            ret, params = protos.get(start, (None, {}))
            entry = {b: None for b in blocks}
            entry[start] = {r: ("p", s, 0) for r, s in params.items()}
            jr_out = None
            work, pending = [start], sorted(blocks)
            visits = 0
            accesses = {}  # pc -> (struct, offset, access) merged over the visits: None when they disagree
            while (work or pending) and visits < 20000:
                if not work:
                    lead = pending.pop(0)
                    if entry[lead] is not None:
                        continue
                    entry[lead] = dict(jr_out or {})  # a switch case: the registers at the dispatch
                    work.append(lead)
                visits += 1
                lead = work.pop()
                R = dict(entry[lead])
                pend = None
                tail = blocks[lead][-2] if len(blocks[lead]) >= 2 else None
                likely = tail is not None and sc.decode(img.u32(tail), tail)[0] == "branch" and sc.is_likely(img.u32(tail))
                before_delay = None
                for pc in blocks[lead]:
                    if likely and pc == blocks[lead][-1]:
                        before_delay = dict(R)  # a branch-likely's delay slot runs only when it is taken
                    w = img.u32(pc)
                    op, rs, rt, rd, fn = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31, w & 63
                    imm = sc.sx(w & 0xFFFF)
                    new = {}  # register writes of this instruction
                    if op in MEM:
                        kind, size, sign = MEM[op]
                        base = R.get(rs)
                        tgt = None
                        if rs == 29:
                            if kind == "store" and op in (43,) and rt in R:
                                R[("sp", imm)] = R[rt]
                            elif kind == "store":
                                R.pop(("sp", imm), None)
                        elif base and base[0] in ("p", "a"):
                            off = base[2] + imm
                            if base[0] == "a":
                                off %= L.raw[base[1]][0]
                            tgt = (base[1], off)
                        elif base and base[0] in ("c", "x"):
                            g = glob((base[1] + imm) & 0xFFFFFFFF)
                            if g and g[0] in L.raw:
                                tgt = (g[0], g[2])
                            elif g and g[0] in sc_prim():
                                tgt = (g[0], g[2])
                        if tgt and op == 49:  # lwc1 then cvt.s.w / cvt.d.w of it: an integer loaded through the FPU
                            for k in range(1, 5):
                                x = img.u32(pc + 4 * k)
                                if x >> 26 == 17 and (x >> 21) & 31 == 20 and (x & 63) in (0x20, 0x21) and (x >> 11) & 31 == rt:
                                    sign = "i"
                                    break
                        if tgt and op in (36, 37):  # lbu / lhu then andi of it: a bit test, any width will do
                            for k in range(1, 4):
                                x = img.u32(pc + 4 * k)
                                if x >> 26 == 12 and (x >> 21) & 31 == rt:
                                    sign = "bit"
                                    break
                        if tgt and op == 57 and ("fw", rt) in R:
                            sign = "i"  # swc1 of trunc.w.s / cvt.w.s: an integer stored through the FPU
                        if tgt:
                            key = (tgt, kind, size, sign)
                            accesses[pc] = key if accesses.get(pc, key) == key else None
                        if kind == "load" and op not in (49, 53):
                            v = None
                            if rs == 29:
                                v = R.get(("sp", imm)) if op == 35 else None
                            elif tgt and tgt[0] in L.raw:
                                hit = L.at(tgt[0], tgt[1])
                                if hit and hit[0] == tgt[1] and hit[1][1] == "p" and hit[1][3]:
                                    v = ("p", hit[1][3], 0)
                            new[rt] = v
                    elif op == 17 and rs in (16, 17) and (fn in (0x0C, 0x0D, 0x0E, 0x0F, 0x24)):
                        R[("fw", (w >> 6) & 31)] = True  # an integer in an FPR
                    elif op == 15:  # lui
                        new[rt] = ("c", (w & 0xFFFF) << 16)
                    elif op == 9:  # addiu
                        b = R.get(rs)
                        if rs == 0:
                            new[rt] = ("c", imm & 0xFFFFFFFF)
                        elif b and b[0] == "c":
                            new[rt] = ("c", (b[1] + imm) & 0xFFFFFFFF)
                        elif b and b[0] in ("p", "a"):
                            new[rt] = (b[0], b[1], b[2] + imm)
                        elif b and b[0] == "x":
                            new[rt] = ("x", (b[1] + imm) & 0xFFFFFFFF)
                        else:
                            new[rt] = None
                    elif op == 13:  # ori
                        b = R.get(rs)
                        new[rt] = ("c", (b[1] | (w & 0xFFFF))) if b and b[0] == "c" else \
                            (("c", w & 0xFFFF) if rs == 0 else None)
                    elif op == 0 and fn in (0x21, 0x25, 0x2D):  # addu / or / daddu: moves and indexing
                        a, b = R.get(rs) if rs else ("c", 0), R.get(rt) if rt else ("c", 0)
                        v = None
                        if a and b and a[0] == "c" and b[0] == "c":
                            v = ("c", (a[1] + b[1]) & 0xFFFFFFFF) if fn != 0x25 else ("c", a[1] | b[1])
                        elif fn != 0x25 or rs == 0 or rt == 0:
                            for x, y in ((a, b), (b, a)):
                                if x and x[0] in ("p", "a") and y and y[0] == "c":
                                    v = (x[0], x[1], x[2] + (y[1] if y[1] < 0x80000000 else y[1] - (1 << 32)))
                                elif v is None and x and x[0] == "c" and y is None:
                                    g = glob(x[1])
                                    if g and g[0] in L.raw:  # a typed global plus an index
                                        v = ("a", g[0], g[2])
                                    else:  # lui's half of a global plus an index: resolved at the access
                                        v = ("x", x[1])
                        new[rd] = v
                    else:
                        d = sc.decode(w, pc)
                        if d[0] in ("set", "clobber") and d[1]:
                            new[d[1]] = None
                        elif op == 17 and rs in (0, 1, 2):
                            new[rt] = None
                    for r, v in new.items():
                        if r == 0:
                            continue
                        if v is None:
                            R.pop(r, None)
                        else:
                            R[r] = v
                    if pend is not None:  # the call happens after its delay slot
                        callee = pend
                        cret, cparams = protos.get(callee, (None, {}))
                        for r in (4, 5, 6, 7):
                            v = R.get(r)
                            if v and v[0] == "p":
                                obs[callee][r].add(v[1] if v[2] == 0 else None)
                        for r, s in cparams.items():
                            if callee not in declared:
                                break  # a typed argument passed where another type is expected
                            v = R.get(r)
                            if v and v[0] == "p" and s not in L.starts.get(v[1], {}).get(v[2], set()):
                                found["i. argument"].append((pc - 4, "%08X in %08X: %s gets %s+0x%X as its %s * (a%d)" % (
                                    pc - 4, start, "%08X" % callee, v[1], v[2], s, r - 4)))
                        for r in (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 24, 25, 31):
                            R.pop(r, None)
                        if cret:
                            R[2] = ("p", cret, 0)
                        pend = None
                    if op == 17 and rs in (16, 17, 4) and not (fn in (0x0C, 0x0D, 0x0E, 0x0F, 0x24) and rs != 4):
                        fd = (w >> 6) & 31 if rs != 4 else rd  # any other FPU write (and mtc1) ends it
                        R.pop(("fw", fd), None)
                    if op in (49, 53):
                        R.pop(("fw", rt), None)
                    d = sc.decode(w, pc)
                    if d[0] == "call":
                        pend = d[1]
                    elif d[0] == "callr":
                        pend = -1
                    if d[0] == "jr" and rs != 31:
                        jr_out = R if jr_out is None else merge(jr_out, R)
                for s in set(succ[lead]):
                    out = R
                    if before_delay is not None and s == blocks[lead][-1] + 4:
                        out = merge(before_delay, R) if s == sc.decode(img.u32(tail), tail)[1] else before_delay
                    nxt = merge(entry[s], out)
                    if nxt != entry[s]:
                        entry[s] = nxt
                        work.append(s)
            for pc in range(start, end, 4):
                w = img.u32(pc)
                if (w >> 26) in MEM and ((w >> 21) & 31) != 29:
                    STATS["memory"] += 1
            STATS["typed"] += sum(1 for k in accesses.values() if k)
            for pc, key in sorted(accesses.items()):
                if key is None:
                    continue
                (s, off), kind, size, sign = key
                usage[(s, off)][(kind, size, sign)] += 1
                judge(L, s, off, kind, size, sign, pc, start, found, unnamed)
        added = 0
        for callee, regs in obs.items():
            if callee in declared:
                continue
            r0, p0 = protos.get(callee, (None, {}))
            p1 = {r: next(iter(t)) for r, t in regs.items() if len(t) == 1 and None not in t}
            if p1 != p0:
                protos[callee] = (r0, p1)
                added += 1
        if not added:
            break
    # signedness, per field: the compiler loads a field with the other sign now and then (a compare
    # with an unsigned constant, a mask), so only a field read mostly with the other sign is reported
    for (s, off), kinds in sorted(usage.items()):
        hit = L.at(s, off) if s in L.raw else None
        if not hit or hit[0] != off or hit[1][1] not in ("s", "u") or hit[1][0] > 2:
            continue
        fsz, fk, name, _ = hit[1]
        own = kinds.get(("load", fsz, fk), 0)
        other = kinds.get(("load", fsz, "u" if fk == "s" else "s"), 0)
        if other >= 2 and other > own:
            found["i. sign"].append((off, "%s+0x%X %s is %s, but %d of its %d loads are %s" % (
                s, off, name.split(".", 1)[1], "signed" if fk == "s" else "unsigned", other, own + other,
                "unsigned" if fk == "s" else "signed")))
    return found, unnamed, usage


STATS = defaultdict(int)  # memory accesses not through sp, and those with a typed base


def sc_prim():
    return PRIM


def judge(L, s, off, kind, size, sign, pc, fn, found, unnamed):
    where = "%08X in %08X" % (pc, fn)
    acc = "%s%d%s" % (kind, size * 8, "" if sign in (None, "i") else "u" if sign == "bit" else sign)
    if s in PRIM:  # an array of a basic type (g_move_anims, g_pin_counts ...)
        k, sz = PRIM[s]
        if sz == 1:
            return  # a byte array is a blob (g_ai_blocks, g_movesets): its records are not typed here
        if kind == "load" and size < sz and (off % sz == sz - size or sign == "bit"):
            return  # the low half / byte of a wider value (a cast), or a bit test
        if off % sz or size != sz:
            found["i. width"].append((pc, "%s: %s at +0x%X of a %s array element" % (where, acc, off, s)))
        return
    if off < 0 or off >= L.raw[s][0]:
        found["i. outside"].append((pc, "%s: %s at %s+0x%X, past the struct's 0x%X bytes" % (
            where, acc, s, off, L.raw[s][0])))
        return
    hit = L.at(s, off)
    if not hit:
        found["i. padding"].append((pc, "%s: %s at %s+0x%X: no field there" % (where, acc, s, off)))
        return
    lo, (fsz, fk, name, _) = hit
    short = name.split(".", 1)[1]
    if "._unk" in name or "._pad" in name or short.startswith("_unk") or short.startswith("_pad"):
        unnamed[(s, off)][(kind, size, sign)].add(fn)
        return
    if lo != off or fsz != size:
        if size == 8 and fsz == 4 and lo == off:
            return  # ld / sd of two words at once (a struct copy)
        if kind == "load" and size < fsz and (off + size == lo + fsz or sign == "bit"):
            return  # the low half / byte of a wider field (big-endian, a cast to s16 / s8), or a bit test
        if lo == off and size > fsz:
            names = []
            o = off
            while o < off + size:
                h = L.at(s, o)
                if not h:
                    break
                names.append(h[1][2].split(".", 1)[1])
                o = h[0] + h[1][0]
            if o >= off + size:
                found["i. spans"].append((pc, "%s: %s at %s+0x%X reads %s as one value" % (
                    where, acc, s, off, " + ".join(names))))
                return
        found["i. width"].append((pc, "%s: %s at %s+0x%X, field %s is %d bytes%s" % (
            where, acc, s, off, short, fsz, "" if lo == off else " from +0x%X" % lo)))
        return
    if sign == "f" and fk != "f":
        found["i. float"].append((pc, "%s: %s at %s+0x%X, field %s is %s" % (where, acc, s, off, short,
                                                                          "a pointer" if fk == "p" else "an integer")))


def main():
    import argparse
    import json
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--detail", action="store_true")
    a = ap.parse_args()
    img = sc.Image()
    export = json.load(open(sc.EXPORT))
    regions, _ = sc.true_regions(img, export["funcs"])
    syms = sc.load_symbols()
    found, unnamed, usage = check(img, regions, syms)
    for cat in sorted(found):
        print("%s: %d" % (cat, len(found[cat])))
        for _, line in found[cat][: None if a.detail else 15]:
            print("   ", line)
    print("typed: %d of %d loads / stores (not through sp)" % (STATS["typed"], STATS["memory"]))
    print("unnamed-field accesses: %d offsets" % len(unnamed))
    for (s, off), kinds in sorted(unnamed.items()):
        print("    %s+0x%X: %s (%d functions)" % (s, off, ", ".join(sorted("%s%d%s" % (k, z * 8, g or "") for k, z, g in kinds)),
                                               len(set().union(*kinds.values()))))


if __name__ == "__main__":
    main()
