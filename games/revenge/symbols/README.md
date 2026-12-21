# Revenge symbol files

Same format as `../../worldtour/symbols/README.md`. Names first came from World Tour (when a Revenge function is matched
to a World Tour one, it gets the same name and `desc` says how it was matched); since 2026-12-10 they are
also paired with No Mercy's for the decompilation (`../../revenge/provenance/decomp_plan.md`).

- `match.toml`: the first landmarks, read from this game's code.
- `from_worldtour.toml`, `bulk.toml`, `states_aligned.toml`: names from World Tour (`bulk.toml`: read from
  Revenge's pseudocode). A function among them that is paired with No Mercy has
  `[Paired with No Mercy NAME (0x...) by METHOD, STATUS]` at the end of its `desc` (`name kept` when the
  No Mercy pairing was the weaker evidence).
- `from_nomercy.toml`: names carried over from No Mercy by `match_games.py`, `match_consts.py`,
  `match_calls.py --strict-seeds`, merged by `tools/sym/merge_carry.py --back-refs --resolve`. Unchecked;
  the text after "No Mercy:" in a desc, and any state or mode number inside a name, is No Mercy's. `was`
  is the World Tour-based name the function had before, and the text after "Before:" its old desc.
- `states.toml`, `ai.toml`: the state and AI mode handlers under this game's own numbers, written by
  `tools/sym/table_symbols.py --game revenge` from the tables lined up with No Mercy's. Regenerate rather
  than edit by hand; the World Tour line-up that named them before is read from
  `../../revenge/provenance/handlers_wt.toml` into each desc ("Before").
- `globals.toml`: the state-handler context globals (Revenge's handlers take no argument) and the globals
  `map_fields.py` paired with named No Mercy ones.
- `types.h`: Revenge's own layout since 2026-12-10 (Wrestler, AiBlock), from `map_fields.py` against No
  Mercy and checked by hand in places; each field's comment gives its source and votes.
