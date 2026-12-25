/*
 * Virtual Pro Wrestling 2: Oudou Keishou (Japan) - structures recovered from the original game.
 *
 * Reverse-engineering reference only, not the decomp's own types. Pointers are 32-bit on
 * the N64; the IDA build adds __ptr32 to every pointer automatically.
 *
 * The structs below were laid out 2026-11-27 by tools/sym/map_fields.py: functions paired with
 * No Mercy's were lined up instruction by instruction, and each access No Mercy's types.h names
 * voted for the offset and width this game uses. A field is here with 2 or more votes and 75%
 * agreement; its name is No Mercy's, and what the field means is in ../nomercy/types.h. The names
 * are not checked one by one against this game's code. _unk gaps are bytes nothing voted for.
 */
typedef unsigned char u8; typedef signed char s8;
typedef unsigned short u16; typedef short s16;
typedef unsigned int u32; typedef int s32; typedef float f32;

struct Vec3 { f32 x, y, z; };
struct Vec4 { f32 x, y, z, w; };

/* A wrestler's attribute record, 60 bytes a slot (A_ATTRS 0x8009C3B0, Wrestler.attrs), unpacked from its 30-byte file by
 * wrestler_data_unpack. The meanings in quotes are the game's own labels, from the wrestler editor's text (archive file 5, from
 * string 255; translated from the Japanese, with the help texts of file 11), matched
 * through wrestler_data_from_choices, whose 50 choices are these fields. Laid out as No Mercy's up to +0x2F.
 * Typed 2026-12-24. */
struct WrestlerAttrs {
    s8   speed;                 /* +0x00: "Speed": 1 slow, 2 normal, 3 fast (walk_speed) */
    s8   move_variant;          /* +0x01: "Way of reversing grapples": row of the move variants (move_anim_offset): 0 heavy, 1 martial arts, 2 light, 3-5 others */
    s8   bleed_tendency;        /* +0x02: "Bleeding": 0 never, 1 rarely, 2 normal, 3 often (chance_roll kind 4) */
    s8   regen;                 /* +0x03: "Recovery Rate": 2 slow, 4 normal, 6 fast: health regained every 60 frames (health_regen) */
    s8   regen_bled;            /* +0x04: the same every 90 frames once it has bled; the editor stores half of regen */
    s8   bled_spirit;           /* +0x05: "Reaction to blood": what bleeding does to its spirit (apply_damage) */
    s8   weapon_luck;           /* +0x06: "Weapons use": finding a crowd weapon, 1 in (4 - this), 0 never (chance_roll kind 11); AI tables too */
    s8   tko_save;              /* +0x07: "Recovering from a knockdown": 1 weak, 2 normal, 3 strong (0x801536AC) */
    s8   own_weapon;            /* +0x08: "Enter with weapon": the weapon it brings to the ring, 0 none (weapon_pick_type with how 0x04) */
    s8   special_weapon;        /* +0x09: "Specific weapon": the crowd weapon it finds 80% of the time, 0 none (weapon_pick_type) */
    s8   attack[5];             /* +0x0A: "Offensive Strength": head, body, arms, legs, flying (apply_damage) */
    s8   defence[5];            /* +0x0F: "Defensive Strength", the same five (apply_damage) */
    s8   dive_reach;            /* +0x14: "Jumping Distance": 0 shortest to 4 longest (A_BUILD_SCALES: dive_aim) */
    s8   weight_class;          /* +0x15: thirds of it are compared (chance_roll, the CPU's size class); stored, not worked out from the weight as in No Mercy */
    s8   hold_skill;            /* +0x16: "Submission Skills": 0 expert, 1 normal, 2 novice (apply_damage's hold table 0x801535C4) */
    u8   school;                /* +0x17: 0 pro wrestling, 1 martial arts, 2 indie (label "Stance"); no reader found */
    s8   ai_type;               /* +0x18: "Type" of CPU play: 0 power, 1 technique, 2 flying, 3 rough, 4 single-minded, 5 strikes */
    u8   ai_standing_list[2];   /* +0x19: "Attack to stand", early / final stage (opponent at 100+ health / below): 0 strikes, 1 grapples, 2 flying */
    u8   _pad1B;                /* +0x1B: not unpacked */
    s16  finisher;              /* +0x1C: "Finish to stand": its finishing move on a standing opponent, 0 none */
    u8   ai_down_list[2];       /* +0x1E: "Attack to down", early / final stage: 0 strikes, 1 ground moves, 2 flying, 3 pull it up */
    s16  finisher2;             /* +0x20: "Finish to down": its finishing move on a downed opponent, 0 none */
    u8   ai_traits[6];          /* +0x22: CPU levels: attacking, vs strikes, vs grapples, balance, ring out, appeal (values: No Mercy damage_and_spirit.md) */
    s16  rivals[3];             /* +0x28: "Run-in wrestler 1" to 3: roster ids, 0 none; no reader found in the match */
    s16  partner_id;            /* +0x2E: "Second": the roster id that comes to the ring with it (match_load: slots 2 / 3) */
    u32  traits;                /* +0x30: enum trait: style, stance, weight, ring entry, whips, dodges ... */
    u32  has_move_a;            /* +0x34: which special moves its set has (moveset_unpack), tested by the AI and the inputs */
    u16  has_move_b;            /* +0x38: the same from the second table */
    u8   _pad3A[2];             /* +0x3A: not unpacked */
};

