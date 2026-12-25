/*
 * WCW/nWo Revenge (US) - structures recovered from the original game.
 *
 * Reverse-engineering reference only, not the decomp's own types. Pointers are 32-bit on
 * the N64; the IDA build adds __ptr32 to every pointer automatically.
 *
 * Laid out 2026-12-10 (this replaces the copy of World Tour's types.h kept here before). Most fields come
 * from tools/sym/map_fields.py --src nomercy --dst revenge --all --loose --streams 3 (dst-ptr: the g_cur_*
 * wrestler pointers, AiBlock 0x800FABD0): functions paired with No Mercy's were lined up instruction by
 * instruction (registers exact, then free) and by their record accesses alone, and each access No Mercy's
 * types.h names voted for the offset and width used here. "N of T votes (method:offset/votes ...)" is the
 * tally; a name taken from No Mercy is No Mercy's, with what the field means in ../nomercy/types.h. Fields
 * marked "hand" were checked against this game's pseudocode (2026-12-10); ones from
 * ../../revenge/docs/wrestler.md (read from the code against World Tour, 2026-11-01) say so.
 * _unk gaps are bytes nothing voted for. The Revenge struct is not No Mercy's reordered one for one: the
 * flag words in particular are packed differently (flags_hi / flags_lo below).
 *
 * Field descriptions: the trailing comment of each field is indexed by tools/sym. Start it with "?" when
 * the meaning is a guess.
 */
typedef unsigned char u8; typedef signed char s8;
typedef unsigned short u16; typedef short s16;
typedef unsigned int u32; typedef int s32; typedef float f32;

struct Vec3 { f32 x, y, z; };
struct Vec4 { f32 x, y, z, w; };

/* A wrestler's 64-byte header (A_ATTRS 0x800705A0 + 64 * slot; Wrestler.attrs points at it). No reader was
 * found for the _unk bytes. */
struct WrestlerAttrs {
    s8   bleed_tendency;         /* +0x00: the higher, the likelier it bleeds: chance_roll kind 4 is 1000 / (15 - this - MoveParams.bleed_class - spirit / 30) */
    s8   regen;                  /* +0x01: health regained every 60 frames (health_regen) */
    s8   regen_bled;             /* +0x02: health regained every 90 frames once bled, flags_hi 0x4 (health_regen) */
    s8   bled_spirit;            /* +0x03: extra spirit on its hits once bled (apply_damage) */
    s8   speed;                  /* +0x04: walking speed class (walk_speed); was walk_class until 2026-12-24 */
    s8   attack[5];              /* +0x05: attack by MoveParams.atk_part (apply_damage) */
    s8   defence[5];             /* +0x0A: defence by MoveParams.target_region (apply_damage) */
    s8   duck_kind;              /* +0x0F: how it ducks a runner (state_19_ducking_runner): 0 anim 3660, 1 anim 3661, 2 counts as 0, 3 and up one of the two by chance_check(500) */
    s8   weapon_luck;            /* +0x10: finding a weapon in the crowd, 1 in (3 - this) (chance_roll kind 10) */
    s8   climb_kind[7];          /* +0x11: animation 3851 + this on the turnbuckle for dive moves 209, 213, 214, 215, 216, 217, 210 in that order (state_0A_turnbuckle_perch) */
    s8   weight_class;           /* +0x18: chance_roll kinds 1 and 11 take the difference of the two wrestlers' thirds; some AI choices use the third too */
    u8   _unk19[2];
    s8   dive_reach;             /* +0x1B: a dive reaches at most 0.2 * MoveParams.dive_pct * this (dive_aim) */
    s8   tko_save;               /* +0x1C: index into the u16 table 0x800E38CC (chance_roll kind 6) */
    u8   _unk1D;
    u8   hit_anim_style;         /* +0x1E: 1-6 picks animation 4219-4224 for a hit from the front with hit_flags 0x10000000, else 4169 (strike_reaction_anim) */
    u8   _unk1F;
    s8   move_variant;           /* +0x20: row (400 bytes) of A_BUILD_MOVE_VARIANTS used by move_anim_offset */
    u8   _unk21[3];
    u16  favourite[2];           /* +0x24: favourite moves for the CPU, move number + 1 (ai_pick_favourite) */
    u8   _unk28[6];
    s16  run_ins[5];             /* +0x2E: roster ids of those who may run in for it (match_fill_empty_slots) */
    u32  traits_hi;              /* +0x38: 0x4 lock-up struggle; 0x40 / 0x80 own weapon (weapon_pick_type); 0x200 ringside ally (flags_lo 0x1); 0x1000 moves 86 / 87; 0x2000 moves 88 / 89; 0x4000 moves 110 / 119; 0x8000 moves 126 / 130; 0x40000 move 210; 0x80000 move 228 (move_allowed) */
    u32  traits;                 /* +0x3C: 0x1 strike exchange (states 0x4B / 0x4C); 0x2 non-wrestler (flags_lo 0x8); 0x4-0x100 stance style 0-6 and 0x200 other animations (anim_pick); 0x400 trips the runner it whips and resists a whip (state 0x0B); 0x800 / 0x1000 may dive out while running; 0x2000-0x10000 climb-in animations; 0x20000 may climb the turnbuckle; 0x40000 rope taunt; 0x80000 state 0x65 (from the ring); from the apron 0x100000 state 0x67, 0x200000 state 0x68, 0x2000000 state 0x69; 0x400000 state 0x66; 0x800000 other get-up; 0x1000000 state 0x6A; 0x4000000 / 0x8000000 cover animations; 0x40000000 dives 214 / 215 and not 213 at a downed opponent (turnbuckle_dive_move); 0x80000000 running dive (run_inputs) */
};

