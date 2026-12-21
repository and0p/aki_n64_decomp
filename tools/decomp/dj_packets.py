#!/usr/bin/env python3
"""Write the review packets of the dynamic annotation pass: per batched function, what the repo claims
about it beside what the machine code says and what real calls of it did.

    py tools/decomp/dj_packets.py BATCH [BATCH ...] [--game nomercy] [--max-runs 60]

Reads batches.json (dj_batches.py), blocks.json and evidence/ (dj_evidence.py) in _local/annot/<id>/, the
symbol files, the C++ tree and mips_dis.py's image. Writes _local/annot/<id>/packets/<batch>/:
  NN_<name>.md    the [[func]] entry; the C++ from its `// N64` tag to the next; the disassembly with each
                  block marked [evidence] (a recorded call ran it), [run] (a match ran it, no call recorded)
                  or [NEVER RUN]; the recorded calls
  index.md        the functions in order, with their packet, blocks and calls
In a call, reads and writes include those of the functions it called (its stack left out); reads of
unnamed addresses are only counted, and past --max-runs the rest are too.
"""
import argparse
import collections
import glob
import json
import os
import re
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(ROOT, "tools", "sym"))
import mips_dis  # noqa: E402
from games import src_dir, symbols_dir  # noqa: E402

TAG = re.compile(r"^// N64 0x([0-9A-Fa-f]{8})")


def sources(game):
    """{address: (repo path, first line, text)}, from each `// N64` tag to the next."""
    out = {}
    base = os.path.join(ROOT, src_dir(game))
    for path in sorted(glob.glob(os.path.join(base, "*.cpp"))):
        if re.match(r"[a-z]+_ovl[a-d]_", os.path.basename(path)):
            continue    # another overlay's code, at the match overlay's addresses
        lines = open(path, encoding="utf8").read().splitlines()
        tags = [(i, int(m.group(1), 16)) for i, m in ((i, TAG.match(l)) for i, l in enumerate(lines)) if m]
        for k, (i, addr) in enumerate(tags):
            end = tags[k + 1][0] if k + 1 < len(tags) else len(lines)
            body = "\n".join(f"{n + 1:5}  {lines[n]}" for n in range(i, end)).rstrip()
            out.setdefault(addr, (os.path.relpath(path, ROOT), i + 1, body))
    return out


def entries(game):
    """{address: (repo path, line, the [[func]] entry's text)}."""
    out = {}
    for path in sorted(glob.glob(os.path.join(ROOT, symbols_dir(game), "*.toml"))):
        lines = open(path, encoding="utf8").read().splitlines()
        heads = [i for i, l in enumerate(lines) if l.startswith("[[")] + [len(lines)]
        for a, b in zip(heads, heads[1:]):
            if lines[a] != "[[func]]":
                continue
            text = "\n".join(lines[a:b]).rstrip()
            m = re.search(r"^addr\s*=\s*(0x[0-9A-Fa-f]+)", text, re.M)
            if m:
                out[int(m.group(1), 16)] = (os.path.relpath(path, ROOT), a + 1, text)
    return out


