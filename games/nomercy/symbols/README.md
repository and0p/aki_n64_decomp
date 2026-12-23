# No Mercy symbol files

Same format as `../../worldtour/symbols/README.md`. Addresses are for the **USA Rev 1** ROM (SHA1 `91cee3d0…`,
the one the No Mercy recomp uses; `_roms/WWF No Mercy (USA) (Rev A).z64`), not Rev 0. Start
from the earlier games' names: when a No Mercy function is matched to a Revenge or World Tour
one, give it the same name and say in `desc` how it was matched.

## Keys beyond the shared format

Written by hand:

- `status`: how sure the **name and desc** are (`confirmed`, `likely`, `guess`). It says nothing about
  the decomp; no tool changes it.
- `name_basis`: what the name rests on, any of `code` (read in this game's code), `tag` (agrees with
  Andrew's animation tags), `recording` (seen in a recording or RAM), `earlier_game` (matched from
  Revenge / World Tour), `recomp_symbols` (the recomp's symbol dump), or `unknown`. Seeded on
  2026-11-04 from what each desc said; keep it up to date when a name is checked. A `confirmed` name
  should have at least one of `code`, `tag`, `recording` (`static_checks.py` lists the ones that do not).

Written by tools (rewritten on every run, never edit by hand):

- `decomp`, `decompiled` (`full` / `partial`: an NM_UNDECOMPILED guard is left), `validated` (`recording` /
  `none`: whether the frame-by-frame recordings, removed on 2026-12-14, checked it): `py tools/decomp/decomp_status.py`.
- `gen_sets_states`, `gen_sets_modes`, `gen_plays_anims`, `gen_computed`, `gen_entered_from`: what the
  machine code sets, starts and is entered from (state setters, ai_set_mode and its weighted pick
  tables, wrestler_set_anim), `gen_computed` naming the kinds it also sets through a value the analysis
  cannot resolve: `py tools/decomp/static_checks.py --write-facts`. Descs no longer list setters.

`py tools/decomp/static_checks.py --dossier games/nomercy/docs/state_graph.md`
writes the per-state and per-mode summary from the same facts. `--gate` (the CTest case
`static_checks`) fails on a new contradiction between the decomp and the machine code, an IDA fragment
or a prototype the calling convention contradicts; accepted ones are in
`tools/decomp/static_checks_baseline.txt`.
