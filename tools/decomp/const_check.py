#!/usr/bin/env python3
"""Constants: each decompiled function's literals against the constants in the original's machine code.

A wrong float (73.539 for 73.5), a neighbouring table (0x8014D1F8 for 0x8014D208), an address with a
wrong digit (0x80046264 for 0x80076264) or the wrong enum (state::Strike 0x22 where the code compares
with 8) all leave a constant in the decomp that the original function never uses. Per `// N64 0x...`
function, the binary side is every constant the function (and the functions it calls, since the decomp
sometimes folds a helper in) builds:

  - floats: lui (+ ori) moved into an FPU register, and lwc1 / ldc1 from a constant address;
  - addresses: lui + addiu / ori, and lui + a load / store offset, inside the data range;
  - integers: every immediate (li, addiu, andi, ori, xori, slti, load / store offsets), and the
    shifted, negated and complemented forms the compiler emits for the same value.

The decomp side is the function's body: float literals, 0x80xxxxxx literals and the A_ names defined in
games/nomercy/src, and state:: / ai_mode:: names. A decomp constant the binary side never builds is reported:

  j. float     a float literal the original does not load (a wrong digit, a rounded constant)
  j. address   an address the original does not touch (none from 12 bytes below to 3 above: a field of a
               record whose base the code builds, or a byte of a word; further above for an array of
               records or a variable offset, see const_terms)
  j. enum      a state / AI mode id the original does not use

    py tools/decomp/const_check.py [--detail]

static_checks.py imports check() for its category j (baselined like the others).
"""
import glob
import math
import os
import re
import struct
import sys
from collections import defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import static_checks as sc  # noqa: E402

DATA_LO, DATA_HI = 0x80040000, 0x80400000  # constant addresses worth comparing (code and data above main's text)
LOADS = {32: 1, 33: 2, 35: 4, 36: 1, 37: 2, 40: 1, 41: 2, 43: 4, 49: 4, 53: 8, 57: 4, 61: 8}  # lb..sw, lwc1, ldc1, swc1, sdc1


def f32(bits):
    return struct.unpack(">f", struct.pack(">I", bits & 0xFFFFFFFF))[0]


def f64(hi, lo):
    return struct.unpack(">d", struct.pack(">II", hi, lo))[0]


def binary_constants(img, start, end):
    """({floats}, {addresses}, {integers}, {callees}) built by the function at [start, end)."""
    floats, addrs, ints, callees = set(), set(), set(), set()
    hi = {}  # register -> value built by lui (+ ori / addiu)
    bias = {}  # register -> x after addiu r, s, -x (a switch's lowest case)
    n = len(img.data)
    for pc in range(start, end, 4):
        w = img.u32(pc)
        op, rs, rt, rd, fn = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31, w & 63
        imm, simm = w & 0xFFFF, sc.sx(w & 0xFFFF)
        if op == 3:
            callees.add((pc & 0xF0000000) | ((w & 0x3FFFFFF) << 2))
            continue
        if op == 15:  # lui
            hi[rt] = imm << 16
            floats.add(f32(imm << 16))
            continue
        if op == 13 and rs in hi:  # ori on a lui: a 32-bit constant (a float's low half, or an address)
            v = hi[rs] | imm
            hi[rt] = v
            floats.add(f32(v))
            addrs.add(v)
            ints.add(v)
            continue
        if op == 9 and rs in hi:  # addiu on a lui: an address (or a large integer)
            v = (hi[rs] + simm) & 0xFFFFFFFF
            hi[rt] = v
            addrs.add(v)
            ints.add(v)
            continue
        if op in LOADS:
            ints.add(simm)
            if rs in hi:
                a = (hi[rs] + simm) & 0xFFFFFFFF
                addrs.add(a)
                if op in (49, 53) and 0 <= a - sc.BASE < n - 8:  # lwc1 / ldc1 of a constant
                    x, y = struct.unpack_from(">II", img.data, a - sc.BASE)
                    floats.add(f32(x) if op == 49 else f64(x, y))
            if op in (32, 33, 35, 36, 37, 49, 53) and rt in hi and op not in (49, 53):
                del hi[rt]
            continue
        if op == 0 and fn == 0x21 and (rs in hi) != (rt in hi):  # addu of an index to a lui: a table's base
            hi[rd] = hi[rs] if rs in hi else hi[rt]
            continue
        if op == 17 and rs == 4 and rt in hi:  # mtc1 of a built constant
            floats.add(f32(hi[rt]))
            continue
        if op in (8, 9, 10, 11, 12, 13, 14):  # addi(u) / slti(u) / andi / ori / xori with any base
            ints.add(imm if op in (12, 13, 14) else simm)
        if op in (10, 11):  # x < n is also x <= n - 1
            ints.add(simm - 1 if op == 10 else imm - 1)
        if op == 11 and 0 < imm <= 256:  # sltiu: a range check or a jump table's bound, from a bias or 0
            b = bias.get(rs, 0)
            ints.update(range(b, b + imm))
        if op == 9 and rs != 0 and simm < 0:
            bias[rt] = -simm
        elif op == 0 and fn == 0x21 and rt == 0 and rs in bias:  # move
            bias[rd] = bias[rs]
        if op == 0 and fn in (0, 2, 3) and rs == 0:  # shifts by constants: a multiply / divide by 2^n
            ints.add(1 << ((w >> 6) & 31))
        # a write to a register ends what lui built in it
        d = sc.decode(w, pc)
        if d[0] in ("set", "clobber") and d[1] in hi and not (op == 9 and rs in hi):
            del hi[d[1]]
    ints |= {(-x) & 0xFFFFFFFF for x in list(ints)} | {(~x) & 0xFFFF for x in list(ints)}
    return floats, addrs, ints, callees


