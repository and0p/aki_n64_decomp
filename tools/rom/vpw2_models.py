"""Animation previewer for Virtual Pro Wrestling 2: Oudou Keishou (Japan).

    python tools/rom/vpw2_models.py viewer [OUT.html] [--rom ROM] [--nomercy ROM]

Builds the World Tour / Revenge / No Mercy previewer page (tools/rom/wcw_viewer.html) with this
game's animations: archive files 6800-13090, animation id = file number. The page holds ROM data,
so it goes under git-ignored _tools/ (default _tools/viewer/vpw2_viewer.html).

This game's wrestler models are not decoded yet. Its skeleton table (0x8003FDD0) is byte for byte
No Mercy's (0x80047ED0), so the page shows a few No Mercy wrestlers as stand-ins, built by
nomercy_models.py from the No Mercy ROM.

Labels, searchable in the page's filter:
- `new: not in No Mercy`: no No Mercy animation file has the same bytes.
- `No Mercy N`: the same bytes as No Mercy's animation N, with Andrew's tag for N when there is one.
- `check: ...`: animations the state handlers read from this game's code start by constant
  (CHECK_ANIMS; notes in _re_docs/individual_games/virtual_pro_wrestling_2/handlers_read.toml).
"""
import argparse
import base64
import hashlib
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
from aki_archive import Archive  # noqa: E402
import nomercy_models as nm  # noqa: E402
from revenge_models import is_anim  # noqa: E402
from wcw_models import decode_mesh, png  # noqa: E402

ANIM_FIRST = 6800
STAND_INS = 4               # No Mercy wrestlers to show the animations on
NM_TAGS = os.path.join(REPO, "_re_docs", "individual_games", "wwf_no_mercy", "anim_tags.json")

# Strikes on a downed opponent (states 0x5C-0x61): the attacker's animation; the defender plays
# the one after it. Two sets, taken as opponent face up / face down.
GROUND = [
    (7965, 8000, "getting on (0x5C; the defender 0x5D)"),
    (7967, 8002, "sitting on the opponent, waiting for input (0x60 step 1)"),
    (7969, 8004, "getting off with R (0x60)"),
    (7971, 8006, "B strike, no side (0x60)"),
    (7973, 8008, "B strike, side 1 (0x60)"),
    (7975, 8010, "B strike, side 2 (0x60)"),
    (7977, 8012, "B strike, side 3 (0x60)"),
    (7979, None, "B strike, side 4 (0x60)"),
    (7981, 8014, "the blow reversed, defender's flag 0x20 (0x60)"),
    (7983, 8016, "the blow reversed, defender's flag 0x40 (0x60)"),
    (7985, None, "after ten blows (0x60 step 6)"),
    (7987, 8018, "the finish after four sides hit: knockout? (0x60 step 9)"),
    (7989, None, "the attacker's flag 0x10 (sub_8010C808)"),
    (7991, 8022, "the attacker taunting while mounting the opponent (stick), side 0 (0x60)"),
    (7992, 8023, "the attacker taunting while mounting the opponent (stick), side 1 (0x60)"),
    (7993, 8024, "the attacker taunting while mounting the opponent (stick), side 2 (0x60)"),
    (7994, 8025, "the attacker taunting while mounting the opponent (stick), side 3 (0x60)"),
    (7995, 8026, "the DEFENDER's answer to the mounting attacker's taunt (0x61)"),
    (7996, 8029, "walking up and getting on, from one side (0x5E; the defender 0x5F)"),
    (7998, 8027, "walking up and getting on, from the other side (0x5E; the defender 0x5F)"),
]
# Other constants in handlers read so far: {animation: text}
CHECK_ANIMS = {
    6807: "state 0x00 before the bell, idle", 6808: "state 0x00 before the bell, idle with +0x5C bit 0x10",
    7124: "state 0x1E the runner hopping over a ducker",
    7207: "state 0x0D shove", 8225: "state 0x0D shove, +0x58 bit 8", 8229: "state 0x0D shove, +0x58 bit 1",
    7209: "state 0x0F shove", 8227: "state 0x0F shove, +0x58 bit 0x10", 8231: "state 0x0F shove, +0x58 bit 2",
}


def check_labels():
    out = {}
    for up, down, text in GROUND:
        for a, way in ((up, "face up"), (down, "face down")):
            if a is None:
                continue
            defender = "DEFENDER" in text
            out.setdefault(a, []).append("check: ground strikes, %s, %s: %s" % (way, "defender" if defender else "attacker", text))
            if not defender:
                out.setdefault(a + 1, []).append("check: ground strikes, %s, defender's side of %d: %s" % (way, a, text))
    for a, text in CHECK_ANIMS.items():
        out.setdefault(a, []).append("check: " + text)
    return out


