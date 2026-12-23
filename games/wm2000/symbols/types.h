/*
 * WWF WrestleMania 2000 (US, V1.2) - structures recovered from the original game.
 *
 * Reverse-engineering reference only, not the decomp's own types. Pointers are 32-bit on
 * the N64; the IDA build adds __ptr32 to every pointer automatically.
 *
 * Laid out 2026-12-11 by tools/sym/map_fields.py --src nomercy --dst wm2000 --all --loose --streams 3
 * (dst-ptr: the g_cur_* and AI wrestler pointers, AiBlock 0x80168430; src-ptr: No Mercy's AI wrestler pointers,
 * AiBlock 0x8015A6F0; _local/wm2000_carry/fields_all): the functions paired with No Mercy's were lined up
 * instruction by instruction (registers exact, then free) and by their record accesses alone, and each access
 * No Mercy's types.h names voted for the offset and width used here (782 pairs, 95,148 instructions lined up).
 * "N of T votes (method:offset/votes ...)" is the tally; a name taken from No Mercy is No Mercy's, with what the
 * field means in ../nomercy/types.h. "hand" marks what was checked against this game's code; "?" a guess. _unk
 * gaps are bytes nothing voted for. The Wrestler drafts come from tools/sym/fields_header.py (2 votes, 75 %).
 *
 * Field descriptions: the trailing comment of each field is indexed by tools/sym. Start it with "?" when
 * the meaning is a guess.
 */
typedef unsigned char u8; typedef signed char s8;
typedef unsigned short u16; typedef short s16;
typedef unsigned int u32; typedef int s32; typedef float f32;

struct Vec3 { f32 x, y, z; };
struct Vec4 { f32 x, y, z, w; };

/* One wrestler, 1172 (0x494) bytes; g_wrestlers[4] at 0x801671E0 (wrestler_update: 0x801671E0 + 1172 x slot).
   No Mercy's is 856 (0x358) bytes, Revenge's 944. */