/* One wrestler, 788 (0x314) bytes; g_wrestlers[4] at 0x8016C450 (No Mercy's is 0x358 bytes). The
 * order is not No Mercy's: the slot and the animation and state words come first here. */
struct Wrestler {
    s16  slot;                   /* +0x00: No Mercy's slot (+0x9E there); 61 of 61 votes */
    u8   _pad02[2];           /* alignment padding */
    s32  pair_other;             /* +0x04: No Mercy's pair_other (+0x0 there); 5 of 5 votes */
    s32  third_slot;                 /* +0x08: No Mercy's third_slot (+0x4 there); 5 of 5 votes */
    s32  opponent;               /* +0x0C: No Mercy's opponent (+0x8 there); 17 of 17 votes */
    s32  partner;                /* +0x10: No Mercy's partner (+0xC there); 6 of 6 votes */
    s32  runner_slot;            /* +0x14: No Mercy's leap_over_slot (+0x10 there); 6 of 6 votes */
    s16  roster_id;              /* +0x18: No Mercy's roster_id. who is in this slot (-1 = empty): 64 reads test == -1 to skip unloaded slots (AI, tag, countout, match_tick, wrestlers_by_distance); sits before anim_frames_left as No Mercy's +0xA0 does before +0xA2 (named 2026-12-09) */
    s16  anim_frames_left;       /* +0x1A: No Mercy's anim_frames_left (+0xA2 there); 67 of 67 votes */
    s16  anim_frame;             /* +0x1C: No Mercy's anim_frame (+0xA4 there); 17 of 17 votes */
    s16  anim_id;                /* +0x1E: No Mercy's anim_id (+0xA6 there); 41 of 41 votes */
    s16  state;                  /* +0x20: No Mercy's state (+0x14 there) (s32 there); 44 of 44 votes */
    s16  state_step;             /* +0x22: No Mercy's state_step (+0x18 there) (s32 there); 376 of 377 votes */
    u16  state_timer;            /* +0x24: No Mercy's state_timer. frames in the current state: zeroed by every wrestler_set_state variant and the pair setter, incremented by wrestler_update (vp_wrestler.cpp:480) (named 2026-12-09) */
    s16  health;                 /* +0x26: No Mercy's health (+0xAA there); 9 of 9 votes */
    s16  health_max;             /* +0x28: No Mercy's health_max. health cap: set from the roster byte / 255 at match set-up, wrestler_add_health caps health here, health_eff returns it in finisher mode (meter_flags 0x0C), apply_damage lowers it (floor test < 65) (named 2026-12-09) */
    s16  spirit;                 /* +0x2A: No Mercy's spirit (+0xAE there); 6 of 7 votes */
    s16  spirit_timer;           /* +0x2C: No Mercy's spirit_timer (+0xB0 there); 2 of 2 votes */
    u16  count_timer;            /* +0x2E: No Mercy's count_timer (+0xB2 there); 51 of 51 votes */
    s16  escape;                 /* +0x30: No Mercy's escape (+0xB4 there); 40 of 40 votes */
    s16  rebound_count;          /* +0x32: No Mercy's rebound_count (+0xB6 there); 2 of 2 votes */
    s16  hop_overs;              /* +0x34: No Mercy's hop_overs (+0xB8 there); 2 of 2 votes */
    s16  pin_count;              /* +0x36: No Mercy's pin_count. pins taken this match: state_48_pin_defender adds 1, wrestler_reset clears it, escape_time adds 2 x it to the pin's escape time (named 2026-12-09) */
    s16  rebounds_left;            /* +0x38: No Mercy's rebounds_left (+0xBC there); 7 of 7 votes */
    s16  last_damage;          /* +0x3A: No Mercy's last_damage (+0xBE there); 2 of 2 votes */
    s16  hit_flash_timer;        /* +0x3C: No Mercy's hit_flash_timer (+0xC0 there); 4 of 4 votes */
    u8   _pad3E[2];           /* alignment padding */
    u32  pickup_anims;           /* +0x40: No Mercy's pickup_anims (+0xC4 there); 11 of 11 votes */
    s16  regen_timer;            /* +0x44: No Mercy's regen_timer (+0xC8 there); 4 of 4 votes */
    u8   _pad46[2];           /* alignment padding */
    u32  strike_flags;           /* +0x48: No Mercy's strike_flags (+0x70 there); 6 of 6 votes */
    u32  hit_flags;              /* +0x4C: No Mercy's hit_flags (+0x74 there); 30 of 30 votes */
    u32  grapple_flags;                /* +0x50: No Mercy's grapple_flags (+0x78 there); 100 of 102 votes */
    u32  counter_bits;           /* +0x54: No Mercy's counter_bits (+0x7C there); 7 of 7 votes */
    u16  scratch_flags;          /* +0x58: No Mercy's scratch_flags (+0x84 there); 64 of 68 votes. Used as flag bits in the running states (0x02 leapfrog / run dodge; 0x200 set on a striker whose blow was dodged, where No Mercy sets contact_flags 0x40), and state_04_run_rebound reads +0x58 and run_flags as one 32-bit word (pilot decomp, 2026-11-27) */
    u16  run_flags;                /* +0x5A: No Mercy's run_flags (+0x86 there); 34 of 34 votes */
    u16  place_action_flags;               /* +0x5C: No Mercy's location (+0x82 there, 160 of 162 votes) and most of its action_flags (+0x80 there, 97 of 117; the other 17 land on the byte at +0x72). One word here; the bit values are not No Mercy's (before the bell, bit 0x10 here picks the idle No Mercy picks with location 2). Read masks from this game's code. */
    u16  update_flags;                /* +0x5E: No Mercy's update_flags (+0x88 there); 20 of 20 votes */
    u16  pose_flags;                /* +0x60: No Mercy's pose_flags (+0x8A there); 133 of 134 votes */
    u16  misc_flags;                /* +0x62: No Mercy's misc_flags (+0x8C there); 28 of 29 votes */
    u16  saved_end_flags;        /* +0x64: No Mercy's saved_end_flags. end_flags saved by match_end before the fall clears them, read by the run-in (vp_tag.cpp 0x10 test / clear); the mount states 0x60 / 0x61 (VPW2-only) borrow it as scratch: the sides hit as bits, and whether the stick is pushed during a taunt (named 2026-12-09) */
    u16  tko_flags;              /* +0x66: No Mercy's tko_flags. aftermath bits: cleared and ORed by move_aftermath_check, read by state_31_tko_check (bits 0x04 / 0x08 / 0x10 to 0x80; it also sets 0x10) and state_32_bleeding (0x04 / 0x08 / 0x100) (named 2026-12-09) */
    u16  end_flags;              /* +0x68: No Mercy's end_flags (+0x94 there); 24 of 24 votes */
    u8   role_flags;               /* +0x6A: No Mercy's role_flags (+0xE9 there); 42 of 43 votes */
    u8   dive_flags;               /* +0x6B: No Mercy's dive_flags (+0xEA there); 15 of 15 votes */
    u8   ground_side;            /* +0x6C: No Mercy's ground_side (+0xEB there); 14 of 14 votes */
    u8   frame_flags;            /* +0x6D: No Mercy's frame_flags (+0xEC there); 19 of 19 votes */
    u8   press_kind;             /* +0x6E: No Mercy's press_kind (+0xED there); 8 of 8 votes */
    u8   meter_flags;               /* +0x6F: No Mercy's meter_flags (+0xEE there); 27 of 27 votes */
    u8   weapon_flags;               /* +0x70: No Mercy's weapon_flags (+0xEF there; 3 of 6 votes): bit 0 holding a weapon (state_33_settle tests it where No Mercy tests weapon_flags 0x01; the weapon drop 0x801509CC clears bits 0-1). From the pilot decomp, 2026-11-27 */
    u8   reversal_flags;               /* +0x71: No Mercy's reversal_flags (+0xF0 there); 36 of 36 votes */
    u8   hold_flags;               /* +0x72: hold / carry bits: 0x01 attacker (hold, carry, mount), 0x02 held / carried / mounted, 0x04 set with both by holds and carries, 0x08 set on the held wrestler in state_4C_held (stick pushed with escape below 0, escaped, or the finisher give-up roll passed), needed for its give-up at region 0 and kept until wrestler_reset, 0x10 / 0x20 more grapple and hold bits; cleared by wrestler_reset, tested '& 3' as 'in a hold' by AI, aerial, run and strike code. Where No Mercy uses action_flags 0x40 / 0x80 / 0x100 / 0x200 (named 2026-12-09) */
    u8   entrant_flags;               /* +0x73: No Mercy's entrant_flags (+0xF1 there); 5 of 5 votes */
    u8   tag_place_flags;             /* +0x74: No Mercy's tag_place_flags (+0xF2 there); 5 of 5 votes */
    u8   bonus_flags;            /* +0x75: No Mercy's bonus_flags (+0xF3 there); 2 of 2 votes */
    u8   act_flags;              /* +0x76: No Mercy's act_flags (+0xF4 there); 8 of 8 votes */
    u8   end_pose;               /* +0x77: No Mercy's end_pose (+0xE2 there); 10 of 10 votes */
    u8   hits_taken;             /* +0x78: No Mercy's hits_taken (+0xE3 there); 3 of 3 votes */
    u8   fall_chance;            /* +0x79: No Mercy's fall_chance (+0xE4 there); 8 of 8 votes */
    u8   down_hits;          /* +0x7A: No Mercy's down_hits. hits taken while down: state_6C_hit_while_down adds 1 per hit and tests (s8) < 5 for the stay-down roll; cleared there, by wrestler_settle_pose and wrestler_reset (named 2026-12-09; was down_hit_kind until 2026-12-20) */
    s8   side_index;             /* +0x7B: a side / direction index 0-5: the side of the current blow (grapple_strikes_move_pick 0-4 from the d-pad, ground_strikes_attacker_buttons side + 1), offsets the animation (+2 x it) and generic move (+ it), indexes the d-pad table 0x80152DF0, shifts the mount's side bit into +0x64 (vp_strike_exchange.cpp); state_A7_run_in reuses it as the corner index into 0x80153920 / 0x80153940 (named 2026-12-09) */
    u8   weakest_region;         /* +0x7C: No Mercy's weakest_region (+0xE7 there); 4 of 4 votes */
    u8   team_member;            /* +0x7D: No Mercy's team_member. which member of the slot's line-up is in: set at match load (sum of earlier line-ups, or the slot), indexes the line-up table 0x8009819C (305-byte records) in slot_load_b; elimination_record moves it on after a fall; elimination_record copies it into the fall record (named 2026-12-09) */
    u8   team_end;               /* +0x7E: No Mercy's team_end. end of the slot's line-up (start index + member count, not a plain count): set at match load from 0x8009B0D0[slot] + the running sum; elimination_record compares team_member + 1 with it (named 2026-12-09; was team_size until 2026-12-24) */
    u8   _pad7F;              /* alignment padding */
    s16  down_damage;         /* +0x80: No Mercy's down_damage. damage taken while down, summed: state_6C_hit_while_down adds apply_damage's result and looks the total up in the 0x80152408 table; wrestler_settle_pose / wrestler_reset clear it (named 2026-12-09; was down_hit_count until 2026-12-20) */
    s16  ring_zone;              /* +0x82: No Mercy's ring_zone (+0x60 there) (s32 there); 23 of 23 votes */
    s16  dir;                    /* +0x84: No Mercy's dir (+0xCC there); 75 of 75 votes */
    s16  down_count;             /* +0x86: No Mercy's down_count (+0xCE there); 3 of 3 votes */
    s16  aux_timer;              /* +0x88: No Mercy's aux_timer (+0xD0 there); 18 of 19 votes  +0x88: a per-state scratch count (as No Mercy's aux_timer +0xD0): d-pad-held frames in a lock-up (7), the floor-grapple slide frames, the turnbuckle get-down kind (4 / 5), the dive flight frames, the strike exchange's blows left / landed / approach animation index. Type only: every ordered compare reads it signed (lh); No Mercy still declares u16. */
    s16  slide_frames;           /* +0x8A: No Mercy's slide_frames (+0xD2 there); 4 of 4 votes */
    s16  ground_blow_count;      /* +0x8C: blows landed in the ground-strike run (state_60_ground_strikes_attacker): cleared at step 0 and when a blow is reversed, +1 per blow; at 10 on a face-up opponent plays the ten-blow animation 7985 (named 2026-12-09) */
    s16  fall_move;              /* +0x8E: No Mercy's fall_move (+0xD6 there); 2 of 2 votes */
    s16  ally_id;                /* +0x90: No Mercy's ally_id. roster id of the wrestler who runs in for this one: set at match set-up from 0x800B5CC0, copied to roster_id (+0x18) by run_in_try / state_A7_run_in (named 2026-12-09) */
    s16  run_target;             /* +0x92: No Mercy's run_target. the rope side ahead set by run_inputs, read (bit 0) by state_7A_running_target_move to pick the bounds (named 2026-12-09) */
    s16  tag_state;              /* +0x94: No Mercy's tag_state (+0xDC there); 3 of 3 votes */
    s16  tag_health;             /* +0x96: No Mercy's tag_health. health when the wrestler last came in (wrestler_reset, tag_in); ai_wants_tag_out compares it with health (a drop of 51 or more) (named 2026-12-09) */
    u8   _unk98[4];           /* +0x98: no access found */
    s32  run_dir_copy;           /* +0x9C: No Mercy's run_dir_copy (+0x28 there); 2 of 2 votes */
    s32  lockup_facing;          /* +0xA0: No Mercy's lockup_facing (+0x2C there); 39 of 40 votes */
    s32  wall_dirs;              /* +0xA4: No Mercy's wall_dirs (+0x98 there) (u16 there); 4 of 4 votes. Not the pad: the sides keep_in_bounds pushed the wrestler off, as d-pad bits (0x100 max x, 0x200 min x, 0x400 min z, 0x800 max z). The low half has the sides of the ring and the apron, and outside the side toward the ring; the high half has the sides outside (floor, raised place). Cleared every frame by wrestler_update; set by state_01_stand (walk_step's result), the lock-up (grapple_walk, state 0x55) and states 0x49, 0x4B, 0x4C, 0x61 */
    struct Vec3 pos;             /* +0xA8: No Mercy's pos (+0xFC there); 29 of 30 votes */
    s32  facing;                 /* +0xB4: No Mercy's facing (+0x10C there); 133 of 133 votes */
    struct Vec4 joint0;              /* +0xB8: entry 0 of the list of 16-byte joint points (+0xB8 + 16 * joint); joints start at 1, so nothing writes it */
    struct Vec3 point_120;       /* +0xC8: No Mercy's point_120 (+0x120 there); 20 of 20 votes */
    u32  point_120_w;            /* +0xD4: the fourth word of point_120's 16-byte slot (joint 1 of the 16-byte joint array from +0xB8); wrestler_contact_list / body_in_reach copy it with the centre into Body.w1c (named 2026-12-09) */
    struct Vec4 joints[18];             /* +0xD8: the model's world joint positions 2-19, 16 bytes apart (joint j at +0xB8 + 16*j): wrestler_joints_update copies each model joint's +0x54 point here every frame; wrestler_translate(_xyz) move them; state_47_pin_attacker reads joints[0] as No Mercy does (named 2026-12-09) */
    u8   _unk1F8[0x50];       /* +0x1F8: room for five more joints after 19; no access found */
    u32  joint_pts2;             /* +0x248: N64 pointer to the slot's 400-byte block of 25 16-byte points (0x80175150 + 400*slot, set by wrestler_reset): entries 1-19 get each model joint's second point (+0x6C) in wrestler_joints_update, wrestler_translate(_xyz) move them, strike_hit_test reads limb end points from it (named 2026-12-09) */
    struct Vec4 approach_pts[3]; /* +0x24C: No Mercy's approach_pts (+0x264 there; 4 of 4 votes), but 16 bytes a point here, not 12: ground_approach_plan writes them at +0x24C / +0x25C / +0x26C (audit of batch 2, 2026-11-27) */
    struct Vec3 step_vec;        /* +0x27C: No Mercy's step_vec (+0x288 there); 20 of 20 votes */
    s32  turn_step;              /* +0x288: No Mercy's turn_step (+0x298 there); 27 of 27 votes */
    struct Vec3 dive_target;     /* +0x28C: No Mercy's dive_target (+0x2A0 there); 7 of 7 votes */
    s32  saved_facing;           /* +0x298: No Mercy's saved_facing (+0x2B0 there); 3 of 3 votes */
    f32  approach_t;             /* +0x29C: No Mercy's approach_t. where along the approach curve the walker is (0..1), ground_approach_plan (named 2026-12-09) */
    f32  approach_dt;            /* +0x2A0: No Mercy's approach_dt. the approach curve's step per frame, ground_approach_plan (named 2026-12-09) */
    f32  region[5];              /* +0x2A4: body-part condition per region: wrestler_reset loads them from the slot's 8-byte record (bytes 1, 4, 2, 3, 5) or 50 for a run-in, match_tick writes them back as bytes; state_60 tests region[0] <= 5, ground_hold_crawl sums region[0] + region[1] (named 2026-12-09) */
    u8   partner_hold_flags;        /* +0x2B8: No Mercy's partner_action_flags (+0x96 there) (u16 there); 5 of 5 votes. The partner's hold_flags byte: bits as hold_flags in vp_enums.h */
    u8   _pad2B9;             /* alignment padding */
    u16  state_flags;            /* +0x2BA: No Mercy's state_flags (+0x9C there); 141 of 142 votes */
    s32  pair_slot;              /* +0x2BC: No Mercy's pair_slot (+0x30 there); 4 of 4 votes */
    s32  pair_slot2;             /* +0x2C0: No Mercy's pair_slot2. second pair link (a slot or -1): double_team_grapple_start sets it to the third wrestler's slot, wrestler_reset / wrestler_unpair set -1, pair_link_clear_others clears it with pair_slot (both -1 drops update_flags 0x04) (named 2026-12-09) */
    struct WrestlerAttrs *attrs;                  /* +0x2C4: No Mercy's attrs (+0x2E4 there); 28 of 28 votes */
    u8 anim_player[28];          /* +0x2C8: No Mercy's anim_player (+0x2E8 there); 2 of 2 votes */
    u8   move_slot;              /* +0x2E4: No Mercy's move_slot (+0x304 there); 4 of 4 votes */
    u8   _pad2E5;             /* alignment padding */
    s16  move_repeat;            /* +0x2E6: No Mercy's move_repeat. Set by wrestler_start_move: +1 when the new move number equals the old move_slot byte, else 1 (No Mercy compares the old move number, so there it counts repeats) (named 2026-12-09) */
    s16  move_num;               /* +0x2E8: No Mercy's move_num (+0x308 there); 25 of 25 votes */
    s16  move_anim;              /* +0x2EA: No Mercy's move_anim. the current move's animation, from the table at 0x800906B0 (1096 bytes per moveset) in wrestler_start_move; move_anim_id and move_metrics_measure read it (named 2026-12-09) */
    s16  move_record_id;             /* +0x2EC: No Mercy's move_record_id. the current move's record index (not an animation), from g_move_record_ids (0x8009C4A0) in wrestler_start_move; move_anim_offset / move_follow_up read it (named 2026-12-09) */
    u8   _pad2EE[2];          /* alignment padding */
    u32  move;                   /* +0x2F0: No Mercy's move (+0x310 there); 37 of 38 votes */
    s32  damage_hist_pos;        /* +0x2F4: No Mercy's damage_hist_pos. current entry (0-29) of the damage history (+0x2F8): damage_history_tick moves it on and clears that entry, damage_history_init zeroes it, damage_history_add / apply_damage write the entry it points at (named 2026-12-09) */
    u32  damage_history;         /* +0x2F8: No Mercy's damage_history (+0x344 there); 3 of 3 votes */
    s32  held_obj;               /* +0x2FC: No Mercy's held_obj. index into the object records (0x8016BF10 + 64 x index) of the object held: set by object_spawn_for_move / state_93_crowd_weapon_grab, handed over by object_hand_over, read by weapon_release / weapon_mid_point / weapon_pick_type (named 2026-12-09) */
    s32  apron_hold;             /* +0x300: No Mercy's apron_hold. frames the d-pad has pushed along the apron: input_apron_dpad counts it up to 9 and clears it otherwise (named 2026-12-09) */
    s32  dive_hit;               /* +0x304: No Mercy's dive_hit (+0x50 there); 6 of 6 votes */
    s32  out_of_place_count;             /* +0x308: No Mercy's out_of_place_count. frames out_of_place_timer has counted while out of place; compared with the per-difficulty limit at 0x80154504[0x800B62CA], cleared otherwise (named 2026-12-09) */
    s32  points;                 /* +0x30C: the point rule's (g_match_rules 0x10000) points: wrestler_reset loads the starting value from 0x801537E4[0x800B5D15] (else -1), point_rule_deduct takes costs off (at 0 end_flags 0x200), match_result's time limit compares slot 0's and 1's, wrestler_points returns it (named 2026-12-09) */
    s32  tko_count;              /* +0x310: No Mercy's tko_count. staggers so far: state_31_tko_check adds 1; chance_roll kind 7 and escape_time kind 8 scale with it; wrestler_reset clears it (not in mode 2) (named 2026-12-09) */
};