/* The layout of Wrestler.anim_player (+0x368), 0x1C bytes, filled by anim_player_set from the animation index and the
 * animation's 36-byte record (rec[n]); wrestler_set_anim then replaces the 0 / 255 defaults. */
struct AnimPlayer {
    u32  yaw_delta;              /* +0x00: turn of the whole animation (1/4096 turns); anim_end_apply adds it to Wrestler.facing at the end */
    u8   frame_count;            /* +0x04: length in frames; wrestler_set_anim starts anim_frames_left from it */
    u8   loops;                  /* +0x05: rec[1] >> 7: not 0 = wrestlers_animate starts it again at the end; 0 = it holds the last frame */
    u8   location;               /* +0x06: rec[0] & 0xF: where it ends: 1 ring, 2 floor, 3 apron (anim_end_location), 5 slumped in the corner (wrestler_settle_pose) */
    u8   pose_class;             /* +0x07: end pose; anim_end_apply copies it to Wrestler.end_pose */
    u8   hit_start;              /* +0x08: rec[3]: first frame of the hit window (0 becomes 1, 255 frame_count); strike_hit_test; grapples from 2 frames before (grapple_attempt_resolve) */
    u8   hit_end;                /* +0x09: rec[4]: last frame of the hit window, same defaults */
    u8   rec18;                  /* +0x0A: rec[18], no reader found */
    u8   rec19;                  /* +0x0B: rec[19], no reader found */
    u8   object_kind;            /* +0x0C: rec[5]: not 0 = the move throws an object at the opponent: 1 object type 12, else 11 (object_spawn_for_move); also turns on move_texture_stamp */
    u8   object_frame;           /* +0x0D: rec[6]: the frame object_spawn_for_move does it; move_texture_stamp runs 7 frames later */
    u8   busy_start;             /* +0x0E: rec[7]: wrestler_tick sets flags_hi 0x10 (Busy) while busy_start <= anim_frame <= busy_end */
    u8   busy_end;               /* +0x0F: rec[8]: last frame of the busy window */
    u8   reversal_frame;         /* +0x10: rec[9] (0 becomes 1): the frame a move whose defender has flags_lo 0x1000000 turns into the reversal (states 0x49, 0x4D, 0x51) */
    u8   pair_free_frame;        /* +0x11: rec[10]: not 0 = after this frame keep_in_bounds no longer moves the partner along */
    u8   flight_start;           /* +0x12: rec[11]: first frame of a dive's flight (dive_aim, aerial_step) */
    u8   flight_end;             /* +0x13: rec[12]: last frame of the flight, 255 becomes frame_count */
    u8   settled_frame;          /* +0x14: rec[17] (0 becomes 1): from this frame wrestler_tick sets flags_lo 0x400000 (Down) and, when not Busy, calls anim_end_location; not for animation 4351 */
    u8   rec16;                  /* +0x15: rec[16], no reader found */
    u8   rec2;                   /* +0x16: rec[2], no reader found */
    u8   rec0_hi;                /* +0x17: rec[0] >> 4, no reader found */
    u8   rec13;                  /* +0x18: rec[13], no reader found */
    u8   rec14;                  /* +0x19: rec[14], no reader found */
    u8   replay_frame;           /* +0x1A: rec[15] (0 becomes frame_count): replay_record acts 15 frames after it */
    u8   _pad1B;
};

