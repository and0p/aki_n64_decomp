# Virtual Pro Wrestling 2 symbol files

Same format as `../../worldtour/symbols/README.md`. Addresses are for the Japanese ROM (SHA1 `82dd25a0…`,
`_roms/Virtual Pro Wrestling 2 - Oudou Keishou (Japan).z64`). The match overlay is ovl_d
(`0x800E6AF0`), the one holding `rng_match`. There is no recomp for this game: the IDA build
(`py tools/sym/build.py --game vpw2 --ida`) finds function starts itself.

- `match.toml`: the first landmarks, read from this game's code.
- `from_nomercy.toml`: names carried over from No Mercy by `match_games.py`, `match_consts.py` and
  `match_calls.py`, merged by `tools/sym/merge_carry.py`. Unchecked; the text after "No Mercy:" in
  a description, and any state or mode number inside a name, is No Mercy's.
- `states.toml`, `ai.toml`: the state and AI mode handlers under this game's own numbers, written by
  `tools/sym/table_symbols.py --game vpw2` from the tables lined up with No Mercy's. Regenerate
  rather than edit by hand until a handler is checked; a checked handler should move to its own
  file first, since the script rewrites these two.
