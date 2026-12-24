"""Check that each decompiled function's C++ name is its symbol-file name.

    py tools/decomp/name_check.py --game vpw2 [--check]

For every `// N64 0x...` tag in games/<game>/src/*.cpp that heads a function definition, the function's name must be
the `name` of the [[func]] entry at that address. A rename done in the C++ but not in the symbol file (or the other way
round) shows up here: the symbol files are the source of truth, and the headers, concordance and pairings follow them.

Allowed: a C library name taken by the game (sinf, cosf, ...) is defined as NAME_n64 in the C++, and a function with a
second C++ form under the same tag (vec_from_s16 and vec_from_s16_mem, which reads the N64 image) passes when one of
its forms has the symbol name. Other games' match
overlays are skipped (No Mercy's nm_ovla_ / nm_ovlb_ / nm_ovlc_ / nm_ovld_ files hold menu overlays that reuse the
match overlay's addresses).

Without --check it lists the mismatches and exits 0; with --check it exits 1 when there is any.
"""
import glob
import os
import re
import sys
import tomllib

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
GAME = sys.argv[sys.argv.index("--game") + 1] if "--game" in sys.argv else "nomercy"
CHECK = "--check" in sys.argv
SKIP_FILE = re.compile(r"nm_ovl[a-d]_")
TAG = re.compile(r"// N64 (0x[0-9A-Fa-f]{8})")
DEF = re.compile(r"^(?!\s*(?:if|while|for|switch|return)\b)[A-Za-z_][\w\s\*:<>,]*?\b(\w+)\s*\([^;]*\)\s*(?:const\s*)?\{?\s*$")


def symbol_names():
    names = {}
    for path in glob.glob(os.path.join(REPO, "games", GAME, "symbols", "*.toml")):
        with open(path, "rb") as f:
            for e in tomllib.load(f).get("func", []):
                names[e["addr"]] = (e.get("name", ""), os.path.basename(path))
    return names


def main():
    names = symbol_names()
    found = {}  # addr -> [(C++ name, where)]
    for path in sorted(glob.glob(os.path.join(REPO, "games", GAME, "src", "*.cpp"))):
        if SKIP_FILE.search(os.path.basename(path)):
            continue
        with open(path, encoding="utf-8", errors="replace") as f:
            lines = f.read().split("\n")
        for i, line in enumerate(lines):
            m = TAG.match(line)
            if not m:
                continue
            j = i + 1
            while j < len(lines) and (lines[j].startswith("//") or not lines[j].strip()):
                if TAG.match(lines[j]):
                    break  # a later tag heads the definition: this one is a fragment's ("no code of its own")
                j += 1
            d = DEF.match(lines[j]) if j < len(lines) else None
            addr = int(m.group(1), 16)
            if not d or addr not in names:
                continue
            found.setdefault(addr, []).append((d.group(1), "%s:%d" % (os.path.relpath(path, REPO), j + 1)))
    bad = []
    for addr, defs in sorted(found.items()):
        sym, toml = names[addr]
        if not any(cpp in (sym, sym + "_n64") for cpp, _ in defs):
            for cpp, where in defs:
                bad.append("%s: 0x%08X is %s in %s but %s in the C++" % (where, addr, sym, toml, cpp))
    for b in bad:
        print(b)
    print("%s: %d function names differ between the C++ and the symbol files" % (GAME, len(bad)))
    if CHECK and bad:
        sys.exit(1)


if __name__ == "__main__":
    main()
