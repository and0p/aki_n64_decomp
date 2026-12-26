"""Resolve a segment reference by id/prefix or by project name.

    d502c1db                 a segment or draft id or unique prefix
    singles                  the singles match segment
    singles/neutral          the Neutral hub under that match
    singles/rear             a hub short name
"""
from __future__ import annotations

from pathlib import Path

HUB_ALIASES = {
    "neutral": "Neutral",
    "grapple-range": "Grapple Range",
    "rear": "Behind Opponent",
    "dazed": "Opponent Dazed",
    "opponent-down": "Kneeling",
    "running": "Opponent Running",
    "run-p1": "P1 Running",
    "corner": "Opponent in Corner",
    "hang": "Corner Hang",
    "perched": "On Turnbuckle",
    "lockup-front-weak": "Front Lock-up Weak",
    "lockup-front-strong": "Front Lock-up Strong",
    "lockup-rear": "Rear Lock-up",
    "lockup-corner": "Corner Lock-up",
    "ring-apron": "Opponent on Apron",
    "apron-ring": "P1 on Apron",
    "apron-apron": "Both on Apron",
    "ring-floor": "Opponent on Floor",
    "apron-floor": "Apron over Floor",
    "floor-apron": "P1 on Floor, P2 on Apron",
    "floor-ring": "P1 on Floor",
    "floor": "Both on Floor",
    "near-table": "Near Announce Table",
    "raised": "Near Announce Table",
    "on-table": "P1 on Table",
    "table-top": "P1 on Table",
    "weapon": "Holding Weapon",
    "weapon-opp": "Opponent Holding Weapon",
    "weapon-p2": "Opponent Holding Weapon",
    "floor-feature": "Opponent at Barricade",
    "barricade": "Opponent at Barricade",
    "ramp": "Ramp",
    "entrance-stage": "Entrance Stage",
    "hallway": "Hallway",
    "bar": "Bar",
    "garage": "Parking Garage",
    "boiler-room": "Boiler Room",
    "locker-room": "Locker Room",
    "steps": "At Ring Steps",
    "special": "Full Energy",
    "low-health": "Low Health",
    "cpu": "CPU vs CPU",
    "at-ropes": "Opponent at Ropes",
    "ring-neutral": "Neutral",
    "ring-grapple": "Grapple",
    "ring-rear": "Rear",
    "ring-down": "Kneeling",
    "down": "Kneeling",
    "prone": "Prone",
    "supine": "Supine",
    "ring-corner": "Corner",
    "ring-ropes": "Ropes",
    "ring-turnbuckle": "Turnbuckle",
    "ring-dazed": "Dazed",
    "ring-special": "Full Energy",
    "ring-low-health": "Low Health",
    "apron": "Apron",
    "front-lockup-weak": "Front Lock-up Weak",
    "front-lockup-strong": "Front Lock-up Strong",
    "rear-lockup": "Rear Lock-up",
    "rear-lockup-strong": "Rear Lock-up Strong",
    "corner-lockup": "Corner Lock-up",
    "corner-lockup-strong": "Corner Lock-up Strong",
    "corner-hang": "Corner Hang",
    "turnbuckle-standing": "Opponent Standing",
    "turnbuckle-downed": "Opponent Downed",
    "turnbuckle-outside": "Opponent Outside",
    "climb-back-down": "Climb Back Down",
    "landing-standing": "Landing Attack (Standing)",
    "missing-standing": "Missing Attack (Standing)",
    "block-counter": "Block/Counter",
    "hold-to-stay": "Hold to Stay",
    "taunt": "Taunt (from Stay)",
    "landing-downed": "Landing Attack (Downed)",
    "missing-downed": "Missing Attack (Downed, Gets Up)",
    "landing-outside": "Landing Attack (Outside)",
    "missing-outside": "Missing Attack (Outside)",
    "p2-special-dive": "P2 Special Dive",
    "dazed-ends-naturally": "Ends Naturally",
    "dazed-spun-by-p1": "Spun",
    "dazed-p2-mashes": "P2 Mashes Out",
    "dazed-hit-weak": "Hit While Dazed (Weak)",
    "dazed-hit-strong": "Hit While Dazed (Strong)",
    "dazed-counter": "Counter",
}


def headers(project: Path | str) -> list[dict[str, str]]:
    project = Path(project)
    out: list[dict[str, str]] = []
    for draft, folder in ((False, project / "segments"), (True, project / ".local" / "drafts")):
        if not folder.is_dir():
            continue
        for p in sorted(folder.glob("*.segment")):
            h: dict[str, str] = {}
            for line in p.read_text().split("\n---", 1)[0].splitlines()[1:]:
                if ":" in line:
                    k, v = line.split(":", 1)
                    h.setdefault(k.strip(), v.strip())
            h["id"] = h.get("id", p.stem)
            h["draft"] = "1" if draft else ""
            out.append(h)
    return out


def by_id(project: Path | str, ref: str) -> str | None:
    hits = []
    for folder in (Path(project) / "segments", Path(project) / ".local" / "drafts"):
        if folder.is_dir():
            hits += [p.stem for p in folder.glob("*.segment") if p.stem.startswith(ref)]
    if len(hits) == 1:
        return hits[0]
    if len(hits) > 1:
        raise KeyError(f"{ref}: {len(hits)} segments or drafts match")
    return None


def _tags(h: dict[str, str]) -> set[str]:
    return set(h.get("tags", "").split())


def resolve(project: Path | str, ref: str) -> str:
    ref = str(ref).strip()
    hit = by_id(project, ref)
    if hit:
        return hit
    if "/" not in ref:
        config, hub = ref.lower(), None
    else:
        config, hub = (x.strip().lower() for x in ref.split("/", 1))
    saved = [h for h in headers(project) if not h.get("draft")]
    # The match-start segment whose setup nodes carry the config's tag.
    of_config = {h.get("parent") for h in saved if f"cfg-{config}" in _tags(h)}
    matches = [h for h in saved if "match-start" in _tags(h) and h["id"] in of_config]
    if not matches:
        raise KeyError(f"{ref}: no match segment for {config!r}")
    if not hub:
        return matches[0]["id"]
    title = HUB_ALIASES.get(hub)
    match_id = matches[0]["id"]
    parents = {h["id"]: h.get("parent") for h in headers(project)}

    def under_match(node_id: str) -> bool:
        seen = set()
        while node_id in parents and node_id not in seen:
            seen.add(node_id)
            parent = parents[node_id]
            if parent == match_id:
                return True
            node_id = parent
        return False

    hits = []
    for h in headers(project):
        if not ({"hub", "gameplay"} & _tags(h)) or not under_match(h["id"]):
            continue
        ht = h.get("title", "").lower()
        if (title and ht == title.lower()) or ht == hub or ht.replace("-", " ") == hub.replace("-", " "):
            hits.append(h)
    if len(hits) == 1:
        return hits[0]["id"]
    if len(hits) > 1:
        raise KeyError(f"{ref}: {len(hits)} hubs match")
    raise KeyError(f"{ref}: no hub or case {hub!r} under {config}")
