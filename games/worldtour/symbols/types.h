/*
 * WCW vs. nWo: World Tour (US) - structures recovered from the original game.
 *
 * Reverse-engineering reference only, not the decomp's own types. Pointers are 32-bit on
 * the N64; the IDA build adds __ptr32 to every pointer automatically.
 *
 * Field descriptions: the trailing comment of each field is indexed by tools/sym. Start
 * it with "?" when the meaning is a guess. Fields named _unkXXX are not understood yet.
 *
 * Wrestler and AiBlock checked 2026-12-10 against Revenge (tools/sym/map_fields.py --src revenge --dst wcw --all
 * --loose --streams 3, with the g_cur_* and AI pointer globals of both games; _local/wt_carry/fields_all) and a
 * count of every access through those pointers in ovl_b. The layout World Tour's own reading gave was right
 * throughout; the fields now carry Revenge's names (which are mostly No Mercy's), so that the decompilation,
 * decompiled by difference from games/revenge/src, keeps the same names. Each comment gives the name the World Tour docs
 * (games/worldtour/docs/*.md, symbol descriptions before 2026-12-10) use ("World Tour docs: ..."),
 * Revenge's offset, and the votes ("V of T votes (method:offset/votes ...)").
 */
typedef unsigned char u8; typedef signed char s8;
typedef unsigned short u16; typedef short s16;
typedef unsigned int u32; typedef int s32; typedef float f32;

struct Vec3 { f32 x, y, z; };
struct Vec4 { f32 x, y, z, w; };

struct FileInfo {
    u32 rom_start;            /* ROM address of the file data */
    u32 rom_end;
    u32 size;                 /* unpacked size */
    u32 packed;               /* packed length, 0 when stored raw */
};

struct Pad {                  /* g_pads[], one per controller port, 12 bytes */
    u32 status_ptr;           /* +0x00: address of the port's libultra OSContStatus (pads_init) */
    u16 held;                 /* N64 buttons held (enum N64Button) */
    u16 pressed;              /* buttons newly pressed this frame: down now, up last frame */
    u16 released;             /* buttons released this frame: down last frame, up now */
    s8  stick_x;
    s8  stick_y;
};

struct WrestlerAttrs {       /* move-set file 0 (0x20 bytes), one per wrestler */
    s8  bleed_tendency;       /* +0x00: the higher, the likelier it bleeds: chance_roll kind 4 is 1000 / (15 - this - the move's bleed value - spirit / 30) */
    s8  regen;                /* +0x01: health regained every 60 frames (health_regen) */
    s8  regen_bled;           /* +0x02: health regained every 90 frames once bled (health_regen) */
    s8  bled_spirit;          /* +0x03: extra spirit on its hits once bled (apply_damage) */
    s8  speed;                /* +0x04: walking speed class 1-3 (walk_speed); was walk_class until 2026-12-24 */
    s8  attack[5];            /* +0x05: attack by MoveParams.atk_part (apply_damage) */
    s8  defence[5];           /* +0x0A: defence by MoveParams.target_region (apply_damage) */
    s8  crawl_weight;         /* +0x0F: crawl speed in a hold goes by this minus the other wrestler's (ground_hold_crawl) */
    s8  weapon_luck;          /* +0x10: finding a weapon in the crowd, 1 in (3 - this) (chance_roll kind 10) */
    s8  climb_kind[6];        /* +0x11: climb animation for the dive slots 166-171 (state_09_turnbuckle_perch) */
    s8  weight_class;         /* +0x17: read by chance_roll kind 12 */
    s8  block_window;         /* +0x18: index of the block-counter window (block_counter, dive_counter) */
    s8  block_window_far;     /* +0x19: the same for the far strikes, slots 120 / 121 */
    s8  dive_reach;           /* +0x1A: dive reach in tenths, scaled by MoveParams.dive_pct (dive_aim) */
    s8  tko_save;             /* +0x1B: index into the table 0x800E6E50 (chance_roll kind 6) */
    u32 traits;               /* 0x1 strong front B starts the strike exchange (state 0x44); 0x2 does not grapple (A strikes) and takes double damage; bits 2-5 stance style 0-3 used by anim_pick (idle, walk, block); 0x40 / 0x42 other bump and run-stop animations; 0x80 heavyweight whips; 0x100 / 0x200 may dive out of the ring (0x200 from farther); 0x400-0x2000 ring entry animations; 0x4000 may climb the turnbuckle; 0x8000 slot 175 dive; 0x10000 apron dive 0x59; 0x20000 slot 177; 0x40000 kip-up; 0x80000 slot 180; 0x100000 apron dive into the ring 0x5B; 0x200000 / 0x400000 cover animations; 0x1000000 the mask can be torn; 0x2000000 slots 168 / 169; 0x8000000 slot 174 */
};

