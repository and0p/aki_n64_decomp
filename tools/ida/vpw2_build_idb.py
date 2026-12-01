"""Build a MIPS IDA database for Virtual Pro Wrestling 2: Oudou Keishou (Japan) from the ROM.

Same pipeline as wm2000_build_idb.py: lays the main segment and the match overlay (ovl_d) out at
their N64 addresses in a flat image and runs idat headless with wcw_idb_setup.py (AKI_GAME=vpw2).
There is no recomp for this game, so the layout comes from the ROM's own overlay table (ROM
0x488C0, see _re_docs/individual_games/virtual_pro_wrestling_2/README.md) and the function starts
are worked out here from the code (find_seeds) instead of read from a symbol dump. The database is
ROM-derived, so it goes under _tools/ (git-ignored). Usually run via
`py tools/sym/build.py --game vpw2 --ida`.

    py tools/ida/vpw2_build_idb.py [--rom ROM] [--idat PATH] [--out DIR]
"""
import argparse
import hashlib
import json
import os
import struct
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SHA1_JP = "82dd25a044689eab57ab362fe10c0da6388c217a"

IMAGE_BASE = 0x80000000
IMAGE_END = 0x80180000  # covers ovl_d bss (ends 0x80175B70)

# (rom_start, rom_end, vram). ovl_d holds rng_match (LCG x0x5D588B65), so it is taken as the match
# overlay; it spans both overlay slots, so ovl_a-ovl_c (which share its addresses) are left out.
PIECES = [
    (0x001000, 0x04BEA0, 0x80000400),  # entry + main text and data, up to the bss at 0x8004B2A0
    (0x0E11A0, 0x152DF0, 0x800E6AF0),  # ovl_d (match overlay) text/data
]
MAIN = (0x80000400, 0x8004B2A0)        # code with data pockets (RSP microcode, tables)
OVL_TEXT = (0x800E6AF0, 0x801515F0)    # ovl_d text: code only
OVL_DATA = (0x801515F0, 0x80158740)
# text of the overlays that are not in the image (rom_start, rom_end): only their calls into main are used
OTHER_TEXT = [(0x04BF40, 0x04BF40 + 0x80104190 - 0x800E6AF0),   # ovl_a
              (0x071A90, 0x071A90 + 0x801240D0 - 0x80119450),   # ovl_b
              (0x084710, 0x084710 + 0x8016A580 - 0x80119450)]   # ovl_c

JR_RA = 0x03E00008


def build_image(rom, pieces=PIECES):
    img = bytearray(IMAGE_END - IMAGE_BASE)
    for start, end, vram in pieces:
        off = vram - IMAGE_BASE
        img[off:off + end - start] = rom[start:end]
    return bytes(img)


