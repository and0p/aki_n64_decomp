"""The main-segment functions a game's match overlay depends on: the list a main-segment decomp starts from.

    py tools/decomp/main_closure.py --game wm2000 --out _local/wm2000_main/main_funcs.json

Starts from the main functions the overlay calls directly (jal targets below the overlay start) and adds their own
main callees transitively, but stops at the library: a function is the host boundary (declared with a stub, like
games/nomercy/src/nm_libultra.h, never decompiled or followed) when
  - its name is a libultra / C library one (os*, __os*, gu*, gsp*, bcopy, bzero, sprintf, ...), or
  - its code has a syscall, a COP0 / cache instruction, or a 0xA4xx hardware address (lui 0xA400-0xA4FF), or
  - it is at or above the library start (--lib-start, default: the game's function paired with No Mercy's first
    nm_libultra.h address, osDriveRomInit 0x80026BE0; No Mercy's main decomp stops at that address too) and below
    the library end (--lib-end, default none), or
    (LIB_RANGE overrides both per game: Revenge links the library as a band inside main, its music library right
    after game_thread at 0x80013260 and game code again from hex_digit_ptr 0x80028B48, with osDriveRomInit in the
    middle at 0x80021AA0; checked by masked machine code against No Mercy's library 2026-12-13; World Tour likewise,
    0x800112D0 to 0x80027060), or
  - it is paired (desc "As No Mercy NAME (0x...)") with a function nm_libultra.h declares,
unless its No Mercy counterpart is decompiled in games/nomercy/src (sinf / cosf in nm_math, rng_main in nm_rng, the mtx_*
helpers in nm_model sit in the library range but are game code there too): those are decompiled and followed.
The No Mercy partner is read from the description ("No Mercy NAME (0x...)"); for a game paired with an earlier
decomp instead (World Tour with Revenge, tools/sym/games.py derived_from), through that game's partner's description
first (written as "nm_pair" with "nm_pair_status" on the game-code entries, likely only when both links are, for
pair_groups.py), then its own.
Writes {"game", "lib_start", "funcs": [{addr, name, size, direct, boundary, why, nm_stub}]} sorted by address;
`pair_groups.py --funcs-file` reads the non-boundary entries. Prints the counts. Static: reads the IDA export and
the image only.
"""
import argparse
import json
import os
import re
import sqlite3
import struct
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(REPO, "tools", "sym"))
from games import GAMES  # noqa: E402

CFG = {"wm2000": ("_local/ida_wm2000/wm2000_ovl_d.bin", "_local/ida_wm2000/export.json"),
       "vpw2": ("_local/ida_vpw2/vpw2_ovl_d.bin", "_local/ida_vpw2/export.json"),
       "revenge": ("_local/ida_revenge/revenge_ovl_b.bin", "_local/ida_revenge/export.json"),
       "worldtour": ("_local/ida_worldtour/worldtour_ovl_b.bin", "_local/ida_worldtour/export.json")}
LIB = re.compile(r"^(os[A-Z]|__os|gu[A-Z]|gsp|alSyn|alSeq|alCSP|alEvt|alHeap|alLink|alUnlink|n_al|__ll|__d|__f|"
                 r"bcopy$|bzero$|bcmp$|memcpy$|strlen$|strchr$|sprintf$|_Printf$|_Litob$|_Ldtob$|virt_to_phys$|"
                 r"sinf$|cosf$|sqrtf$)")
NM_LIB_START = 0x80026BE0
# games whose library is a band inside main rather than its tail: (start, end). World Tour: osInitialize is the
# first library function (game_thread_start 0x800110D0 and its thread 0x80011134 are game code below it); the last
# is 0x80026D1C, and 0x80027060 (a character lookup the text code calls), str_copy and the text / attire code after
# it are game code again (as in Revenge).
LIB_RANGE = {"revenge": (0x80013260, 0x80028B48), "worldtour": (0x800112D0, 0x80027060)}
# No Mercy pairings the symbol index does not carry yet (game -> {addr: (No Mercy name, No Mercy addr)}), checked by
# hand: Revenge's 0x8001BE70 is guScaleF (mtx_identity, then x / y / z / 1.0 on the diagonal), No Mercy's mtx_scale
# World Tour (2026-12-13, its callers' call sites lined up with No Mercy's, then the code read): 0x80013950 is
# guMtxXFMF (No Mercy's mtx_mul_point), 0x8001C710 guScaleF (mtx_scale).
NM_PAIR_EXTRA = {"revenge": {0x8001BE70: ("mtx_scale", 0x80038A00)},
                 "worldtour": {0x80013950: ("mtx_mul_point", 0x80038B20), 0x8001C710: ("mtx_scale", 0x80038A00)}}