def fmt_runs(runs, total, cap, named_only):
    shown = [r for r in runs if r["name"]] if named_only else runs
    unnamed = len(runs) - len(shown)
    text = ", ".join(f"{r['name'] or r['addr']}={r['hex']}" for r in shown[:cap]) or "none"
    more = len(shown) - cap
    notes = ([f"{more} more"] if more > 0 else []) + ([f"{unnamed} unnamed"] if unnamed else [])
    return text + (f" (+ {', '.join(notes)})" if notes else "")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("batches", nargs="+")
    ap.add_argument("--game", default="nomercy")
    ap.add_argument("--max-runs", type=int, default=60)
    a = ap.parse_args()
    annot = os.path.join(ROOT, "_local", "annot", a.game)
    batches = {b["id"]: b for b in json.load(open(os.path.join(annot, "batches.json")))}
    unknown = [b for b in a.batches if b not in batches]
    if unknown:
        sys.exit(f"no batch {', '.join(unknown)} in batches.json")
    cover = json.load(open(os.path.join(annot, "evidence", "coverage.json")))
    blocks = json.load(open(os.path.join(annot, "blocks.json")))
    calls = collections.defaultdict(list)
    for line in open(os.path.join(annot, "evidence", "calls.jsonl")):
        c = json.loads(line)
        calls[c["fn"]].append(c)
    src, ent = sources(a.game), entries(a.game)
    img, namer = mips_dis.Image(mips_dis.image_path(a.game)), mips_dis.Namer(a.game)
    # The sym index has sizes only where an IDA export was read into it: take them from the blocks.
    namer.func = lambda key: (int(key, 16), cover[key]["name"], int(blocks[key]["size"]))
    for bid in a.batches:
        out = os.path.join(annot, "packets", bid)
        shutil.rmtree(out, ignore_errors=True)
        os.makedirs(out)
        index = [f"# {bid}: {batches[bid]['class']}, {batches[bid]['key']}", ""]
        for n, r in enumerate(batches[bid]["functions"], 1):
            key = r["addr"][2:].upper()
            addr = int(key, 16)
            cv = cover[key]
            never, missed = set(cv["static_only"]), set(cv["missed"])
            t = [f"# {cv['name']} 0x{key}", ""]
            t.append(f"Blocks: {cv['blocks']}, run in a match {cv['blocks_run']}, with evidence "
                     f"{cv['blocks_evidence']}. Calls recorded: {len(calls[key])}.")
            if addr in ent:
                t += ["", f"## Symbol entry ({ent[addr][0]}:{ent[addr][1]})", "", "```toml", ent[addr][2], "```"]
            if addr in src:
                t += ["", f"## C++ ({src[addr][0]}:{src[addr][1]})", "", "```cpp", src[addr][2], "```"]
            t += ["", "## Machine code", "", "```"]
            leaders = {f"{b[0]:08X}" for b in blocks[key]["blocks"]}
            text = mips_dis.function(img, namer, key)[2]
            for line in text.splitlines():
                m = re.search(r"(?:^|\s)([0-9A-F]{8}): ", line)
                la = m.group(1) if m else None
                if la in leaders:
                    t.append(f"-- block {la} [{'NEVER RUN' if la in never else 'run' if la in missed else 'evidence'}]")
                t.append(line)
            t += ["```", "", "## Recorded calls", ""]
            for k, c in enumerate(calls[key], 1):
                t.append(f"### {k}. {c['title']} f{c['frame']} ({c['group']}), caller {c['caller'] or 'unknown'}"
                         + (", PARTIAL (already running at the frame's start)" if c["partial"] else "")
                         + ("" if c["returned"] else ", not returned by the frame's end"))
                if c["entry"]:
                    t.append("- entry: " + ", ".join(
                        f"{x}={v}" + (f" ({c['entry_names'][x]})" if x in c["entry_names"] else "")
                        for x, v in c["entry"].items() if x not in ("sp", "ra")))
                if c["exit"]:
                    t.append("- return: " + ", ".join(f"{x}={v}" for x, v in c["exit"].items()))
                t.append(f"- blocks: {' '.join(c['blocks'])}")
                t.append("- reads: " + fmt_runs(c["reads"], c["reads_total"], a.max_runs, True))
                t.append("- writes: " + fmt_runs(c["writes"], c["writes_total"], a.max_runs, False))
                t.append("")
            fn = f"{n:02}_{cv['name']}.md"
            open(os.path.join(out, fn), "w").write("\n".join(t) + "\n")
            index.append(f"- {fn}: {cv['blocks']} blocks, {cv['blocks_evidence']} with evidence, "
                         f"{len(calls[key])} calls, {cv.get('batch')}")
        open(os.path.join(out, "index.md"), "w").write("\n".join(index) + "\n")
        size = sum(os.path.getsize(os.path.join(out, f)) for f in os.listdir(out))
        print(f"{bid}: {len(batches[bid]['functions'])} packets, {size // 1024} KB in {os.path.relpath(out, ROOT)}")


if __name__ == "__main__":
    main()
