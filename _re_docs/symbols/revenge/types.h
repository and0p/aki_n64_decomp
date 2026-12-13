/*
 * WCW/nWo Revenge (US) - structures recovered from the original game.
 *
 * Reverse-engineering reference only, not the port's own types. Pointers are 32-bit on
 * the N64; the IDA build adds __ptr32 to every pointer automatically.
 *
 * Laid out 2026-12-10 (this replaces the copy of World Tour's types.h kept here before). Most fields come
 * from tools/sym/map_fields.py --src nomercy --dst revenge --all --loose --streams 3 (dst-ptr: the g_cur_*
 * wrestler pointers, AiBlock 0x800FABD0): functions paired with No Mercy's were lined up instruction by
 * instruction (registers exact, then free) and by their record accesses alone, and each access No Mercy's
 * types.h names voted for the offset and width used here. "N of T votes (method:offset/votes ...)" is the
 * tally; a name taken from No Mercy is No Mercy's, with what the field means in ../nomercy/types.h. Fields
 * marked "hand" were checked against this game's pseudocode (2026-12-10); ones from
 * ../../individual_games/wcw_revenge/wrestler.md (read from the code against World Tour, 2026-11-01) say so.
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

/* One wrestler, 944 (0x3B0) bytes; g_wrestlers[4] at 0x800F9D10 (No Mercy's is 0x358 bytes, World Tour's 928). */
struct Wrestler {
    u8   slot;                   /* +0x00: No Mercy's slot (+0x9E there, s16 there); 23 of 29 votes (exact:0x0/23 streams:0xA/2); read as a byte */
    u8   _unk1[0x1];
    s16  roster_id;              /* +0x2: No Mercy's roster_id. who is in this slot, -1 = empty: wrestler_reset / match_init_wrestlers store it, ~30 functions (ai, grapple, tag, match_is_decided) skip a slot when it is -1 (named 2026-12-09) */
    s16  anim_frames_left;       /* +0x04: No Mercy's anim_frames_left (+0xA2 there); 44 of 49 votes (exact:0x4/13 loose:0x4/19 streams:0x4/12) */
    s16  anim_frame;             /* +0x06: No Mercy's anim_frame (+0xA4 there); 39 of 41 votes (exact:0x6/11 loose:0x6/15 streams:0x6/13) */
    s16  anim_id;                /* +0x08: No Mercy's anim_id (+0xA6 there); 25 of 31 votes (exact:0x8/9 loose:0x8/7 streams:0x8/9) */
    s16  state;                  /* +0x0A: No Mercy's state (+0x14 there, s32 there); 13 of 21 votes (exact:0xA/13, the other 8 from the access streams); hand: wrestler_update indexes g_state_handlers with it, wrestler_set_state_now writes it */
    s16  state_step;             /* +0x0C: No Mercy's state_step (+0x18 there, s32 there); 49 of 93 votes (exact:0xC/49, streams:0x24/18 is noise); hand: zeroed by wrestler_set_state_now, the handlers switch on it */
    u16  state_counter;          /* +0x0E: No Mercy's state_counter (+0x84 there); hand: zeroed with the step by wrestler_set_state_now (as No Mercy zeroes state_counter), used as per-state flag bits (state_11 |1 |2, state_17_taunt tests 1), as VPW2's +0x58; no votes reached it */
    s16  health;                 /* +0x10: No Mercy's health (+0xAA there); 6 of 7 votes (loose:0x12/1 streams:0x10/5) */
    s16  health_max;             /* +0x12: No Mercy's health_max (+0xAC there); 4 of 5 votes (loose:0x12/3 streams:0x12/1) */
    s16  spirit;                 /* +0x14: No Mercy's spirit (+0xAE there); 18 of 18 votes (exact:0x14/3 loose:0x14/7 streams:0x14/8) */
    u16  count_timer;            /* +0x16: No Mercy's count_timer (+0xB2 there); 38 of 42 votes (exact:0x16/5 loose:0x16/21 streams:0x16/12). No Mercy's aux_timer also votes here (6 of 10): one counter here for both */
    s16  escape;                 /* +0x18: No Mercy's escape (+0xB4 there); 38 of 44 votes (exact:0x18/10 loose:0x18/11 streams:0x18/17) */
    u8   _unk1A[0x6];
    u32  flags_hi;               /* +0x20: flag word (wrestler.md "hi"; World Tour +0x18): 0x2000 pinning / holding / carrying, 0x10000 / 0x20000 holding a weapon / one-handed; wrestler_set_state_now sets 0x10 and clears 0x108. No Mercy's flags80 (7 exact votes) and location (2) land here, so No Mercy's flags80 / location bits are split over this word and flags_lo: read masks from this game's code */
    u32  flags_lo;               /* +0x24: flag word (wrestler.md "lo"; World Tour +0x1C): 0x4 CPU-controlled, 0x40 / 0x80 / 0x100 location ring / apron / floor, 0x200 legal man, 0x4000 / 0x8000 won / lost the fall, 0x80000 SPECIAL, 0x10000000 rerun the new state now (No Mercy: flags88 0x01), 0x40000000 grapple lead. No Mercy's flags88 votes here (6 of 7, exact) */
    u16  flags86;                /* +0x28: No Mercy's flags86 (+0x86 there); 21 of 25 votes (exact:0x28/5 loose:0x28/12 streams:0x28/4). wrestler.md calls it run_flags (run_inputs tests bits 1 and 8) */
    u8   _unk2A[0x2];
    u32  flags78;                /* +0x2C: No Mercy's flags78 (+0x78 there); 91 of 105 votes (exact:0x2C/30 loose:0x2C/31 streams:0x2C/30) */
    u32  hit_flags;              /* +0x30: ? No Mercy's hit_flags (+0x74 there); 4 of 9 votes (exact:0x30/1 loose:0x30/2; streams:0x24/3). hand: state_05_run_collide_hit sets 0x10000000 and clears 0x70001000, state_2F_knocked_back tests the sign and 0x20000000 / 0x40000000, state_41_block_hit tests 0xE1: how the last hit landed, as No Mercy's */
    u8   flags_ea;               /* +0x34: No Mercy's flags_ea (+0xEA there); 17 of 18 votes (exact:0x34/1 loose:0x34/2 streams:0x34/14) */
    u8   tko_flags;              /* +0x35: No Mercy's tko_flags. aftermath bits: move_aftermath_check clears it and sets TKO / bleeding / corner / lying / partner-SPECIAL bits, picks state 0x29 or 0x2A; state_29_tko_check adds 0x10 (named 2026-12-09) */
    u8   ground_side;            /* +0x36: No Mercy's ground_side (+0xEB there); 14 of 14 votes (exact:0x36/4 loose:0x36/6 streams:0x36/4) */
    u8   frame_flags;            /* +0x37: No Mercy's frame_flags (+0xEC there); 7 of 7 votes (loose:0x37/3 streams:0x37/4); hand: wrestler_update clears bit 0x01 every frame */
    u8   frame_flags2;           /* +0x38: hand: wrestler_update clears bits 0x03 every frame (No Mercy clears bits of several flag bytes there) */
    u8   _unk39[0x1];
    u16  counter_bits;           /* +0x3A: ? No Mercy's counter_bits (+0x7C there, u32 there); 1 exact vote; hand: the strike-counter states 0x58 and 0x5A test its bits (0x100, 0x2200, 0x400, 0x4800) */
    s16  ring_zone;              /* +0x3C: No Mercy's ring_zone (+0x60 there, s32 there); 5 of 8 votes (exact:0x3C/5 streams:0x24/2); hand: wrestler_update stores ring_zone_of(&pos) here every frame (wrestler.md) */
    s16  dir;                    /* +0x3E: No Mercy's dir (+0xCC there); 103 of 109 votes (exact:0x3E/23 loose:0x3E/37 streams:0x3E/43) */
    s16  down_count;             /* +0x40: No Mercy's down_count. knockdowns so far: state_2C_down adds one, escape_time takes 80 frames per count off the time down; cleared by state_01_stand and tag_in (named 2026-12-09) */
    u8   end_pose;               /* +0x42: No Mercy's end_pose (+0xE2 there); 5 of 6 votes (loose:0x42/4 streams:0x42/1) */
    u8   hits_taken;             /* +0x43: No Mercy's hits_taken (+0xE3 there); 2 of 2 votes (exact:0x43/1 loose:0x43/1) */
    s16  move_link;              /* +0x44: No Mercy's move_link. the attacker's move u16 (move_params[2..3], +0x38E) stored on the defender by move_aftermath_check / move_chain_check, -1 from the pin defender / down states; match_record_fall reads it as the fall's move (named 2026-12-09) */
    s16  move_link_param;        /* +0x46: the attacker's move_params[0x18] (+0x3A4, 6-bit field), sign-extended and stored beside move_link by move_aftermath_check, move_chain_check, the dive pin and state_4E (which keeps it across move_aftermath_check); no reader ported yet (named 2026-12-09) */
    s16  ally_id;                /* +0x48: No Mercy's ally_id. roster id of the wrestler who runs in for this slot: br_next_entrant stores the battle royal's next entrant (or 0), state_8F_run_in passes it to func_8000DC50 and wrestler_reset (named 2026-12-09) */
    u8   _unk4A[0x2];
    struct Vec3 pos;             /* +0x4C: No Mercy's pos (+0xFC there); 53 of 75 votes (exact:0x4C/13 loose:0x4C/18 streams:0x4C/22; the runner-up 0x6C is point_120); pos.z (+0x54) 30 of 46; wrestler.md agrees */
    s32  facing;                 /* +0x58: No Mercy's facing (+0x10C there); 114 of 123 votes (exact:0x58/21 loose:0x58/44 streams:0x58/49) */
    u8   _unk5C[0x10];
    struct Vec3 point_120;       /* +0x6C: No Mercy's point_120 (+0x120 there); 39 of 53 votes (exact:0x6C/10 loose:0x6C/13 streams:0x6C/16); its z (+0x74) 24 of 30 */
    u8   _unk78[0x4];
    struct Vec4 joints[18];             /* +0x7C: model joints 2-19, first point (model joint record +0x54, pt_a_world), world space, w unused: wrestler_joints_update writes +0x5C + 16j for j 1..19 (j 1 is point_120), wrestler_translate moves x / z (named 2026-12-09) */
    u8   _unk19C[0x40];
    struct Vec4 joints_b[19];           /* +0x1DC: model joints 1-19, second point (model joint record +0x6C, pt_b_world), 16-byte stride: wrestler_joints_update writes +0x1CC + 16j for j 1..19, wrestler_translate moves x / z; strike_hit_test uses them as limb tip / base points (named 2026-12-09) */
    u8   _unk30C[0x30];
    struct Vec3 step_vec;        /* +0x33C: No Mercy's step_vec (+0x288 there); 17 of 18 votes (exact:0x33C/3 loose:0x33C/6 streams:0x33C/8) */
    s32  turn_step;              /* +0x348: No Mercy's turn_step (+0x298 there); 12 of 14 votes (exact:0x348/3 loose:0x348/3 streams:0x348/6); hand: state_84 / the whip add it to facing with angle_add (wrestler.md's +0x368 is wrong) */
    s8   region[5];              /* +0x34C: body-region condition, one byte per region 0-4: wrestler_reset loads it from the slot condition record 0x8007E288, match_tick writes it back, wrestler_region_condition reads +0x34C + region (50 with flags_lo 0x80000), region_add adds and floors at 0 (named 2026-12-09) */
    s8   pair_other;             /* +0x351: No Mercy's pair_other (+0x0 there, s32 there); 2 of 4 votes (exact:0x351/2); hand: wrestler_update loads this slot's record into 0x800EB414 / 0x800F9B64, where No Mercy fills rec_c from +0x00 (wrestler.md: partner_idx) */
    s8   slot_d;                 /* +0x352: No Mercy's slot_d (+0x4 there, s32 there); 4 of 6 votes (exact:0x352/4); hand: its record goes to 0x800EB418 / 0x800FAF7C, No Mercy's rec_d (wrestler.md: other_idx) */
    s8   opponent;               /* +0x353: No Mercy's opponent (+0x8 there, s32 there); 7 of 11 votes (exact:0x353/7) */
    s8   runner_slot;            /* +0x354: No Mercy's runner_slot. slot of the downed wrestler a runner leapfrogs: input_run stores the target's slot (and skips that slot in its search), state_01_stand, the run states and wrestler_reset set -1 (named 2026-12-09) */
    s8   partner;                /* +0x355: No Mercy's partner (+0xC there, s32 there) by its place: hand: wrestler_update loads its record into 0x800EB410 / 0x800FABE0 (No Mercy's rec_b, from partner) and copies its two flag words to +0x358 (wrestler.md: teammate_idx) */
    u8   _unk356[0x2];
    u32  partner_flags[2];       /* +0x358: hand: the partner's flags_hi / flags_lo, copied by wrestler_update every frame (No Mercy's partner_flags80 is the same idea, one u16) */
    u16  state_flags;            /* +0x360: No Mercy's state_flags (+0x9C there); 72 of 84 votes (exact:0x360/15 loose:0x360/30 streams:0x360/27); hand: zeroed by wrestler_set_state_now */
    s8   pair_slot;              /* +0x362: ? No Mercy's pair_slot (+0x30 there, s32 there); 1 exact vote */
    s8   pair_slot2;             /* +0x363: ? No Mercy's pair_slot2 (+0x34 there, s32 there); 1 exact vote */
    u32  attrs;                  /* +0x364: No Mercy's attrs (+0x2E4 there); 11 of 17 votes (exact:0x364/2 loose:0x364/4 streams:0x364/5): N64 pointer to the wrestler's 64-byte header (trait words at +0x38 / +0x3C, wrestler.md) */
    u8   anim_player[28];        /* +0x368: No Mercy's anim_player (+0x2E8 there); 8 of 8 votes at the start, and 9 of its bytes at the same distance (+0x36C 21 votes, +0x370 13, +0x371 15, +0x378 9, ...) */
    s8   move_slot;              /* +0x384: No Mercy's move_slot (u8 +0x304 there). Slot whose move set the current move comes from: wrestler_start_move / wrestler_set_move store their slot argument (sb), it is read back with lb to index the 6704-byte sets at 0x80075478 (grapple follow-ups, func_800A7F6C). Every access is a byte (renamed from moveset s16, 2026-12-10; World Tour +0x370) */
    u8   _unk385[0x1];
    s16  move_num;               /* +0x386: No Mercy's move_num (+0x308 there); 6 of 7 votes (loose:0x386/3 streams:0x386/3) */
    s16  stat_category;          /* +0x388: wrestler.md (World Tour +0x374) */
    u8   _unk38A[0x2];
    u8   move_params[0x20];      /* +0x38C: the current move's parameters (wrestler.md: MoveParams; World Tour +0x378); not laid out for this game */
    u32  move;                   /* +0x3AC: No Mercy's move (+0x310 there); 7 of 15 votes (loose:0x3AC/1 streams:0x3AC/6); wrestler.md: the move's flags (World Tour +0x398) */
};