def nm_stubs():
    """nm_libultra.h: address -> stub name."""
    out = {}
    for line in open(os.path.join(REPO, "games", "nomercy", "src", "nm_libultra.h"), encoding="utf-8"):
        m = re.match(r"^\s*[\w\s\*]+?\b(\w+)\(.*//\s*0x([0-9A-Fa-f]{8})", line)
        if m:
            out[int(m.group(2), 16)] = m.group(1)
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--game", default="wm2000")
    ap.add_argument("--out", required=True)
    ap.add_argument("--lib-start", type=lambda s: int(s, 16))
    ap.add_argument("--lib-end", type=lambda s: int(s, 16))
    a = ap.parse_args()
    binp, expp = CFG[a.game]
    lo, hi = GAMES[a.game]["overlay"]
    img = open(os.path.join(REPO, binp), "rb").read()
    fl = json.load(open(os.path.join(REPO, expp), encoding="utf-8"))["funcs"]
    main_f = {f["addr"]: f for f in fl if f["addr"] < lo}
    db = sqlite3.connect(os.path.join(REPO, "_local", "sym", a.game + ".sqlite"))
    desc = {ad: d or "" for ad, d in db.execute("select addr, desc from func where addr<?", (lo,))}
    names = {ad: n for ad, n in db.execute("select addr, name from func where addr<?", (lo,))}
    stubs = nm_stubs()
    nm_db = sqlite3.connect(os.path.join(REPO, "_local", "sym", "nomercy.sqlite"))
    nm_ported = {ad for ad, decomp in nm_db.execute("select addr, decomp from func") if decomp}
    via = GAMES[a.game].get("derived_from")
    via = via if via and via != "nomercy" else None
    via_desc, via_title = {}, None
    if via:  # World Tour: its descriptions name a Revenge partner; Revenge's name the No Mercy one
        vdb = sqlite3.connect(os.path.join(REPO, "_local", "sym", via + ".sqlite"))
        via_desc = {ad: d or "" for ad, d in vdb.execute("select addr, desc from func")}
        via_status = {ad: st or "" for ad, st in vdb.execute("select addr, status from func")}
        via_title = GAMES[via]["title"]
    status_of = {ad: st or "" for ad, st in db.execute("select addr, status from func where addr<?", (lo,))}
    chained = {}  # addr -> status of a pairing through the earlier decomp: likely when both links are
    stub_names = set(stubs.values())

    def nm_pair(ad):
        """The No Mercy function this one is paired with: (name, addr) or None."""
        if ad in NM_PAIR_EXTRA.get(a.game, {}):
            return NM_PAIR_EXTRA[a.game][ad]
        d = desc.get(ad, "")
        m = None
        if via:  # through the earlier decomp first: World Tour's own description may quote a different No Mercy name
            v = re.search(r"%s \w+ \(0x([0-9A-Fa-f]{8})\)( by [^\]]*?, (likely|guess|confirmed)[;\]])?" % re.escape(via_title), d)
            vd = via_desc.get(int(v.group(1), 16), "") if v else ""
            m = re.search(r"No Mercy (\w+) \(0x([0-9A-Fa-f]{8})\)", vd)
            if m:
                links = (v.group(3) or status_of.get(ad, ""), via_status.get(int(v.group(1), 16), ""))
                chained[ad] = "likely" if all(x in ("likely", "confirmed") for x in links) else "guess"
        m = m or re.search(r"No Mercy (\w+) \(0x([0-9A-Fa-f]{8})\)", d) or re.search(r"same-named No Mercy 0x([0-9A-Fa-f]{8})", d)
        if not m:
            return None
        return (m.group(1), int(m.group(2), 16)) if m.lastindex == 2 else (names.get(ad), int(m.group(1), 16))

    lib_start, lib_end = LIB_RANGE.get(a.game, (a.lib_start, a.lib_end))
    if a.lib_start is not None:
        lib_start = a.lib_start
    if a.lib_end is not None:
        lib_end = a.lib_end
    if lib_start is None:
        cands = [ad for ad in main_f if (nm_pair(ad) or (None, 0))[1] == NM_LIB_START]
        lib_start = min(cands) if cands else None

    def w(pc):
        return struct.unpack(">I", img[pc - 0x80000000: pc - 0x7FFFFFFC])[0]

    def callees(s, e):
        out = set()
        for pc in range(s, e, 4):
            x = w(pc)
            if x >> 26 == 3:
                out.add((pc & 0xF0000000) | ((x & 0x3FFFFFF) << 2))
        return out

    def sysop(f):
        for pc in range(f["addr"], f["addr"] + f["size"], 4):
            x = w(pc)
            op = x >> 26
            if op == 0 and (x & 0x3F) == 0x0C:
                return "syscall at 0x%08X" % pc
            if op == 0x10:
                return "COP0 at 0x%08X" % pc
            if op == 0x2F:
                return "cache at 0x%08X" % pc
            if op == 0x0F and 0xA400 <= (x & 0xFFFF) <= 0xA4FF:
                return "hardware address 0x%04X0000 at 0x%08X" % (x & 0xFFFF, pc)
        return None

    def boundary(ad):
        n = names.get(ad) or main_f[ad]["name"]
        p = nm_pair(ad)
        if p and p[1] in nm_ported:
            return None  # No Mercy decompiled its counterpart as game code
        if LIB.match(n):
            return "libultra name"
        if lib_start is not None and ad >= lib_start and (lib_end is None or ad < lib_end):
            return ("library range (0x%08X and up)" % lib_start if lib_end is None else
                    "library range (0x%08X-0x%08X)" % (lib_start, lib_end))
        if p and (p[1] in stubs or p[0] in stub_names):
            return "paired with No Mercy's nm_libultra.h %s" % stubs.get(p[1], p[0])
        return sysop(main_f[ad])

    direct = {t for t in callees(lo, hi) if t in main_f}
    closure, why, stack = set(), {}, list(direct)
    while stack:
        ad = stack.pop()
        if ad in closure:
            continue
        closure.add(ad)
        why[ad] = boundary(ad)
        if why[ad]:
            continue
        stack += [t for t in callees(ad, ad + main_f[ad]["size"]) if t in main_f and t not in closure]
    out = []
    for ad in sorted(closure):
        p = nm_pair(ad)
        e = {"addr": "0x%08X" % ad, "name": names.get(ad) or main_f[ad]["name"], "size": main_f[ad]["size"],
             "direct": ad in direct, "boundary": bool(why[ad])}
        if why[ad]:
            e["why"] = why[ad]
            e["nm_stub"] = stubs.get(p[1]) if p and p[1] in stubs else (p[0] if p and p[0] in stub_names else None)
            e["nm_pair"] = "%s (0x%08X)" % p if p else None
        elif ad in NM_PAIR_EXTRA.get(a.game, {}):
            e["nm_pair"] = "%s (0x%08X)" % p  # pair_groups.py pairs it with this No Mercy function
        elif ad in chained:  # World Tour: paired through Revenge; pair_groups.py takes it with this status
            e["nm_pair"] = "%s (0x%08X)" % p
            e["nm_pair_status"] = chained[ad]
        out.append(e)
    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    with open(a.out, "w", encoding="utf-8", newline="\n") as o:
        d = {"game": a.game, "lib_start": "0x%08X" % lib_start if lib_start else None}
        if lib_end:
            d["lib_end"] = "0x%08X" % lib_end
        d["funcs"] = out
        json.dump(d, o, indent=1)
    b = [e for e in out if e["boundary"]]
    print("direct %d | closure %d: boundary %d, game code %d (%d bytes) | library start %s%s" % (
        len(direct), len(out), len(b), len(out) - len(b), sum(e["size"] for e in out if not e["boundary"]),
        "0x%08X" % lib_start if lib_start else "?", " end 0x%08X" % lib_end if lib_end else ""))
    for e in b:
        print("  %s %-28s %-24s %s" % (e["addr"], e["name"], e["nm_stub"] or "-", e["why"]))


if __name__ == "__main__":
    main()