/* The layout of Wrestler.move_params (+0x38C) with Wrestler.move as its last word, 0x24 bytes: a 24-byte move record
 * (words W0-W5) unpacked by move_record_unpack. "signed" fields are 6 bits, sign-extended. */
struct MoveParams {
    s16  move_id;                /* +0x00: W0 & 0x7FF, global move id (move_anim_offset) */
    u16  end_value;              /* +0x02: (W5 >> 5) & 0xFFF, copied to the receiver's fall_move when the move ends (move_chain_check, move_aftermath_check); match_record_fall stores it as the fall's move */
    u8   power;                  /* +0x04: (W0 >> 11) & 0x3F, scales all the damage (apply_damage) */
    s8   spirit_atk;             /* +0x05: (W0 >> 17) & 0x3F signed, the attacker's spirit change */
    s8   spirit_def;             /* +0x06: (W0 >> 23) & 0x3F signed, the defender's spirit change */
    u8   bleed_class;            /* +0x07: W1 & 7, not 0 = it can make the defender bleed (move_aftermath_check) and raises the chance (chance_roll kind 4) */
    u8   tko_class;              /* +0x08: (W1 >> 3) & 7, not 0 = it can end in a TKO (move_aftermath_check); index into the f32 chances at 0x800E38B4 (chance_roll kind 5) */
    u8   atk_part;               /* +0x09: (W1 >> 6) & 7, attacker body part used: the attack stat WrestlerAttrs.attack[this] and the attacker's region condition */
    u8   target_region;          /* +0x0A: (W1 >> 9) & 7, defender region hit: the defence stat WrestlerAttrs.defence[this]; can set A_WEAKEST_REGION; 4 = none */
    u8   hit_joint[3];           /* +0x0B: W2 & 0x1F, (W2 >> 5) & 0x1F, (W2 >> 10) & 0x1F: joints of the striking limb (strike_hit_test); ai_learn_strike_reach and aerial_step use the first */
    u8   aim_joint;              /* +0x0E: W5 & 0x1F, the defender joint a dive aims at (dive_aim); state 0x4E tests its nearest corner */
    u8   hit_reaction;           /* +0x0F: (W3 >> 22) & 7, the receiver's reaction to a strike (strike_land, state 0x28) */
    u8   dmg_head;               /* +0x10: (W3 >> 28) & 7, region 0 damage (3 bits here, 4 in World Tour) */
    u8   dmg_body;               /* +0x11: W4 & 7, region 1 damage */
    u8   dmg_arms;               /* +0x12: (W4 >> 3) & 7, region 2 damage */
    u8   dmg_legs;               /* +0x13: W1 >> 28, region 3 damage */
    u8   dmg_region4;            /* +0x14: (W1 >> 12) & 0xF, region 4 damage */
    u8   reaction_variant;       /* +0x15: (W3 >> 25) & 7, added to animation 4205 or 4181 in state 0x28 */
    s8   dive_value;             /* +0x16: (W3 >> 16) & 0x3F signed, spirit change of a diver who misses and ends up lying (dive states 0x63-0x6B); read after the generic move is stamped over the record */
    u8   next_slot;              /* +0x17: W3 & 0xFF, move number chained after this one (move_chain_check, states 0x07, 0x1F, 0x4B, 0x58) */
    u8   link_param;             /* +0x18: (W2 >> 20) & 0x3F, copied sign-extended to the receiver's fall_move_param beside end_value */
    u8   f19;                    /* +0x19: ? (W2 >> 15) & 0x1F, no reader found */
    u8   dive_pct;               /* +0x1A: (W3 >> 8) & 0xFF, scales WrestlerAttrs.dive_reach (dive_aim) */
    s8   followup;               /* +0x1B: (W2 >> 26) & 0x3F, pins, holds and follow-ups go on with move 239 + this */
    s8   meter_atk;              /* +0x1C: (W1 >> 16) & 0x3F signed, added to the attacker's A_COMBO_METER (kept in 30..200) by apply_damage */
    s8   meter_def;              /* +0x1D: (W1 >> 22) & 0x3F signed, the same for the defender */
    u8   _pad1E[2];
    u32  flags;                  /* +0x20: W4 >> 6 (World Tour: W4 >> 8). 0x8000 on moves below 239 = favourite, sets flags_hi 0x40000000 (wrestler_start_move); 0x4000 can tear the mask */
};