struct Wrestler {
    s8   slot;                  /* +0x00: No Mercy's slot (+0x9E there) (s16 there); 78 of 99 votes (exact:0x0/78 loose:0xA/1 streams:0xA/6); hand: ai_update / wrestler_update index by the slot argument, not this byte */
    u8   _unk01[0x1];
    s16  roster_id;              /* +0x02: No Mercy's roster_id; who is in this slot, -1 = empty: wrestler_reset stores the roster word; AI / tag / anim / down code skips slots where it is -1; hand 2026-12-12 */
    s16  anim_frames_left;      /* +0x04: No Mercy's anim_frames_left (+0xA2 there); 109 of 111 votes (exact:0x4/52 loose:0x4/54 streams:0x4/3) */
    s16  anim_frame;            /* +0x06: No Mercy's anim_frame (+0xA4 there); 56 of 59 votes (exact:0x6/19 loose:0x6/25 streams:0x6/12) */
    s16  anim_id;               /* +0x08: No Mercy's anim_id (+0xA6 there); 51 of 52 votes (exact:0x8/29 loose:0x8/16 streams:0x8/6) */
    s16  state;                 /* +0x0A: No Mercy's state (+0x14 there) (s32 there); 58 of 63 votes (exact:0xA/58 streams:0x424/3); hand: wrestler_update indexes g_state_handlers with it (lh +0x0A, 0x800EEA60) */
    s16  state_step;            /* +0x0C: No Mercy's state_step (+0x18 there) (s32 there); 274 of 280 votes (exact:0xC/274 loose:0x8/1 streams:0x450/2); hand: the handlers switch on it with lh (state 0x00 at 0x800EEAA0) */
    u16  state_timer;            /* +0x0E: No Mercy's state_timer; frames in the current state: zeroed by every wrestler_set_state* variant, ++ by wrestler_update; hand 2026-12-12 */
    s16  health;                /* +0x10: No Mercy's health (+0xAA there); 24 of 24 votes (exact:0x10/5 loose:0x10/9 streams:0x10/10) */
    s16  health_max;            /* +0x12: No Mercy's health_max (+0xAC there); 8 of 8 votes (exact:0x12/1 loose:0x12/5 streams:0x12/2) */
    s16  spirit;                /* +0x14: No Mercy's spirit (+0xAE there); 45 of 47 votes (exact:0x14/11 loose:0x14/14 streams:0x14/20) */
    u16  count_timer;           /* +0x16: No Mercy's count_timer (+0xB2 there); 114 of 131 votes (exact:0x16/43 loose:0x16/53 streams:0x16/18) */
    s16  escape;                /* +0x18: No Mercy's escape (+0xB4 there); 96 of 100 votes (exact:0x18/41 loose:0x18/39 streams:0x18/16) */
    s16  rebound_count;          /* +0x1A: No Mercy's rebound_count; rope rebounds in this run: ++ by the rope rebound (0x04) and the whip runner (0x0C); ==1 / >=2 pick branches; cleared by wrestler_reset and the hop-over; hand 2026-12-12 */
    s16  run_timer;             /* +0x1C: No Mercy's run_timer (+0xB8 there); 3 of 3 votes (exact:0x1C/1 loose:0x1C/1 streams:0x1C/1) */
    s16  pin_count;              /* +0x1E: No Mercy's pin_count; pins taken this match: state_48_pin_defender adds 1 per counted pin; escape_time op 1 adds 2 x this; cleared by wrestler_reset; hand 2026-12-12 */
    s16  kickout_count;          /* +0x20: ++ by state_48_pin_defender for a counted pin under g_match_rules 0x20 (pinner state_flags 0x22, in the ring or falls anywhere); cleared by wrestler_reset; no reader in the decomp; hand 2026-12-12 */
    s16  run_counter;           /* +0x22: No Mercy's run_counter (+0xBC there); 5 of 5 votes (exact:0x22/2 loose:0x22/2 streams:0x22/1) */
    s16  tko_count;              /* +0x24: No Mercy's tko_count; TKO staggers so far: ++ in state_31 step 4; chance_roll kind 6 divides by base + 6 x (this - 1); cleared by wrestler_reset; hand 2026-12-12 */
    u8   _unk26[0x2];
    u32  pickup_anims;          /* +0x28: No Mercy's pickup_anims (+0xC4 there); 20 of 20 votes (exact:0x28/10 loose:0x28/10) */
    u32  strike_flags;          /* +0x2C: No Mercy's strike_flags (+0x70 there); 23 of 25 votes (exact:0x2C/8 loose:0x2C/8 streams:0x2C/7) */
    u32  hit_flags;             /* +0x30: No Mercy's hit_flags (+0x74 there); 60 of 60 votes (exact:0x30/24 loose:0x30/26 streams:0x30/10) */
    u32  flags78;               /* +0x34: No Mercy's flags78 (+0x78 there); 285 of 302 votes (exact:0x34/107 loose:0x34/125 streams:0x34/53) */
    u32  counter_bits;          /* +0x38: No Mercy's counter_bits (+0x7C there); 12 of 12 votes (exact:0x38/5 loose:0x38/4 streams:0x38/3) */
    u16  state_counter;         /* +0x3C: No Mercy's state_counter (+0x84 there); 69 of 92 votes (exact:0x3C/29 loose:0x3C/27 streams:0x3C/13) */
    u16  flags86;               /* +0x3E: No Mercy's flags86 (+0x86 there); 38 of 39 votes (exact:0x3E/15 loose:0x3E/21 streams:0x3E/2) */
    u16  flags40;                /* +0x40: one word holding No Mercy's location and most of its flags80: per-frame 0x01 busy, 0x04 aerial, 0x200 down, 0x800 running (wrestler_update &= 0xF4B8), 0x400 sitting, places 0x08 ring / 0x10 apron / 0x20 floor / 0x80 cage wall (anim_end_location); bit values are this game's (renamed from location); was: No Mercy's location (+0x82 there); 313 of 342 votes (exact:0x40/112 loose:0x40/150 streams:0x40/51); hand 2026-12-12 */
    u16  flags88;               /* +0x42: No Mercy's flags88 (+0x88 there); 39 of 40 votes (exact:0x42/17 loose:0x42/14 streams:0x42/8) */
    u16  flags8a;               /* +0x44: No Mercy's flags8a (+0x8A there); 319 of 329 votes (exact:0x44/123 loose:0x44/144 streams:0x44/52) */
    u16  flags8c;               /* +0x46: No Mercy's flags8c (+0x8C there); 42 of 48 votes (exact:0x46/17 loose:0x46/18 streams:0x46/7) */
    u16  mount_input;            /* +0x48: mount exchange scratch: attacker (0x62) ORs 1 << strike_side per punch and tries a pin at 4+ sides; defender (0x63) keeps the last input byte and flags the attacker (state_flags 0x800) when it changes; hand 2026-12-12 */
    u16  tko_flags;              /* +0x4A: No Mercy's tko_flags; move_aftermath_check clears it and sets bleed / TKO result bits (0x04 / 0x08 / 0x10 / 0x40 / 0x100); the bleeding (0x32) and TKO (0x31) staggers read it; hand 2026-12-12 */
    u16  flags_f7;              /* +0x4C: No Mercy's flags_f7 (+0xF7 there) (u8 there); 8 of 8 votes (exact:0x4C/8) */
    u16  end_flags;             /* +0x4E: No Mercy's end_flags (+0x94 there); 43 of 50 votes (exact:0x4E/14 loose:0x4E/18 streams:0x4E/11) */
    u8   flags_e9;              /* +0x50: No Mercy's flags_e9 (+0xE9 there); 138 of 153 votes (exact:0x50/53 loose:0x50/58 streams:0x50/27) */
    u8   flags_ea;              /* +0x51: No Mercy's flags_ea (+0xEA there); 4 of 4 votes (loose:0x51/2 streams:0x51/2) */
    u8   ground_side;           /* +0x52: No Mercy's ground_side (+0xEB there); 37 of 37 votes (exact:0x52/14 loose:0x52/15 streams:0x52/8) */
    u8   frame_flags;           /* +0x53: No Mercy's frame_flags (+0xEC there); 29 of 29 votes (exact:0x53/12 loose:0x53/12 streams:0x53/5) */
    u8   press_kind;            /* +0x54: No Mercy's press_kind (+0xED there); 2 of 2 votes (exact:0x54/1 loose:0x54/1) */
    u8   flags_ee;              /* +0x55: No Mercy's flags_ee (+0xEE there); 154 of 163 votes (exact:0x55/57 loose:0x55/63 streams:0x55/34) */
    u8   flags_ef;              /* +0x56: No Mercy's flags_ef (+0xEF there); 20 of 22 votes (exact:0x56/6 loose:0x56/10 streams:0x56/4) */
    u8   flags_f0;              /* +0x57: No Mercy's flags_f0 (+0xF0 there); 59 of 63 votes (exact:0x57/25 loose:0x57/27 streams:0x57/7) */
    u8   flags_58;               /* +0x58: hold / carry bits: 0x01 holding, 0x02 held, 0x04 break-up target, 0x08 hold region bit, 0x10 rear lift, 0x20 no partner save; zeroed by wrestler_reset, copied to the partner's partner_flags80 by wrestler_update; tested & 0x3 as 'in a hold'; hand 2026-12-12 */
    u8   flags_f1;              /* +0x59: No Mercy's flags_f1 (+0xF1 there); 15 of 17 votes (exact:0x59/5 loose:0x59/7 streams:0x59/3) */
    u8   tag_place_flags;            /* +0x5A: No Mercy's tag_place_flags (+0xF2 there); 21 of 21 votes (exact:0x5A/7 loose:0x5A/7 streams:0x5A/7) */
    u8   bonus_flags;            /* +0x5B: No Mercy's bonus_flags; once-per-match bits: 0x02 has bled, 0x01 hold bonus taken, 0x04 walk / AI bit, 0x08 grapple one-shot; health_regen reads 0x01 / 0x02; cleared by wrestler_reset; hand 2026-12-12 */
    u8   act_flags;             /* +0x5C: No Mercy's act_flags (+0xF4 there); 12 of 12 votes (exact:0x5C/4 loose:0x5C/4 streams:0x5C/4) */
    u8   end_pose;              /* +0x5D: No Mercy's end_pose (+0xE2 there); 36 of 36 votes (exact:0x5D/12 loose:0x5D/13 streams:0x5D/11) */
    u8   hits_taken;            /* +0x5E: No Mercy's hits_taken (+0xE3 there); 5 of 5 votes (exact:0x5E/2 loose:0x5E/2 streams:0x5E/1) */
    u8   fall_chance;           /* +0x5F: No Mercy's fall_chance (+0xE4 there); 9 of 9 votes (exact:0x5F/5 loose:0x5F/4) */
    u8   down_hits;         /* +0x60: No Mercy's down_hits (+0xE5 there), the number of hits taken while down; was down_hit_kind until 2026-12-20; 2 of 2 votes (loose:0x60/1 streams:0x60/1) */
    s8   strike_side;            /* +0x61: side (0-3) of the current grapple / mount / ground strike exchange: picks anim + 2 x side and move + side; the defender must hold the matching d-pad to block / reverse; hand 2026-12-12 */
    u8   weakest_region;         /* +0x62: No Mercy's weakest_region; the weakest body region: from the condition record byte 7 at reset, set by apply_damage; anim_pick_hurt adds it to 5650 / 5732; hand 2026-12-12 */
    u8   team_member;            /* +0x63: No Mercy's team_member; which member of the slot's line-up is in: set at load, moved on by elimination_record and the run-in; indexes the 244-byte roster records; hand 2026-12-12 */
    u8   team_size;              /* +0x64: No Mercy's team_end; members in the slot's line-up (match_load_wrestlers); elimination_record compares team_member + 1 with it; hand 2026-12-12 */
    u8   _unk65[0x1];
    s16  down_damage;         /* +0x66: No Mercy's down_damage; damage taken while down: state_6E adds apply_damage's result and picks a stay chance band from it; cleared there, by wrestler_settle_pose and wrestler_reset; hand 2026-12-12; was down_hit_count until 2026-12-20 */
    s16  ring_zone;             /* +0x68: No Mercy's ring_zone (+0x60 there) (s32 there); 22 of 27 votes (exact:0x68/22 loose:0x98/1 streams:0x34/3) */
    s16  dir;                   /* +0x6A: No Mercy's dir (+0xCC there); 163 of 164 votes (exact:0x6A/59 loose:0x6A/69 streams:0x6A/35) */
    s16  down_count;            /* +0x6C: No Mercy's down_count (+0xCE there); 6 of 6 votes (exact:0x6C/2 loose:0x6C/2 streams:0x6C/2) */
    s16  aux_timer;              /* +0x6E: No Mercy's aux_timer (+0xD0 there); 41 of 44 votes (exact:0x6E/16 loose:0x6E/20 streams:0x6E/5); retyped u16 -> s16 (hand 2026-12-12: a frame counter states use for their own purposes) */
    s16  slide_frames;          /* +0x70: No Mercy's slide_frames (+0xD2 there); 21 of 21 votes (exact:0x70/4 loose:0x70/9 streams:0x70/8) */
    s16  mount_strike_count;     /* +0x72: punches in the current mount: state_62 zeroes it, ++ per punch; at 10 the mount ends; hand 2026-12-12 */
    s16  move_link;              /* +0x74: No Mercy's move_link; move-animation word of the last move (move_aftermath_check / move_chain_check from A_MOVE_ANIMS); the pin defender stores -1; hand 2026-12-12 */
    s16  ally_id;                /* +0x76: No Mercy's ally_id; roster id of the next team member / run-in for this slot; the run-in resets the slot with it; hand 2026-12-12 */
    s16  run_target;             /* +0x78: No Mercy's run_target; side_point's result set by run_inputs; state_7C picks 3072 / 768 from bit 0x01; hand 2026-12-12 */
    s16  tag_state;             /* +0x7A: No Mercy's tag_state (+0xDC there); 11 of 11 votes (exact:0x7A/4 loose:0x7A/3 streams:0x7A/4) */
    s16  tag_health;            /* +0x7C: No Mercy's tag_health (+0xDE there); 6 of 6 votes (exact:0x7C/2 loose:0x7C/2 streams:0x7C/2) */
    s16  climb_counter;         /* +0x7E: No Mercy's climb_counter (+0xE0 there); 12 of 12 votes (exact:0x7E/6 loose:0x7E/6) */
    s32  run_dir_copy;           /* +0x80: No Mercy's run_dir_copy; the run's direction: state_03 copies the slot's run angle at the start; run_target_downed heads along it and sets facing to it; hand 2026-12-12 */
    s32  lockup_facing;         /* +0x84: No Mercy's lockup_facing (+0x2C there); 77 of 77 votes (exact:0x84/25 loose:0x84/31 streams:0x84/21) */
    u32  dpad_held;              /* +0x88: No Mercy's dpad_held; the wall / bounds direction bits keep_in_bounds pushed the wrestler off (walk result in state_01); cleared by wrestler_update; AI modes and place checks test it; hand 2026-12-12 */
    struct Vec3 pos;                   /* +0x8C: No Mercy's pos (+0xFC there); 101 of 121 votes (exact:0x8C/36 loose:0x8C/42 streams:0x8C/23) */
    s32  facing;                /* +0x98: No Mercy's facing (+0x10C there); 328 of 339 votes (exact:0x98/119 loose:0x98/149 streams:0x98/60) */
    u8   _unk9C[0x10];
    struct Vec3 point_120;             /* +0xAC: No Mercy's point_120 (+0x120 there); 112 of 127 votes (exact:0xAC/34 loose:0xAC/44 streams:0xAC/34) */
    u32  point_120_w;            /* +0xB8: fourth word of point_120's 16-byte slot (joint 1 of the 16-byte joint list from +0x9C); never computed, copied raw with point_120 (ai_update, the lying body's center); hand 2026-12-12 */
    struct Vec4 joints[18];            /* +0xBC: model joints 2-19, 16 bytes apart (joint j at +0x9C + 16 x j; point_120 is joint 1); the w word is padding (retyped Vec3[18] -> Vec4[18]); No Mercy's joints (+0x12C there); hand 2026-12-12 */
    u8   _unk1DC[0x50];
    struct Vec4 joint_pts2[20];         /* +0x22C: each model joint's second posed point (model joint entry +0x18), joint j at +0x22C + 16 x j: wrestler_joints_update writes entries 1-19 (entry 0 never written), wrestler_translate(_xz) move them; strike_hit_test reads limb end points from it; hand 2026-12-12 */
    u8   _unk36C[0x50];
    struct Vec4 approach_pts[3];       /* +0x3BC: No Mercy's approach_pts (+0x264 there, Vec3 there); x, z at +0 / +8 of each; 16 bytes apart (keep_in_bounds, ground_approach_plan) */
    struct Vec3 step_vec;              /* +0x3EC: No Mercy's step_vec (+0x288 there); 55 of 55 votes (exact:0x3EC/22 loose:0x3EC/25 streams:0x3EC/8) */
    s32  turn_step;             /* +0x3F8: No Mercy's turn_step (+0x298 there); 65 of 66 votes (exact:0x3F8/23 loose:0x3F8/31 streams:0x3F8/11) */
    struct Vec3 dive_target;           /* +0x3FC: No Mercy's dive_target (+0x2A0 there); 14 of 14 votes (exact:0x3FC/6 loose:0x3FC/7 streams:0x3FC/1) */
    s32  saved_facing;          /* +0x408: No Mercy's saved_facing (+0x2B0 there); 6 of 6 votes (exact:0x408/3 loose:0x408/3) */
    f32  approach_t;            /* +0x40C: No Mercy's approach_t (+0x2BC there); 3 of 3 votes (loose:0x40C/3) */
    f32  approach_dt;            /* +0x410: No Mercy's approach_dt; the approach curve's step of approach_t per frame (ground_approach_plan writes it, added each frame); hand 2026-12-12 */
    s8   region[5];              /* +0x414: No Mercy's region; body-part condition, one byte per region (from / to the slot condition record bytes 1,4,2,3,5; 50 fresh); apply_damage lowers them, the submission tests region[move +0x0C] <= 0, walk_vector uses region[2] + region[3]; hand 2026-12-12 */
    s8   pair_other;            /* +0x419: No Mercy's pair_other (+0x0 there) (s32 there); 4 of 4 votes (exact:0x419/4); hand: wrestler_update copies it to g_cur_slot_c (g_cur_rec_c) */
    s8   slot_d;                /* +0x41A: No Mercy's slot_d (+0x4 there) (s32 there); 4 of 5 votes (exact:0x41A/4 streams:0x34/1); hand: wrestler_update copies it to g_cur_slot_d (g_cur_rec_d) */
    s8   opponent;              /* +0x41B: No Mercy's opponent (+0x8 there) (s32 there); 16 of 16 votes (exact:0x41B/16); hand: wrestler_update copies it to g_cur_opp_slot and loads g_cur_opponent from it; ai_update the same into A_AI_OPP */
    s8   runner_slot;            /* +0x41C: No Mercy's leap_over_slot; the runner / downed wrestler this one leapfrogs or dodges (states 0xA2 / 0xA3, run_target_downed); -1 from state_01 and wrestler_reset; hand 2026-12-12 */
    s8   partner;               /* +0x41D: No Mercy's partner (+0xC there) (s32 there); 3 of 4 votes (exact:0x41D/3); hand: wrestler_update copies it to g_cur_partner_slot (g_cur_partner) */
    u8   partner_flags80;       /* +0x41E: No Mercy's partner_flags80 (+0x96 there) (u16 there); 6 of 8 votes (exact:0x41E/6 streams:0x4E/1); copy of the partner's flags_58 (wrestler_update) */
    u8   _unk41F[0x1];
    u16  state_flags;           /* +0x420: No Mercy's state_flags (+0x9C there); 283 of 285 votes (exact:0x420/125 loose:0x420/144 streams:0x420/14) */
    s8   pair_slot;              /* +0x422: No Mercy's pair_slot (+0x30 there) (s32 there); 4 of 4 votes (exact:0x422/4); retyped u8 -> s8 (hand 2026-12-12: the paired wrestler's slot while a pair move runs; -1 after unpairing) */
    s8   pair_slot2;             /* +0x423: No Mercy's pair_slot2 (+0x34 there) (s32 there); 2 of 2 votes (exact:0x423/2); retyped u8 -> s8 (hand 2026-12-12: the second paired slot (the double-team victim); -1 after unpairing) */
    u32  attrs;                 /* +0x424: No Mercy's attrs (+0x2E4 there); 131 of 141 votes (exact:0x424/42 loose:0x424/50 streams:0x424/39) */
    u8   anim_player[28];        /* +0x428: No Mercy's anim_player; the animation player record copied in by anim_player_set: [0..3] turn word (read as s32), [4] frames, [5] loop, [6] end place, [7] end pose, [8] hit from, [9] hold frame, [12] object kind, [13] spawn frame, [14/15] active window, [16] reversal frame, [17] pair frame, [18/19] flight from / to, [20] frames_b, [26] replay frame; hand 2026-12-12 */
    u8   move_slot;             /* +0x444: No Mercy's move_slot (+0x304 there); 7 of 7 votes (exact:0x444/2 loose:0x444/4 streams:0x444/1) */
    u8   _unk445[0x1];
    u16  move_repeat;            /* +0x446: No Mercy's move_repeat; 1, or +1 when wrestler_start_move starts the same move again; hand 2026-12-12 */
    s16  move_num;              /* +0x448: No Mercy's move_num (+0x308 there); 36 of 41 votes (exact:0x448/11 loose:0x448/19 streams:0x448/6) */
    s16  move_anim;              /* +0x44A: No Mercy's move_anim; the move's animation from A_MOVE_ANIMS (wrestler_start_move); anim_style indexes by it; hand 2026-12-12 */
    u16  move_anim2;             /* +0x44C: No Mercy's move_anim2; the partner's animation word from 0x80096370 (No Mercy g_move_record_ids); move_anim_offset picks the defender's variant by it; hand 2026-12-12 */
    s16  stat_kind;              /* +0x44E: the statistic the current move counts toward (stats_slot_count sets it; stats_count_landed bumps the slot's counter for it; 87 = none); hand 2026-12-12 */
    u32  move;                  /* +0x450: No Mercy's move (+0x310 there); 74 of 76 votes (exact:0x450/24 loose:0x450/40 streams:0x450/10) */
    s8   damage_hist_pos;        /* +0x454: No Mercy's damage_hist_pos; current entry (0-29) of damage_history; damage_history_tick moves it on and clears that entry; hand 2026-12-12 */
    u8   damage_history[60];     /* +0x455: No Mercy's damage_history; 30 inline (hits, damage) byte pairs filled by damage_history_add / apply_damage, summed by damage_history_ratio; hand 2026-12-12 */
    u8   _unk491[0x3];
};
/* Not placed (overlap with a field with more votes, or below 2 votes / 75%): check by hand.
 *   +0x00 finisher_heat: No Mercy's last_damage (+0xBE there) (s16 there); 2 of 2 votes (exact:0x0/2)
 *   +0x00 hit_flash_timer: No Mercy's hit_flash_timer (+0xC0 there); 1 of 1 votes (loose:0x0/1)
 *   +0x00 regen_timer: No Mercy's regen_timer (+0xC8 there); 1 of 1 votes (loose:0x0/1)
 *   +0x08 team_member: No Mercy's team_member (+0xF8 there) (u8 there); 2 of 2 votes (exact:0x8/2)
 *   +0x0A joint_zone: No Mercy's joint_zone (+0x64 there) (s32 there); 1 of 2 votes (exact:0xA/1 streams:0x98/1)
 *   +0x0C zone_info: No Mercy's zone_info (+0x348 there); 2 of 3 votes (loose:0xC/2)
 *   +0x30 opp_distance: No Mercy's opp_distance (+0x2B8 there); 1 of 1 votes (loose:0x30/1)
 *   +0x38 facing_to_opponent: No Mercy's facing_to_opponent (+0x24 there); 9 of 12 votes (loose:0x38/9 streams:0x98/2)
 *   +0x3C call_flags: No Mercy's call_flags (+0xF5 there) (u8 there); 2 of 5 votes (exact:0x3C/2 streams:0x41B/1)
 *   +0x40 flags80: No Mercy's flags80 (+0x80 there); 180 of 209 votes (exact:0x40/74 loose:0x40/77 streams:0x40/29)
 *   +0x46 move_anim2: No Mercy's move_anim2 (+0x30C there); 1 of 2 votes (streams:0x46/1)
 *   +0x4A tko_flags: No Mercy's tko_flags (+0x92 there); 11 of 15 votes (exact:0x4A/5 loose:0x4A/5 streams:0xC/2)
 *   +0x4C flags8e: No Mercy's flags8e (+0x8E there); 2 of 2 votes (streams:0x4C/2)
 *   +0x58 stay_flags: No Mercy's stay_flags (+0xF6 there); 1 of 1 votes (streams:0x58/1)
 *   +0x5B bonus_flags: No Mercy's bonus_flags (+0xF3 there); 4 of 6 votes (exact:0x5B/1 loose:0x5B/2 streams:0x50/2)
 *   +0x62 weakest_region: No Mercy's weakest_region (+0xE7 there); 1 of 1 votes (loose:0x62/1)
 *   +0x66 down_damage: No Mercy's down_damage (+0xCA there); 2 of 3 votes (loose:0x66/1 streams:0xA/1)
 *   +0x74 move_link: No Mercy's move_link (+0xD6 there); 1 of 2 votes (loose:0x74/1 streams:0x4A/1)
 *   +0x80 run_dir_copy: No Mercy's run_dir_copy (+0x28 there); 2 of 3 votes (exact:0x80/1 loose:0x80/1)
 *   +0x88 dpad_held: No Mercy's dpad_held (+0x98 there) (u16 there); 4 of 6 votes (exact:0x88/4 loose:0x68/1)
 *   +0x41C runner_slot: No Mercy's leap_over_slot (+0x10 there) (s32 there); 1 of 1 votes (exact:0x41C/1)
 *   +0x428 anim_player: No Mercy's anim_player (+0x2E8 there) (u8 there); 11 of 11 votes (exact:0x428/4 loose:0x428/4 streams:0x428/3)
 *   +0x44A move_anim: No Mercy's move_anim (+0x30A there); 1 of 1 votes (exact:0x44A/1)
 *   +0x450 held_obj: No Mercy's held_obj (+0x3C there); 1 of 1 votes (streams:0x450/1)
 */