/* There is no handler context record in Revenge: the state handlers take no argument and read globals
 * that wrestler_update sets each frame (No Mercy's WrestlerCtx, 0x80159xxx, gathers the same things). Each
 * pointer is kept twice; the handlers mostly use the second copy. From wrestler_update (hand) and the
 * context votes of map_fields.py --ctx-globals WrestlerCtx (ctx_globals.tsv):
 *   0x800EB408 / 0x800FAF5C  self   (WrestlerCtx.self: 13 + 78 votes)
 *   0x800EB40C / 0x800F9B00  rec_a, the opponent's record (12 votes; slot from 0x800FABE4)
 *   0x800EB410 / 0x800FABE0  rec_b, the record of +0x355 (the partner)
 *   0x800EB414 / 0x800F9B64  rec_c, the record of +0x351 (pair_other)
 *   0x800EB418 / 0x800FAF7C  rec_d, the record of +0x352 (slot_d)
 *   0x800FADB8 (u8)  slot;  0x800FABE4 (u8)  slot_a (the opponent's slot)
 *   0x800FABE6 (u16) buttons (4 of 6 votes);  0x800FAF8A (u16) pressed (2 of 2)
 * These are [[data]] entries in match.toml. */

/* The CPU AI's per-slot block, 96 bytes (g_ai_state, 0x800F9B88, u8[4][96]; World Tour's is 84, No Mercy's
 * 176). The block being decided is g_ai_cur_block (0x800FABD0). Offsets from ../../individual_games/wcw_revenge/
 * ai.md (read against World Tour, 2026-11-01); widths from every access through g_ai_cur_block in ovl_b
 * (hand count, 2026-12-10). No Mercy has no struct for its block; where map_fields.py --src-ptr
 * AiBlock=0x8015A6F0 lined accesses up, No Mercy's offset is given. */
