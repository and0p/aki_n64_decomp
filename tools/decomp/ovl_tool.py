"""Disassembly, pseudocode and decomp groups for No Mercy's other overlays (ovl_a, ovl_b, ovl_c, ovl_d).

    py tools/decomp/ovl_tool.py --overlay c dis ADDR|NAME [...] [--out DIR]   disassemble functions
    py tools/decomp/ovl_tool.py --overlay c code ADDR|NAME [...]              IDA pseudocode (a hint only)
    py tools/decomp/ovl_tool.py --overlay c list                              the overlay's functions
    py tools/decomp/ovl_tool.py --overlay c groups OUT_DIR [--bytes 5200]     decomp groups + their asm

The overlays share address ranges (ovl_a and ovl_e start at 0x800D9960; ovl_b, ovl_c and ovl_d at
0x80106760), so each has its own flat image and IDA export in _local/ida_nomercy_<x>/ (built by
`py tools/ida/nomercy_build_idb.py --overlay x`: main, ovl_a in the first slot, the overlay in the
second). mips_dis.py and hr_draft.py read the match overlay's (ovl_e) and must not be used for these:
they would name ovl_e's functions and globals at the same addresses. Here main-segment addresses get
the symbol index's names; overlay addresses get the export's (IDA's sub_... shown as func_800XXXXX).
"""
import argparse
import json
import os
import re
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mips_dis  # noqa: E402

OVL_LO = 0x800D9960
# text ranges per overlay build: {overlay: [(piece, lo, hi)]}
TEXT = {
    "a": [("a", 0x800D9960, 0x800F2940)],
    "b": [("a", 0x800D9960, 0x800F2940), ("b", 0x80106760, 0x8011EBD0)],
    "c": [("a", 0x800D9960, 0x800F2940), ("c", 0x80106760, 0x80147EE0)],
    "d": [("a", 0x800D9960, 0x800F2940), ("d", 0x80106760, 0x801470B0)],
}


def clean(name):
    m = re.match(r"sub_(?:FFFFFFFF)?([0-9A-Fa-f]{8})$", name or "")
    return "func_" + m.group(1).upper() if m else name


class OvlNamer(mips_dis.Namer):
    """Names for one overlay build: the symbol index below the overlays, the export above."""

    def __init__(self, overlay):
        super().__init__()
        d = os.path.join(REPO, "_local", "ida_nomercy_" + overlay)
        self.image = os.path.join(d, "nomercy_ovl_%s.bin" % overlay)
        with open(os.path.join(d, "export.json"), encoding="utf-8") as f:
            ex = json.load(f)
        self.funcs = {}
        for fn in ex["funcs"]:
            a = int(str(fn["addr"]), 0) & 0xFFFFFFFF
            self.funcs[a] = dict(fn, addr=a, name=clean(fn["name"]))
        self.by_name = {f["name"]: f for f in self.funcs.values()}
        self.piece = TEXT[overlay]

    def in_text(self, a, piece=None):
        return any(lo <= a < hi and (piece is None or p == piece) for p, lo, hi in self.piece)

    def name(self, a):
        if a < OVL_LO:
            return super().name(a)
        f = self.funcs.get(a)
        return f["name"] if f else None

    def near(self, a):
        return super().near(a) if a < OVL_LO else self.name(a)

    def func(self, key):
        f = self.by_name.get(key)
        if f is None:
            try:
                f = self.funcs.get(int(key, 0) & 0xFFFFFFFF)
            except ValueError:
                f = None
        if f is None:
            m = re.match(r"func_([0-9A-Fa-f]{8})$", key)
            f = self.funcs.get(int(m.group(1), 16)) if m else None
        if f is None:
            raise SystemExit("not a function in this overlay build: %s" % key)
        return f["addr"], f["name"], f["size"]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--overlay", required=True, choices=sorted(TEXT))
    ap.add_argument("cmd", choices=("dis", "code", "list", "groups"))
    ap.add_argument("args", nargs="*")
    ap.add_argument("--out")
    ap.add_argument("--bytes", type=int, default=5200)
    ap.add_argument("--piece", help="only this piece's functions (list / groups): a, or the overlay's own letter")
    a = ap.parse_args()
    namer = OvlNamer(a.overlay)
    img = mips_dis.Image(namer.image)
    piece = a.piece or a.overlay
    own = sorted((f for f in namer.funcs.values() if namer.in_text(f["addr"], piece) and f["size"] > 0),
                 key=lambda f: f["addr"])
    if a.cmd == "dis":
        for key in a.args:
            name, addr, text = mips_dis.function(img, namer, key)
            if a.out:
                os.makedirs(a.out, exist_ok=True)
                with open(os.path.join(a.out, "%08X_%s.s" % (addr, name)), "w") as f:
                    f.write(text)
            else:
                print(text)
    elif a.cmd == "code":
        for key in a.args:
            addr, name, _ = namer.func(key)
            print("// %s 0x%08X\n%s\n" % (name, addr, namer.funcs[addr].get("pseudocode") or "(no pseudocode)"))
    elif a.cmd == "list":
        for f in own:
            print("%08X %-40s %d" % (f["addr"], f["name"], f["size"]))
        print("%d functions, %d bytes" % (len(own), sum(f["size"] for f in own)))
    elif a.cmd == "groups":
        out = a.args[0]
        asm = os.path.join(out, "asm_ovl" + piece)
        os.makedirs(asm, exist_ok=True)
        os.makedirs(os.path.join(out, "groups"), exist_ok=True)
        groups, cur, n = [], [], 0
        for f in own:
            if cur and n + f["size"] > a.bytes:
                groups.append(cur)
                cur, n = [], 0
            cur.append(f)
            n += f["size"]
        if cur:
            groups.append(cur)
        ids = []
        for k, g in enumerate(groups):
            gid = "ovl%s_%02d" % (piece, k + 1)
            rows = []
            for f in g:
                name, addr, text = mips_dis.function(img, namer, "0x%08X" % f["addr"])
                fn = "%08X_%s.s" % (addr, name)
                with open(os.path.join(asm, fn), "w") as fp:
                    fp.write(text)
                rows.append({"name": name, "addr": "0x%08X" % addr, "size": f["size"], "asm": "asm_ovl%s/%s" % (piece, fn)})
            with open(os.path.join(out, "groups", gid + ".json"), "w") as fp:
                json.dump({"group": gid, "overlay": a.overlay, "piece": piece, "funcs": rows}, fp, indent=1)
            ids.append(gid)
        print(json.dumps(ids))
        print("%d groups, %d functions, %d bytes" % (len(groups), len(own), sum(f["size"] for f in own)))


if __name__ == "__main__":
    main()
