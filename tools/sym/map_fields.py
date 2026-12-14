"""Work out where one game keeps the struct fields and globals another game's symbols describe.

    py tools/sym/map_fields.py --src nomercy --dst vpw2 --out DIR

For every destination function named after a source function (from_<src>.toml and the handler
files), the two bodies are lined up instruction by instruction on their shape (operation class and
registers, not immediates). On the source side each register's struct type is followed from the
function's prototype (`struct Wrestler *self`), through pointer fields of types.h and typed return
values. Where a typed source instruction reads, writes or takes the address of `S + off`, the
destination instruction it lines up with gives the destination's offset and access width: one vote.
The same is done for addresses built with lui + a low half: a vote for a global's address.

Writes DIR/fields.tsv (struct, source field, source offset, destination offset, width, votes,
runner-up) and DIR/globals.tsv (source address, name, destination address, votes, runner-up).
Votes come only from pairs with status `likely` unless --all. The type following is linear (no
control flow), so single votes are noise: read the counts.
"""
import argparse
import collections
import difflib
import glob
import os
import re
import sqlite3
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(REPO, "tools", "decomp"))
import symdb  # noqa: E402
import fields as trace_fields  # noqa: E402
from games import title as game_title  # noqa: E402

BASE = 0x80000000
LOADS = {0x20: (1, "s8"), 0x21: (2, "s16"), 0x23: (4, "s32"), 0x24: (1, "u8"), 0x25: (2, "u16"), 0x31: (4, "f32"),
         0x37: (8, "s64"), 0x22: (4, "lwl"), 0x26: (4, "lwr")}
STORES = {0x28: (1, "8"), 0x29: (2, "16"), 0x2B: (4, "32"), 0x39: (4, "f32"), 0x3F: (8, "64"), 0x2A: (4, "swl"), 0x2E: (4, "swr")}
CALLER_SAVED = [2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 24, 25, 31]


