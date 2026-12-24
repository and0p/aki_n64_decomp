# Batch review of World Tour (2026-12-23)

Every decompiled World Tour function was read again against its own machine code: names, prototypes, descriptions,
comments, constants and the C++ itself, in 27 batches, after four passes over the whole game (tools, scans, pairings,
shared data). There were no replays, so nothing here was checked by running the game. Text here uses the names as they
were at the time; the renames are in the table below.

## Result

- **307 findings in the batches** and 84 in the shared-data pass, each checked by a second reviewer that tried to
  disprove it. All 307 were confirmed, some with their wording corrected.
- Each reader also planted three false findings. The second reviewers rejected **all 81**, so their yes means something.
  Planted errors may be easier to spot than honest ones: treat the text as likely rather than proven.
- **Behaviour changed in 2 functions** (next section). The rest were names and text.
- World Tour's compiled code before and after was compared function by function: only those two differ.
- 708 of 788 functions now have a counterpart recorded in Revenge: 158 pairs were added, 5 corrected and 1 removed.

## Behaviour fixed

| Where | Was | Is | Evidence |
|---|---|---|---|
| `ai_mode_run` | modes 46 and 47 stopped the program | they run `ai_mode_46_whip_wait` and `ai_mode_47_go_outside` | table 0x800E7B98: 0x800E5330, 0x800E53BC |
| `hold_for_partner_walk`, the diagonal step | 0.7071067811865476 | 0.707106781 | the f64s at 0x800E9070 and 0x800E9078 |

## Renames

| Old | New | Games |
|---|---|---|
| `aim_at_side_point` | `aim_at_corner` | World Tour, Revenge |
| `match_hud_free` | `pause_menu_free` | World Tour, Revenge |
| `node_set_xy` | `sprite_pair_bind` | World Tour, Revenge |
| `shadow_nodes_update` | `wrestler_node_modes_pick` | World Tour |
| `shadow_node_place` | `node_draw_mode_pick` | World Tour |
| `tlut_channel_to_ia16` (0x8009290C) | `tlut_channel_to_ia16_alpha` | World Tour |
| `ai_mode_32_block_dive` | `ai_mode_32_timed_block` | World Tour |
| `flags_hi::StayDown` | `GetUpDazed` | World Tour |
| `MoveParams.f07`, `f08` | `bleed_class`, `tko_class` | World Tour |
| `tag_partner_takes_over` | `wrestler_out_ends_match` | No Mercy, WrestleMania 2000, VPW2 |

World Tour keeps a `tag_partner_takes_over` (0x800B1FFC); the later games' function of that name is another one, World
Tour's 0x800B31F8.

## How it was done

`_local/annot/worldtour/review/` (not committed) held a packet per batch with each function's symbol entry, C++ and
machine code. One reader wrote findings with exact replacement text, a second checked them without knowing which were
planted, and a script applied the confirmed ones. A script also measured how much of its packet each reader displayed:
five readers missed lines (from 1 to 55), and one marked `grapple_lock_attacker` and `grapple_lock_defender` checked
without displaying them. All of those were then read by hand and match the C++.

## Left open

- Settled on 2026-12-24 with Revenge's review: `EvadeAndCounter` (AI mode 7) is now `RunAndStrike` in all five games.
- Found on 2026-12-24 with Revenge's review: `state_handler` was called but never defined. It is now generated
  (`wt_states.cpp`, all 120 states).
- 80 functions have no Revenge counterpart recorded: some have none, some were too uncertain to record.

## For Revenge, the next game

Already fixed there: the three renames above, the pairs of `arena_props_build` and `file_load`, and the comments of
`cover_try`, state 0x86 and `hud_sprite_set_texture`. To check in its review:

- `node_attach_display`'s second argument is called `layer`; here it is a vertex count (WrestleMania 2000 too).
- `nullsub_1` (0x80003478) stands where World Tour calls `sfx_master_volume_set`; a pair by place only.
- `file_load` (0x80004580) is not World Tour's `file_read`; that one's counterpart is Revenge's `file_read` (0x80003684).
- For WrestleMania 2000: `flags8c::StayDown` is described as staying down only; check whether it means getting up dazed,
  as here.