def port_names():
    """{A_NAME or kName: value} for the 0x8... constants named in games/nomercy/src (enums and constexprs)."""
    out = {}
    for path in glob.glob(os.path.join(sc.SRC, "*.cpp")) + glob.glob(os.path.join(sc.SRC, "*.h")):
        for m in re.finditer(r"\b((?:A|k)_?[A-Z][A-Za-z0-9_]*)\s*=\s*(0x8[0-9A-Fa-f]{7})u?\b",
                             open(path, encoding="utf-8").read()):
            out.setdefault(m.group(1), int(m.group(2), 16))
    return out


FLOAT = re.compile(r"(?<![\w.])(\d+\.\d*(?:[eE][+-]?\d+)?|\d+[eE][+-]?\d+)(f?)(?![\w.])")
HEX = re.compile(r"\b0x(8[0-9A-Fa-f]{7})u?\b")
ENUM = re.compile(r"\b(state|ai_mode)::([A-Za-z_]\w*)")


NUM = r"(?:0x[0-9A-Fa-f]+|\d+)[uU]?"


def const_terms(body, i):
    """(constant, reach) of `base + ...` after position i. The constant is the sum of the terms that are a
    number or a product of numbers (0x8008FA70 + 1096u * slot + 2u * 232u gives 464). The reach is how far
    above base + constant the original's own constant may lie: 3 for a plain address or a small stride
    (an angle table indexed by 2 or 4 must be the very table), 8 strides for a record array (stride 32 or
    more, whose fields the compiler folds into the base), 0x1000 for a bare variable offset."""
    depth, j = 0, i
    while j < len(body):
        c = body[j]
        if c in "([":
            depth += 1
        elif c in ")]":
            if depth == 0:
                break
            depth -= 1
        elif c in ",;?:" and depth == 0:
            break
        j += 1
    expr = body[i:j].strip()
    if not expr.startswith("+"):
        return 0, 3
    total, reach = 0, 3
    for term in expr[1:].split("+"):
        term = term.strip()
        if re.fullmatch(NUM + r"(?:\s*\*\s*" + NUM + r")*", term):
            v = 1
            for n in re.findall(NUM, term):
                v *= int(n.rstrip("uU"), 0)
            total += v
            continue
        k = re.match(r"\(?\s*(" + NUM + r")\s*\*", term)
        if k:
            stride = int(k.group(1).rstrip("uU"), 0)
            if stride >= 32:
                reach = max(reach, 8 * stride)
        else:
            reach = max(reach, 0x1000)
    return total, reach


