# sym: reverse-engineering knowledge index

There are three layers:

1. **Hand-written** (in git): `_re_docs/symbols/<game>/*.toml` and `types.h`. These hold names,
   prototypes, descriptions, status, notes, port location, struct field comments and enums.
2. **Computed by IDA** (git-ignored): `_tools/ida_<game>/export.json`. It holds every
   function's callers, callees, data xrefs, struct-field reads and writes, and Hex-Rays
   pseudocode. It is produced by the IDA database build.
3. **Index** (git-ignored): `_tools/sym/<game>.sqlite`, which merges layers 1 and 2.

```bash
py tools/sym/build.py --ida
```
That rebuilds the IDA database, the export and the index, and takes about a minute. Every
command takes `--game` (default `wcw`); `--game revenge` uses `tools/ida/revenge_build_idb.py`
and `_re_docs/symbols/revenge/`. `--game nomercy` uses `tools/ida/nomercy_build_idb.py` and
`_re_docs/symbols/nomercy/` (USA Rev 1 ROM, main + the match overlay ovl_e). After
editing only TOML or `types.h`, `sym.py` re-indexes by itself in a second or so. Rebuild with
`--ida` when prototypes or types change, so the pseudocode and field xrefs pick them up.

## Queries

| Command | Answers |
|---------|---------|
| `sym.py show NAME\|ADDR` | docs, prototype, callers, callees, globals used, fields read and written |
| `sym.py code NAME` | pseudocode |
| `sym.py tree NAME [-d N] [--up]` | call tree down, or callers up |
| `sym.py struct Wrestler` | field layout with descriptions and how many functions touch each field |
| `sym.py field Wrestler.spirit` | functions writing and reading a field |
| `sym.py enum [NAME]` | documented enum values |
| `sym.py find TEXT` | names, descriptions and fields matching TEXT |
| `sym.py todo [-n N]` | undocumented functions most connected to documented ones (what to name next) |
| `sym.py stats` / `check` | coverage, and `types.h` vs IDA layout |

In lists, `*` marks a documented function. Undocumented ones show as `sub_<addr>`.

## Workflow when documenting a function

1. `sym.py todo` or `sym.py show <caller>` to choose a function, then `sym.py code sub_XXXXXXXX`.
2. Add a `[[func]]` entry (and any fields or enums) to the right TOML file or `types.h`.
3. `py tools/sym/build.py --ida` if you added a prototype or type, so it propagates.
4. When the function is ported, set `port = "path/file.cpp"` and tag the C++ code with
   `// N64 0x800A0860`.

## Cross-game matching

- `match_consts.py`: pairs functions of two games by their constant sets.
- `match_calls.py`: spreads names from already-paired functions along the call graph (constants,
  size and agreeing neighbours); output TSV `name, src addr, dst addr, doc, score`.
- `merge_matches.py`: merges the three matchers' Revenge -> No Mercy output into
  `_re_docs/symbols/nomercy/from_revenge.toml` (drops clashes and names already given by hand).
- `merge_carry.py`: the general merge for any two games into `_re_docs/symbols/<dst>/from_<src>.toml`;
  `--resolve` weighs a pair against a name the destination already has (Revenge's World Tour names),
  `--back-refs` also takes the pairs the source's descriptions name (an earlier match the other way).
- `match_calls.py --strict-seeds`: seeds only from pairings made against `--src`, for a destination whose
  names came from a third game.
- `align_tables.py` / `table_symbols.py`: line up the state and AI-mode tables with an earlier game's and
  write `states.toml` / `ai.toml` (a one-call handler is scored by the function it calls; `--floor`).
- `map_fields.py`: struct offsets and globals from paired functions (`--loose`, `--streams N`,
  `--dst-ptr` / `--src-ptr` record-pointer globals, `--ctx-globals`); `fields_header.py` drafts a struct
  from its votes.
- For a destination that is the earlier game (World Tour paired with Revenge, 2026-12-10): `prior_pairs.py` reads
  the earlier match the other way back from the source's symbol files and their git history (`--rev`);
  `merge_carry.py --prior` takes it, `--tables` the handler line-up and `--annotate` names files whose names are
  noted but never replaced; `align_tables.py --paired` names each destination handler by its paired source
  function, and `--pairs-out` writes the line-up for `--tables`.
- `pairs.py`: writes each `[[func]]` entry's structured `pair` field from its pairing prose, the port's
  `// <Game>:` header line and `from_<game>.toml` names (re-run safe; `--check`). `merge_carry.py` and
  `table_symbols.py` call it after rewriting a file.
- `concordance.py`: the cross-game table `_re_docs/symbols/CONCORDANCE.md` / `concordance.json` (`--check` is the
  CTest `symbols_concordance`; `--verify` checks the ROM offsets); see `_re_docs/README.md`.
- `games.py`: what the tools need per game (title, match overlay range, tables, C++ file prefix and
  namespace, the tree's folder and the game it is ported from). Add a game there first.
