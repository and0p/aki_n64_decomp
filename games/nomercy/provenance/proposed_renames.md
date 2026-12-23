# Names: what is left

The 91 renames this file used to list for No Mercy were made on 2026-12-21 (each symbol's `notes` gives its old name), and the
addresses that had several constant names now have one each, in `symbols/globals.toml`. Two things are left: the same renames in the
other four games, and the rest of No Mercy's list at the end.

## The same renames in the other games

These games still use the old name. "Uses" counts their source, symbols and docs, without generated files; a small number may be only a
comment. The evidence comes from No Mercy's ROM and each game's own C++ has not been checked, so check it before renaming.
A rename goes in the symbol file, the C++ and the docs together, with "Renamed from X (date): reason." in `notes`; then regenerate the
headers, state ids, concordance and status. The `provenance/` logs keep the old names. Delete a row once its rename is made.

| Now | New (No Mercy's) | Why | Uses |
|---|---|---|---|
| `finisher_heat` (Wrestler +0xBE) | `last_damage` | It holds the size of the last health change; `wrestler_add_health` stores it for any hit, finisher or not. `escape_time` sets it to 180 for a beaten wrestler. World Tour already calls its counterpart `g_last_damage`. `A_HEAT_BANDS` and the locals called `heat` in nm_down.cpp go with it (`A_DAMAGE_BANDS`, `damage`). | WM2000 1, VPW2 13 |
| `runner_slot` (Wrestler +0x10) | `leap_over_slot` | It holds the downed wrestler this one is leaping over (states 0x9E and 0x9F read that slot), or -1. It is never the runner, and it stays set after the leap so that the same wrestler is not leapt again. | WM2000 12, VPW2 16, Revenge 5, World Tour 2 |
| `hud_countout_show` | `hud_countout_hide` | It only sets the hide bit; no path shows anything. The descriptions that say "Despite the name" go with it. | WM2000 10, VPW2 11, Revenge 10, World Tour 10 |
| `HitByRunner`; `state_05_run_collide_hit` (other games `state_05_hit_by_runner`) | `RunnerBump`, `state_05_runner_bump` | State 5 is given to the runner (both of them when two runners meet), never to a wrestler a runner hits. | WM2000 21, VPW2 12, Revenge 16, World Tour 13 |
| `HitCageWall`, `state_C1_hit_cage_wall` | `TeeteringAtEdge`, `state_C1_teeter_at_edge` | The state is teetering at an open edge, such as the announce table top; no cage is involved. Leave `StrikeAtOpponentOnCageWall` and `BothOnCageWall`: those are the cage. | WM2000 1 |
| `OnCageWall`, `CageWallWeak`, `CageWallOther` | `AtDropEdge`, `EdgeFallWeak`, `EdgeFallOther` | The strike and hit flags that go with state 0xC1. Make these with the row above. | WM2000 1, VPW2 1 |
| `grapple_anim_defender` | `grapple_anim_attacker` | Its only caller is the attacker's state 0x51 and it reads the attacker's own flags. Revenge and World Tour already use the new name. | WM2000 17, VPW2 10, Revenge 1, World Tour 1 |
| `state_36_cover_approach` | `state_36_flip_downed_opponent_attacker` | It flips a downed opponent over; the cover is 0x42 / 0x43. Revenge and WM2000 already use the new name. VPW2's is `state_39_cover_approach`. | WM2000 2, VPW2 1 |
| `hud_submission_message` | `hud_rope_break_message` | Both places that show it set the rope-break flag just before; giving up never shows it. In No Mercy those calls name it as a string (`host_hud`), so a compiler will not catch a missed one. | WM2000 18, VPW2 16, Revenge 12, World Tour 11 |
| `apron_walk_dpad` | `illegal_man_may_be_in_ring` | It decides whether the tag partner may be in the ring, and reads no buttons. It is the CPU's copy of `tag_may_be_in_ring`, and is also asked about a partner already inside, so the earlier suggestion `illegal_man_may_enter` was too narrow. | WM2000 25, VPW2 27, Revenge 11, World Tour 2 |
| `state_7F_rear_lift`, `state_80_carried_escape`, `RearLiftAttacker` / `Defender`, `flags80::RearLift`, `REAR_LIFTING` | `state_7F_rear_hold`, `state_80_rear_held`, `RearHoldAttacker` / `Defender`, `flags80::RearHold`, `REAR_HOLDING` | Both wrestlers stay standing: it is the rear hold. In the other four games, check their animations first. | WM2000 24, VPW2 26, Revenge 20, World Tour 9 |
| `audio_sfx_start` | `sfx_reverb_set` | It sets a playing sound's reverb and starts nothing. Its parameter `vol` is the reverb. | WM2000 13, VPW2 18, Revenge 17, World Tour 1 |
| `audio_voices_set` | `audio_voices_stop` | It stops the chosen voices, over a number of frames: the parameters `mask` and `value` are which voices and the fade. | WM2000 12, VPW2 14, Revenge 10, World Tour 2 |
| `sfx_voices_reset` | `sfx_voices_stop` | It stops every sound effect over 4 steps, through the function above. | WM2000 2, VPW2 2, Revenge 2 |
| `mtx_mul4` | `mtx_ortho` | It builds an orthographic projection and multiplies nothing. World Tour's own `mtx_mul4` is a real 4x4 product and must keep its name. | WM2000 11, VPW2 11, Revenge 10, World Tour 3 |
| `camera_floor_snap` | `node_floor_place` | It places a wrestler's model node on the floor; no camera is read or written. | WM2000 6, VPW2 7, Revenge 5, World Tour 6 |
| `match_rule_slot` | `match_winner_theme_track` | It returns the winner's music track, not a slot or a rule. WM2000 and VPW2 call theirs `winner_theme_track`, but No Mercy already has a different function of that name in nm_ovlc_08.cpp, so using it would not link. | VPW2 2 |
| `aerial_height` | `aerial_push_apart` | It is a push between wrestlers and objects in contact, not a height. | WM2000 2, VPW2 4 |
| `anim_pick_hurt`, `anim_pick_hurt_b` | `walk_anim_pick`, `idle_anim_pick` | They pick the walk and the idle; the hurt set is only one of three in each. Check the other games before renaming there. | WM2000 14, VPW2 13 |
| `state_C8_cage_climb_start`, `CageClimbStart`, `cage_climb_check`; WM2000 `state_AB_cage_climb_start` | `state_C8_cage_shake`, `CageShake`, `cage_shake_check`; WM2000 `state_AB_cage_shake` | The state shakes the cage wall at a climber and never climbs. The real climb is 0x6E. | WM2000 15 |
| `RunIntoCorner`, `state_15_run_into_corner` | `RunIntoWall`, `state_15_run_into_wall` | A runner whipped into a wall or the ring's side, not a corner. The number is 0x11 in Revenge and 0x10 in World Tour. | WM2000 17, VPW2 16, Revenge 6, World Tour 5 |
| `RopesLButtonMove`, `ai_mode_100_ropes_l_move` | `SpinDazedOpponent`, `ai_mode_100_spin_dazed_opponent` | It needs a dazed opponent, who need not be on the ropes. | WM2000 6, VPW2 9 |
| `CatchWhippedRunnerAttacker` / `Defender` | `CatchRunnerAttacker` / `Defender` | It catches any runner, whipped or not. | WM2000 4, VPW2 3, Revenge 2, World Tour 6 |
| `scene_setup`, `scene_draw`, `A_SCENE_READY` | `hand_meshes_load`, `hand_meshes_update`, `A_HAND_MESHES_LOADED` | They load and swap the hand models; no scene is built or drawn. They pair with `hand_meshes_free`. | WM2000 14, VPW2 13, Revenge 1 |
| `weapon_models_build`, `weapon_models_free` | `ladder_models_build`, `ladder_models_free` | They handle only the ladder and the ladder match's prize. World Tour's `weapon_models_build` does build weapons and keeps its name. | WM2000 1, VPW2 3, Revenge 1, World Tour 24 |
| `running_ground_attack_check` | `body_in_reach` | A general reach test: one of its 10 calls is the running ground attack. | WM2000 15, VPW2 18, Revenge 3, World Tour 1 |
| `dazed_turn_target`, `A_DAZED_TURN_ANIMS` | `lying_anim_check`, `A_LYING_ANIM_LIST` | It says whether the wrestler is in one of the listed lying animations. No Mercy's two callers pass no angle to fill, so nothing uses it as a turn target, and the earlier suggestion `lying_turn_target` kept that mistake. Revenge already uses the new list name. | WM2000 11, VPW2 9, Revenge 7, World Tour 1 |
| `lying_body_dist` | `body_radius_toward` | It returns the radius of a body's ellipse toward a point, for standing wrestlers too. | WM2000 12, VPW2 11, Revenge 29, World Tour 28 |
| `whip_ctx_steer`, `_targets`, `_dpad`, `whip_push_check` | `rope_push_steer`, `_targets`, `_end`, `rope_push_blocked` | They serve states 0x11-0x14, which are already named `RopesLockupPush...`; the whip states never call them. "Push" matches those names better than the earlier "drag", and `_dpad` returns how the push ends: not yet, past the end, or into someone. | WM2000 15, VPW2 14, Revenge 16, World Tour 18 |
| `run_step_corner` | `sphere_touches_wall` | A plain sphere against wall test. The name came from a wrong match with Revenge, whose `run_step_keep_off_corner` is right. | WM2000 1, Revenge 2, World Tour 1 |
| `wobble_timer_set`, `A_WOBBLE_TIMER` | `cage_shake_set`, `A_CAGE_SHAKE` | The timer shakes the cage walls. nm_main_arena.cpp already calls it `A_CAGE_SHAKE`. | WM2000 6 |
| `grapple_attempt_slide` | `grapple_attempt_from_floor` | It is a yes / no test and moves nobody. WM2000 already uses the new name. | VPW2 6 |
| `PutOntoTableOrStepsAttacker` / `Defender` | `PutOntoRingOrTableAttacker` / `Defender` | The steps never lead to these states; the ring and the tables do. | VPW2 1 |
| `results_page_text`, `results_page_draw` | `banner_text_draw`, `text_layer_draw` | They draw the name banner and the text layer during the match, not a results page. | WM2000 16, VPW2 18, Revenge 19, World Tour 21 |
| `ai_style_lookup`, `ai_style_class` | `ai_finisher_validate`, `ai_finisher_class` | They check and classify the CPU's finisher; no style is involved. | WM2000 12, VPW2 13 |
| `node_set_xy` | `sprite_pair_bind` | It gives a sprite its image and palette pointers, not a position. Its parameter `xy` is that pair. | Revenge 5, World Tour 11 |
| `climb_target` | `wall_push_dirs` | A mask of the walls' push directions, not something climbed to. | WM2000 2, VPW2 4 |
| `ref_count_reset` | No Mercy `hud_bell_message_set`; VPW2 `hud_caption_show` | No referee's count in either. VPW2's shows any of 11 captions, as WM2000's `hud_caption_show` does. No Mercy's is what is left of it: only kind 9, the bell message, does anything. So the two games need different names. | VPW2 42, Revenge 1, World Tour 1 |
| VPW2 symbols `dl_alloc`, `hud_free_all`, `anim_record` | `mesh_part_alloc`, `anim_system_free`, `anim_hand_pose_set` | Half-finished renames: VPW2's C++ and notes already use the new names; only `name` in symbols/from_nomercy.toml is behind. | VPW2, one `name` each |
| `anim_style`, parameter `variant`; `A_STYLE_ANIMS` | `move_anim_id`, `part`; `A_MOVE_ANIM_BASES` | It returns the animation number of the current move; the wrestler's style is not involved. The name has already misled: WM2000's and VPW2's own comments say "in the wrestler's style". `anim_style_variant`, next to it, really is about style and stays. The review suggested `move_anim_file`, but it returns an animation number. Many places, but one mechanical change. | WM2000 167, VPW2 151, Revenge 134, World Tour 124 |
| `team_size` | `team_end` | One past the team's last member, so it equals the size only for the first team. Code that takes it for a size goes wrong for every other team. | WM2000 8, VPW2 8 |
| `hit_kind` | `hit_region` | The defender's body region that is hit, used to index `region[]`. "Kind" reads as a type of hit, and the field next to it, `region`, is the attacker's. | WM2000 9, VPW2 6, Revenge 6 |
| `weapon_tip_point` | `weapon_mid_point` | It gives the middle of the weapon and returns half its length as the reach. The review suggested `weapon_hit_point`, which sounds like health. | WM2000 7, VPW2 8, Revenge 8, World Tour 8 |
| `A_ROPE_IN`, `A_ROPE_OUT` | `A_ROPE_ALONG_CW`, `A_ROPE_ALONG_CCW` | Both directions run along the rope. | VPW2 1 |
| `A_ZOOMS`, `zoom_index`, local `zoom` in nm_camera.cpp | `A_ROLLS`, `roll_index`, `roll` | They are the camera's roll. | WM2000 2, VPW2 2, Revenge 2 |
| VPW2 `texture_stamp_by_class`'s parameter `tex_class` | `obj` | It is an object slot. | VPW2, one function |

## Names to keep

Checked again on 2026-12-21: these names are right, or close enough.

| Now | Suggested | Why | Uses |
|---|---|---|---|
| `A_BADGE_SPECIAL_SPRITES`, `A_BADGE_SPECIAL_PAIR` | keep (`A_BADGE_FINISHER_*` was suggested) | The name is right and the suggestion is wrong. The badge shows at spirit 100, which the game calls SPECIAL, before finisher mode as well as during it. | No Mercy 11, WM2000 11, VPW2 10, Revenge 13, World Tour 12 |
| `hud_text` | keep (`hud_sprite_quad_set` was suggested) | Narrow rather than false: it draws the HUD's text, and bars and badges too. World Tour also has a separate `hud_sprite_place`, and a port replaces the HUD drawing anyway. | No Mercy 41, WM2000 58, VPW2 57, Revenge 86, World Tour 106 |
| `model_pose_in_place` | keep (`wrestler_pose_model` was suggested) | It poses the model where the wrestler stands and writes the position back, which "in place" describes well enough. | No Mercy 11, WM2000 1, VPW2 2 |
| `PART_SHARED` | keep (`PART_POOL` was suggested) | When it is set, the buffers belong to a shared pool and are not freed one by one. The name fits. | No Mercy 2 |

## What is left in No Mercy

From whole-project sweeps on 2026-12-21. None of these is known to change what the code does.

| What | How much | Notes |
|---|---|---|
| Functions no review has checked | 638 of 1,423 (193 in nm_ai.cpp) | Out of scope for now (Andrew, 2026-12-21): the review covers only code the existing replay segments run. These will be reviewed when replays of more match modes and CPU play are recorded. |
| Menu files: addresses with several names | up to 191 | 71 are in the main segment and 53 in ovl_a's memory: real duplicates. The other 67 mix overlays that share memory, so some of those are two different things. Menus are outside the project's goal. |
| Menu files: one name for several addresses | up to 27 | The same files. |
| Core files: the same constant defined in several files | 25 | Same name and same address, so nothing misleads; they could move to `globals.toml`. |
| Core files: addresses written as raw numbers | 573 | 35 of them have a named constant in some other file. |
| Function names with no recorded reason | 197 | `name_basis = ["unknown"]` in the symbol files. |
| Names their own comments contradict | 2 | `text_load` (0x8000B354) builds the created wrestlers' attires and loads no text; `state_counter` (Wrestler +0x84) is mostly a word of flags. |
| Function names marked only `likely` | 846 | The other 638 are `confirmed`. |
| Questions about the game itself | see `docs/QUESTIONS.md` | Most need RAM or a new recording. |
| Generated text that is out of date | PreBell entries in the symbols and `docs/state_graph.md`; 12 comments in the `vp_`, `wm_` and `rv_` id headers | Needs No Mercy's IDA export, or the other games' ROMs, to regenerate. |

Four addresses keep two meanings on purpose, because the game uses them for two things: 0x800484E4, 0x80056670, 0x8005D410 and
0x80060AA0 (the last three are also stack tops or the start of cleared memory).
