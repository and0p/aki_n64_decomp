Reverse engineering docs will live in this folder.

Subfolders TBD, some ideas:

individual_games/
    one folder for each game for things we find that are specific to them
file_formats/
    one markdown for each file type we derive from ROMs

other findings go in MD files right in this folder?

## Index

- `state_comparison.md`: checking the library against the original frame by frame (built for No Mercy:
  `tools/trace/`, the decompilation in `src/nomercy/`)
  (golden traces from the emulator, a shared field list, diffing, the recompiled code as oracle).
- `QUESTIONS.md`: the tracker for open questions, grouped by how to settle them (viewer, RAM,
  code). Add new ones there; when one is answered, record it in its doc and remove it.
- `individual_games/wcw_world_tour/match_state.md`: World Tour in-match RAM layout (clock,
  wrestler array, spirit, positions, joints, action state and animation ids), and how to read
  RDRAM out of the recomp from IDA (helper: `tools/ida/n64mem.py`).
- `individual_games/wcw_world_tour/moves.md`: move sets (222 slots per wrestler), the packed
  24-byte move record, the animation lookup, and the asset archive file table and loader.
- `individual_games/wcw_world_tour/animation_states.md`: which states and pickers start the
  generic animations 2901–3027, checked against Andrew's hand tags (`anim_tags.json`).
- `individual_games/wcw_world_tour/grapples.md`: the grapple flow: lock-up, input window,
  what each input does, the defender's reversal roll, breaks.
- `individual_games/wcw_world_tour/match_options.md`: the match modes and options from the
  menus, and the option globals seen in code so far.
- `individual_games/wcw_world_tour/movement.md`: directions, walking and walk speed, running,
  ring/arena bounds and wrestler-to-wrestler push-apart.
- `individual_games/wcw_world_tour/arena.md`: ring, ropes, barrier, crowd and entrance
  geometry, and how it lines up with the collision boxes.
- `individual_games/wcw_world_tour/frame_loop.md`: the 30 Hz frame loop, input and button
  remapping, and the random number generators.
- `individual_games/wcw_world_tour/strikes.md`: starting a strike, the hit test and joint radii, hit reactions and their odds, blocking and just-frame block counters.
- `individual_games/wcw_world_tour/knockdown.md`: where a wrestler goes after a move, time spent down, get-up options, corner slump and running into the post.
- `individual_games/wcw_world_tour/ai.md`: the CPU opponent: AI block, difficulty and perception noise, situation classes, how modes are chosen, mode list (first pass).
- `individual_games/wcw_world_tour/tag_team.md`: legal man, tags and the corners, tag-in bookkeeping, saves.
- `individual_games/wcw_world_tour/outside_ring.md`: climbing in and out, crowd weapons, the turnbuckle.
- `individual_games/wcw_world_tour/body_parts.md`: body-part condition: how parts get hurt, the four effects (weaker attacks, slower legs, injured idle, submissions), carry-over between matches.
- `individual_games/wcw_world_tour/match_end.md`: pin count and kick-out formula, submissions, TKO, count-out and time-limit decisions, the rule switches and how results are recorded.
- `individual_games/wcw_world_tour/decomp_plan.md`: plan for the World Tour match overlay decomp (port by
  difference from Revenge's C++ in `src/revenge`; pairing, record layouts, tools, the `src/wt` tree and the port
  briefs done 2026-12-10; batches). `states_and_modes.md` beside it: every World Tour state and AI mode beside
  the Revenge entry it lines up with (generated, unchecked).
- `individual_games/wcw_revenge/README.md`: Revenge compared with World Tour: index of the Revenge
  pages, tooling (IDA build, symbols, function matching), memory layout, first landmarks (146
  states, 62 AI modes, 944-byte wrestler). Per-system pages beside it: `states.md`, `wrestler.md`,
  `strikes.md`, `weapons.md`, `matches.md` (match types, falls, run-ins, battle royal), `ai.md`,
  `moves.md`, `controls.md`, `models.md` (attires, palette recolouring), `arena.md`.
- `individual_games/wcw_revenge/decomp_plan.md`: plan for the Revenge match overlay decomp (port by
  difference from No Mercy, as VPW2; pairing, record layouts, tools and tree done 2026-12-10; batches).
  `states_and_modes.md` beside it: every Revenge state and AI mode beside the No Mercy entry it lines up
  with (generated, unchecked); `handlers_wt.toml`: the World Tour line-up that named the handlers before.
- `individual_games/wwf_wrestlemania_2000/decomp_plan.md`: plan for the WrestleMania 2000 (USA V1.2) match
  overlay decomp (port by difference from No Mercy; pairing, record layouts, tools, the `src/wm2000` tree and
  the port briefs done 2026-12-11; batches). `states_and_modes.md` beside it: every WrestleMania 2000 state and
  AI mode beside the No Mercy entry it lines up with (generated, unchecked). Symbols in `symbols/wm2000/`.