/* There is no handler context record passed in WrestleMania 2000: wrestler_update calls the state handler with no
 * argument, and the handlers read globals it fills each frame, as in Revenge. Unlike Revenge's, the globals are
 * one block at 0x801588F0 laid out like a packed WrestlerCtx (No Mercy fills g_wrestler_ctx and passes it), each
 * pointer kept once. From wrestler_update (hand, 2026-12-11) and the context votes of map_fields.py --ctx-globals
 * WrestlerCtx (ctx_globals.tsv):
 *   0x801588F0 (s8)  g_cur_slot (WrestlerCtx.slot); 0x801588F1-F4 (s8) the slots of +0x41B / +0x41D / +0x419 /
 *                    +0x41A (slot_a .. slot_d: the opponent, the partner, pair_other, slot_d)
 *   0x801588F8       g_cur_wrestler (WrestlerCtx.self: 51 of 52 votes)
 *   0x801588FC       g_cur_opponent (rec_a, 22 of 22);  0x80158900 / 04 / 08  g_cur_partner, g_cur_rec_c, g_cur_rec_d
 *   0x8015890C (u16) g_cur_buttons (6 of 6), 0x8015890E (u16) g_cur_pressed (7 of 7), then input entry +0x0A, +0x0C,
 *                    the +0x08 byte, the stick (+0x04, +0x06) at 0x80158910-18 (input entries 0x80166ED8, 0x36 a slot)
 * These are [[data]] entries in globals.toml. ai_update keeps its own: A_AI_SELF 0x8016F088, A_AI_OPP 0x80166F90,
 * A_AI_PARTNER 0x8016F0A8, A_AI_REC_4 0x8016EEEC, A_AI_BLOCK 0x80168430. */