/* One wrestler, 944 (0x3B0) bytes; g_wrestlers[4] at 0x800F9D10 (No Mercy's is 0x358 bytes, World Tour's 928). */
struct Wrestler {
    u8   slot;                   /* +0x00: No Mercy's slot (+0x9E there, s16 there); 23 of 29 votes (exact:0x0/23 streams:0xA/2); read as a byte */
    u8   _pad1;               /* alignment padding */
    s16  roster_id;              /* +0x2: No Mercy's roster_id. who is in this slot, -1 = empty: wrestler_reset / match_init_wrestlers store it, ~30 functions (ai, grapple, tag, match_play_stopped) skip a slot when it is -1 (named 2026-12-09) */
    s16  anim_frames_left;       /* +0x04: No Mercy's anim_frames_left (+0xA2 there); 44 of 49 votes (exact:0x4/13 loose:0x4/19 streams:0x4/12) */
    s16  anim_frame;             /* +0x06: No Mercy's anim_frame (+0xA4 there); 39 of 41 votes (exact:0x6/11 loose:0x6/15 streams:0x6/13) */
    s16  anim_id;                /* +0x08: No Mercy's anim_id (+0xA6 there); 25 of 31 votes (exact:0x8/9 loose:0x8/7 streams:0x8/9) */
    s16  state;                  /* +0x0A: No Mercy's state (+0x14 there, s32 there); 13 of 21 votes (exact:0xA/13, the other 8 from the access streams); hand: wrestler_update indexes g_state_handlers with it, wrestler_set_state_now writes it */
    s16  state_step;             /* +0x0C: No Mercy's state_step (+0x18 there, s32 there); 49 of 93 votes (exact:0xC/49, streams:0x24/18 is noise); hand: zeroed by wrestler_set_state_now, the handlers switch on it */
    u16  scratch_flags;          /* +0x0E: No Mercy's scratch_flags (+0x84 there); hand: zeroed with the step by wrestler_set_state_now (as No Mercy zeroes scratch_flags), used as per-state flag bits (state_11_run_into_wall |1 |2, state_17_taunt tests 1), as VPW2's +0x58; no votes reached it */
    s16  health;                 /* +0x10: No Mercy's health (+0xAA there); 6 of 7 votes (loose:0x12/1 streams:0x10/5) */
    s16  health_max;             /* +0x12: No Mercy's health_max (+0xAC there); 4 of 5 votes (loose:0x12/3 streams:0x12/1) */
    s16  spirit;                 /* +0x14: No Mercy's spirit (+0xAE there); 18 of 18 votes (exact:0x14/3 loose:0x14/7 streams:0x14/8) */
    u16  count_timer;            /* +0x16: No Mercy's count_timer (+0xB2 there); 38 of 42 votes (exact:0x16/5 loose:0x16/21 streams:0x16/12). No Mercy's aux_timer also votes here (6 of 10): one counter here for both */
    s16  escape;                 /* +0x18: No Mercy's escape (+0xB4 there); 38 of 44 votes (exact:0x18/10 loose:0x18/11 streams:0x18/17) */
    u8   _pad1A[6];           /* +0x1A: alignment padding: flags_hi / flags_lo are one 64-bit word, so they start on an 8-byte boundary; no access found */
    u32  flags_hi;               /* +0x20: flag word (wrestler.md "hi"; World Tour +0x18): 0x2000 pinning / holding / carrying, 0x10000 / 0x20000 holding a weapon / one-handed; wrestler_set_state_now sets 0x10 and clears 0x108. No Mercy's action_flags (7 exact votes) and location (2) land here, so No Mercy's action_flags / location bits are split over this word and flags_lo: read masks from this game's code */
    u32  flags_lo;               /* +0x24: flag word (wrestler.md "lo"; World Tour +0x1C): 0x4 CPU-controlled, 0x40 / 0x80 / 0x100 location ring / apron / floor, 0x200 legal man, 0x4000 / 0x8000 won / lost the fall, 0x80000 finisher mode, 0x10000000 rerun the new state now (No Mercy: update_flags 0x01), 0x40000000 grapple lead. No Mercy's update_flags votes here (6 of 7, exact) */
    u16  run_flags;                /* +0x28: No Mercy's run_flags (+0x86 there); 21 of 25 votes (exact:0x28/5 loose:0x28/12 streams:0x28/4). wrestler.md calls it run_flags (run_inputs tests bits 1 and 8) */
    u8   _pad2A[2];           /* alignment padding */
    u32  grapple_flags;                /* +0x2C: No Mercy's grapple_flags (+0x78 there); 91 of 105 votes (exact:0x2C/30 loose:0x2C/31 streams:0x2C/30) */
    u32  hit_flags;              /* +0x30: No Mercy's hit_flags (+0x74 there); 4 of 9 votes (exact:0x30/1 loose:0x30/2; streams:0x24/3). hand: state_05_runner_bump sets 0x10000000 and clears 0x70001000, state_2F_knocked_back tests the sign and 0x20000000 / 0x40000000, state_41_block_hit tests 0xE1: how the last hit landed, as No Mercy's */
    u8   dive_flags;               /* +0x34: No Mercy's dive_flags (+0xEA there); 17 of 18 votes (exact:0x34/1 loose:0x34/2 streams:0x34/14) */
    u8   tko_flags;              /* +0x35: No Mercy's tko_flags. aftermath bits: move_aftermath_check clears it and sets TKO / bleeding / corner / lying / partner-SPECIAL bits, picks state 0x29 or 0x2A; state_29_technical_knockout_stagger adds 0x10 (named 2026-12-09) */
    u8   ground_side;            /* +0x36: No Mercy's ground_side (+0xEB there); 14 of 14 votes (exact:0x36/4 loose:0x36/6 streams:0x36/4) */
    u8   frame_flags;            /* +0x37: No Mercy's frame_flags (+0xEC there); 7 of 7 votes (loose:0x37/3 streams:0x37/4); hand: wrestler_update clears bit 0x01 every frame */
    u8   frame_flags2;           /* +0x38: hand: wrestler_update clears bits 0x03 every frame (No Mercy clears bits of several flag bytes there) */
    u8   _pad39;              /* alignment padding */
    u16  counter_bits;           /* +0x3A: No Mercy's counter_bits (+0x7C there, u32 there); 1 exact vote; hand: which strike is being countered: strike_counter_check sets it by the move, move_chain_check by the follow-up, state 0x58 (0x1BE, 0x1) and states 0x5A / 0x5B (0x2200, 0x400, 0x4800, 0x1000) pick the counter move or animation by it */
    s16  ring_zone;              /* +0x3C: No Mercy's ring_zone (+0x60 there, s32 there); 5 of 8 votes (exact:0x3C/5 streams:0x24/2); hand: wrestler_update stores ring_zone_of(&pos) here every frame (wrestler.md) */
    s16  dir;                    /* +0x3E: No Mercy's dir (+0xCC there); 103 of 109 votes (exact:0x3E/23 loose:0x3E/37 streams:0x3E/43) */
    s16  down_count;             /* +0x40: No Mercy's down_count. knockdowns so far: state_2C_lying_down adds one, escape_time takes 80 frames per count off the time down; cleared by state_01_standing and state_7E_illegal_man_return (named 2026-12-09) */
    u8   end_pose;               /* +0x42: No Mercy's end_pose (+0xE2 there); 5 of 6 votes (loose:0x42/4 streams:0x42/1) */
    u8   hits_taken;             /* +0x43: No Mercy's hits_taken (+0xE3 there); 2 of 2 votes (exact:0x43/1 loose:0x43/1) */
    s16  fall_move;              /* +0x44: No Mercy's fall_move. the attacker's move u16 (move_params[2..3], +0x38E) stored on the defender by move_aftermath_check / move_chain_check, -1 from the pin defender (state_39_pin_defender); match_record_fall reads it as the fall's move (named 2026-12-09) */
    s16  fall_move_param;        /* +0x46: the attacker's move_params[0x18] (+0x3A4, 6-bit field), sign-extended and stored beside fall_move by move_aftermath_check, move_chain_check, the dive pin and state_4E (which keeps it across move_aftermath_check); no other reader (named 2026-12-09) */
    s16  ally_id;                /* +0x48: No Mercy's ally_id. roster id of the wrestler who runs in for this slot: br_next_entrant stores the battle royal's next entrant (or 0), state_8F_run_in passes it to wrestler_model_set_name and wrestler_reset (named 2026-12-09) */
    u8   _pad4A[2];           /* alignment padding */
    struct Vec3 pos;             /* +0x4C: No Mercy's pos (+0xFC there); 53 of 75 votes (exact:0x4C/13 loose:0x4C/18 streams:0x4C/22; the runner-up 0x6C is point_120); pos.z (+0x54) 30 of 46; wrestler.md agrees */
    s32  facing;                 /* +0x58: No Mercy's facing (+0x10C there); 114 of 123 votes (exact:0x58/21 loose:0x58/44 streams:0x58/49) */
    struct Vec4 joint0;              /* +0x5C: entry 0 of the first-point list (+0x5C + 16 * joint); joints start at 1, so nothing writes it */
    struct Vec3 point_120;       /* +0x6C: No Mercy's point_120 (+0x120 there); 39 of 53 votes (exact:0x6C/10 loose:0x6C/13 streams:0x6C/16); its z (+0x74) 24 of 30 */
    f32  point_120_w;         /* +0x78: the unused fourth word of point_120 (joint 1 of the 16-byte list) */
    struct Vec4 joints[18];             /* +0x7C: model joints 2-19, first point (model joint record +0x54, pt_a_world), world space, w unused: wrestler_joints_update writes +0x5C + 16j for j 1..19 (j 1 is point_120), wrestler_translate moves x / z (named 2026-12-09) */
    u8   _unk19C[0x40];       /* +0x19C: room for three more joints after 19, then the unused joint 0 of joints_b's list (+0x1CC); no access found */
    struct Vec4 joints_b[19];           /* +0x1DC: model joints 1-19, second point (model joint record +0x6C, pt_b_world), 16-byte stride: wrestler_joints_update writes +0x1CC + 16j for j 1..19, wrestler_translate moves x / z; strike_hit_test uses them as limb tip / base points (named 2026-12-09) */
    u8   _unk30C[0x30];       /* +0x30C: room for three more joints after joints_b's 19; no access found */
    struct Vec3 step_vec;        /* +0x33C: No Mercy's step_vec (+0x288 there); 17 of 18 votes (exact:0x33C/3 loose:0x33C/6 streams:0x33C/8) */
    s32  turn_step;              /* +0x348: No Mercy's turn_step (+0x298 there); 12 of 14 votes (exact:0x348/3 loose:0x348/3 streams:0x348/6); hand: state_84_spin_dazed_opponent_defender / the whip add it to facing with angle_add (wrestler.md's +0x368 is wrong) */
    s8   region[5];              /* +0x34C: body-region condition, one byte per region 0-4: wrestler_reset loads it from the slot condition record 0x8007E288, match_tick writes it back, wrestler_region_condition reads +0x34C + region (50 with flags_lo 0x80000), region_add adds and floors at 0 (named 2026-12-09) */
    s8   pair_other;             /* +0x351: No Mercy's pair_other (+0x0 there, s32 there); 2 of 4 votes (exact:0x351/2); hand: wrestler_update loads this slot's record into 0x800EB414 / 0x800F9B64, where No Mercy fills rec_c from +0x00 (wrestler.md: partner_idx) */
    s8   third_slot;                 /* +0x352: No Mercy's third_slot (+0x4 there, s32 there); 4 of 6 votes (exact:0x352/4); hand: its record goes to 0x800EB418 / 0x800FAF7C, No Mercy's rec_d (wrestler.md: other_idx) */
    s8   opponent;               /* +0x353: No Mercy's opponent (+0x8 there, s32 there); 7 of 11 votes (exact:0x353/7) */
    s8   runner_slot;            /* +0x354: No Mercy's leap_over_slot. slot of the downed wrestler a runner leapfrogs: input_run stores the target's slot (and skips that slot in its search), state_01_standing, state_04_running_rope_rebound, run_collide and wrestler_reset set -1 (named 2026-12-09) */
    s8   partner;                /* +0x355: No Mercy's partner (+0xC there, s32 there) by its place: hand: wrestler_update loads its record into 0x800EB410 / 0x800FABE0 (No Mercy's rec_b, from partner) and copies its two flag words to +0x358 (wrestler.md: teammate_idx) */
    u8   _pad356[2];          /* alignment padding */
    u32  partner_flags[2];       /* +0x358: hand: the partner's flags_hi / flags_lo, copied by wrestler_update every frame (No Mercy's partner_action_flags is the same idea, one u16) */
    u16  state_flags;            /* +0x360: No Mercy's state_flags (+0x9C there); 72 of 84 votes (exact:0x360/15 loose:0x360/30 streams:0x360/27); hand: zeroed by wrestler_set_state_now */
    s8   pair_slot;              /* +0x362: No Mercy's pair_slot (+0x30 there, s32 there); 1 exact vote; hand: slot of the wrestler wrestlers_update_all updates right after this one when this one leads a paired move (flags_lo 0x40000000); -1 = none */
    s8   pair_slot2;             /* +0x363: No Mercy's pair_slot2 (+0x34 there, s32 there); 1 exact vote; hand: the victim of a double team, set by double_team_grapple_start (pair_slot is the partner); updated after pair_slot; -1 = none */
    struct WrestlerAttrs *attrs;                  /* +0x364: No Mercy's attrs (+0x2E4 there); 11 of 17 votes (exact:0x364/2 loose:0x364/4 streams:0x364/5): N64 pointer to the wrestler's 64-byte header, struct WrestlerAttrs above (A_ATTRS + 64 * slot) */
    u8   anim_player[28];        /* +0x368: laid out as struct AnimPlayer above. No Mercy's anim_player (+0x2E8 there); 8 of 8 votes at the start, and 9 of its bytes at the same distance (+0x36C 21 votes, +0x370 13, +0x371 15, +0x378 9, ...) */
    s8   move_slot;              /* +0x384: No Mercy's move_slot (u8 +0x304 there). Slot whose move set the current move comes from: wrestler_start_move stores its slot argument, wrestler_set_generic_move the wrestler's own slot (sb); it is read back with lb as the 6704-byte set at 0x80075478 for follow-up moves and by move_anim_id; move_stat_count compares it with the slot. Every access is a byte (renamed from moveset s16, 2026-12-10; World Tour +0x370) */
    u8   _pad385;             /* alignment padding */
    s16  move_num;               /* +0x386: No Mercy's move_num (+0x308 there); 6 of 7 votes (loose:0x386/3 streams:0x386/3) */
    s16  stat_category;          /* +0x388: move statistics category set by move_stat_count and read by move_use_count; 87 = none. wrestler.md (World Tour +0x374) */
    u8   _pad38A[2];          /* alignment padding */
    u8   move_params[0x20];      /* +0x38C: the current move's parameters, laid out as struct MoveParams above and filled by move_record_unpack (World Tour +0x378) */
    u32  move;                   /* +0x3AC: No Mercy's move (+0x310 there); 7 of 15 votes (loose:0x3AC/1 streams:0x3AC/6); MoveParams.flags of the current move, W4 >> 6 of the record (World Tour +0x398) */
};

