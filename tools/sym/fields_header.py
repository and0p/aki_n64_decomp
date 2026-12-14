"""Draft a struct for a game's types.h from the offsets map_fields.py voted for.

    py tools/sym/fields_header.py FIELDS.tsv --src nomercy --struct Wrestler --size 0x3B0 [--min-votes 2] [--share 0.75]

FIELDS.tsv is map_fields.py's fields.tsv. A source field goes in when its top destination offset has at least
--min-votes votes and --share of all its votes (entries for an offset inside a field, `pos+8`, only count as
support). Fields that would overlap are placed by votes, the larger first; the rest are listed after the struct
as a comment, with fields below the threshold, for checking by hand. The type is the source field's when the
widths agree, else the width the destination used. Names and the meaning are the source game's; every comment
says so, with the vote counts. Gaps become `u8 _unkXX[n]`. Prints the struct; nothing is written.
"""
import argparse
import csv
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(REPO, "tools", "decomp"))
import symdb  # noqa: E402
import fields as trace_fields  # noqa: E402
from games import title  # noqa: E402

WIDTH = {"8": (1, "u8"), "u8": (1, "u8"), "s8": (1, "s8"), "16": (2, "u16"), "u16": (2, "u16"), "s16": (2, "s16"),
         "32": (4, "u32"), "s32": (4, "s32"), "f32": (4, "f32"), "64": (8, None), "s64": (8, None)}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("tsv")
    ap.add_argument("--src", required=True)
    ap.add_argument("--struct", required=True)
    ap.add_argument("--size", required=True, type=lambda x: int(x, 0))
    ap.add_argument("--min-votes", type=int, default=2)
    ap.add_argument("--share", type=float, default=0.75)
    a = ap.parse_args()
    st = title(a.src)
    lay = trace_fields.parse_types(symdb.Symbols(a.src).types_c)[a.struct]
    sfield = {f["name"]: f for f in lay["fields"]}
    rows = [r for r in csv.DictReader(open(a.tsv, encoding="utf-8"), delimiter="\t") if r["struct"] == a.struct]
    picked, weak = [], []
    for r in rows:
        name = r["field"]
        if "+" in name or name not in sfield:
            continue
        f = sfield[name]
        off, votes, total = int(r["dst_off"], 16), int(r["votes"]), int(r["total"])
        widths = [w.split(":")[0] for w in r["widths"].split(",") if w]
        wd = next((w for w in widths if w in WIDTH), None)
        if f["type"] in ("u8", "s8", "u16", "s16", "u32", "s32", "f32") or f["type"].startswith("ptr:"):
            size, ctype = f["size"] // f["count"], f["type"] if not f["type"].startswith("ptr:") else "u32"
            if wd and WIDTH[wd][0] != size and WIDTH[wd][1]:
                note = " (%s there)" % ctype
                size, ctype = WIDTH[wd]
            else:
                note = ""
            dims = "".join("[%d]" % d for d in f["dims"])
            size *= f["count"]
        else:  # a struct or array of them: keep it whole
            size, ctype, note = f["size"], "struct " + f["type"], ""
            dims = "".join("[%d]" % d for d in f["dims"])
        item = dict(name=name, off=off, size=size, ctype=ctype, dims=dims, votes=votes, total=total,
                    comment="%s's %s (+0x%X there)%s; %d of %d votes (%s)" % (st, name, f["off"], note, votes, total, r.get("methods", "")))
        if votes >= a.min_votes and votes / total >= a.share and off + size <= a.size:
            picked.append(item)
        else:
            weak.append(item)
    placed, clash = [], []
    for it in sorted(picked, key=lambda x: -x["votes"]):
        if any(it["off"] < p["off"] + p["size"] and p["off"] < it["off"] + it["size"] for p in placed):
            clash.append(it)
        else:
            placed.append(it)
    placed.sort(key=lambda x: x["off"])
    out = ["struct %s {" % a.struct]
    pos = 0
    for it in placed:
        if it["off"] > pos:
            out.append("    u8   _unk%02X[0x%X];" % (pos, it["off"] - pos))
        out.append("    %-4s %s;%s/* +0x%02X: %s */" % (it["ctype"], it["name"] + it["dims"], " " * max(1, 22 - len(it["name"] + it["dims"])),
                                                     it["off"], it["comment"]))
        pos = it["off"] + it["size"]
    if pos < a.size:
        out.append("    u8   _unk%02X[0x%X];" % (pos, a.size - pos))
    out.append("};")
    out.append("/* Not placed (overlap with a field with more votes, or below %d votes / %d%%): check by hand." % (a.min_votes, a.share * 100))
    for it in sorted(clash + weak, key=lambda x: x["off"]):
        out.append(" *   +0x%02X %s: %s" % (it["off"], it["name"], it["comment"]))
    out.append(" */")
    print("\n".join(out))


if __name__ == "__main__":
    main()
