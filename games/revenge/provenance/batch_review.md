# Batch review of Revenge (2026-12-24)

Every decompiled Revenge function was read again against its own machine code: names, prototypes, descriptions,
comments, constants and the C++ itself, in 31 batches, after scans over the whole game and a pass over the shared data.
There were no replays, so nothing here was checked by running the game. Text here uses the names as they were at the
time; the renames are in the table below.

## Result

- **458 findings in the batches** and 108 in the shared-data pass, each checked by a second reviewer that tried to
  disprove it. All 458 were confirmed, some with their wording corrected.
- Each reader also planted three false findings. The second reviewers rejected **all 93**, so their yes means something.
  Planted errors may be easier to spot than honest ones: treat the text as likely rather than proven.
- **Behaviour changed in 4 functions** and one missing function was added (next section). The rest were names and text.
- The compiled code of all five games before and after was compared function by function: Revenge differs only in the
  functions named below, the other games only where a missing dispatch was filled in.
- 871 of 942 named functions now have a counterpart recorded in another game, 843 of them in No Mercy (570 before):
  276 were added, 18 corrected and 3 removed as wrong.

## Behaviour fixed

| Where | Was | Is | Evidence |
|---|---|---|---|
| `ai_mode_run` | 54 of the 62 CPU modes stopped the program | all 62 run | table 0x800E3660, every word checked |
| `state_handler` | declared and called, never defined | generated: all 146 states (`rv_states.cpp`) | table 0x800E2FF0 |
| `run_collide`, `run_target_downed` | the leapfrogged wrestler's slot in +0x352 (`slot_d`) | +0x354 (`runner_slot`) | 0x800B5388, 0x800B5708, 0x800B6830, 0x800B6874 |
| `apron_side_ok` | team read from `flags_lo` 0x02 (a run-in) | `flags_hi` 0x02 (`TeamA`) | 0x800D9848, 0x800D98A4 |

The three field mix-ups are Revenge's alone: the other four games' C++ was checked and is right.

Signatures only, no caller affected: `result_stats_record` returns nothing, `pause_menu_sprites` returns 1, `nullsub_3`
takes the new opponent as a second argument.

The missing dispatch was then looked for in every game. `state_handler` was also missing in VPW2 and World Tour, and
VPW2 had no `ai_mode_run`; WrestleMania 2000's was an empty switch. All are filled in now, and no game's library has an
undefined function left.

## Renames

| Old | New | Games |
|---|---|---|
| `ai_decide_grapple_or_finish` | `ai_vs_downed` | Revenge, World Tour |
| `ai_decide_hurt` | `ai_try_pin` | Revenge |
| `dazed_turn_target` | `lying_anim_check` | Revenge, WrestleMania 2000 |
| `illegal_man_leave` | `apron_partner_start` | Revenge, No Mercy, WrestleMania 2000, VPW2 |
| `camera_floor_snap` | `node_floor_place` | Revenge, World Tour, WrestleMania 2000 |
| `spirit_reset_special` | `finisher_mode_end` | Revenge |
| `A_DAZED_TURN_ANIMS` | `A_LYING_ANIM_LIST` | WrestleMania 2000, VPW2 |
| `A_TRIP_COUNT` | `A_HOP_COUNT` | Revenge |
| AI mode `EvadeAndCounter`, `ai_mode_N_evade` | `RunAndStrike`, `ai_mode_N_run_and_strike` | all five |
| `AiBlock.a0a`, `a0e`, `a16`, `a18`, `a1a`, `a24`, `a26`, `a28` | `mode_buttons`, `mode_timer`, `self_` / `opp_` `health_p`, `spirit_p`, `escape_p` | Revenge, World Tour |

World Tour keeps `apron_enter_try`, which also climbs in. The dive states 0x6B-0x6D keep No Mercy's names, whose move
numbers (256, 257, ...) are No Mercy's: here the moves are 209 / 210 / 213, 216 / 217 and 214 / 215.

## How it was done

As World Tour's (`games/worldtour/provenance/batch_review.md`): `_local/annot/revenge/review/` (not committed) held a
packet per batch with each function's symbol entry, C++ and machine code; one reader wrote findings with exact
replacement text, a second checked them without knowing which were planted, and a script applied the confirmed ones. A
script measured how much of the machine code each reader displayed: all of it, but for 2 lines in one batch.

## Left open

- `flags_hi` 0x20: no meaning found.
- Arena names 1, 3, 4 and 5 are not confirmed.
- States 0x71, 0x8E and 0x91: nothing found that sets them.
- 71 functions have no counterpart recorded: some have none, some were too uncertain to record.

## For WrestleMania 2000, the last game

- Its `flags8c::StayDown` is described as choosing to stay down; World Tour's `GetUpDazed` and Revenge's
  `state_counter` 0x01, set by the same roll, mean getting up dazed at once. Check which holds.
- Its `gen_wm_dispatch.py` check is skipped without the local overlay image (`_local/ida_wm2000/wm2000_ovl_d.bin`).
- Its pairs with No Mercy were not read again; about 1 in 30 of Revenge's old ones was wrong.
