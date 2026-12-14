"""Apply the verified replacements of a static audit (audit_units.py units) to games/nomercy/src.

    py tools/decomp/audit_apply.py AUDIT_DIR [--dry] [--kinds behavior suspect comment question annotation new]

Reads AUDIT_DIR/out/<unit>_verify.json. A verdict with `apply` true and an `old` / `new` pair is applied
when `old` occurs exactly once inside its function (from that function's `// N64 0x...` tag to the next
tag), with the file's own line endings kept. Annotations marked `ok` with an `old` text are applied the
same way. Everything that could not be placed is written to AUDIT_DIR/apply_failed.json for a hand pass;
what was applied goes to AUDIT_DIR/apply_done.json. Generated headers are never edited.
"""
import argparse
import glob
import io
import json
import os
import re
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
GENERATED = {"nm_types.h", "nm_state_ids.h", "nm_ai_mode_ids.h"}
TAG = re.compile(r"^// N64 0x([0-9A-Fa-f]{8})", re.M)


def span(text, addr):
    """Character range of the function tagged with addr (to the next tag), or the whole text."""
    if addr is None:
        return 0, len(text)
    tags = [(m.start(), int(m.group(1), 16)) for m in TAG.finditer(text)]
    for k, (pos, a) in enumerate(tags):
        if a == addr:
            # a function's comment block can start a few lines above nothing: the tag is its first line
            return pos, tags[k + 1][0] if k + 1 < len(tags) else len(text)
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("audit")
    ap.add_argument("--dry", action="store_true")
    ap.add_argument("--prefix", default="", help="only units whose id starts with this (a second run over applied units would apply some twice)")
    ap.add_argument("--kinds", nargs="*", default=["behavior", "suspect", "comment", "question", "annotation", "new"])
    a = ap.parse_args()
    texts, done, failed = {}, [], []

    def load(rel):
        if rel not in texts:
            texts[rel] = io.open(os.path.join(REPO, rel), encoding="utf8", newline="").read()
        return texts[rel]

    def place(rel, addr, old, new, what):
        if not rel or not old or new is None or old == new:
            failed.append(dict(what, why="no old / new text"))
            return
        if os.path.basename(rel) in GENERATED or not os.path.exists(os.path.join(REPO, rel)):
            failed.append(dict(what, why="generated or missing file"))
            return
        text = load(rel)
        eol = "\r\n" if "\r\n" in text else "\n"
        old = old.replace("\r\n", "\n").replace("\n", eol)
        new = new.replace("\r\n", "\n").replace("\n", eol)
        sp = span(text, addr)
        if sp is None:
            sp = (0, len(text))
        lo, hi = sp
        n = text.count(old, lo, hi)
        if n != 1 and (lo, hi) != (0, len(text)) and text.count(old) == 1:
            lo, hi, n = 0, len(text), 1  # just outside the span (a helper, or the header above the tag)
        if n != 1:
            failed.append(dict(what, why="old text found %d times" % n))
            return
        at = text.index(old, lo, hi)
        texts[rel] = text[:at] + new + text[at + len(old):]
        done.append(what)

    for vp in sorted(glob.glob(os.path.join(a.audit, "out", "*_verify.json"))):
        unit = os.path.basename(vp)[:-12]
        if not unit.startswith(a.prefix):
            continue
        ver = json.load(open(vp, encoding="utf8"))
        aud = json.load(open(os.path.join(a.audit, "out", unit + "_audit.json"), encoding="utf8"))
        info = json.load(open(os.path.join(a.audit, "units", unit + ".json")))
        addr_of = {f["name"]: int(f["addr"], 16) for f in info["funcs"]}
        finds = {f.get("id"): f for f in aud.get("findings", [])}
        for v in ver.get("verdicts", []):
            f = finds.get(v.get("finding"), {})
            sev = f.get("severity", "?")
            what = {"unit": unit, "finding": v.get("finding"), "severity": sev, "func": f.get("func"),
                    "file": v.get("cpp_file") or f.get("cpp_file") or info["file"], "old": v.get("old"), "new": v.get("new"),
                    "claim": f.get("claim"), "verdict": v.get("verdict")}
            if not v.get("apply") or sev not in a.kinds:
                continue
            addr = addr_of.get(f.get("func"))
            if addr is None and v.get("func_addr"):  # a finding in a function outside the unit (a caller)
                addr = int(v["func_addr"], 16)
            place(what["file"], addr, v.get("old"), v.get("new"), what)
        if "annotation" in a.kinds:
            for n in ver.get("annotations", []):
                if not isinstance(n, dict) or not n.get("new") or n.get("ok") is False and not n.get("old"):
                    continue
                what = {"unit": unit, "severity": "annotation", "func": n.get("func"), "file": info["file"],
                        "old": n.get("old"), "new": n.get("new"), "cpp_line": n.get("cpp_line")}
                place(info["file"], addr_of.get(n.get("func")), n.get("old"), n.get("new"), what)
        if "new" in a.kinds:
            for f in ver.get("new_findings", []):
                if not isinstance(f, dict):
                    f = {"claim": str(f)}
                failed.append({"unit": unit, "severity": "new:" + str(f.get("severity")), "func": f.get("func"),
                               "file": f.get("cpp_file") or info["file"], "claim": f.get("claim"),
                               "new": f.get("proposed_fix"), "cpp_line": f.get("cpp_line"), "why": "found by the verifier, not verified"})
    if not a.dry:
        for rel, text in texts.items():
            io.open(os.path.join(REPO, rel), "w", encoding="utf8", newline="").write(text)
        json.dump(done, open(os.path.join(a.audit, "apply_done%s.json" % a.prefix), "w"), indent=1)
        json.dump(failed, open(os.path.join(a.audit, "apply_failed%s.json" % a.prefix), "w"), indent=1)
    by = {}
    for d in done:
        by[d["severity"]] = by.get(d["severity"], 0) + 1
    fb = {}
    for d in failed:
        fb[(d["severity"], d["why"])] = fb.get((d["severity"], d["why"]), 0) + 1
    print("applied" if not a.dry else "would apply", by)
    for k in sorted(fb):
        print("  not placed:", k, fb[k])


if __name__ == "__main__":
    main()
