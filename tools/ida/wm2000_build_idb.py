"""Build a MIPS IDA database for WWF WrestleMania 2000 (USA, V1.2) from the ROM.

Same pipeline as vpw2_build_idb.py: lays the main segment and the match overlay (ovl_d) out at
their N64 addresses in a flat image and runs idat headless with idb_setup.py
(AKI_GAME=wm2000). The layout is read from the ROM's own overlay table (ROM 0x48A80, 9 words per
overlay) and the entry stub's bss clear, and checked against the values below (they agree with the
recomp's disasm/wm2k.yaml). Function starts are the ones found from the code
(vpw2_build_idb.find_seeds) plus the main and ovl_d starts of the recomp's symbol dump
(games/wm2000/symbols/func_bounds.json, the function starts and sizes snapshotted from the recomp's symbol dump, made from this ROM), whose sizes are the
fallback for add_func.

Only V1.2 (SHA1 d7d1fad4...) is accepted: the recomp and games/wm2000/symbols are keyed by its
addresses. (USA V1.0, SHA1 442d417a..., has the same overlay table and entry stub, and every jal
in its ovl_d lands on a V1.2 dump start, but it is not used.) The database is ROM-derived, so it
goes under _local/ (git-ignored). Usually run via `py tools/sym/build.py --game wm2000 --ida`.

    py tools/ida/wm2000_build_idb.py [--rom ROM] [--idat PATH] [--out DIR]
"""
import argparse
import hashlib
import json
import os
import struct
import subprocess
import sys
import tomllib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from vpw2_build_idb import find_seeds  # noqa: E402

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SHA1_V12 = "d7d1fad473fef9b61fe5f8273c975ee7c603a51b"
BOUNDS = os.path.join(REPO, "games", "wm2000", "symbols", "func_bounds.json")

IMAGE_BASE = 0x80000000
IMAGE_END = 0x80170000  # covers ovl_d bss (ends 0x8016F170)

OVL_TABLE = 0x48A80     # ROM offset of the overlay table: rom start, rom end, vram, text, data, bss bounds
# what the table and the entry stub hold (as disasm/wm2k.yaml records them); checked in read_layout
EXPECTED = {
    "main": (0x001000, 0x04C0C0, 0x80000400, 0x8004B4C0, 0x800B1390),  # rom, rom end, vram, bss start, bss end
    "ovl_a": (0x04C160, 0x073390, 0x800E1B90, 0x800FEF10, 0x80108DC0, 0x8011C900),
    "ovl_b": (0x073390, 0x0809D0, 0x8011C900, 0x801226F0, 0x80129F40, 0x8012A6C0),
    "ovl_c": (0x0809D0, 0x0D2720, 0x8011C900, 0x80161460, 0x8016E650, 0x80171A60),
    "ovl_d": (0x0D2720, 0x144AA0, 0x800E1B90, 0x8014C640, 0x80153F10, 0x8016F170),  # text end, data end, bss end
}
MATCH = "ovl_d"          # holds rng_match (LCG x0x5D588B65); it spans both overlay slots, so a-c are left out
MAIN_CODE_END = 0x8003BA28  # main's last code (the recomp's late code pocket ends at ROM 0x3C628); tables follow


def read_layout(rom):
    """Overlay table + entry stub -> {name: tuple as in EXPECTED}; exits if they differ."""
    got = {}
    for i, name in enumerate(("ovl_a", "ovl_b", "ovl_c", "ovl_d")):
        a, b, v, ts, te, ds, de, bs, be = struct.unpack_from(">9I", rom, OVL_TABLE + 36 * i)
        if not (v == ts and te == ds and de == bs):
            sys.exit("overlay table entry %d is not contiguous" % i)
        got[name] = (a, b, v, te, de, be)
    w = [struct.unpack_from(">I", rom, 0x1000 + 4 * i)[0] for i in range(4)]  # lui t0; addiu t0; lui t1; addiu t1
    def lo(x):
        return x & 0xFFFF if x & 0x8000 == 0 else (x & 0xFFFF) - 0x10000
    bss = ((w[0] & 0xFFFF) << 16) + lo(w[1])
    size = ((w[2] & 0xFFFF) << 16) + lo(w[3])
    got["main"] = (0x1000, 0x1000 + bss - 0x80000400, 0x80000400, bss, bss + size)
    for k, v in EXPECTED.items():
        if got[k] != v:
            sys.exit("layout differs from the expected one at %s: %s" % (k, " ".join("%X" % x for x in got[k])))
    return got