struct AnimPlayer {           /* 0x18 bytes, filled by anim_player_set from file 618 metadata: the layout of Wrestler.anim_player */
    u32 yaw_delta;            /* animation header bits 16-25 * 4 (1/4096 turns); added to Wrestler.facing by anim_end_apply when the animation is over */
    u8  frame_count;           /* animation header bits 0-15 (anim_frame_count), truncated to u8 */
    u8  loops;                /* meta[1] >> 7: not 0 = wrestlers_animate restarts the animation when it ends; 0 = it holds the last frame */
    u8  location;             /* meta[0] & 0xF: 1 ring, 2 floor, 3 apron, 5 slumped in the corner (wrestler_settle_pose); see anim_end_height */
    u8  pose_class;            /* animation header bits 26-30 (anim_pose_class); copied to Wrestler.end_pose when the animation is over (anim_end_apply) */
    u8  hit_start;            /* meta[3]: first frame of the attack's hit window hit_start..hit_end (grapple reach from - 2). No Mercy's AP_HIT_FROM */
    u8  hit_end;              /* meta[4]: last frame of the hit window; strikes hit lying targets on it. Revenge +9, No Mercy's AP_HOLD_FRAME */
    u8  meta5;
    u8  meta6;
    u8  busy_start;           /* meta[7]: wrestler_tick sets flags_hi 0x4 (busy) while busy_start <= anim_frame <= busy_end. Revenge +0xE */
    u8  busy_end;             /* meta[8]: last frame of the busy window (wrestler_tick). Revenge +0xF, No Mercy's AP_ACTIVE_TO */
    u8  reversal_frame;       /* meta[9]: state 0x42 reverses when anim_frame equals this */
    u8  meta10;
    u8  flight_start;         /* meta[11]: first frame of a dive's flight (dive_aim, aerial_step) */
    u8  flight_end;           /* meta[12]: last frame of the flight; 255 becomes frame_count (wrestler_set_anim) */
    u8  meta13;               /* no reader found */
    u8  meta2;                /* meta[2] */
    u8  _unk14[4];
};

struct MatchClock {
    s16 minutes;              /* counts up; resets at 60 when there is no time limit */
    s16 seconds;              /* 0..59 */
    s16 ticks;                /* 0..29, 30 ticks per second */
};