/* There is no handler context record in Revenge: the state handlers take no argument and read globals
 * that wrestler_update sets each frame (No Mercy's WrestlerCtx, 0x80159xxx, gathers the same things). Each
 * pointer is kept twice; the handlers mostly use the second copy. From wrestler_update (hand) and the
 * context votes of map_fields.py --ctx-globals WrestlerCtx (ctx_globals.tsv):
 *   0x800EB408 / 0x800FAF5C  self   (WrestlerCtx.self: 13 + 78 votes)
 *   0x800EB40C / 0x800F9B00  rec_a, the opponent's record (12 votes; slot from 0x800FABE4)
 *   0x800EB410 / 0x800FABE0  rec_b, the record of +0x355 (the partner)
 *   0x800EB414 / 0x800F9B64  rec_c, the record of +0x351 (pair_other)
 *   0x800EB418 / 0x800FAF7C  rec_d, the record of +0x352 (third_slot)
 *   0x800FADB8 (u8)  slot;  0x800FABE4 (u8)  slot_a (the opponent's slot)
 *   0x800FABE6 (u16) buttons (4 of 6 votes);  0x800FAF8A (u16) pressed (2 of 2)
 * These are [[data]] entries in match.toml. */

/* The CPU AI's per-slot block, 96 bytes (g_ai_state, 0x800F9B88, u8[4][96]; World Tour's is 84, No Mercy's
 * 176). The block being decided is g_ai_cur_block (0x800FABD0). Offsets from ../../revenge/docs/
 * ai.md (read against World Tour, 2026-11-01); widths from every access through g_ai_cur_block in ovl_b
 * (hand count, 2026-12-10). No Mercy has no struct for its block; where map_fields.py --src-ptr
 * AiBlock=0x8015A6F0 lined accesses up, No Mercy's offset is given. */
