# Shared notes

What applies to more than one game lives here. Each game's own notes are in `games/<game>/docs/`
(the system pages: states, strikes, grapples, pins, AI, models, ...), its symbol tables in
`games/<game>/symbols/`, and its generated counts in `games/<game>/STATUS.md`.

## Start here

- [`engine_overview.md`](engine_overview.md): what the five games have in common: where the code lives,
  one frame, wrestlers and states, input, moves and animation, health and spirit, how a match ends, the
  CPU. Each game's notes describe what differs from this.
- [`glossary.md`](glossary.md): the terms the notes and the decompiled code use with a fixed meaning.
- Each game's `docs/README.md` opens with the same list of topics and the page that covers each (No
  Mercy's lists its pages under "System docs").

## Methodology

- [`methodology/decomp_conventions.md`](methodology/decomp_conventions.md): how the C++ is written: one
  function per original, the `// N64` tags, undecompiled stops, divide traps, host variables and the
  RDRAM image, named addresses, values and bits, readable code, the checks.
- [`methodology/symbol_files.md`](methodology/symbol_files.md): the symbol files, the source of truth:
  the files, the entry format, confidence and `name_basis`, which keys the tools write, the tools.
- [`methodology/workflow.md`](methodology/workflow.md): how a game gets decompiled: set-up, pairing
  with an earlier game, batches of groups with audit, consolidation, the checks that keep it honest.

## Reference

- [`QUESTIONS.md`](QUESTIONS.md): the tracker for open questions, grouped by how to settle them. Add new
  ones there; when one is answered, record it in its doc and remove it.
- [`provenance/questions_history.md`](provenance/questions_history.md): the tracker as it stood on
  2026-12-20, with how earlier questions were settled. A record, not maintained.
- [`possible_bugfixes.md`](possible_bugfixes.md): behaviour in the original that looks like a bug, kept
  faithfully in the decomp and listed for a port to decide on.
- [`concordance/CONCORDANCE.md`](concordance/CONCORDANCE.md) and `concordance.json`: the same function,
  state, AI mode or global of the five games in one row (below).
- `file_formats/`: the ROM data formats shared by the games:
  [`asset_archive.md`](file_formats/asset_archive.md) (the numbered file archive, its LZSS compression and
  what the files hold; tool `tools/rom/aki_archive.py`), [`wrestler_models.md`](file_formats/wrestler_models.md)
  (mesh parts, seam skinning, CI4 textures, the roster → costume → body tables),
  [`animations.md`](file_formats/animations.md) (the 19-joint skeleton, the posing maths, the streamed
  animation format, the previewer `tools/rom/worldtour_models.py viewer`).
- `gamefaq/` (git-ignored): public FAQs used for names, controls and move lists; taken as accurate.

## Comparing the games: the concordance

`concordance/CONCORDANCE.md` (to read) and `concordance/concordance.json` (for scripts) put the same
function, state, AI mode or global of the five games in one row: World Tour (`worldtour`), Revenge
(`revenge`), WrestleMania 2000 (`wm2000`), No Mercy (`nomercy`), VPW2 (`vpw2`). Both are generated;
regenerate them after changing a symbol file, a `// N64 0x...` tag or comment in a `src/` tree, or a
`states_and_modes.md` line-up:

```bash
py tools/sym/concordance.py            # rewrite both files
py tools/sym/concordance.py --check    # what CTest symbols_concordance runs: fails when they are stale
py tools/sym/concordance.py --verify   # check the ROM offsets against the ROMs, IDA images and functions.toml
```

- **Where the links come from.** Each `[[func]]` entry's `pair` field (`pair = { game = "nomercy", addr = 0x...,
  method = "...", status = "likely" }`, or a list), which `py tools/sym/pairs.py` writes from the entry's own
  prose ("As No Mercy NAME (0x...)", "Matches World Tour ...", "[Paired with ...]", the table line-up), the
  decomp's `// No Mercy:` / `// Revenge:` header line, or, for a rewritten `from_<game>.toml` entry, the same
  name. `merge_carry.py` and `table_symbols.py` refresh it when they rewrite a file; `desc` is unchanged. A
  pairing the decomp says is "Not the same function" gets status `rejected` and is not followed. States and AI
  modes come from the `states_and_modes.md` line-ups (names from each game's enum TOMLs); globals from their
  descriptions and, as `guess`, an identical name with the game they were named from.
- **Rows.** Links are chained, so World Tour -> Revenge -> No Mercy and WrestleMania 2000 / VPW2 -> No Mercy end
  up in one row. Where one entry claims two functions of a game, only the best claim is followed (the decomp's
  header, then the stronger status); the others are kept in the row's `other_claims`. A row with two entries of
  one game (a wrapper and its body, one handler serving two states) is marked `ambiguous`.
- **Per function**: address, name, symbol file and status, segment (`main` or the match overlay's id), ROM
  offset, and the decompilation file and line of its `// N64` tag; per link: method and status. The status is
  the pairing's, mostly unchecked: treat `guess` as a lead.
- **ROM offsets.** Main is copied by IPL3 from ROM 0x1000 to the header's entry point 0x80000400, so ROM =
  addr - 0x80000400 + 0x1000; a match-overlay address is addr - vram + the overlay's ROM start (table at the end
  of CONCORDANCE.md, from the IDA build scripts). bss has none.
- **Using it**: find a name in CONCORDANCE.md to see its counterparts; in a script, load the JSON and index
  `functions[i]["games"][game]`. `py tools/sym/sym.py --game G show NAME` still gives one game's detail.
