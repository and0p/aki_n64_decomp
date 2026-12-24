# The symbol files

`games/<game>/symbols/` is the hand-maintained source of truth for what is known about a game's code:
names, prototypes, descriptions, confidence, where the decompilation holds each function, struct layouts
and enums. The query tool (`tools/sym/sym.py`), the IDA database build, the header generators and the
status pages all read these files. Callers, callees and xrefs are **not** written here; they are computed
from the IDA database by `tools/sym/build.py` into the git-ignored index `_local/sym/<game>.sqlite`.
Markdown notes should point at symbol names rather than repeat these tables.

## Files

- `types.h`: the recovered structs, in plain C with N64 alignment. Each field's trailing comment is its
  description (`?` marks a guess). `tools/decomp/fields.py` lays it out and writes the decompilation's
  `<prefix>_types.h`.
- `*.toml`: one file per subsystem (`match`, `wrestler`, `ai`, `moves`, `models`, ...), each holding
  functions, globals and enums. `bulk.toml` holds short helpers named in one pass over the overlay;
  move an entry to its subsystem file when it is studied properly. `globals.toml` holds most `[[data]]`
  entries, `libultra.toml` the library.
- `from_<game>.toml`: functions named after their counterpart in another game by the matchers
  (`tools/sym/merge_carry.py`); `was` is the name an entry replaced. Unchecked until read in this game's
  code; the text after "No Mercy:" (or another game's name) in a `desc` is that game's.
- `states.toml`, `ai.toml`: the state and AI-mode handlers under the game's own table numbers. For the
  games lined up with an earlier one, `tools/sym/table_symbols.py` writes them; regenerate rather than
  edit until a handler is checked.
- `state_enum.toml`, `ai_mode_enum.toml`, `enums.toml`: the names the decompilation uses for states, AI
  modes, value sets and flag bits (generated into `<prefix>_state_ids.h`, `<prefix>_ai_mode_ids.h`,
  `<prefix>_enums.h`).
- `functions.toml`: every function's start and size, one line each, in a `[[section]]` per part of the ROM
  (overlays share addresses). No names: those stay in the `[[func]]` entries. Hand-maintained: correct a
  wrong size here, from the machine code. The first version came from jessetbh's recomp disassembly and is
  not re-imported. The IDA build and `gen_dj_symbols.py` read it. VPW2 has none; its IDA build finds the
  starts itself.

## Entry format

```toml
[[func]]
addr   = 0x800A0860            # N64 address (overlay functions are the match overlay's addresses)
name   = "wrestler_add_spirit"
proto  = "void wrestler_add_spirit(struct Wrestler *w, s16 delta)"   # plain C
desc   = "One line: what it does."
status = "confirmed"           # confirmed | likely | guess: how sure the name and desc are
notes  = "Optional longer notes, edge cases, open questions."
name_basis = ["code"]          # what the name rests on (below)
decomp     = "games/worldtour/src/wt_wrestler.cpp"   # written by decomp_status.py from the // N64 tags
decompiled = "full"            # full | partial (an *_UNDECOMPILED guard is left); written by decomp_status.py
validated  = "recording"       # recording | none: checked by the old recordings (No Mercy only); kept by decomp_status.py
pair   = { game = "revenge", addr = 0x80000854, method = "call graph (score 1.42)", status = "likely" }
                               # written by tools/sym/pairs.py from the desc's pairing prose (or a list); do not edit

[[data]]
addr = 0x800F16EC
name = "g_match_clock"
type = "struct MatchClock"     # plain C, may be an array: "s16[4]"
desc = "..."
status = "confirmed"

[[enum]]
name = "ring_side"
desc = "..."
values = { Far = 0, Right = 1, Near = 2, Left = 3 }
kind = "bits"                  # optional: a flag word's named bits (namespace after the field)
```

- `status` says how sure the **name and description** are: `confirmed` is backed by reading this game's
  code (or code plus a memory snapshot), `likely` by strong but indirect evidence, `guess` anything
  weaker. It says nothing about the decompilation; no tool changes it.
- `name_basis`: any of `code` (read in this game's code), `tag` (agrees with the animation tags),
  `recording` (seen in a recording or RAM), `earlier_game` (matched from another game), `recomp_symbols`
  (a library name from the recomp's symbol dump), or `unknown`. A `confirmed` name should have at least
  one of `code`, `tag`, `recording`.
- Keys written by tools are rewritten on every run and never edited by hand: `decomp`, `decompiled`,
  `validated` (`decomp_status.py`), `pair` (`pairs.py`), and No Mercy's `gen_sets_states`,
  `gen_sets_modes`, `gen_plays_anims`, `gen_computed`, `gen_entered_from` (`static_checks.py --write-facts`:
  what the machine code sets, starts and is entered from).

## Renaming

A name that turns out wrong is renamed everywhere (symbol file, C++, docs), with the old name noted
(`was`, or "renamed from" in the notes). The matchers' names in `from_<game>.toml` are leads, not facts,
until the function is read in this game's code.

## Tools

| Command | Does |
|---|---|
| `py tools/sym/build.py --game G --ida` | builds the IDA database from the ROM and `functions.toml`, exports it, rebuilds the index (about a minute; `sym.py` re-indexes by itself after a TOML edit) |
| `py tools/sym/sym.py --game G show NAME` / `code NAME` / `tree NAME` / `struct S` / `field S.f` / `enum` / `find TEXT` / `todo` / `stats` / `check` | queries over the index (see `tools/sym/README.md`) |
| `py tools/decomp/gen_globals.py --game G` / `gen_enums.py` / `gen_states.py` | the generated headers (`--check` is the CTest case) |
| `py tools/decomp/gen_states.py --game G` without the game's image | rewrites the state and AI-mode notes from the TOML, taking each handler from the header (following "Renamed from" notes) |
| `py tools/decomp/name_check.py --game G` | lists functions whose C++ name is not their symbol-file name (`--check` is the CTest case) |
| `py tools/decomp/fields.py --game G header OUT` | `<prefix>_types.h` from `types.h` |
| `py tools/decomp/decomp_status.py` | `decomp` / `decompiled` / `validated` from the `// N64` tags (No Mercy) |
| `py tools/sym/pairs.py` | the `pair` fields from the pairing prose |
| `py tools/sym/concordance.py` | `docs/concordance/`: the five games side by side |
| `py tools/decomp/status_md.py` | `games/*/STATUS.md` and the README table |