struct AiBlock {
    s16  a00;                    /* +0x00: 0 from ai_state_init and wrestler_tick (Z switch to CPU), 4 from ai_vs_turnbuckle; modes 40-42 act on the corner only while it is 4 */
    s16  mode;                   /* +0x02: the AI mode, index into g_ai_modes (ai_update); 108 accesses */
    s16  step;                   /* +0x04: step within the mode; 304 accesses. No Mercy's block +0x04 (18 of 29 votes, exact) */
    u16  held;                   /* +0x06: buttons the CPU holds. No Mercy's block +0x0C (14 of 29 votes) */
    u16  pressed;                /* +0x08: buttons the CPU presses */
    u16  mode_buttons;                    /* +0x0A: the buttons (mostly d-pad) the mode has chosen, kept to hold or press over several frames; 22 accesses. No Mercy's block +0x10 (5 of 9 votes) */
    s8   stick[2];               /* +0x0C: byte 0: the far-stick value the CPU gives, 80 or 0, copied by wrestler_tick to g_cur_stick_pushed; it has no direction (that comes from the d-pad bits in held). No access to byte 1 found */
    u16  mode_timer;                    /* +0x0E: the mode's countdown in frames (lhu, - 1, sh, then tested as signed); 28 accesses */
    s16  level;                  /* +0x10: No Mercy's AI_LEVEL (+0x1C there). The CPU level (0-2) copied from the slot's u16 at 0x8007E2A8 by ai_state_init (sh, read back as s16); indexes the skill table 0x800E3370 (renamed from _unk10, 2026-12-10) */
    s16  skill;                  /* +0x12: skill out of 1000: table 0x800E3370[level] (150 / 450 / 800) + rand % 40 - 20, kept in 10..990 (ai_state_init); the decisions use it as a chance */
    s16  self_class;             /* +0x14: the CPU's situation class (ai_situation) */
    s16  self_health_p;                    /* +0x16: perceived own health, ai_perceive(health, 0.1) (ai_update_perception) */
    s16  self_spirit_p;                    /* +0x18: perceived own spirit, ai_perceive(spirit, 0.1) */
    s16  self_escape_p;                    /* +0x1A: perceived own escape, ai_perceive(escape, 0.3); no reader found */
    s16  self_quarter;           /* +0x1C: the CPU's ring quarter (ring_quadrant) */
    s16  self_zone;              /* +0x1E: the CPU's ring zone */
    s16  last_state;             /* +0x20: No Mercy's AI_LAST_STATE (s16 +0x44 there). The CPU's own state last seen by ai_choose_mode; a new hurt state counts focus_count down (renamed from a20, 2026-12-10) */
    s16  opp_class;              /* +0x22: the opponent's situation class; No Mercy's block +0x48 (2 of 4 votes) */
    s16  opp_health_p;                    /* +0x24: perceived opponent's health, ai_perceive(health, 0.3) */
    s16  opp_spirit_p;                    /* +0x26: perceived opponent's spirit, ai_perceive(spirit, 0.2) */
    s16  opp_escape_p;                    /* +0x28: perceived opponent's escape, ai_perceive(escape, 0.3); 10 reads */
    s16  opp_quarter;            /* +0x2A: the opponent's ring quarter */
    s16  opp_zone;               /* +0x2C: the opponent's ring zone */
    s16  opp_state_at_mode;      /* +0x2E: the opponent's state when the mode started; 94 accesses */
    s16  apron_time;             /* +0x30: No Mercy's AI_APRON_TIME (s32 there). Frames the legal man (flags_lo 0x200) has been on the apron (flags_lo 0x80); at 151 it resets and the CPU goes to mode 0 (renamed from a30 u16, 2026-12-10) */
    s16  focus_count;            /* +0x32: No Mercy's AI_FOCUS_COUNT (s16 +0x5E there). New hurt states left before a following CPU re-focuses (block flags 0x08); rolled % 8 (0..7) by ai_state_init and on expiry (renamed from a32 u16, 2026-12-10) */
    f32  dist_p;                 /* +0x34: No Mercy's AI_DIST_P (+0x60 there; 8 of 8 votes). Perceived (noisy) distance to the opponent, ai_perceive(dist, 0.2); the decisions read this one; 28 reads (renamed from distance, 2026-12-10) */
    f32  dx;                     /* +0x38: x offset to the opponent, word 1 of vec_xz_dist_angle's out record {dx, dist, dz, angle} written by ai_update (ai.md's "the angle" here is wrong; renamed from _unk38, 2026-12-10) */
    f32  dist;                   /* +0x3C: No Mercy's AI_DIST (+0x68 there; 2 of 2 votes). True x/z distance to the opponent (out record word 2); ai_perceive turns it into dist_p; compared with body_dist (renamed from a3c, 2026-12-10) */
    f32  dz;                     /* +0x40: z offset to the opponent, out record word 3 (from _unk40, 2026-12-10) */
    s32  angle;                  /* +0x44: No Mercy's AI_ANGLE (+0x64 there). The angle to the opponent (4096 a turn), out record word 4; lw, compared with facing (from _unk40, 2026-12-10) */
    f32  corners[4];             /* +0x48: No Mercy's AI_CORNERS. x/z distance from the CPU's point_120 to each ring corner (0x800E3C50 pairs), written by ai_update; read indexed by the opponent's dir (was u8[16], 2026-12-10) */
    f32  body_dist;              /* +0x58: No Mercy's AI_BODY_DIST (+0x7C there, same + 90). Distance to the opponent's body as if lying (body_radius_toward) + 90, written by ai_update; compared with dist (renamed from a58, 2026-12-10) */
    u32  flags;                  /* +0x5C: AI flags; 196 accesses */
};
