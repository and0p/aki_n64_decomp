# Batch review of WrestleMania 2000 (2026-12-24)

Every decompiled WrestleMania 2000 function was read again against its own machine code: names, prototypes, descriptions,
comments, constants and the C++ itself, in 46 batches, after scans over the whole game and a pass over the shared data.
There were no replays, so nothing here was checked by running the game. This was the last of the five games.

## Result

- **566 findings in the batches** and 113 in the shared-data pass, each checked by a second reviewer that tried to
  disprove it. All 566 were confirmed, some with their wording corrected.
- Each reader also planted three false findings. The second reviewers rejected **all 138** in the batches and all 15 in
  the shared pass, so their yes means something. Planted errors may be easier to spot than honest ones: treat the text
  as likely rather than proven.
- **Behaviour changed in 2 functions** (next section). The rest were names, comments and descriptions.
- The compiled code and constant tables of all five games before and after were compared: WrestleMania 2000 differs only
  in those two functions, the other games only in names.
- 1147 of 1283 named functions now have a No Mercy counterpart recorded (910 of 1290 before); 11 wrong ones were removed
  or corrected. Seven "functions" were pieces of others and are gone (900 -> 893 in the match overlay).

## Behaviour fixed

| Where | Was | Is | Evidence |
|---|---|---|---|
| `ai_decide_in_ring` | stopped the program on one path, for a register the caller leaves set | both random numbers are drawn and the roll always fails | the register holds 0x8014D290, left by `ai_update`, on every call path |
| `appearance_unpack` | six bit-field widths shifted by one entry (bytes 53, 10, 11, 9, 15, 18) | 5, 3, 0, 3, 4, 7 | all 38 reads from 0x8001AC78, and `appearance_pack` (0x8001A9D4) writes the same widths |

VPW2 and No Mercy do not have the second slip.

## The ROM

The review was done against the "V1.2" ROM. That file is V1.0 with changes patched in by hand, and almost certainly not
an official revision:

- the header's version byte (0x3F) is 0 in both files, where a real revision counts up;
- changed code is reached by jumps out of the old functions into what was empty padding;
- the rest is text ("Last Staning" -> "Last Standing", "Hall" -> "Arena", "Place" -> "Location"); 4,787 words differ.

A search found only copies of the file, under a page of patched ROMs, and no mention of an official V1.2.

**The reference was switched to V1.0 the same day.** Outside the functions below, every decompiled function's machine code
is the same in both ROMs, so the review holds for V1.0. These were rewritten from V1.0's code:

| Function | V1.2 (what the C++ did) | V1.0 (what it does now) |
|---|---|---|
| `match_record_fall` | the fall's move read from 0x8003A480 + 1172 x the loser: the patcher moved a menu table off 0x80167254 and changed this load too, though here that address is slot 0's `move_link` | the loser's `move_link`, as No Mercy and VPW2 |
| `pause_menu_init` | row 4 (captions) never closed, row 5 (replay) closed unless type 0x100 | row 4 closed unless (type & 0x20100) is 0x100, row 5 closed under 0x200, as VPW2 |
| `pause_menu_sprites` | rows 4 and 5 drawn to match that | rows 4 and 5 drawn grey when closed, as VPW2 |
| `hud_init`, `hud_draw_all` | captions with fewer than 5 panels | captions with fewer than 3 panels |
| `banner_text_set` | the name looked up with the slot as its attire bank | with the bank the caller passes, as VPW2 |
| `roster_theme_track` | a jump to patch code that can read an overlay table | byte +6 of the record |
| `rope_build_side` | colours from sets by arena, all using set 0 | one colour set, 0x80047C34 / 38 / 3C |

The odd branches on a constant that the decompilation had noted in the pause menu were the patcher's work, not the game's.
`roster_theme_track_patch` (0x8003B4D0) existed only in the patch and is gone, as are the patch's other pieces in
`functions.toml` and the false starts its jumps had made; functions they had split are whole again (0x80006668 in main,
the rest in the menu overlays).

## Renames

| Old | New | Games |
|---|---|---|
| `ai_evade_direction` | `ai_run_strike_dir` | all five |
| `weapon_tip_point` | `weapon_mid_point` | the four other than No Mercy, which had it already |
| `anim_style` | `move_anim_id` | WrestleMania 2000, Revenge, World Tour |
| `music_option_volume` | `music_master_volume_get` (World Tour `music_volume_get`) | WrestleMania 2000, Revenge, World Tour |
| `audio_sfx_start` | `sfx_reverb_set` | WrestleMania 2000, Revenge |
| `ai_mode_94_ropes_l_move`, VPW2 `ai_mode_111_ropes_l_move`; mode `RopesLButtonMove` | `..._spin_dazed_opponent`; `SpinDazedOpponent` | WrestleMania 2000, VPW2 |
| `ai_mode_19_chain_lockup_reply` | `ai_mode_19_grapple_strikes` | WrestleMania 2000 |
| `ai_mode_59_vs_carried`, mode `RunAtCarriedOpponent` | `ai_mode_59_apron_to_ring_move`, `ApronToRingMove` | WrestleMania 2000 |
| `ai_mode_124_apron_walk_to_tag`, mode `ApronWalkToTag` | `ai_mode_124_apron_run_and_climb_in`, `ApronRunAndClimbIn` | WrestleMania 2000 |
| `ai_list_pick_finisher`, `A_AI_LIST_FINISHERS` | `ai_list_pick_pin_move`, `A_AI_LIST_PIN_MOVES` | WrestleMania 2000 |
| `cpu_slot_mask` | `slots_human_legal_mask` | WrestleMania 2000 |
| `scene_setup`, `scene_draw` | `hand_meshes_load`, `hand_meshes_update` | WrestleMania 2000 |
| `cage_climb_check`, `state_AB_cage_climb_start` | `cage_shake_check`, `state_AB_cage_shake` | WrestleMania 2000 |

`ai_finisher_kind` keeps its name in No Mercy and VPW2, but what it looks for is a move that ends in a pin (record flag
0x200), not a finisher; its description says so.

## How it was done

As World Tour's (`games/worldtour/provenance/batch_review.md`): `_local/annot/wm2000/review/` (not committed) held a
packet per batch with each function's symbol entry, C++ and machine code; one reader wrote findings with exact
replacement text, a second checked them without knowing which were planted, and a script applied the confirmed ones.

The script that compares compiled code skipped constant tables until this review, when it missed the `appearance_unpack`
fix. The earlier steps of World Tour's, Revenge's and VPW2's work were compared again with tables included: the only
constants that had changed were deliberate fixes (2992 -> 3000, 1496 -> 1500, 1144 -> 1150).

## Left open

- State `IllegalManLeave` keeps its name though the illegal man may only be stepping back.
- No Mercy's mode 67 and VPW2's mode 77 keep `RunAtCarriedOpponent`, which looks wrong there too (`docs/QUESTIONS.md`).
- 136 functions have no No Mercy counterpart recorded: most have none, some were too uncertain to record.
