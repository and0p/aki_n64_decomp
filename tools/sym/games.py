"""What the tools need to know about each game, in one place.

    from games import GAMES, title, src_dir
    GAMES["revenge"]["overlay"]   # the match overlay's text range
    src_dir("worldtour")          # "games/worldtour/src" (repository-relative)

The game ids are the folder names under games/: nomercy, wm2000, revenge, worldtour, vpw2.

Keys per game (only what is known; a missing key means the tool does not support that game yet):
  title      the name used in descriptions ("No Mercy: ..."), and what other games' descriptions call it
  overlay    (start, end) of the match overlay's text
  states     "ADDR:COUNT" of the state handler table;  modes: the same for the AI mode table
  prefix     file prefix of the C++ tree games/<game>/src/ ("nm_", "vp_")
  ns         C++ namespace of that tree
  derived_from  the game whose C++ the tree was decompiled from by difference (its counterparts; default nomercy)
  strict_aliasing  False when the tree is built with -fno-strict-aliasing (games/<game>/CMakeLists.txt)

Paths: every game's material sits under games/<game>/ (src, symbols, docs, replays, regions.toml);
ROM-derived and generated working files (IDA databases, the query index, scratch) sit under the
git-ignored _local/. The helpers below return repository-relative paths; join them with REPO.
"""
import os

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
LOCAL = "_local"

GAMES = {
    "worldtour": dict(title="World Tour", overlay=(0x80090000, 0x800E5F70), states="0x800E723C:120",
                      modes="0x800E7AE0:48", prefix="wt_", ns="wt", derived_from="revenge", strict_aliasing=False),
    "revenge": dict(title="Revenge", overlay=(0x80090000, 0x800E2B10), states="0x800E2FF0:146",
                    modes="0x800E3660:62", prefix="rv_", ns="revenge", strict_aliasing=False),
    "wm2000": dict(title="WrestleMania 2000", overlay=(0x800E1B90, 0x8014C640), states="0x8014CD00:189",
                   modes="0x8014D960:125", prefix="wm_", ns="wm2000", derived_from="nomercy", strict_aliasing=False),
    "nomercy": dict(title="No Mercy", overlay=(0x800D9960, 0x80144670), states="0x80144CF0:211",
                    modes="0x80145A10:145", prefix="nm_", ns="nm", strict_aliasing=True),
    "vpw2": dict(title="Virtual Pro Wrestling 2", overlay=(0x800E6AF0, 0x801515F0), states="0x80152130:179",
                 modes="0x80152E20:136", prefix="vp_", ns="vpw2", strict_aliasing=False),
}


def title(game):
    return GAMES.get(game, {}).get("title", game)


def prefix(game):
    return GAMES[game]["prefix"]


def game_dir(game):
    """The game's folder: "games/nomercy"."""
    return "games/%s" % game


def src_dir(game):
    """The C++ tree: "games/nomercy/src"."""
    return "games/%s/src" % game


def symbols_dir(game):
    """The hand-written symbol files: "games/nomercy/symbols"."""
    return "games/%s/symbols" % game


def docs_dir(game):
    """The game's reverse-engineering notes: "games/nomercy/docs"."""
    return "games/%s/docs" % game


def ida_dir(game, suffix=""):
    """The IDA build's folder (git-ignored): "_local/ida_nomercy", "_local/ida_nomercy_c"."""
    return "%s/ida_%s%s" % (LOCAL, game, suffix)


def sqlite_path(game):
    """The query index (git-ignored): "_local/sym/nomercy.sqlite"."""
    return "%s/sym/%s.sqlite" % (LOCAL, game)


def derived_from(game):
    return GAMES[game].get("derived_from", "nomercy")


def prefixes():
    return tuple(g["prefix"] for g in GAMES.values() if "prefix" in g)