- `individual_games/wwf_no_mercy/README.md`: No Mercy compared with Revenge: ROM revision, tooling,
  memory layout, first landmarks (211 states, 145 AI modes, 856-byte wrestler) and the engine changes.
- `individual_games/wwf_no_mercy/*.md`: No Mercy system docs (frame loop, movement, strikes, grapples,
  pins and holds, damage and spirit, match rules, AI), listed in its README.
- `individual_games/wwf_no_mercy/wrestler_models.md`: how No Mercy builds a wrestler's model from a
  63-byte appearance (attire records in file 1, the builder, part slots and texture layers).
- `individual_games/virtual_pro_wrestling_2/port_log.md`: generated per-function notes of the VPW2 port
  (differences from No Mercy, audit doubts, fields to name, questions).
- `individual_games/virtual_pro_wrestling_2/decomp_plan.md`: plan for the VPW2 match overlay decomp
  (port by difference from No Mercy; what is needed first; batches).
- `individual_games/virtual_pro_wrestling_2/README.md`: Virtual Pro Wrestling 2 (Japan), first notes:
  ROM identity, the overlay table and memory layout (match overlay ovl_d at `0x800E6AF0`), first
  landmarks (179 states, 136 AI modes), the archive (13,090 files), tooling. Symbols in
  `symbols/vpw2/`; IDA build `py tools/sym/build.py --game vpw2 --ida` (main + match overlay ovl_d).
- `individual_games/virtual_pro_wrestling_2/states_and_modes.md`: every VPW2 state and AI mode beside
  the No Mercy entry it lines up with (generated, unchecked).
- `symbols/nomercy/`: WWF No Mercy symbols (USA **Rev 1** addresses), same format; IDA build
  `py tools/sym/build.py --game nomercy --ida` (main + match overlay ovl_e).
- `file_formats/asset_archive.md`: the ROM's numbered file archive, its LZSS compression and a
  map of which files hold what (tool: `tools/rom/aki_archive.py`, with `survey` for the map).
- `file_formats/wrestler_models.md`: wrestler mesh parts, seam skinning, CI4 textures, and
  the roster → costume → body type / head variant tables that pick the files.
- `file_formats/animations.md`: the 19-joint skeleton, the posing maths, the streamed
  animation file format, and the animation previewer (`tools/rom/wcw_models.py viewer`).
- `individual_games/wcw_world_tour/ida_database.md`: building the static MIPS IDA database
  with Hex-Rays (`tools/ida/wcw_build_idb.py`).
- `symbols/wcw/`: **the source of truth for named functions, globals, enums and structs**
  (TOML plus `types.h`; `from_revenge.toml` and the `[Paired with Revenge ...]` notes pair it with Revenge,
  and the record fields carry Revenge's names since 2026-12-10). Query it with `py tools/sym/sym.py`; see `tools/sym/README.md`.
  Markdown notes should point at symbol names rather than repeat these tables.
- `symbols/CONCORDANCE.md` / `symbols/concordance.json`: the five games side by side (see below).
- `gamefaq/`: two public FAQs (move lists per wrestler, finisher rules). Treated as accurate;
  they were used to name move slots in `moves.md`.

## Comparing the games: the concordance

`symbols/CONCORDANCE.md` (to read) and `symbols/concordance.json` (for scripts) put the same function, state,
AI mode or global of the five games in one row: World Tour (`wcw`), Revenge (`revenge`), WrestleMania 2000
(`wm2000`), No Mercy (`nomercy`), VPW2 (`vpw2`). Both are generated; regenerate them after changing a symbol
file, a `// N64 0x...` tag or comment in `src/`, or a `states_and_modes.md` line-up:

```bash
py tools/sym/concordance.py            # rewrite both files
py tools/sym/concordance.py --check    # what CTest symbols_concordance runs: fails when they are stale
py tools/sym/concordance.py --verify   # check the ROM offsets against the ROMs, IDA images and recomp dumps
```

- **Where the links come from.** Each `[[func]]` entry's `pair` field (`pair = { game = "nomercy", addr = 0x...,
  method = "...", status = "likely" }`, or a list), which `py tools/sym/pairs.py` writes from the entry's own
  prose ("As No Mercy NAME (0x...)", "Matches World Tour ...", "[Paired with ...]", the table line-up), the
  port's `// No Mercy:` / `// Revenge:` header line, or, for a rewritten `from_<game>.toml` entry, the same
  name. `merge_carry.py` and `table_symbols.py` refresh it when they rewrite a file; `desc` is unchanged. A
  pairing the port says is "Not the same function" gets status `rejected` and is not followed. States and AI
  modes come from the `states_and_modes.md` line-ups (names from each game's enum TOMLs); globals from their
  descriptions and, as `guess`, an identical name with the game they were named from.
- **Rows.** Links are chained, so World Tour -> Revenge -> No Mercy and WrestleMania 2000 / VPW2 -> No Mercy end
  up in one row. Where one entry claims two functions of a game, only the best claim is followed (the port's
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
