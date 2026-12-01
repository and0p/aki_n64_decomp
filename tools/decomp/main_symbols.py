#!/usr/bin/env python3
"""Symbol entries for the main-segment functions of the 2026-11-20 static port (src/nomercy/nm_main_*.cpp).

    py tools/decomp/main_symbols.py --reports AUDIT/out [--dry-run]

Reads the port workers' reports (main_NN_port.json: name, addr, desc per function) and the `// N64 0x...`
tags in src/nomercy, then:

  - writes _re_docs/symbols/nomercy/main.toml: a [[func]] entry for every ported function that has no
    entry in any other nomercy TOML file (most were IDA's sub_ functions), under the name the code uses,
    with the report's desc, status "likely" and name_basis ["code"] (read from the code, not otherwise
    confirmed), and a notes line starting "Unvalidated" (so port_status.py writes validated = "none");
  - for an existing entry (a name carried over from another game or given earlier) that this port is the
    first to implement (no `port` key yet), adds the same "Unvalidated" note (in front of any notes it has)
    so it is not marked as validated by a recording. Names and descs of existing entries are left alone.

Run `py tools/decomp/port_status.py --protos` afterwards to fill in port / ported / validated / proto.
"""
import argparse
import glob
import json
import os
import re

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = os.path.join(REPO, "src", "nomercy")
SYMS = os.path.join(REPO, "_re_docs", "symbols", "nomercy")
OUT = os.path.join(SYMS, "main.toml")
TAG = re.compile(r"^// N64 (0x[0-9A-Fa-f]{8})", re.M)
SIG = re.compile(r"^(?:static\s+|inline\s+)*[A-Za-z_][\w ]*?(?:\s*\*)?\s*\b([A-Za-z_]\w*)\([^)]*\)\s*\{", re.M | re.S)
NOTE = "Unvalidated: named and described in the 2026-11-20 static port of the main segment (unverified); no recording has reached it."
NOTE_EXISTING = "Unvalidated: ported in the 2026-11-20 static port of the main segment; no recording has reached it."


def code_names():
    """{addr: name} of the tagged functions in src/nomercy/nm_main_*.cpp."""
    out = {}
    for p in sorted(glob.glob(os.path.join(SRC, "nm_main_*.cpp"))):
        t = open(p, encoding="utf-8").read()
        tags = list(TAG.finditer(t))
        for i, m in enumerate(tags):
            end = tags[i + 1].start() if i + 1 < len(tags) else len(t)
            s = SIG.search(t, m.end(), end)
            if s:
                out.setdefault(int(m.group(1), 16), s.group(1))
    return out


def toml_entries():
    """{addr: file} of the [[func]] entries in the nomercy TOML files other than main.toml."""
    out = {}
    for p in sorted(glob.glob(os.path.join(SYMS, "*.toml"))):
        if os.path.abspath(p) == os.path.abspath(OUT):
            continue
        for b in open(p, encoding="utf-8").read().split("[[func]]")[1:]:
            m = re.search(r"^addr\s*=\s*(0x[0-9A-Fa-f]+)", b, re.M)
            if m:
                out.setdefault(int(m.group(1), 16), p)
    return out


def q(s):
    return '"%s"' % s.replace("\\", "\\\\").replace('"', '\\"')


def mark_existing(path, addrs, dry):
    """Adds the Unvalidated note to the entries at `addrs` in one TOML file; returns how many changed."""
    lines = open(path, encoding="utf-8").read().split("\n")
    out, i, n = [], 0, 0
    while i < len(lines):
        if lines[i].strip() != "[[func]]":
            out.append(lines[i])
            i += 1
            continue
        j = i + 1
        while j < len(lines) and lines[j].strip() and not lines[j].startswith("[["):
            j += 1
        block = lines[i:j]
        a = next((int(m.group(1), 16) for b in block for m in [re.match(r"addr\s*=\s*(0x[0-9A-Fa-f]+)", b)] if m), None)
        if a in addrs and not any(b.startswith("port =") for b in block) and \
                not any(b.startswith('notes = "Unvalidated') for b in block):
            k = next((x for x, b in enumerate(block) if b.startswith("notes = ")), None)
            if k is None:
                at = next((x for x, b in enumerate(block) if b.startswith(("port =", "ported =", "validated =", "gen_"))),
                          len(block))
                block.insert(at, "notes = %s" % q(NOTE_EXISTING))
            else:
                old = block[k][len('notes = "'):]
                block[k] = 'notes = "%s %s' % (NOTE_EXISTING.replace("\\", "\\\\").replace('"', '\\"'), old)
            n += 1
        out += block
        i = j
    if n and not dry:
        open(path, "w", encoding="utf-8", newline="\n").write("\n".join(out))
    return n


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--reports", required=True, help="folder with main_NN_port.json")
    ap.add_argument("--dry-run", action="store_true")
    a = ap.parse_args()
    names = code_names()
    have = toml_entries()
    new, existing = [], {}
    for path in sorted(glob.glob(os.path.join(a.reports, "main_[0-9][0-9]_port.json"))):
        rep = json.load(open(path, encoding="utf-8"))
        for f in rep["functions"]:
            addr = int(f["addr"], 16)
            if addr not in names:  # not a function (IDA's epilogue chunks), or not tagged
                continue
            if addr in have:
                existing.setdefault(have[addr], set()).add(addr)
                continue
            new.append((addr, names[addr], " ".join(f.get("desc", "").split()), f.get("subsystem", "")))
    new.sort()
    lines = ["# No Mercy main segment (0x80000400-0x80026BE0): the functions first named in the 2026-11-20 static port",
             "# (src/nomercy/nm_main_*.cpp), generated by tools/decomp/main_symbols.py from the port workers' reports.",
             "# The names and descs were read from the code and asm, not checked against a recording or by the owner.",
             "# Move an entry to its subsystem file when it is studied properly.", ""]
    for addr, name, desc, sub in new:
        lines += ["[[func]]", "addr = 0x%08X" % addr, "name = %s" % q(name),
                  "desc = %s" % q(desc + (" (Subsystem: %s.)" % sub if sub else "")),
                  'status = "likely"', 'name_basis = ["code"]', "notes = %s" % q(NOTE), ""]
    marked = 0
    for path, addrs in sorted(existing.items()):
        marked += mark_existing(path, addrs, a.dry_run)
    if not a.dry_run:
        open(OUT, "w", encoding="utf-8", newline="\n").write("\n".join(lines))
    print("%d new entries in %s; %d existing entries kept (%d marked Unvalidated)" %
          (len(new), os.path.relpath(OUT, REPO), sum(len(v) for v in existing.values()), marked))


if __name__ == "__main__":
    main()