/* The context a state handler is called with (No Mercy's WrestlerCtx, 16 bytes longer here: the
 * record pointers start at +0x3C, not +0x2C). */
struct WrestlerCtx {
    s32  slot;                   /* +0x00: No Mercy's slot (+0x0 there); 59 of 59 votes */
    s32  slot_a;                 /* +0x04: No Mercy's slot_a (+0x4 there); 6 of 6 votes */
    s32  slot_b;              /* +0x08: copy of partner (wrestler_update) */
    s32  slot_c;              /* +0x0C: copy of pair_other */
    s32  slot_d;              /* +0x10: copy of third_slot */
    s32  stick_pushed;                /* +0x14: No Mercy's stick_pushed (+0x14 there); 19 of 19 votes */
    s32  stick_x;             /* +0x18: control stick x (input entry +0x04) */
    s32  stick_y;             /* +0x1C: control stick y (input entry +0x06) */
    u16  buttons;                /* +0x20: No Mercy's buttons (+0x20 there); 43 of 44 votes */
    u16  pressed;                /* +0x22: No Mercy's pressed (+0x22 there); 37 of 37 votes */
    u16  held2;                  /* +0x24: No Mercy's held2 (+0x24 there); 2 of 2 votes */
    u16  pressed2;            /* +0x26: newly pressed this frame or the frame before (input entry +0x0C) */
    u16  held_prev;           /* +0x28: buttons held the frame before (input entry +0x0E) */
    u8   _unk2A[6];           /* no access found */
    f32  opp_distance;           /* +0x30: the distance to the opponent: state_03_run compares it with 120.0 where No Mercy reads the wrestler record's opp_distance. From the pilot decomp, 2026-11-27 */
    u8   _unk34[4];           /* no access found */
    s32  facing_to_opponent;     /* +0x38: the angle to the opponent: state_03_run's dodge test, where No Mercy reads the wrestler record's facing_to_opponent. From the pilot decomp, 2026-11-27 */
    struct Wrestler *self;                 /* +0x3C: No Mercy's self (+0x2C there); 916 of 917 votes */
    struct Wrestler *rec_a;                 /* +0x40: No Mercy's rec_a (+0x30 there); 249 of 249 votes */
    struct Wrestler *rec_b;              /* +0x44: the record of slot_b, the partner (wrestler_update) */
    struct Wrestler *rec_c;                 /* +0x48: No Mercy's rec_c (+0x38 there); 7 of 7 votes */
    struct Wrestler *rec_d;                 /* +0x4C: No Mercy's rec_d (+0x3C there); 3 of 3 votes */
};