struct MoveParams {           /* unpacked from a 24-byte move record by move_record_unpack: the layout of Wrestler.move_params (+0x378) and Wrestler.move (flags, +0x398); field notes in games/worldtour/docs/moves.md */
    s16 move_id;              /* W0 & 0x7FF, global move id (read with lh) */
    u16 end_value;            /* (W5 >> 5) & 0xFFF, rises with slot number; copied to the receiver's fall_move when the move ends (move_chain_check, move_aftermath_check); match_record_fall stores the loser's fall_move in the fall history (-1 after a plain pin) */
    u8  power;                /* (W0 >> 11) & 0x3F; apply_damage scales all damage by it (0-40+) */
    s8  spirit_atk;           /* (W0 >> 17) & 0x3F signed; attacker's spirit change on the hit (0..15) */
    s8  spirit_def;           /* (W0 >> 23) & 0x3F signed; defender's spirit change on the hit (-15..+5) */
    u8  bleed_class;                  /* W1 & 7; 0-5, rare (grapples); the move's bleeding value: not 0 = it can make the defender bleed (move_aftermath_check), and it raises the chance (chance_roll kind 4: 1000 / (15 - header[0] - this - spirit / 30)) */
    u8  tko_class;                  /* (W1 >> 3) & 7; 0-5, rare; the move's TKO value: not 0 = it can end in a TKO (move_aftermath_check); indexes the f32 chances (of 1000) at 0x800E6E38, doubled while the attacker is SPECIAL (chance_roll kind 5) */
    u8  atk_part;             /* (W1 >> 6) & 7; attacker body part used, 0 head, 1 body, 2 arms, 3 legs, 4 whole body; selects the attack stat header[5 + part] and the attacker's condition */
    u8  target_region;        /* (W1 >> 9) & 7; defender region hit, same numbering, 4 = none; selects the defence stat header[10 + region] and can set A_WEAKEST_REGION */
    u8  hit_joint;            /* W2 & 0x1F; strikes: attacker joint that lands the blow (ai_learn_strike_reach measures from it), 0 for grapples */
    u8  hit_joint2;           /* (W2 >> 5) & 0x1F; strikes: second joint of the striking limb */
    u8  hit_joint3;           /* (W2 >> 10) & 0x1F; strikes: third joint of the striking limb */
    u8  aim_joint;            /* W5 & 0x1F; ground attacks and dives (slots 154-182): defender joint 1-4 the attacker aims at (dive_aim) */
    u8  hit_reaction;         /* (W3 >> 22) & 7; strikes (slots 118-130, 157): switch value for the receiver's reaction (state_24, strike_land) */
    u8  dmg_head;             /* (W3 >> 28) & 0xF; region 0 damage, subtracted from the defender's +0x33C[0] */
    u8  dmg_body;             /* W4 & 0xF; region 1 damage */
    u8  dmg_arms;             /* (W4 >> 4) & 0xF; region 2 damage */
    u8  dmg_legs;             /* (W1 >> 28) & 0xF; region 3 damage */
    u8  dmg_region4;          /* (W1 >> 12) & 0xF; region 4 damage */
    u8  reaction_variant;     /* (W3 >> 25) & 7; 0-2 on a few strikes; state_24 plays animation 3309 + this */
    s8  dive_value;           /* (W3 >> 16) & 0x3F, signed 6-bit (read with lb) (52-62 = -12..-2); on slots 154-182 and generic moves; spirit change of a diver who crashes and ends up lying, read after generic move 35 (dive_crash) or 36 (state_5D_turnbuckle_dive_moves256_and257 step 6, the lying target evaded, its state 0x28 step 5) has been stamped over the params, so the generic move's value counts, not the dive's */
    u8  next_slot;            /* W3 & 0xFF; move slot chained after this one (strike counters 136-144, rear slots 63-68); state_1E_strong_strike and move_chain_check start it */
    u8  f18;                  /* (W2 >> 20) & 0x3F; always 0 in World Tour */
    u8  f19;                  /* (W2 >> 15) & 0x1F; 1/3/5/7/13, mostly 1 strikes, 3 grapples; no reader found */
    u8  dive_pct;             /* (W3 >> 8) & 0xFF; slots 166-182 only, 50/75/100/125; scales header[0x1A] in the dive aim code (dive_aim) */
    s8  followup_190;         /* (W2 >> 26) & 0x3F (read with lb); pins, holds and failed moves continue with move slot 190 + this */
    s8  meter_atk;            /* (W1 >> 16) & 0x3F signed; added to the attacker's 0x800F1CB0[slot] (clamped 30..200); always 0 in World Tour */
    s8  meter_def;            /* (W1 >> 22) & 0x3F signed; same for the defender; always 0 in World Tour */
    u8  _pad1E[2];
    u32 flags;                /* (W4 >> 8) & 0xFFFFFF; bit 0 reversible (grapple_check_reversal); 0x3000 the move needs another place: in the ring the pair walks there first (0x1000 ropes, 0x2000 corner; states 0x46 / 0x47), elsewhere slot + 5 is used (grapple_choose_move); others in moves.md */
};