def find_seeds(img, main, ovl_text, ovl_data, extra_words=()):
    """Function starts, without a symbol dump.

    Overlay text is code only, so every jal target and every instruction that follows a
    `jr ra` + delay slot is taken, plus data pointers that land on such a boundary (handler tables;
    jump-table targets do not). A stack-frame set-up is not used as a start: this compiler often
    puts a few instructions before it. The main segment has data in it (RSP microcode, tables), so
    there only code reached from the entry point or by a call is taken, each function read to its
    return to find the next; what follows a return is taken only if it reads as CPU code up to a
    return of its own. Checked against No Mercy's recomp dump: it finds 957 of main's 987 starts and
    894 of the match overlay's 934 (most of the rest are pieces the dump cut out of a function),
    with 17 and 6 starts the dump does not have (library assembly, functions with two returns).
    extra_words: instruction words of code outside the image (other overlays) whose calls count.
    """
    def w(a):
        return struct.unpack_from(">I", img, a - IMAGE_BASE)[0]

    def jal(x):
        return 0x80000000 | ((x & 0x3FFFFFF) << 2) if x >> 26 == 3 else None

    # primary opcodes the CPU code never uses (COP2 / COP3 and the reserved ones): RSP microcode is full of them
    bad = {0x12, 0x13, 0x1C, 0x1D, 0x1E, 0x1F, 0x32, 0x33, 0x36, 0x3A, 0x3B, 0x3E}

    def code_like(a, end):
        """True if the words from a read as CPU code up to a `jr ra` within 64 KB."""
        for n in range(a, min(end, a + 0x10000), 4):
            x = w(n)
            if x >> 26 in bad:
                return False
            if x == JR_RA:
                return n > a or w(n + 4) != 0
        return False

    lo, hi = ovl_text
    starts, calls = {lo}, set()
    for a in range(lo, hi, 4):
        x = w(a)
        t = jal(x)
        if t is not None:
            calls.add(t)
        if x == JR_RA:
            n = a + 8
            while n < hi and w(n) == 0:
                n += 4
            if n < hi:
                starts.add(n)
    for a in range(ovl_data[0], ovl_data[1], 4):
        t = w(a)
        if lo < t < hi and t % 4 == 0 and w(t - 8) == JR_RA:
            starts.add(t)
    starts.update(t for t in calls if lo <= t < hi)
    calls.update(t for t in map(jal, extra_words) if t is not None)

    mlo, mhi = main
    todo = [mlo] + [t for t in calls if mlo <= t < mhi]
    seen = set()
    while todo:
        f = todo.pop()
        if f in seen or not mlo <= f < mhi:
            continue
        seen.add(f)
        a = f
        while a < mhi:
            x = w(a)
            t = jal(x)
            if t is not None and mlo <= t < mhi:
                todo.append(t)
            if x == JR_RA:
                n = a + 8
                while n < mhi and w(n) == 0:
                    n += 4
                if n < mhi and code_like(n, mhi):  # the next function, when it plainly is one
                    todo.append(n)
                break
            a += 4
            if a in seen:
                break
    return sorted(starts | seen)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--rom", default=os.path.join(REPO, "_roms", "Virtual Pro Wrestling 2 - Oudou Keishou (Japan).z64"))
    ap.add_argument("--idat", default=r"C:\Program Files\IDA Professional 9.2\idat.exe")
    ap.add_argument("--out", default=os.path.join(REPO, "_tools", "ida_vpw2"))
    args = ap.parse_args()

    rom = open(args.rom, "rb").read()
    if hashlib.sha1(rom).hexdigest() != SHA1_JP:
        sys.exit("ROM is not Virtual Pro Wrestling 2 - Oudou Keishou (Japan) .z64")

    os.makedirs(args.out, exist_ok=True)
    image = os.path.join(args.out, "vpw2_ovl_d.bin")
    img = build_image(rom)
    with open(image, "wb") as f:
        f.write(img)
    extra = [x for s, e in OTHER_TEXT for (x,) in struct.iter_unpack(">I", rom[s:e])]
    starts = find_seeds(img, MAIN, OVL_TEXT, OVL_DATA, extra)
    print("function starts found:", len(starts), "(main %d, ovl_d %d)" % (
        sum(a < MAIN[1] for a in starts), sum(a >= OVL_TEXT[0] for a in starts)))
    seeds = os.path.join(args.out, "seed_funcs.json")
    with open(seeds, "w", encoding="utf-8") as f:
        json.dump(starts, f)
    idb = os.path.join(args.out, "vpw2_ovl_d.i64")
    for ext in (".i64", ".id0", ".id1", ".id2", ".nam", ".til"):
        p = os.path.splitext(idb)[0] + ext
        if os.path.exists(p):
            os.remove(p)

    setup = os.path.join(os.path.dirname(os.path.abspath(__file__)), "wcw_idb_setup.py")
    log = os.path.join(args.out, "build.log")
    if os.path.exists(log):
        os.remove(log)  # idat appends to -L logs
    env = dict(os.environ, AKI_GAME="vpw2", AKI_SEED_FUNCS=seeds)
    cmd = [args.idat, "-A", "-c", "-pmipsb", "-b%X" % (IMAGE_BASE >> 4), "-L" + log,
           "-S" + setup, "-o" + idb, image]
    print(" ".join('"%s"' % c if " " in c else c for c in cmd))
    r = subprocess.run(cmd, env=env)
    print("idat exit", r.returncode, "->", idb, "(log:", log + ")")
    return r.returncode


if __name__ == "__main__":
    sys.exit(main())