def port_constants(body, names, enums):
    """({floats}, {address: spelling}, {(kind, name): value}) used in a decomp function body."""
    floats = {}
    # a literal quotient (1.0 / 6.0) is one constant to the compiler
    for m in re.finditer(r"(?<![\w.])(\d+\.\d*)f?\s*/\s*(\d+\.\d*)f?(?![\w.])", body):
        floats.setdefault(float(m.group(1)) / float(m.group(2)), m.group(0))
    body = re.sub(r"(?<![\w.])(\d+\.\d*)f?\s*/\s*(\d+\.\d*)f?(?![\w.])", " ", body)
    for m in FLOAT.finditer(body):
        floats.setdefault(float(m.group(1)), m.group(0))
    addrs = {}
    for m in HEX.finditer(body):
        if re.search(r"-\s*\(?\s*$", body[max(0, m.start() - 4):m.start()]):
            continue  # (p - 0x80159990) / 856: a pointer turned into an index, not an access
        c, reach = const_terms(body, m.end())
        addrs.setdefault(int(m.group(1), 16) + c, (m.group(0), reach))
    for m in re.finditer(r"\b([A-Za-z_]\w*)\b", body):
        if m.group(1) in names:
            c, reach = const_terms(body, m.end())
            addrs.setdefault(names[m.group(1)] + c, (m.group(1), reach))
    ens = {}
    for m in ENUM.finditer(body):
        v = enums[m.group(1)].get(m.group(2))
        if v is not None:
            ens[(m.group(1), m.group(2))] = v
    return floats, addrs, ens


def same_float(x, fs):
    for y in fs:
        if isinstance(y, float) and not math.isnan(y) and (abs(x) == abs(y) or
                                                           abs(abs(x) - abs(y)) <= 1e-6 * max(abs(x), abs(y))):
            return True
    return False


def check(img, regions, syms):
    """{category key: [lines]} for static_checks.py's report."""
    names = port_names()
    enums = {"state": sc.load_enum("nm_state_ids.h"), "ai_mode": sc.load_enum("nm_ai_mode_ids.h")}
    cache = {}

    def consts(a):
        if a not in cache:
            e = regions.get(a)
            cache[a] = binary_constants(img, a, e) if e and e > a else (set(), set(), set(), set())
        return cache[a]

    found = defaultdict(list)
    seen = set()
    for f, name, addr, body in sc.port_functions():
        if not addr or addr in seen or addr not in regions:
            continue
        seen.add(addr)
        fl, ad, it, calls = consts(addr)
        fl, ad, it = set(fl), set(ad), set(it)
        for c in calls:  # one level of callees: the decomp folds small helpers in
            cf, ca, ci, _ = consts(c)
            fl |= cf
            ad |= ca
            it |= ci
        pf, pa, pe = port_constants(body, names, enums)
        where = "%08X %s (%s)" % (addr, name, f)
        for x, spelled in sorted(pf.items()):
            if x in (0.0, 1.0, 0.5, 2.0, -1.0) or same_float(x, fl):
                continue
            found["j. float"].append("%s: %s, not a constant the original loads" % (where, spelled))
        for x, (spelled, reach) in sorted(pa.items()):
            if not DATA_LO <= x < DATA_HI or x in syms:  # a function address is a call, checked elsewhere
                continue
            if any(x - 12 <= b <= x + reach for b in ad):  # a field of a vector or record whose base the code builds
                continue
            found["j. address"].append("%s: %s (0x%08X), not an address the original touches" % (where, spelled, x))
        for (kind, nm), v in sorted(pe.items()):
            if v in (0, 1) or (v & 0xFFFFFFFF) in it or v in it:
                continue
            found["j. enum"].append("%s: %s::%s (0x%X), not a value the original uses" % (where, kind, nm, v))
    return found


def main():
    import argparse
    import json
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--detail", action="store_true")
    ap.parse_args()
    img = sc.Image()
    regions, _ = sc.true_regions(img, json.load(open(sc.EXPORT))["funcs"])
    found = check(img, regions, sc.load_symbols())
    for k in sorted(found):
        print("%s: %d" % (k, len(found[k])))
        for line in found[k]:
            print("  " + line)


if __name__ == "__main__":
    main()