struct AiBlock {
    s16  a00;                    /* +0x00: ? read in 3 functions */
    s16  mode;                   /* +0x02: the AI mode, index into g_ai_modes (ai_think); 108 accesses */
    s16  step;                   /* +0x04: step within the mode; 304 accesses. No Mercy's block +0x04 (18 of 29 votes, exact) */
    u16  held;                   /* +0x06: buttons the CPU holds. No Mercy's block +0x0C (14 of 29 votes) */
    u16  pressed;                /* +0x08: buttons the CPU presses */
    u16  a0a;                    /* +0x0A: ? 22 accesses. No Mercy's block +0x10 (5 of 9 votes) */
    s8   stick[2];               /* +0x0C: the control stick the CPU gives (byte writes) */
    u16  a0e;                    /* +0x0E: ? 28 accesses */
    s16  level;                  /* +0x10: No Mercy's AI_LEVEL (+0x1C there). The CPU level (0-2) copied from the slot's u16 at 0x8007E2A8 by ai_state_init (sh, read back as s16); indexes the skill table 0x800E3370 (renamed from _unk10, 2026-12-10) */
    s16  skill;                  /* +0x12: skill level */
    s16  self_class;             /* +0x14: the CPU's situation class (ai_situation) */
    s16  a16;                    /* +0x16: ? */
    s16  a18;                    /* +0x18: ? */
    s16  a1a;                    /* +0x1A: ? */
    s16  self_quarter;           /* +0x1C: the CPU's ring quarter (ai_ring_quarter) */
    s16  self_zone;              /* +0x1E: the CPU's ring zone */
    s16  last_state;             /* +0x20: No Mercy's AI_LAST_STATE (s16 +0x44 there). The CPU's own state last seen by ai_choose_mode; a new hurt state counts focus_count down (renamed from a20, 2026-12-10) */
    s16  opp_class;              /* +0x22: the opponent's situation class; No Mercy's block +0x48 (2 of 4 votes) */
    s16  a24;                    /* +0x24: ? */
    s16  a26;                    /* +0x26: ? */
    s16  a28;                    /* +0x28: ? 10 reads */
    s16  opp_quarter;            /* +0x2A: the opponent's ring quarter */
    s16  opp_zone;               /* +0x2C: the opponent's ring zone */
    s16  opp_state_at_mode;      /* +0x2E: the opponent's state when the mode started; 94 accesses */
    s16  apron_time;             /* +0x30: No Mercy's AI_APRON_TIME (s32 there). Frames the legal man (flags_lo 0x200) has been on the apron (flags_lo 0x80); at 151 it resets and the CPU goes to mode 0 (renamed from a30 u16, 2026-12-10) */
    s16  focus_count;            /* +0x32: No Mercy's AI_FOCUS_COUNT (s16 +0x5E there). New hurt states left before a following CPU re-focuses (block flags 0x08); rolled % 8 (-7..7) by ai_state_init and on expiry (renamed from a32 u16, 2026-12-10) */
    f32  dist_p;                 /* +0x34: No Mercy's AI_DIST_P (+0x60 there; 8 of 8 votes). Perceived (noisy) distance to the opponent, ai_perceive(dist, 0.2); the decisions read this one; 28 reads (renamed from distance, 2026-12-10) */
    f32  dx;                     /* +0x38: x offset to the opponent, word 1 of vec_xz_dist_angle's out record {dx, dist, dz, angle} written by ai_update (ai.md's "the angle" here is wrong; renamed from _unk38, 2026-12-10) */
    f32  dist;                   /* +0x3C: No Mercy's AI_DIST (+0x68 there; 2 of 2 votes). True x/z distance to the opponent (out record word 2); ai_perceive turns it into dist_p; compared with body_dist (renamed from a3c, 2026-12-10) */
    f32  dz;                     /* +0x40: z offset to the opponent, out record word 3 (from _unk40, 2026-12-10) */
    s32  angle;                  /* +0x44: No Mercy's AI_ANGLE (+0x64 there). The angle to the opponent (4096 a turn), out record word 4; lw, compared with facing (from _unk40, 2026-12-10) */
    f32  corners[4];             /* +0x48: No Mercy's AI_CORNERS. x/z distance from the CPU's point_120 to each ring corner (0x800E3C50 pairs), written by ai_update; read indexed by the opponent's dir (was u8[16], 2026-12-10) */
    f32  body_dist;              /* +0x58: No Mercy's AI_BODY_DIST (+0x7C there, same + 90). Distance to the opponent's body as if lying (lying_body_dist) + 90, written by ai_update; compared with dist (renamed from a58, 2026-12-10) */
    u32  flags;                  /* +0x5C: AI flags; 196 accesses */
};