def dump_starts(path, sections=("entry", "main_1050", "main_3A1D8", "main_3C0D0", "ovl_d")):
    """{vram: size} of the recomp dump's functions in main and ovl_d (V1.2 addresses)."""
    with open(path, "rb") as f:
        dump = json.load(f)
    return {fn["vram"]: fn["size"] for sec in dump["section"] if sec["name"] in sections
            for fn in sec.get("functions", [])}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--rom", default=os.path.join(REPO, "_roms", "WWF WrestleMania 2000 (U) (V1.2).z64"))
    ap.add_argument("--idat", default=r"C:\Program Files\IDA Professional 9.2\idat.exe")
    ap.add_argument("--out", default=os.path.join(REPO, "_local", "ida_wm2000"))
    args = ap.parse_args()

    rom = open(args.rom, "rb").read()
    if hashlib.sha1(rom).hexdigest() != SHA1_V12:
        sys.exit("ROM is not WWF WrestleMania 2000 (USA) V1.2 .z64 (SHA1 %s; V1.0 is not supported)" % SHA1_V12)
    lay = read_layout(rom)

    m_rom, m_end, m_vram, m_bss, _ = lay["main"]
    o_rom, o_end, o_vram, o_text, o_data, _ = lay[MATCH]
    img = bytearray(IMAGE_END - IMAGE_BASE)
    for start, end, vram in ((m_rom, m_end, m_vram), (o_rom, o_end, o_vram)):
        img[vram - IMAGE_BASE:vram - IMAGE_BASE + end - start] = rom[start:end]
    img = bytes(img)

    os.makedirs(args.out, exist_ok=True)
    image = os.path.join(args.out, "wm2000_ovl_d.bin")
    with open(image, "wb") as f:
        f.write(img)

    extra = []
    for name in ("ovl_a", "ovl_b", "ovl_c"):  # their calls into main count
        a, _, v, te, _, _ = lay[name]
        extra += [x for (x,) in struct.iter_unpack(">I", rom[a:a + te - v])]
    starts = find_seeds(img, (m_vram, MAIN_CODE_END), (o_vram, o_text), (o_text, o_data), extra)
    dump = dump_starts(BOUNDS)
    print("function starts from the code: %d (main %d, ovl_d %d); the recomp dump has %d, %d of them found by the code"
          % (len(starts), sum(a < o_vram for a in starts), sum(a >= o_vram for a in starts),
             len(dump), len(set(dump) & set(starts))))
    seeds = os.path.join(args.out, "seed_funcs.json")
    with open(seeds, "w", encoding="utf-8") as f:
        json.dump(sorted(set(starts) | set(dump)), f)
    sizes = os.path.join(args.out, "seed_sizes.json")
    with open(sizes, "w", encoding="utf-8") as f:
        json.dump({str(a): n for a, n in sorted(dump.items())}, f)

    idb = os.path.join(args.out, "wm2000_ovl_d.i64")
    for ext in (".i64", ".id0", ".id1", ".id2", ".nam", ".til"):
        p = os.path.splitext(idb)[0] + ext
        if os.path.exists(p):
            os.remove(p)

    setup = os.path.join(os.path.dirname(os.path.abspath(__file__)), "idb_setup.py")
    log = os.path.join(args.out, "build.log")
    if os.path.exists(log):
        os.remove(log)  # idat appends to -L logs
    env = dict(os.environ, AKI_GAME="wm2000", AKI_SEED_FUNCS=seeds, AKI_SEED_SIZES=sizes)
    cmd = [args.idat, "-A", "-c", "-pmipsb", "-b%X" % (IMAGE_BASE >> 4), "-L" + log,
           "-S" + setup, "-o" + idb, image]
    print(" ".join('"%s"' % c if " " in c else c for c in cmd))
    r = subprocess.run(cmd, env=env)
    print("idat exit", r.returncode, "->", idb, "(log:", log + ")")
    return r.returncode


if __name__ == "__main__":
    sys.exit(main())