/* One wrestler, 928 (0x3A0) bytes; g_wrestlers[4] at 0x800F07F0 (Revenge's is 944, No Mercy's 0x358). */
struct Wrestler {
    s8   slot;                /* +0x00: index in g_wrestlers (Revenge's slot, u8 there); 8 of 9 votes; read with lb */
    u8   _pad001;             /* alignment padding */
    s16  roster_id;           /* +0x02: who this is: group << 8 | (index + 1), the same encoding as g_roster_slots (0x101 Lex Luger, 0x10B Chris Benoit, 0x007 Scott Hall); -1 empty slot. World Tour docs: roster_entry */
    s16  anim_frames_left;    /* +0x04: counts down during a move; hit applied at 1, move ends at 0. Revenge's anim_frames_left (+0x04); 89 of 109 votes. World Tour docs: move_frames_left */
    s16  anim_frame;          /* +0x06: frames into the current animation; tested against the anim player's window and reversal bytes. 13 of 15 votes */
    s16  anim_id;             /* +0x08: current animation = archive file number (>= 2901). 20 of 27 votes */
    s16  state;               /* +0x0A: action state, index into g_state_handlers. 49 of 56 votes */
    s16  health;              /* +0x0C: current health; wrestler_add_health clamps it to 0..health_max; apply_damage subtracts the damage. Revenge +0x10; 2 of 2 votes */
    s16  health_max;          /* +0x0E: recoverable cap of health; each hit also lowers it by damage / 4, never below 128. While SPECIAL, wrestler_health_eff reads this instead of health. Revenge +0x12 */
    s16  spirit;              /* +0x10: 0..100. Revenge +0x14; 3 of 6 votes */
    s16  state_step;          /* +0x12: step within the current state; reset by wrestler_set_state. Revenge +0x0C; 342 of 388 votes (streams:0x12/336) */
    s16  count_timer;         /* +0x14: general per-state counter, read with lh: most states zero it on entry and count frames or retries up (state_65_rear_hold_defender's slide frames, held-button frames, run_step's < 20); others load a countdown into it and count down (escape_time, formerly recover_difficulty, in states 0x10, 0x24 and 0x56; state 0x5D adds 30 to a lying wrestler its dive hits). Revenge's count_timer (+0x16, u16 there; 14 votes here against 15 for +0x12, which is state_step's noise). World Tour docs: state_timer */
    s16  escape;              /* +0x16: frames left to get out of a pin or hold or to get up: counts down every frame and once more each time enough A/B/L/R presses are in (mash_count: every 4th press; every 8th in state 0x34; 4, 2 or 1 by the count in a pin) (recover_tick); set by escape_time when lying (0x28), pinned (0x32), slumped in the corner (0x13), held (0x36, 0x65) or carried (0x67). The dazed state 0x29 counts down what is left in it. Revenge's escape (+0x18); 23 of 32 votes. World Tour docs: recover_count */
    u32  flags_hi;            /* +0x18: status flags, high word (Revenge's flags_hi, +0x20). The streams voted it onto +0x1C (195 against 165) and the loose line-up onto +0x18 (9); by hand: wrestler_set_state clears 0x42 here and the RERUN bit 0x1000000 in +0x1C, as Revenge's clears 0x108 in +0x20 and RERUN 0x10000000 in +0x24, so the words are not swapped. Bit values differ from Revenge's */
    u32  flags_lo;            /* +0x1C: status flags, low word (Revenge's flags_lo, +0x24): 1 CPU-controlled (Revenge 4), 0x1000000 rerun the new state now (Revenge 0x10000000); & 0x1800 blocks spirit changes */
    u16  run_flags;             /* +0x20: enum run_flags: bits set and tested by the run / rope-rebound / whip states (0x8, 0x20, 0x40, 0x100). Revenge's run_flags (+0x28); 9 of 13 votes. World Tour docs: run_flags */
    u8   _pad022[2];          /* alignment padding */
    u32  grapple_flags;             /* +0x24: grapple context bits, see enum GrappleCtx; picks which move-set slots apply. Revenge's grapple_flags (+0x2C); 36 of 43 votes. World Tour docs: grapple_ctx */
    u32  hit_flags;           /* +0x28: set by strike_land on the receiver: hit kind (1 tap, 2 strong, 4 vs runner, 8/0x10 running, 0x200 weapon), 0x800 from behind, reaction 0x2000 flinch / 0x4000 stagger / 0x8000 knockdown / 0x10000-0x400000 special and apron, height 0x800000 high / 0x1000000 mid / 0x2000000 low. Revenge's hit_flags (+0x30); 6 of 7 votes. World Tour docs: hit_info */
    u8   dive_flags;            /* +0x2C: enum dive_flags: state_5D_turnbuckle_dive_moves256_and257 bits 0x2/0x4/0x8/0x20. Revenge's dive_flags (+0x34); 14 of 14 votes. World Tour docs: dive_flags */
    u8   tko_flags;           /* +0x2D: enum tko_flags: state_25_technical_knockout_stagger/26 bits 0x4/0x8/0x10/0x20 (the TKO check). Revenge's tko_flags (+0x35); 9 of 9 votes. World Tour docs: state25_flags */
    u8   ground_side;         /* +0x2E: state_33_ground_grapple_attacker: bit 0 near the head (slots 158/159, else +4 = legs), bit 1 opponent face down, bit 2 the defender has used its reversal try, bit 3 reversed (ground_grapple_defend), bit 4 go into the drag (L: set by state_3B_crouch_after_get_up and input_l). Revenge's ground_side (+0x36); 6 of 7 votes. World Tour docs: ground_grapple_flags */
    u8   _pad02F;             /* alignment padding */
    u16  counter_bits;        /* +0x30: enum counter_bits: caught-strike record set by block_counter for states 0x51/0x52: 1 far strike, 2 counter roll won, 4/8/0x10/0x20/0x40/0x80/0x100/0x200 = slot 123/124/125/126/128/131/5/6. Revenge's counter_bits (+0x3A) by its place and use (the strike-counter states test it there too); no votes. World Tour docs: state51_flags */
    s16  ring_zone;           /* +0x32: result of ring_zone_of(&pos), stored by wrestler_update every frame. Revenge +0x3C; 6 of 6 votes */
    s16  dir;                 /* +0x34: 0..3, indexes A_SIDE_IN_ANGLES. Revenge's dir (+0x3E); 47 of 56 votes. World Tour docs: facing_quadrant */
    s16  down_count;          /* +0x36: times knocked down since last standing: state_28_lying_down (down) adds 1, state_01_stand / state_70_illegal_man_return reset it; escape_time takes 60 per count off the recovery value. Revenge +0x40; 4 of 4 votes */
    s8   end_pose;            /* +0x38: pose class the last animation ended in (copied from the anim player's pose_class by anim_end_apply, wrestler_settle_pose, state_27_settle_after_animation); 0, 4, 5 = standing, 1 = crouching (goes to the get-up 0x3B), 2 = off balance (0x2A), 3 = dazed (0x29), 7-0x1C = lying variants (odd face up, even face down). s8: read with lb everywhere (the lying-animation table 0x800E7202, the < 7 / >= 27 tests: states 0x25, 0x26, 0x27, 0x28, 0x76, move_aftermath_check) except the three jump-table switches (wrestler_settle_pose, state_27_settle_after_animation steps 0 and 1), which load it with lbu. Revenge's end_pose (+0x42, u8 there with the same mixed reads); 3 of 4 votes. World Tour docs: pose */
    s8   hits_taken;          /* +0x39: strikes taken in a row, 1-4; cleared when this wrestler lands one and by state_28_lying_down / state_23_weapon_ground_attack; picks the reaction table row. Revenge +0x43; 2 of 2 votes */
    s16  fall_move;           /* +0x3A: MoveParams.end_value of the last move received (copied by move_chain_check / move_aftermath_check at the end of a move; match_record_fall stores the loser's in the fall history), -1 while pinned (state_32_pin_defender). Revenge's fall_move (+0x44); 1 vote. World Tour docs: last_move_value. World Tour has no fall_move_param / ally_id (Revenge +0x46 / +0x48) */
    struct Vec3 pos;          /* +0x3C: y up, ring mat at y = 90. Revenge +0x4C; 40 of 42 votes */
    s32  facing;              /* +0x48: 0x1000 per turn, 0 = facing +Z, positive toward +X. Revenge +0x58; 56 of 66 votes */
    struct Vec4 joint0;              /* +0x4C: entry 0 of the list of 16-byte joint points (+0x4C + 16 * joint); joints start at 1, so nothing writes it (zero in both RAM snapshots) */
    struct Vec3 point_120;    /* +0x5C: joint 1, world space (x, y, z; w at +0x68 unused). Revenge's point_120 (+0x6C); 29 of 32 votes. World Tour docs: joints[0] */
    f32  point_120_w;         /* +0x68: the unused fourth word of point_120 (joint 1 of the 16-byte list) */
    struct Vec4 joints[18];   /* +0x6C: joints 2-19, world-space positions (x, y, z, 0), as Revenge's joints (+0x7C). World Tour docs: joints[1..18] */
    u8   _unk18C[0x40];       /* +0x18C: room for three more joints after 19, then the unused joint 0 of joints_b's list (+0x1BC); no access found, zero in both RAM snapshots */
    struct Vec4 joints_b[19]; /* +0x1CC: the second point of each model joint 1-19 (wrestler_joints_update, model joint +0x6C), near the first; strike_hit_test uses it for the ends of the limb bones. Revenge's joints_b (+0x1DC). World Tour docs: joints2 */
    u8   _unk2FC[0x30];       /* +0x2FC: room for three more joints after joints_b's 19; no access found, zero in both RAM snapshots */
    struct Vec3 step_vec;     /* +0x32C: per-frame x/z slide applied by the state code (wrestler_slide_to, run, rope rebound, whips). Revenge's step_vec (+0x33C); 15 of 15 votes. World Tour docs: slide_vel */
    s32  turn_step;           /* +0x338: facing change per frame toward a target angle; input_cup_opponent stores the target for state_29_dazed step 3. Revenge +0x348 */
    s8   region[5];           /* +0x33C: per-body-region condition, s8: every reader loads it with lb (apply_damage, wrestler_region_condition, region_add, state_36_ground_hold_defender, match_tick's write-back) and region_add floors it at 0; wrestler_base_anim switches to injured idle/walk when the region in A_WEAKEST_REGION[slot] is below 26 (reads 50 while flags_lo & 0x1000). Revenge's region (+0x34C, s8 there). World Tour docs: region_condition */
    s8   pair_other;          /* +0x341: wrestler index of g_cur_partner (0x800F1688): the one this wrestler is linked to in a move, pin or hold; credited as the winner of a pinfall / submission / TKO. Revenge's pair_other (+0x351, its record is g_cur_rec_c there); 6 of 6 votes. World Tour docs: partner_idx */
    s8   third_slot;              /* +0x342: wrestler index of g_cur_other (0x800F168C): the other man of a double team (each attacker holds the other's, the victim the second attacker's), or a diver onto a carried wrestler. Revenge's third_slot (+0x352, its record is g_cur_rec_d there); 1 vote. World Tour docs: other_idx */
    s8   opponent;            /* +0x343: g_opp_index while this wrestler updates. Revenge +0x353; 3 of 3 votes. World Tour docs: opponent_idx */
    s8   partner;             /* +0x344: tag partner's wrestler index (snapshot 9: 0<->1 and 2<->3); 0 in singles. wrestler_update copies its flags into partner_flags (World Tour keeps no pointer to its record; Revenge's g_cur_partner is it). Revenge's partner (+0x355; Revenge has runner_slot at +0x354 before it); 3 of 3 votes. World Tour docs: teammate_idx */
    u8   _pad345[3];          /* alignment padding */
    u32  partner_flags[2];    /* +0x348: copy of g_wrestlers[partner].flags_hi / flags_lo at the start of this wrestler's update (confirmed in both RAM snapshots), taken before UPDATED (0x2000000) is set. Revenge +0x358. World Tour docs: teammate_flags_hi / teammate_flags_lo */
    u16  state_flags;         /* +0x350: per-state scratch bits, cleared by wrestler_set_state (pin/hold attacker: 1 released, 2 kicked out / escaped, 4 rope break, 8 won / gave up, 0x10 broken up by a third wrestler's strike or dive (or by the debug Z button), 0x20 ending, 0x200 the hold tore the mask). Revenge's state_flags (+0x360); 104 of 131 votes. World Tour docs: _unk350. World Tour has no scratch_flags (Revenge +0x0E) */
    s8   pair_slot;           /* +0x352: wrestler updated right after this one (grapple partner); -1 = none. Revenge's pair_slot (+0x362); 16 of 16 votes. World Tour docs: linked_idx[0] */
    s8   pair_slot2;          /* +0x353: the second such wrestler; -1 = none. Revenge's pair_slot2 (+0x363). World Tour docs: linked_idx[1] */
    struct WrestlerAttrs *attrs; /* +0x354: this wrestler's move-set header file (A_ATTRS[slot]); an N64 pointer (u32 in the C++). Revenge's attrs (+0x364); 16 of 22 votes. World Tour docs: header */
    u8   anim_player[24];     /* +0x358: animation player, laid out as struct AnimPlayer below (anim_player_set). Revenge's anim_player (+0x368, 28 bytes there: votes for its bytes +4, +7, +8, +9 land on the same bytes here, its +14 / +16 on +12 / +14). World Tour docs: anim */
    s8   move_slot;           /* +0x370: move set (wrestler slot) of this wrestler's current or last move; read with lb. Revenge's move_slot (+0x384). World Tour docs: moveset */
    u8   _pad371;             /* alignment padding */
    s16  move_num;            /* +0x372: 0..221 slot in that move set. Revenge's move_num (+0x386); 1 vote. World Tour docs: move_slot (not this game's move_slot, which is +0x370) */
    s16  stat_category;       /* +0x374: move statistics category set by move_stat_count (58 = none). Revenge +0x388 */
    u8   _pad376[2];          /* alignment padding */
    u8   move_params[0x20];   /* +0x378: unpacked parameters of the current move, laid out as struct MoveParams below (move_record_unpack). Revenge's move_params (+0x38C); its bytes +5, +22, +23 vote for the same bytes here */
    u32  move;                /* +0x398: MoveParams.flags of the current move: bit 0 reversible (grapple_check_reversal); 0x3000 the move needs another place: in the ring the pair walks there first (0x1000 ropes, 0x2000 corner; states 0x46 / 0x47), elsewhere slot + 5 is used (grapple_choose_move); others in moves.md. Revenge's move (+0x3AC); 7 of 13 votes */
    u8   _pad39C[4];          /* +0x39C: the record's length is rounded up to 8 bytes because flags_hi / flags_lo are one 64-bit word; no access found */
};