/* The CPU AI block, 108 (0x6C) bytes a slot; A_AI_BLOCKS[4] at 0x80167028, A_AI_BLOCK (0x80168430) points at the
   current slot's (ai_update). Named by the No Mercy block offset each was paired with (games/nomercy/src/nm_ai.cpp's
   AI_ enum; No Mercy has no struct for its 176-byte block): map_fields.py votes, unchecked. */
struct AiBlock {
    s16  mode;                /* +0x00: No Mercy's AI_MODE (+0x0 there, s32 there): the mode (index into g_ai_modes); 3 of 3 votes (exact:0x0/3) */
    u16  step;                /* +0x02: No Mercy's AI_STEP (+0x4 there, s32 there): the mode's step; 17 of 18 votes (exact:0x2/17) */
    s16  timer;               /* +0x04: No Mercy's AI_TIMER (+0x8 there, s32 there): the mode's timer; 1 of 1 votes (exact:0x4/1) */
    u16  held;                /* +0x06: No Mercy's AI_HELD (+0xC there, u16 there): buttons held this frame (copied into the slot's input); 12 of 13 votes (exact:0x6/5 loose:0x6/4 streams:0x6/3) */
    u16  pressed;             /* +0x08: No Mercy's AI_PRESSED (+0xE there, u16 there): buttons pressed this frame; 8 of 9 votes (exact:0x8/3 loose:0x8/3 streams:0x8/2) */
    u16  pending;             /* +0x0A: No Mercy's AI_PENDING (+0x10 there, u16 there): the buttons a mode will press next (or hold); 31 of 32 votes (exact:0xA/13 loose:0xA/10 streams:0xA/8) */
    s8   stick_x;             /* +0x0C: No Mercy's AI_STICK_X (+0x12 there, s8): the control stick; hand: ai_update clears it with held / pressed (sb +0x0C) */
    s8   stick_y;             /* +0x0D: No Mercy's AI_STICK_Y (+0x13 there, s8); hand: cleared by ai_update (sb +0x0D); 3 of 3 votes (exact:0xD/1 loose:0xD/1 streams:0xD/1) */
    u8   stick_pending;       /* +0x0E: No Mercy's AI_STICK_PENDING (+0x14 there, s8 there): the stick y a mode will push (mode 25: 80 for a special); 8 of 8 votes (exact:0xE/3 loose:0xE/2 streams:0xE/3) */
    u8   _unk0F[0x1];
    u16  mode_timer;          /* +0x10: No Mercy's AI_MODE_TIMER (+0x18 there, s32 there): a mode's own timer; 2 of 2 votes (exact:0x10/2) */
    s16  level;              /* +0x12: No Mercy's AI_LEVEL; CPU level (0-2) from the slot's 0x80090290 (ai_state_init); 0 picks easier factors and skips taunt / tag tactics; hand 2026-12-12 */
    s16  skill;               /* +0x14: No Mercy's AI_SKILL (+0x20 there, s32 there): skill 10-990 (ai_perceive's accuracy); 13 of 13 votes (exact:0x14/13) */
    s16  sit_self;           /* +0x16: No Mercy's AI_SIT_SELF; its own situation (ai_situation(self, self), ai_update); hand 2026-12-12 */
    s16  health;              /* +0x18: No Mercy's AI_HEALTH (+0x3C there, s16 there): its own health, perceived; 5 of 6 votes (exact:0x18/2 loose:0x18/2 streams:0x0/1) */
    s16  spirit;              /* +0x1A: No Mercy's AI_SPIRIT (+0x3E there, s16 there): its own spirit, perceived; 17 of 17 votes (exact:0x1A/7 loose:0x1A/7 streams:0x1A/3) */
    s16  quad_self;           /* +0x1C: No Mercy's AI_QUAD_SELF (+0x40 there, s16 there): its own ring quarter (ring_quadrant); 7 of 7 votes (exact:0x1C/3 loose:0x1C/3 streams:0x1C/1) */
    s16  zone_self;           /* +0x1E: No Mercy's AI_ZONE_SELF (+0x42 there, s16 there): its own ring zone (ring_zone_of); 11 of 13 votes (exact:0x1E/4 loose:0x1E/4 streams:0x1E/3) */
    s16  last_state;             /* +0x20: No Mercy's AI_LAST_STATE (+0x44 there, s16 there): its own state last seen by ai_choose_mode's focus count; 4 of 4 votes (exact:0x20/2 loose:0x20/1 streams:0x20/1); retyped u16 -> s16 (hand 2026-12-12: its own state last seen by ai_choose_mode's focus count) */
    s16  sit_opp;             /* +0x22: No Mercy's AI_SIT_OPP (+0x48 there, s32 there): the opponent's situation; 27 of 27 votes (exact:0x22/27) */
    s16  opp_health;          /* +0x24: No Mercy's AI_OPP_HEALTH (+0x4C there, s16 there): the opponent's health, perceived; 26 of 28 votes (exact:0x24/12 loose:0x24/12 streams:0x24/2) */
    s16  opp_spirit;          /* +0x26: No Mercy's AI_OPP_SPIRIT (+0x4E there, s16 there): the opponent's spirit, perceived; 12 of 13 votes (exact:0x26/4 loose:0x26/5 streams:0x26/3) */
    s16  opp_down;            /* +0x28: No Mercy's AI_OPP_DOWN (+0x50 there, s16 there): how long the opponent will stay down, perceived; 31 of 32 votes (exact:0x28/12 loose:0x28/12 streams:0x28/7) */
    s16  quad_opp;            /* +0x2A: No Mercy's AI_QUAD_OPP (+0x52 there): the opponent's ring quarter; 3 of 5 votes (exact:0x2A/1 loose:0x2A/1 streams:0x2A/1) */
    s16  zone_opp;            /* +0x2C: No Mercy's AI_ZONE_OPP (+0x54 there, s16 there): the opponent's ring zone; 7 of 7 votes (exact:0x2C/3 loose:0x2C/2 streams:0x2C/2) */
    s16  opp_state;           /* +0x2E: No Mercy's AI_OPP_STATE (+0x56 there): the opponent's state when the mode was set; 1 of 1 votes (exact:0x2E/1) */
    u16  apron_time;          /* +0x30: No Mercy's AI_APRON_TIME (+0x58 there, s32 there): frames the legal man has been on the apron; 4 of 4 votes (exact:0x30/4) */
    s16  run_time;            /* +0x32: No Mercy's AI_RUN_TIME (+0x5C there): frames running without a target; 6 of 9 votes (exact:0x32/3 loose:0x32/3 streams:0x30/3) */
    s16  focus_count;            /* +0x34: No Mercy's AI_FOCUS_COUNT (+0x5E there, s16 there): hurt states left before a following wrestler re-focuses (0-7); 8 of 8 votes (exact:0x34/3 loose:0x34/3 streams:0x34/2); retyped u16 -> s16 (hand 2026-12-12: hurt states left before a following wrestler re-focuses (0-7)) */
    u8   _unk36[0x2];
    f32  dist_p;              /* +0x38: No Mercy's AI_DIST_P (+0x60 there, f32 there): the distance to the opponent, perceived; 40 of 40 votes (exact:0x38/17 loose:0x38/18 streams:0x38/5) */
    f32  height_diff;         /* +0x3C: No Mercy's AI_HEIGHT_DIFF (+0x90 there, f32 there): |self.point_120.y - opponent.point_120.y|, perceived; 7 of 7 votes (exact:0x3C/2 loose:0x3C/2 streams:0x3C/3) */
    f32  dx;                 /* +0x40: vec_xz_offset's record self -> opponent: dx here, dist +0x44, dz +0x48, angle +0x4C; hand 2026-12-12 */
    f32  dist;                /* +0x44: No Mercy's AI_DIST (+0x68 there, f32 there): the distance to the opponent; 20 of 20 votes (exact:0x44/7 loose:0x44/9 streams:0x44/4) */
    f32  dz;                 /* +0x48: vec_xz_offset's dz (third word of the record at +0x40); hand 2026-12-12 */
    s32  angle;               /* +0x4C: No Mercy's AI_ANGLE (+0x64 there, s32 there): the angle to the opponent (point_120 to point_120); 2 of 2 votes (exact:0x4C/1 loose:0x4C/1) */
    f32  corners[4];         /* +0x50: No Mercy's AI_CORNERS; distances from point_120 to the four ring corners (ai_update); hand 2026-12-12 */
    f32  body_dist;           /* +0x60: No Mercy's AI_BODY_DIST (+0x7C there, f32 there): the distance to the opponent's body (as if lying) + 90; 11 of 11 votes (exact:0x60/4 loose:0x60/4 streams:0x60/3) */
    u16  flags;                  /* +0x64: No Mercy's AI_FLAGS (u8 +0x80) and AI_WHERE (+0x82) in one halfword: 0x03 mode flags (cleared by ai_set_mode*), 0x04 / 0x08 focus flags, 0x10 up the where-class (renamed from where); was: No Mercy's AI_WHERE (+0x82 there, u16 there): the where-class, both wrestlers' places (bits below; 0x1E00 kept); 58 of 62 votes (exact:0x64/21 loose:0x64/22 streams:0x64/15); hand 2026-12-12 */
    u16  target_bits;            /* +0x66: the plan's target bits (0x8 finisher, 0x2000 grapple vs engage ...), set at AI init from the style-class table 0x8014D900 (renamed from nm_84); was: No Mercy's block +0x84 (no name there); 5 of 5 votes (exact:0x66/2 loose:0x66/2 streams:0x66/1); hand 2026-12-12 */
    s16  return_mode;        /* +0x68: No Mercy's AI_RETURN_MODE; the mode to come back to after a detour (set with the mode, cleared by ai_state_init); hand 2026-12-12 */
    u8   _unk6A[0x2];
};
/* Not placed (below 2 votes / 75 %, or overlapping a field with more votes):
 *   +0x64: No Mercy's AI_FLAGS (+0x80 there); 10 of 15 votes (exact:0x64/10 loose:0x50/1)
 *   +0x32: No Mercy's AI_RUN_TIME (+0x5C there); 6 of 9 votes (exact:0x32/3 loose:0x32/3 streams:0x30/3)
 *   +0x0A: No Mercy's AI_SIT_SELF (+0x24 there); 3 of 5 votes (exact:0xA/3)
 *   +0x2A: No Mercy's AI_QUAD_OPP (+0x52 there); 3 of 5 votes (exact:0x2A/1 loose:0x2A/1 streams:0x2A/1)
 *   +0x04: No Mercy's AI_TIMER (+0x8 there); 1 of 1 votes (exact:0x4/1)
 *   +0x2E: No Mercy's AI_OPP_STATE (+0x56 there); 1 of 1 votes (exact:0x2E/1)
 *   +0x68: No Mercy's AI_RETURN_MODE (+0x86 there); 1 of 1 votes (exact:0x68/1)
 */