class Game:
    def __init__(self, name):
        self.name = name
        self.image = open(glob.glob(os.path.join(REPO, "_local", "ida_" + name, "*.bin"))[0], "rb").read()
        self.con = sqlite3.connect(os.path.join(REPO, "_local", "sym", name + ".sqlite"))
        self.funcs = {a: (n, s, d, p or "", st, desc or "") for a, n, s, d, p, st, desc in self.con.execute(
            "select addr, name, size, documented, proto, status, desc from func")}
        self.by_name = {v[0]: a for a, v in self.funcs.items() if v[2]}
        self.data = {a: n for a, n in self.con.execute("select addr, name from data")}

    def words(self, addr):
        size = self.funcs[addr][1]
        return list(struct.unpack_from(">%dI" % (size // 4), self.image, addr - BASE))


def shape(w):
    """What must agree for two instructions to line up: the operation class and the registers."""
    op, rs, rt = w >> 26, (w >> 21) & 31, (w >> 16) & 31
    if op in LOADS:
        return ("L", op in (0x31,), rs, rt)
    if op in STORES:
        return ("S", op in (0x39,), rs, rt)
    if op == 0:
        return (0, w & 63, rs, rt, (w >> 11) & 31)
    if op in (2, 3):
        return (op,)
    if op in (1, 4, 5, 6, 7, 20, 21, 22, 23):  # branches: the offset is free
        return (op, rs, rt)
    if op in (0x11, 0x10):
        return (op, w & 0x03FFFFFF & ~0xFFFF if rs in (8,) else w & 0x03FFFFFF)
    return (op, rs, rt)


def loose_shape(w):
    """The operation alone, for --loose: load / store class and width, ALU function, branch kind."""
    op = w >> 26
    if op in LOADS:
        return ("L", op)
    if op in STORES:
        return ("S", op)
    if op == 0:
        return (0, w & 63)
    if op == 1:
        return (1, (w >> 16) & 31)
    if op in (0x10, 0x11):
        return (op, (w >> 21) & 31, w & 63)
    return (op,)


def s16(x):
    return x - 0x10000 if x & 0x8000 else x


def proto_types(proto):
    """('Wrestler' or None for the return, [type or None per argument])."""
    m = re.match(r"\s*(.*?)\b\w+\s*\((.*)\)\s*$", proto or "")
    if not m:
        return None, []

    def st(t):
        k = re.search(r"struct\s+(\w+)\s*\*\s*\w*\s*$", t.strip())
        return k.group(1) if k and t.count("*") == 1 else None
    args = [a for a in m.group(2).split(",")] if m.group(2).strip() not in ("", "void") else []
    return st(m.group(1) + " x"), [st(a) for a in args]


def follow(src, addr, structs, args=None, ptr_globals=None):
    """Per instruction of a source function: (struct, offset, kind) when it touches a typed pointer, else None;
    and the full address when it finishes a lui pair. kind: 'r', 'w' or 'a' (address taken).
    args overrides the argument types of the prototype; ptr_globals {address: struct} types what a word load
    from one of those globals gives (for a game without types: the paired function's arguments, and its
    known record pointers)."""
    name, size, _, proto, _, _ = src.funcs[addr]
    words = src.words(addr)
    if args is None:
        _, args = proto_types(proto)
    ptr_globals = ptr_globals or {}
    typ = {4 + i: t for i, t in enumerate(args[:4]) if t}
    hi = {}
    out = []
    pending_call = None
    for i, w in enumerate(words):
        op, rs, rt, imm = w >> 26, (w >> 21) & 31, (w >> 16) & 31, s16(w & 0xFFFF)
        acc = glob_addr = None
        after = pending_call
        pending_call = None
        if op in LOADS or op in STORES:
            if rs in typ:
                acc = (typ[rs], imm, "r" if op in LOADS else "w")
            if rs in hi:
                glob_addr = (hi[rs] + imm) & 0xFFFFFFFF
            if op in LOADS and op != 0x31:
                new = None
                if op == 0x23 and rs in typ:
                    f = structs.get(typ[rs], {}).get(imm)
                    if f and f.startswith("ptr:"):
                        new = f[4:]
                if op == 0x23 and glob_addr in ptr_globals:
                    new = ptr_globals[glob_addr]
                    structs = dict(structs, **{new: structs.get(new, {})})
                hi.pop(rt, None)
                typ.pop(rt, None)
                if new in structs:
                    typ[rt] = new
        elif op == 0x0F:  # lui
            typ.pop(rt, None)
            hi[rt] = (w & 0xFFFF) << 16
        elif op in (0x09, 0x08):  # addiu
            if rs in hi:
                glob_addr = (hi[rs] + imm) & 0xFFFFFFFF
            if rs in typ and imm:
                acc = (typ[rs], imm, "a")
            t = typ.get(rs) if imm == 0 else None
            typ.pop(rt, None)
            hi.pop(rt, None)
            if t:
                typ[rt] = t
        elif op == 0x0D and rs in hi:  # ori after lui
            glob_addr = hi[rs] | (w & 0xFFFF)
            typ.pop(rt, None)
            hi.pop(rt, None)
        elif op == 0:
            fn, rd = w & 63, (w >> 11) & 31
            if fn in (0x21, 0x25, 0x2D) and (rt == 0 or rs == 0):  # move
                t = typ.get(rs if rt == 0 else rt)
                typ.pop(rd, None)
                hi.pop(rd, None)
                if t:
                    typ[rd] = t
            elif fn in (8, 9):
                pending_call = ("r", None)
            else:
                typ.pop(rd, None)
                hi.pop(rd, None)
        elif op == 3:
            callee = src.funcs.get(0x80000000 | ((w & 0x03FFFFFF) << 2))
            pending_call = ("j", proto_types(callee[3])[0] if callee else None)
        elif op in (0x0A, 0x0B, 0x0C, 0x0E):
            typ.pop(rt, None)
            hi.pop(rt, None)
        out.append((acc, glob_addr))
        if after:  # this was the delay slot of a call
            for r in CALLER_SAVED:
                typ.pop(r, None)
                hi.pop(r, None)
            if after[1]:
                typ[2] = after[1]
    return words, out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--src", required=True)
    ap.add_argument("--dst", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--all", action="store_true", help="also use pairs with status guess")
    ap.add_argument("--loose", action="store_true",
                    help="line up on the operation alone (registers free, lui left out): for games whose register "
                         "allocation differs (Revenge against No Mercy)")
    ap.add_argument("--streams", type=int, default=0, metavar="N",
                    help="also line up each pair's record accesses alone (runs of N or more that agree in kind and "
                         "width); the destination's record pointers come from --dst-ptr and the paired arguments")
    ap.add_argument("--dst-ptr", nargs="*", default=[], metavar="STRUCT=ADDR,...",
                    help="destination globals holding a pointer to a STRUCT (Revenge: Wrestler=0x800EB408,...)")
    ap.add_argument("--src-ptr", nargs="*", default=[], metavar="STRUCT=ADDR,...",
                    help="the same for the source, for a record its types.h has no struct for (No Mercy: AiBlock=0x8015A6F0)")
    ap.add_argument("--ctx-globals", nargs="*", default=[],
                    help="source structs whose fields the destination keeps in globals (Revenge: WrestlerCtx); "
                         "their votes go to ctx_globals.tsv")
    a = ap.parse_args()
    src, dst = Game(a.src), Game(a.dst)
    parsed = trace_fields.parse_types(symdb.Symbols(a.src).types_c)
    structs = {s: {} for s in parsed}
    names = {}
    for s, lay in parsed.items():
        for f in lay["fields"]:
            structs[s][f["off"]] = f["type"]
            names[(s, f["off"])] = f["name"]
    title = game_title(a.src)
    pairs = []
    for d, (name, size, doc, proto, status, desc) in dst.funcs.items():
        if not doc or (status != "likely" and not a.all):
            continue
        m = re.search(r"%s (\w+) \(0x" % title, desc) or re.search(r"\((\w+)\), the functions paired", desc)
        s = src.by_name.get(m.group(1)) if m else src.by_name.get(name)
        if s:
            pairs.append((s, d))
    fvotes = collections.defaultdict(collections.Counter)
    gvotes = collections.defaultdict(collections.Counter)
    cvotes = collections.defaultdict(collections.Counter)
    mvotes = collections.defaultdict(lambda: collections.defaultdict(collections.Counter))  # per method, offset only
    ptr_globals = {}
    for spec in a.dst_ptr:
        st_, addrs = spec.split("=")
        for x in addrs.split(","):
            ptr_globals[int(x, 0)] = st_
    dtypes = set(ptr_globals.values())
    src_ptr = {}
    for spec in a.src_ptr:
        st_, addrs = spec.split("=")
        for x in addrs.split(","):
            src_ptr[int(x, 0)] = st_
    used = lined = 0
    for s, d in pairs:
        sw, facts = follow(src, s, structs, ptr_globals=src_ptr)
        dw = dst.words(d)
        sk, dk = [shape(w) for w in sw], [shape(w) for w in dw]
        dhi, dglob = {}, {}
        for j, w in enumerate(dw):  # the destination's lui pairs, the same simple way
            op, rs, rt, imm = w >> 26, (w >> 21) & 31, (w >> 16) & 31, s16(w & 0xFFFF)
            if op == 0x0F:
                dhi[rt] = (w & 0xFFFF) << 16
            elif (op in LOADS or op in STORES or op in (8, 9)) and rs in dhi:
                dglob[j] = (dhi[rs] + imm) & 0xFFFFFFFF
                if op in (8, 9) or (op in LOADS and op != 0x31):
                    dhi.pop(rt, None)
            elif op == 0x0D and rs in dhi:
                dglob[j] = dhi[rs] | (w & 0xFFFF)
                dhi.pop(rt, None)
            elif op == 3:
                dhi.clear()
        used += 1
        if a.streams:  # line up the two functions' record accesses alone, in order
            _, dfacts = follow(dst, d, {t: {} for t in set(ptr_globals.values())},
                               args=[t if t in dtypes else None for t in proto_types(src.funcs[s][3])[1]],
                               ptr_globals=ptr_globals)

            def stream(words, fs, keep):
                out = []
                for k, (acc, _) in enumerate(fs):
                    if acc and keep(acc[0]):
                        op = words[k] >> 26
                        size = (LOADS.get(op) or STORES.get(op) or (0, ""))[0]
                        out.append(((acc[0], acc[2], size, op in (0x31, 0x39)), acc[1], k))
                return out
            ss = stream(sw, facts, lambda t: t in dtypes)
            ds = stream(dw, dfacts, lambda t: True)
            for blk in difflib.SequenceMatcher(None, [x[0] for x in ss], [x[0] for x in ds], autojunk=False).get_matching_blocks():
                if blk.size < a.streams:
                    continue
                for k in range(blk.size):
                    x, y = ss[blk.a + k], ds[blk.b + k]
                    lined += 1
                    w = dw[y[2]]
                    width = (LOADS.get(w >> 26) or STORES.get(w >> 26) or (0, "addr"))[1]
                    fvotes[(x[0][0], x[1])][(y[1], width)] += 1
                    mvotes[(x[0][0], x[1])]["streams"][y[1]] += 1
        for loose in ([False, True] if a.loose else [False]):  # --loose: both line-ups, each votes
            si, di = list(range(len(sw))), list(range(len(dw)))
            if loose:  # registers free, upper halves of addresses left out
                si = [i for i in si if sw[i] >> 26 != 0x0F]
                di = [j for j in di if dw[j] >> 26 != 0x0F]
                sk, dk = [loose_shape(sw[i]) for i in si], [loose_shape(dw[j]) for j in di]
            for blk in difflib.SequenceMatcher(None, sk, dk, autojunk=False).get_matching_blocks():
                if blk.size < (6 if loose else 4):
                    continue
                for k in range(blk.size):
                    i, j = si[blk.a + k], di[blk.b + k]
                    lined += 1
                    acc, g = facts[i]
                    w = dw[j]
                    op = w >> 26
                    if acc and j in dglob and (op in LOADS or op in STORES):
                        if acc[0] in a.ctx_globals:  # a context field the destination keeps in a global
                            cvotes[(acc[0], acc[1])][dglob[j]] += 1
                    elif acc:
                        width = (LOADS.get(op) or STORES.get(op) or (0, "addr"))[1]
                        fvotes[(acc[0], acc[1])][(s16(w & 0xFFFF), width)] += 1
                        mvotes[(acc[0], acc[1])]["loose" if loose else "exact"][s16(w & 0xFFFF)] += 1
                    if g is not None and j in dglob and g >= 0x80040000:
                        gvotes[g][dglob[j]] += 1
    os.makedirs(a.out, exist_ok=True)
    with open(os.path.join(a.out, "fields.tsv"), "w", encoding="utf-8", newline="\n") as f:
        f.write("struct\tfield\tsrc_off\tdst_off\twidths\tvotes\ttotal\trunner_up\tmethods\n")
        for (st, off), c in sorted(fvotes.items()):
            by_off = collections.Counter()
            widths = collections.defaultdict(collections.Counter)
            for (o, wd), n in c.items():
                by_off[o] += n
                widths[o][wd] += n
            top = by_off.most_common(2)
            # the field an offset falls in (arrays and sub-structs cover a range)
            fname = names.get((st, off), "")
            if not fname:
                for fl in parsed.get(st, {"fields": []})["fields"]:
                    if fl["off"] <= off < fl["off"] + fl["size"]:
                        fname = "%s+%d" % (fl["name"], off - fl["off"])
            f.write("%s\t%s\t0x%X\t0x%X\t%s\t%d\t%d\t%s\t%s\n" % (
                st, fname, off, top[0][0] & 0xFFFF if top[0][0] < 0 else top[0][0],
                ",".join("%s:%d" % kv for kv in widths[top[0][0]].most_common()), top[0][1], sum(by_off.values()),
                "0x%X:%d" % (top[1][0] & 0xFFFF, top[1][1]) if len(top) > 1 else "",
                " ".join("%s:0x%X/%d" % (m, mc.most_common(1)[0][0] & 0xFFFF, mc.most_common(1)[0][1])
                         for m, mc in sorted(mvotes[(st, off)].items()))))
    with open(os.path.join(a.out, "globals.tsv"), "w", encoding="utf-8", newline="\n") as f:
        f.write("src_addr\tname\tdst_addr\tvotes\ttotal\trunner_up\n")
        for g, c in sorted(gvotes.items()):
            top = c.most_common(2)
            f.write("0x%08X\t%s\t0x%08X\t%d\t%d\t%s\n" % (
                g, src.data.get(g, ""), top[0][0], top[0][1], sum(c.values()),
                "0x%08X:%d" % top[1] if len(top) > 1 else ""))
    if a.ctx_globals:
        with open(os.path.join(a.out, "ctx_globals.tsv"), "w", encoding="utf-8", newline="\n") as f:
            f.write("struct\tfield\tsrc_off\tdst_addr\tvotes\ttotal\trunner_up\n")
            for (st, off), c in sorted(cvotes.items()):
                top = c.most_common(2)
                f.write("%s\t%s\t0x%X\t0x%08X\t%d\t%d\t%s\n" % (
                    st, names.get((st, off), ""), off, top[0][0], top[0][1], sum(c.values()),
                    "0x%08X:%d" % top[1] if len(top) > 1 else ""))
    print("pairs %d, instructions lined up %d, fields with votes %d, globals with votes %d, context fields %d" % (
        used, lined, len(fvotes), len(gvotes), len(cvotes)))


if __name__ == "__main__":
    main()