/* There is no handler context record in World Tour (nor in Revenge): the state handlers take no argument and read
 * globals that wrestler_update sets each frame, each pointer twice (the handlers use both copies). Revenge's names
 * for the same things, and map_fields.py's votes (globals.tsv), in brackets:
 *   0x800F1680 / 0x800F1670  g_cur_wrestler / g_cur_wrestler2   self         (Revenge g_cur_wrestler 82 of 86 / _b 181 of 191)
 *   0x800F1684 / 0x800F1674  g_cur_opponent / g_cur_opponent2   the record of g_opp_index (Revenge g_cur_opponent / _b, 22 of 30)
 *   0x800F1688 / 0x800F1678  g_cur_partner / g_cur_partner2     the record of +0x341 pair_other (Revenge g_cur_rec_c / _b)
 *   0x800F168C / 0x800F167C  g_cur_other / g_cur_other2         the record of +0x342 third_slot (Revenge g_cur_rec_d / _b)
 *   (none)                                                      Revenge's g_cur_partner, the record of the tag partner
 *   0x800F1698 (s8)  g_cur_index (Revenge g_cur_slot, 32 of 33);  0x800F16B0 (s8)  g_opp_index (Revenge g_cur_opp_slot)
 *   0x800F16B2 (u16) g_input_held (Revenge g_cur_buttons);  0x800F16B4 (u16) g_input_pressed (Revenge g_cur_pressed)
 *   0x800F16B1 (s8)  g_input_far (stick pushed past 41, or set by the AI)
 * Note World Tour's g_cur_partner is Revenge's g_cur_rec_c, not Revenge's g_cur_partner. */

