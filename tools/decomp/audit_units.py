"""Split the No Mercy decomp into audit units for parallel static review, and write their packets.

    py tools/decomp/audit_units.py OUT_DIR [--lines 400] [--files nm_ladder.cpp ...] [--game vpw2|revenge|worldtour|wm2000]

For each games/nomercy/src/*.cpp it finds the functions tagged `// N64 0x...`, cuts the file at tag
boundaries into units of about --lines lines (a longer function is a unit of its own), and writes
  OUT_DIR/units.json            [{id, file, start, end, funcs}] (the short list an orchestrator needs)
  OUT_DIR/units/<id>.json       the unit with each function's name, address, C line range and asm file
  OUT_DIR/asm/<ADDR>_<name>.s   the original's disassembly of every tagged function (mips_dis.py)
Nothing here runs the game: the asm comes from the flat image the IDA build writes.
--game picks another tree and image: games/<game>/src/ (games/worldtour/src for wcw) and mips_dis.py --game <game> (default nomercy).
"""
import argparse
import glob
import json
import os
import re
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(REPO, "tools", "sym"))
from games import prefixes, src_dir  # noqa: E402

SRC = os.path.join(REPO, "games", "nomercy", "src")
TAG = re.compile(r"^// N64 0x([0-9A-Fa-f]{8})")
NAME = re.compile(r"([A-Za-z_][A-Za-z0-9_]*)\s*\(")


def tagged(path):
    """[(tag line (1-based), addr, name)] for one file, plus its line count."""
    lines = open(path, encoding="utf8").read().splitlines()
    out = []
    for i, line in enumerate(lines):
        m = TAG.match(line)
        if not m:
            continue
        name = "?"
        for nxt in lines[i + 1:i + 40]:
            if nxt.startswith("//") or not nxt.strip():
                continue
            n = NAME.search(nxt)
            if n:
                name = n.group(1)
            break
        out.append((i + 1, int(m.group(1), 16), name))
    return out, len(lines)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out")
    ap.add_argument("--lines", type=int, default=400)
    ap.add_argument("--files", nargs="*")
    ap.add_argument("--game", default="nomercy")
    a = ap.parse_args()
    src = os.path.join(REPO, src_dir(a.game))
    os.makedirs(os.path.join(a.out, "units"), exist_ok=True)
    os.makedirs(os.path.join(a.out, "asm"), exist_ok=True)
    os.makedirs(os.path.join(a.out, "out"), exist_ok=True)
    files = sorted(glob.glob(os.path.join(src, "*.cpp")))
    if a.files:
        files = [f for f in files if os.path.basename(f) in a.files]
    units, addrs = [], []
    for path in files:
        funcs, total = tagged(path)
        if not funcs:
            continue
        base = os.path.basename(path)
        stem = base[3:-4] if base[:3] in prefixes() else base[:-4]
        # each function runs from its tag to the line before the next tag
        spans = []
        for k, (line, addr, name) in enumerate(funcs):
            end = funcs[k + 1][0] - 1 if k + 1 < len(funcs) else total
            spans.append({"name": name, "addr": "0x%08X" % addr, "start": line, "end": end,
                          "asm": "asm/%08X_%s.s" % (addr, name)})
            addrs.append(addr)
        cur, n = [], 0
        groups = []
        for s in spans:
            size = s["end"] - s["start"] + 1
            if cur and n + size > a.lines:
                groups.append(cur)
                cur, n = [], 0
            cur.append(s)
            n += size
        if cur:
            groups.append(cur)
        for k, g in enumerate(groups):
            uid = "%s_%02d" % (stem, k + 1)
            unit = {"id": uid, "file": "%s/%s" % (src_dir(a.game), base), "start": g[0]["start"], "end": g[-1]["end"],
                    "preamble_end": funcs[0][0] - 1, "funcs": g}
            json.dump(unit, open(os.path.join(a.out, "units", uid + ".json"), "w"), indent=1)
            units.append({"id": uid, "file": unit["file"], "start": unit["start"], "end": unit["end"],
                          "funcs": len(g)})
    json.dump(units, open(os.path.join(a.out, "units.json"), "w"), indent=1)
    # the disassembly, in batches (command-line length)
    uniq = sorted(set(addrs))
    for k in range(0, len(uniq), 100):
        subprocess.run([sys.executable, os.path.join(REPO, "tools", "decomp", "mips_dis.py"), "--game", a.game, "--out",
                        os.path.join(a.out, "asm")] + ["0x%08X" % x for x in uniq[k:k + 100]],
                       check=True, cwd=REPO, stdout=subprocess.DEVNULL)
    have = {f.split("_")[0] for f in os.listdir(os.path.join(a.out, "asm"))}
    missing = ["0x%08X" % x for x in uniq if "%08X" % x not in have]
    # the asm file is named by the symbol's name, which can differ from the C name: point at what exists
    by_addr = {f.split("_")[0]: f for f in os.listdir(os.path.join(a.out, "asm"))}
    for u in units:
        p = os.path.join(a.out, "units", u["id"] + ".json")
        unit = json.load(open(p))
        for f in unit["funcs"]:
            f["asm"] = "asm/" + by_addr.get(f["addr"][2:], "MISSING")
        json.dump(unit, open(p, "w"), indent=1)
    print("%d units, %d functions, %d asm files, %d without asm %s" %
          (len(units), len(addrs), len(have), len(missing), missing[:10]))


if __name__ == "__main__":
    main()