def stand_ins(nm_rom):
    """A few No Mercy wrestlers in the page's roster format (as nomercy_models.build_viewer makes them)."""
    main, arc = nm.Main(nm_rom), Archive(nm_rom)
    roster, meshes, textures = [], {}, {}
    for w in nm.roster(main, arc):
        if not w["name"] or len(roster) >= STAND_INS:
            continue
        nodes = []
        for slot, p in sorted(nm.model_parts(main, w["attires"][0]["appearance"]).items()):
            if not p["mesh"] or not p["pal"]:
                continue
            if p["mesh"] not in meshes:
                meshes[p["mesh"]] = decode_mesh(arc.read(p["mesh"]))
            key = "%d_%d_%08x" % (p["tex"], p["pal"], hash((tuple(p["layers"]), p.get("colours"))) & 0xFFFFFFFF)
            if key not in textures:
                tw, th, rgba, wrap = nm.composite(arc, p)
                textures[key] = {"w": tw, "h": th, "wrap": wrap, "png": base64.b64encode(png(tw, th, rgba)).decode()}
            nodes.append({"bone": nm.SLOT_BONE.get(slot, slot), "mesh": p["mesh"], "texkey": key,
                          "seamBones": nm.seam_bones(slot, meshes[p["mesh"]])})
        roster.append({"name": "%s (No Mercy stand-in)" % w["name"], "group": "0",
                       "costumes": [{"attire": 0, "nodes": nodes}]})
    nm_anims = {}
    for n in range(1, arc.count + 1):
        d = arc.read(n)
        if is_anim(d):
            nm_anims.setdefault(hashlib.md5(d).digest(), n)
    return nm.skeleton(main), roster, meshes, textures, nm_anims


def build_viewer(rom, nm_rom, out_path):
    arc = Archive(rom)
    if arc.game != "vpw2":
        sys.exit("expected the Virtual Pro Wrestling 2 ROM")
    sk, roster, meshes, textures, nm_anims = stand_ins(nm_rom)
    tags = json.load(open(NM_TAGS, encoding="utf-8")) if os.path.exists(NM_TAGS) else {}
    checks = check_labels()
    blob, anims, labels, new = bytearray(), [], {}, 0
    for n in range(ANIM_FIRST, arc.count + 1):
        d = arc.read(n)
        if not is_anim(d):
            continue
        anims.append([n, len(blob), len(d), "00" * 32])  # the per-animation records (frame events) are not found yet
        blob += d
        same = nm_anims.get(hashlib.md5(d).digest())
        if same is None:
            new += 1
            first = "new: not in No Mercy"
        else:
            tag = tags.get(str(same))
            first = "No Mercy %d" % same + (": " + tag if tag else "")
        labels[str(n)] = checks.get(n, []) + [first]
    data = {"skeleton": sk, "seams": [], "roster": roster, "arenas": [], "arenaNames": [],
            "meshes": {str(k): v for k, v in meshes.items()}, "textures": textures,
            "anims": anims, "labels": labels}
    page = open(os.path.join(HERE, "wcw_viewer.html"), encoding="utf-8").read()

    def rep(a, b):
        nonlocal page
        assert a in page, a
        page = page.replace(a, b)
    # the stand-ins are No Mercy models: their parts name their seam bones (as in nomercy_models.build_viewer)
    rep("const [sa, sb] = m.seam, sm = seams[node.bone];", "const [sa, sb] = m.seam, sm = node.seamBones || seams[node.bone];")
    rep("if (sm && sa > 0 && sb > 0)", "if (sm && (sa > 0 || sb > 0))")
    rep('"wcw_anim_tags"', '"vpw2_anim_tags"')
    rep('"wcw_anim_last"', '"vpw2_anim_last"')
    rep('"wcw_anim_tags.json"', '"vpw2_anim_tags.json"')
    rep("controls.target.set(0, 80, 0);",
        "controls.target.set(0, 80, 0);\n"
        "{ const c = new URLSearchParams(location.hash.slice(1)).get('cam');"
        " if (c) { const v = c.split(',').map(Number); camera.position.set(v[0], v[1], v[2]);"
        " if (v.length > 5) controls.target.set(v[3], v[4], v[5]); controls.update(); } }")
    rep("/*DATA*/null", json.dumps(data, separators=(",", ":")))
    rep("/*ANIMBLOB*/\"\"", '"' + base64.b64encode(bytes(blob)).decode() + '"')
    os.makedirs(os.path.dirname(os.path.abspath(out_path)), exist_ok=True)
    with open(out_path, "w", encoding="utf-8") as f:
        f.write(page)
    print("wrote %s: %d stand-in wrestlers, %d animations (%d not in No Mercy, %d with a check label)"
          % (out_path, len(roster), len(anims), new, sum(1 for n in checks if str(n) in labels)))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("cmd", choices=["viewer"])
    ap.add_argument("out", nargs="?", default=os.path.join(REPO, "_tools", "viewer", "vpw2_viewer.html"))
    ap.add_argument("--rom", default=os.path.join(REPO, "_roms", "Virtual Pro Wrestling 2 - Oudou Keishou (Japan).z64"))
    ap.add_argument("--nomercy", default=os.path.join(REPO, "_roms", "WWF No Mercy (USA) (Rev A).z64"))
    args = ap.parse_args()
    build_viewer(open(args.rom, "rb").read(), open(args.nomercy, "rb").read(), args.out)


if __name__ == "__main__":
    main()