/* The CPU AI's per-slot block, 84 bytes (g_ai_state, 0x800F1710, struct AiBlock[4]; Revenge's is 96, No Mercy's 176).
 * The block being decided is g_ai_cur_block (0x800F1868), with A_AI_SELF / A_AI_OPP (0x800F1860 / 0x800F1864).
 * Offsets from ../../worldtour/docs/ai.md; widths from every access through g_ai_cur_block in ovl_b
 * (2026-12-10); names are Revenge's where map_fields.py --src revenge (src-ptr AiBlock=0x800FABD0, dst-ptr
 * AiBlock=0x800F1868) lined an access up, with Revenge's offset. */
struct AiBlock {
    s16  a00;                    /* +0x00: 0 from ai_state_init, 4 once ai_vs_turnbuckle has run (no write back to 0 seen); modes 40-42 act on the corner only while it is 4. Revenge +0x00; 5 of 5 votes */
    s16  mode;                   /* +0x02: the AI mode, index into g_ai_modes (ai_update, ai_set_mode). Revenge +0x02 (its 7 votes are split: the accesses are few) */
    s16  step;                   /* +0x04: step within the mode; 185 accesses. Revenge +0x04; 58 of 74 votes */
    u16  held;                   /* +0x06: buttons the CPU holds (fed to g_input_held). Revenge +0x06; 33 of 45 votes */
    u16  pressed;                /* +0x08: buttons the CPU presses (fed to g_input_pressed). Revenge +0x08; 12 of 15 votes */
    u16  mode_buttons;                    /* +0x0A: the buttons (mostly d-pad) the mode has chosen, kept to hold or press over several frames; 27 accesses (modes 9, 27, 33, 37, 39, 41, 44). Revenge +0x0A; 6 of 9 votes */
    s8   stick[2];               /* +0x0C: byte 0: the far-stick value the CPU gives, 80 or 0, copied to g_input_far (it has no direction; that comes from the d-pad bits in held); no access to byte 1 found. Revenge +0x0C; 1 vote */
    s16  mode_timer;                    /* +0x0E: the mode's countdown in frames (loaded with a random or timed count); 52 accesses, read with lh (Revenge's mode_timer is u16) */
    s16  level;                  /* +0x10: difficulty level 0-2, from 0x80062060[slot] (values above 2 become 1) by ai_state_init. Revenge +0x10 */
    s16  skill;                  /* +0x12: skill 0-1000 (g_ai_skill_by_level[level] +- 30): a chance_check value for good decisions. Revenge +0x12; 10 of 13 votes */
    s16  self_class;             /* +0x14: the CPU's situation class (ai_situation). Revenge +0x14 */
    s16  self_health_p;                    /* +0x16: perceived health, self (ai_update_perception). Revenge +0x16; 2 of 2 votes */
    s16  self_spirit_p;                    /* +0x18: perceived spirit, self. Revenge +0x18; 1 vote */
    s16  self_escape_p;                    /* +0x1A: perceived escape (recover count), self. Revenge +0x1A; 1 vote */
    s16  opp_class;              /* +0x1C: the opponent's situation class. Revenge +0x22; 9 of 10 votes. World Tour has no self_quarter / self_zone / last_state here (Revenge +0x1C-+0x20) */
    s16  opp_health_p;                    /* +0x1E: perceived health, opponent. Revenge's opp_health_p by its place (1 vote, for +0x12: noise) */
    s16  opp_spirit_p;                    /* +0x20: perceived spirit, opponent. Revenge's opp_spirit_p (+0x26); 1 vote */
    s16  opp_escape_p;                    /* +0x22: perceived escape, opponent. Revenge's opp_escape_p (+0x28); 2 of 2 votes */
    s16  opp_state_at_mode;      /* +0x24: the opponent's state when the mode was chosen; 10 accesses. Revenge's opp_state_at_mode (+0x2E) by ai.md (its 7 votes are split) */
    u8   _pad26[0x2];  /* alignment padding */
    f32  dist_p;                 /* +0x28: perceived distance to the opponent in x and y (sideways and height, not z: vec_xy_dist_angle; pelvis to pelvis, ai_perceive with 0.2); 32 accesses. Revenge's dist_p (+0x34); 13 of 13 votes */
    f32  dx;                     /* +0x2C: record {dx, dist, dz, angle} to the opponent from vec_xz_dist_angle; ai_update takes its address. Revenge's dx (+0x38) */
    f32  dist;                   /* +0x30: true x/z distance to the opponent. Revenge's dist (+0x3C); 2 of 2 votes */
    f32  dz;                     /* +0x34: z offset to the opponent. Revenge's dz (+0x40) */
    s32  angle;                  /* +0x38: the angle to the opponent (4096 a turn). Revenge's angle (+0x44); 2 of 2 votes */
    s16  self_quarter;           /* +0x3C: the ring quarter the CPU stands in (ring_quadrant, by the signs of x and z), written by ai_update. Revenge's self_quarter (+0x1C) */
    u8   _pad3E[0x2];  /* alignment padding */
    f32  corners[4];             /* +0x40: x/z distances to the 4 ring corners (A_RING_CORNERS, 0x800E6FF0), written by ai_update. Revenge's corners (+0x48) */
    u32  flags;                  /* +0x50: flags: bits 0-2 cleared on a mode change; bits 16-24 = where self and opponent are (0x10000 ring-ring ... 0x1000000 floor-floor). Revenge +0x5C; 4 of 4 votes */
};
