/*
 * WWF No Mercy (US, Rev 1) - structures recovered from the original game.
 *
 * Reverse-engineering reference only, not the decomp's own types. Pointers are 32-bit on
 * the N64; the IDA build adds __ptr32 to every pointer automatically.
 *
 * Only the basic types for now: the World Tour / Revenge structs are not copied in, because
 * their layouts differ between the games. Add each struct here once its layout is read from
 * No Mercy's own code. Field comments follow ../../worldtour/symbols/types.h ("?" marks a guess).
 */
typedef unsigned char u8; typedef signed char s8;
typedef unsigned short u16; typedef short s16;
typedef unsigned int u32; typedef int s32; typedef float f32;

struct Vec3 { f32 x, y, z; };
struct Vec4 { f32 x, y, z, w; };

/* Move record, 36 bytes (g_movesets: 548 per slot; the generic table at 0x800A6040). Offsets from the
 * code that reads w->move (+0x310) and w->hit_move (+0x320), 2026-11-02. */
struct MoveRecord {
    u16  _pad00;              /* always 0 in file 495, no reader */
    s16  reach;               /* +0x02: how far the move travels: a dive goes at most 2 * this * the build scale (dive_aim), and the CPU measures its reach with the same sum (move_metrics_measure); was place until 2026-12-24 */
    s16  follow_up;           /* +0x04: follow-up move number (move_follow_up, move_chain_check: 0 = none) */
    u8   damage;              /* +0x06: base damage D (apply_damage) */
    s8   spirit_att;          /* +0x07: spirit for the attacker (spirit_exchange) */
    s8   spirit_def;          /* +0x08: spirit for the defender */
    s8   bleed_class;         /* +0x09: move_aftermath_check / chance_roll kind 4: bleeding (World Tour's bleed_class) */
    s8   tko_class;           /* +0x0A: move_aftermath_check: the TKO stagger (World Tour's tko_class) */
    s8   region;              /* +0x0B: the attacker's body region the move uses (0-4): its condition and strength (attrs +0x0A + it) go into the damage (apply_damage) */
    s8   hit_region;            /* +0x0C: the defender's body region hit (0-4): indexes its defence attrs +0x0F and region[] (weakest_region, not for 4; the submission test in state 0x49); was hit_kind until 2026-12-21 */
    s8   attack_joints[3];    /* +0x0D: the three attacking joints: 1-based joint numbers, or for strike kinds 5-16 / 28 / 31 indices of the joint lists at 0x80146844 (lists 6-19 are the limb joint j is on; 20 both arms: 17, 16, 19, 9, 11, 12; 21 both legs: 8, 6, 7, 15, 13, 14). Read by strike_hit_test, grapple_attempt_target and ai_mode_47_block_dive; was test_kind and _unk0e until 2026-12-21 */
    s8   aim;                 /* +0x10: the opponent's joint (1-based) a dive flies at (dive_aim); state 0x5A tests the corner nearest the defender's own joint of that number */
    s8   reaction;            /* +0x11: reaction kind 0-6 (strike_land's switch, the TKO check's table, 0x2D, 0x90) */
    u8   region_damage[5];    /* +0x12: damage to each of the five regions */
    s8   fall;                /* +0x17: which fall the receiver of a strike plays: animation 12596 + 2 * this after a strong strike, 12628 + this from the front of a running one (state_2D_knocked_down). For a running grapple the side the defender stands on: 0 in front, 1 / 2 33 to a side (pair_scripted_place) */
    s8   special_spirit;      /* +0x18: spirit change when a special / aerial move misses its target, signed (special_move_land) */
    u8   _unk19[2];           /* 0 / 2 / 3 and 1 / 3 / 5 in file 495; no reader found in the match code */
    u8   alt_damage;          /* +0x1B: damage used instead when def +0x31E matches move_check */
    s16  move_check;          /* +0x1C: a move record id, 0 none: when the attacker's move before this one was that record (hit_move_record_id_prev) apply_damage uses alt_damage. 14 records of file 495 have one, each naming a taunt or set-up: Scotty Worm Chop 1144 after Scotty WORM 1851, People's Elbow 1157 after People's Elbow 2112 */
    u8   _pad1e[2];           /* always 0, no reader */
    u32  flags;               /* +0x20: 0x01 reversible, 0x2000 not reversible by 159 / 161, 0x8000 (misc_flags 0x01; preferred by the CPU), 0x600 'partner busy', 0x8000000 damage lowers neither health nor health_max; 0x10, 0x80000, 0x1000000 tested by states */
};

/* The layout of Wrestler.anim_player (+0x2E8), 28 bytes, filled by anim_player_set (0x80011BD8) from the animation's
 * index word and its 36-byte record in file 703 (rec[n]); wrestler_set_anim then replaces the 0 / 255 defaults.
 * docs/animation_data.md has the record byte by byte. Typed 2026-12-24 (was a u8 array). */
struct AnimPlayer {
    s32  yaw_delta;           /* +0x00: the turn over the whole animation (4096 a turn), added to facing at its end (anim_end_apply) */
    u8   frame_count;         /* +0x04: length in frames, the header's s16 cut to a byte (17380's 259 reads as 3); anim_frames_left starts from it */
    u8   loops;               /* +0x05: rec[1] >> 7: starts over when it runs out (wrestlers_animate) */
    u8   location;            /* +0x06: rec[0] & 0xF: where it ends: 1 ring, 2 floor, 3 apron, 6 cage wall, 7 on top; 0 keeps the place; 4 and 5 (28 records) have no reader */
    u8   pose_class;          /* +0x07: the pose it ends in, copied to end_pose */
    u8   hit_start;           /* +0x08: rec[3]: first frame of the hit window (0 becomes 1, 255 frame_count) */
    u8   hit_end;             /* +0x09: rec[4]: last frame of it, same defaults */
    u8   ground_frame;        /* +0x0A: rec[18]: the frame the body touches the mat, tested against loose objects (objects_wrestler_contact) */
    u8   _unk0B;              /* +0x0B: rec[19]: 0 in every record but one (15187, where it is 9); no reader */
    u8   object_kind;         /* +0x0C: rec[5]: not 0 = the move spawns an object (object_spawn_for_move) */
    u8   object_frame;        /* +0x0D: rec[6]: the frame it does */
    u8   busy_start;          /* +0x0E: rec[7]: wrestler_tick sets action_flags Busy from this frame */
    u8   busy_end;            /* +0x0F: rec[8]: to this one */
    u8   reversal_frame;      /* +0x10: rec[9] (0 becomes 1): the frame a reversal takes over */
    u8   pair_free_frame;     /* +0x11: rec[10]: up to this frame the pair moves as one (state_move_step, pair_follow) */
    u8   flight_start;        /* +0x12: rec[11]: first frame of a dive's flight, when it is aimed (dive_aim) */
    u8   flight_end;          /* +0x13: rec[12]: last frame of it (255 becomes frame_count) */
    u8   settled_frame;       /* +0x14: rec[17] (0 becomes 1): from here wrestler_tick sets action_flags Down and the end pose */
    u8   land_frame;          /* +0x15: rec[16]: the frame a move comes down: a table breaks at it (move_table_break), and an apron move has left the ring (0x55 / 0x56); 0 none */
    u8   _unused16;           /* +0x16: rec[2]: 0 in every record, no reader */
    u8   camera_event;        /* +0x17: rec[0] >> 4: the camera event while it plays; anim_slot_event reads the record, not this copy */
    u8   camera_switch_frame; /* +0x18: rec[13]: from this frame the event is camera_event_late (read from the record) */
    u8   camera_event_late;   /* +0x19: rec[14]: the event from then on (read from the record) */
    u8   replay_frame;        /* +0x1A: rec[15] (0 becomes frame_count): replay_record may start a replay 15 frames after it */
    u8   _pad1B;              /* +0x1B: not written */
};

/* A wrestler's attribute record, 64 bytes a slot (A_ATTRS 0x8009FE78, Wrestler.attrs), unpacked bit by bit from its
 * 32-byte file by wrestler_data_unpack. Names in quotes are the game's own labels from the create-a-wrestler editor
 * (menu text, ROM 0x142AD4 on), matched through wrestler_data_from_choices, whose 55 choices are these fields.
 * Typed 2026-12-24. */
struct WrestlerAttrs {
    s8   speed;               /* +0x00: "Speed": 1 slow, 2 normal, 3 fast (walk_speed) */
    s8   move_variant;        /* +0x01: "Counter/Reversals": the row of follow-up and reversal variants (move_anim_offset): 0 heavy, 1 martial arts (Ken Shamrock), 2 light-heavy, 3 Essa Rios alone (no label; the editor offers three values); no roster wrestler has 4 or 5 */
    s8   bleed_tendency;      /* +0x02: "Bleeding": 0 none, 1 rarely, 2 normal, 3 often (chance_roll kind 4) */
    s8   regen;               /* +0x03: "Recovery Rate": 2 slow, 4 normal, 6 fast (health_regen) */
    s8   regen_bled;          /* +0x04: the same once it has bled; the editor stores half of regen */
    s8   bled_spirit;         /* +0x05: "Reaction to Blood": 0 panic, 1 normal, 2 aggression, 3 none: -1, 0, +1, 0 spirit a hit once bled (spirit_exchange) */
    s8   weapon_luck;         /* +0x06: finding a crowd weapon: 1 in (4 - this) (chance_roll kind 9, state 0x8A); the CPU's tables too */
    s8   tko_save;            /* +0x07: "Endurance": 1 weak, 2 normal, 3 strong (chance_roll kind 6) */
    s8   own_weapon;          /* +0x08: "Enter with weapon" (WrestleMania 2000's label): the weapon it brings, 0 none and 0 for the whole roster; no caller asks for it (weapon_pick_type) */
    s8   signature_weapon;    /* +0x09: "Specific Weapon": the one it usually finds, 0 none (weapon_pick_type) */
    s8   attack[5];           /* +0x0A: "Offensive Strength": head, body, arms, legs, flying, by MoveRecord.region (apply_damage) */
    s8   defence[5];          /* +0x0F: "Defensive Strength", by MoveRecord.hit_region (apply_damage) */
    s8   dive_reach;          /* +0x14: "Jumping Distance": 0 shortest to 4 longest (A_BUILD_SCALES: dive_aim, move_metrics_measure) */
    s8   weight_class;        /* +0x15: (its weight - 100 lb) / 42, set by wrestler_set_size over the stored value; a third of it is compared */
    s8   hold_skill;          /* +0x16: "Submission Skills": 0 expert, 1 normal, 2 novice: extra hold damage by both sides' (0x801461C0) */
    u8   school;              /* +0x17: 0 pro wrestling, 1 martial arts, 2 hardcore (labelled only in VPW2); no reader found */
    s8   ai_type;             /* +0x18: "Type" of CPU play (WrestleMania 2000's label): 0 power, 1 technique, 2 flying, 3 rough, 4 single-minded, 5 strikes; read by AI mode 15 only */
    u8   ai_standing_list[2]; /* +0x19: CPU: "Attack to stand", opponent at 100+ health / below: 0 strikes, 1 grapples, 2 flying */
    u8   _pad1B;              /* +0x1B: not unpacked */
    s16  finisher;            /* +0x1C: "Finish to stand": its finishing move on a standing opponent, a move number (its place in the move set), 0 none (wrestler_start_move, ai_state_init) */
    u8   ai_down_list[2];     /* +0x1E: CPU: "Attack to down", opponent at 100+ health / below: 0 strikes, 1 ground moves, 2 flying, 3 pull it up */
    s16  finisher2;           /* +0x20: "Finish to down": its finishing move on a downed opponent, a move number, 0 none (The Rock: 155) */
    u8   ai_traits[6];        /* +0x22: CPU levels: attacking, vs strikes, vs grapples, balance, ring out, appeal (values: No Mercy damage_and_spirit.md) */
    s16  rivals[3];           /* +0x28: "Rival 1" to "Rival 3": roster ids (the roster word, the attire descriptor's first u16), 0 none; no reader in the match */
    s16  partner_id;          /* +0x2E: "Accompanied by": the roster id (roster word) that comes to the ring with it (match_load: a ringside ally) */
    u8   rival_attires[3];    /* +0x30: the attire (bank, 0-3) of each rival: in a slot that holds several people it picks the person; no reader in the match */
    u8   partner_attire;      /* +0x33: the companion's attire (0-3), compared with partner_id (Godfather: 0x805 attire 0, the first HO) */
    u32  traits;              /* +0x34: enum trait: stance, weight class, ring entry, whip evasion ...; bits 0x2000000, 0x4000000 and 0x8000000 are stored and have no reader */
    u32  has_move_a;          /* +0x38: which special moves its set has (moveset_unpack, table 0x8014DEB4); 0 in every file */
    u16  has_move_b;          /* +0x3C: the same from table 0x8014DE2C */
    u8   _unk3E;              /* +0x3E: 4 bits, 0 in every wrestler's file but the last (677); no reader */
    u8   _pad3F;              /* +0x3F: not unpacked */
};

/* One wall of the arena, 48 bytes, static data in the match overlay (docs/movement.md). Typed 2026-12-24. */
struct Wall {
    s16  corners[4][3];       /* +0x00: its four corners */
    struct Vec3 normal;       /* +0x18: filled in at match start */
    s16  id;                  /* +0x24: which side, corner or place it is */
    u16  dirs;                /* +0x26: the d-pad directions that do something at it */
    u16  flags;               /* +0x28: what it offers (bits in docs/movement.md); every reader loads 16 bits (typed u32 until 2026-12-29) */
    u16  _pad2A;              /* +0x2A: 0 in every wall of the ROM, no reader */
    struct Wall *next;        /* +0x2C: the next wall in its list (0x8014D06C), linked at match start; a group is walked along it, not by address */
};

struct Wrestler {             /* 0x358 bytes; g_wrestlers[4] at 0x80159990 */
    s32  pair_other;          /* slot of the wrestler that last acted on it: the other of a paired move (wrestler_pair_set_state), and also, with no pairing, whoever hit it (strike_land, dive_land_hit, run_collide and others); handlers get it as slot_c / rec_c and match_end credits a fall to it; 0 at the start */
    s32  third_slot;          /* +0x04: the other man of a three-man move, a slot: the two double-team attackers hold each other's, their victim holds the second attacker's (double_team_grapple_start); a carried wrestler hit by a dive holds the diver's, who then becomes its opponent (dive_land_hit, state_82_carried). 0 at the start; copied to WrestlerCtx.slot_d / rec_d. Was slot_d until 2026-12-24 */
    s32  opponent;            /* slot it is working on (its focus). Set-up gives the other side's man (tag: the other team's legal man, kept so by tag_in; a guest referee slot 0; a ringside ally its own man); after that C-right (opponent_switch_nearest), a hit taken (strike_land, the dives: the hitter unless it is the partner) and the paired and double-team moves change it, so it can be any slot */
    s32  partner;             /* partner's slot. Tag: the other of its team; type 0x1000: its ally's (slot | 2), and for an ally in slots 2-3 slot & 1; its own when it has none */
    s32  leap_over_slot;         /* +0x10: the downed wrestler it leaps over (0x9E, set by input_run; 0x9F, set by run_target_downed): those states read that slot's record; state_01_stand resets it to -1 (code 2026-11-02); was runner_slot until 2026-12-21 */
    s32  state;               /* action state, index into g_state_handlers */
    s32  state_step;          /* step within the state */
    s32  prev_state;          /* the state before this one */
    s32  prev_step;           /* the step it left prev_state at; written only, no reader found */
    s32  facing_to_opponent;  /* +0x24: the angle from this wrestler's point_120 to its opponent's (4096 a turn), set every frame by wrestler_update */
    s32  run_dir_copy;        /* +0x28: the run's direction, copied by state_03_run when the run starts (code 2026-11-02) */
    s32  lockup_facing;       /* +0x2C: the facing a lock-up turns to (grapple_anim_attacker / grapple_defender_anim); lockup_slide_in sets facing to it when the slide ends */
    s32  pair_slot;           /* the paired wrestler's slot while a pair move runs; -1 after wrestler_unpair */
    s32  pair_slot2;          /* +0x34: the second pair link of a double team, on the first attacker: the victim's slot (pair_slot is the second attacker's); -1 for none (wrestler_unpair, pair_link_clear_others) */
    s32  damage_hist_pos;     /* +0x38: the current entry (0-29) of the damage history (+0x344): damage_history_tick moves it on once a second and clears that entry (code 2026-11-02) */
    s32  held_obj;            /* index into g_objects of the object held: 4 / 5 are the two ring steps (input_weapon_grab sets them directly), a crowd weapon gets a free record (1 for the first after a thrown one, RAM 2026-11-01) */
    s32  ladder_side;         /* +0x40: which side of the ladder it climbs (0 / 1), set with held_obj by input_ladder_climb */
    s32  contact;             /* +0x44: what it is touching this frame: 100 + object index for an object (input_ladder_climb), cleared by wrestler_update */
    s32  ladder_rung;         /* +0x48: the rung it is on while climbing a ladder: + 1 at the end of each step up (state_AC_ladder_up), read by the ladder top / knocked-off states and chance_roll (code 2026-11-02) */
    s32  apron_hold;          /* +0x4C: frames the d-pad has pushed along the apron (input_apron_dpad: at 9 the corner walk 0x02 starts; cleared otherwise) (code 2026-11-02) */
    s32  dive_hit;            /* +0x50: what a dive landed on: a slot, 100 + an object, or -1 (state_79_dive) */
    s32  out_of_place_count;          /* +0x54: frames out_of_place_timer has counted while tag_place_flags 0x01 is set; past the per-difficulty limit (0x8014DCA4[0x800BD929]) it sets tag_place_flags 0x02; cleared when 0x01 is not set (code 2026-11-02) */
    s32  tko_count;           /* +0x58: staggers so far (state 0x2E); chance_roll kind 6 falls with it */
    s32  referee_anim;        /* +0x5C: the guest referee's base animation at a hold (state 0xA7) */
    s32  ring_zone;           /* ring_zone_of(&pos), set by wrestler_update every frame */
    s32  joint_zone;          /* +0x64: ring_zone_of(point_120), set by wrestler_update every frame (code 2026-11-02) */
    s32  bumped_slot;         /* +0x68: what it walked or ran into this frame: the nearest body wrestler_slide pushed it off, a slot or 100 + object index, -1 for none. Set by walk_step and run_collide, reset by wrestler_update; at a dazed opponent it starts the push (pose_flags PushingDazed), and the CPU's ladder modes read it. Was _unk068 until 2026-12-24 */
    s32  dq_victim;           /* +0x6C: strike_dq_check stores here the slot (+0x9E) of the wrestler it hit illegally, both when it disqualifies this one (end_flags 0x400) and under g_match_type 0x80000, where it sets misc_flags 0x1000 on itself and 0x2000 on the victim instead; match_end credits that slot with the DQ fall (code 2026-11-02) */
    u32  strike_flags;        /* +0x70: the incoming strike's flags: 0x100600 unblockable (0x600 a weapon), 0x40 with location 0x10, 0x800 / 0x8000 / 0x80 pick falls in state_2D_knocked_down */
    u32  hit_flags;           /* +0x74: how the last hit landed, set by strike_land; 0x100000-0x1000000 pick the reaction (5 kinds), 0x2000000 hit from behind, 0x10 / 0x01 / 0x8000 / 0x80 / 0x20 / 0x04 other falls (state_2D_knocked_down, strike_reaction_anim) */
    u32  grapple_flags;             /* grapple and situation bits (grapple_start_pair, grapple_attempt_resolve, state_50): 0x04 strong grapple (A held), 0x40 running, 0x80 rear, 0x100 opponent slumped in the corner (its frame_flags 0x02 / 0x04, state 0x18; read as staggered until 2026-11-03), 0x200 / 0x400 defender / attacker on the apron, 0x800 normal standing grapple, 0x20000 / 0x40000 floor to apron / ring, 0x8000 DoubleTeamSide1 (the double-team attacker's anim style 1, states 0x83 / 0x84), 0x8000000 CatchInPlace (state 0x89 catches the flyer where it is); full list in grapple_flags:: (nm_enums.h); copied to the opponent when a grapple starts */
    u32  counter_bits;        /* +0x7C: strike_counter_check's bit for the countered move (0x01 the kick ... 0x4000 move 73); read by the counter states 0x64 / 0x66 */
    u16  action_flags;             /* flag words +0x80-+0x8E: wrestler_update clears some bits of each every frame. action_flags: 0x01 in a grapple or move, 0x08 down, 0x40 / 0x80 ground hold attacker / held, 0x10 down sitting slouched (cleared when a hit lays it flat) (RAM) */
    u16  location;            /* where it is: 0x01 ring, 0x02 apron, 0x04 floor, 0x40 / 0x80 / 0x100 / 0x200 at one of four raised places (state_6F picks one from scratch_flags bits 0x01 / 0x02 / 0x10 / 0x20; 0x40, 0x100 and 0x200 are the three breakable tables, intact bits 0x04 / 0x08 / 0x10 of g_tables_intact, 0x80 has no such check), 0x20 up on top of it (anim_end_location place 7 keeps the place bits and adds 0x20; RAM read 0x40 beside the announce table and 0x60 on it); place codes from anim_end_location: 1 ring, 2 floor, 3 apron, 6 0x400, 7 on top; bits 0xF800 survive those changes; 0x08 on a ladder (set by 0xAA, the climb, cleared by 0xAB); 0x10 set by 0xAF / cleared by 0xB0; 0x800 and 0x1000 are per-frame: wrestler_update clears both every frame and the state handler sets them again (0x800 by 0x0A, perched on the turnbuckle, and 0x95, the partner on the apron; 0x1000 by the whip 0x12 / 0x14, the shove 0x0E, the cheap shot 0x6E and the chain moves 0x87 / 0x9D; read by the collision and landing code) (code); 0x400 up on the cage wall (the cage family 0xC2-0xCF, from Andrew's viewer tags: climbing, hanging, attacks from the top; anim_end_location place 6), probably also a turnbuckle */
    u16  scratch_flags;       /* +0x84: scratch bits of the current state, zeroed by wrestler_set_state: each state gives them its own meaning (scratch_flags:: names the one that crosses states). Never counted. Was state_counter until 2026-12-24 */
    u16  run_flags;             /* +0x86: the run: its kind and direction, whip, hop-over and reversals; every bit is named in run_flags:: (nm_enums.h) */
    u16  update_flags;             /* the update passes (wrestlers_update_all), see update_flags:: in nm_enums.h: 0x01 run the new state again this frame (wrestler_set_state_now), 0x02 already updated this frame (wrestler_tick, the pair setters), 0x04 leads a pair (cleared by wrestler_unpair), 0x10 the state was set this frame */
    u16  pose_flags;             /* +0x8A: pose and motion: face down, taken from behind, airborne, sliding, falling through a table ...; every bit is named in pose_flags:: (nm_enums.h). 0x6B00 is cleared every frame */
    u16  misc_flags;             /* +0x8C: the current move's class, the down choices, fouls and the area change; every bit is named in misc_flags:: (nm_enums.h). 0x68 is cleared every frame */
    u16  contact_flags;             /* +0x8E: contact sounds of what is underfoot, and a dodged strike (0x40); see contact_flags:: in nm_enums.h */
    u16  saved_end_flags;     /* +0x90: end_flags saved by match_end before it clears them (read by the run-in) */
    u16  tko_flags;           /* +0x92: set by move_aftermath_check, read by state_2E_tko_check and animation frame events */
    u16  end_flags;           /* +0x94: why this wrestler lost a fall, read by match_end: 0x08 pinned (count of 3), 0x10 out over the top: set by state_01_stand when it stands on the floor under g_match_rules 0x400 (the battle royal / Rumble rule; also sets action_flags 0x01 and drops the input), result 0x80000 in match_end, 0x20 submitted (ground hold 0x49), 0x40 TKO, 0x100 last one standing: set on itself by state_01_stand when it has entrant_flags 0x10 (entered under elimination rules or by a run-in) and every other slot is on the floor with end_flags 0x01, without entrant_flags 0x01 and not in state 0xA3 (code; the bell sounds), so the flags also mark a winner, 0x200 a fall called by the guest referee, 0x400 disqualified (strike_dq_check, guest_referee_call), 0x800 lost the ladder match (the opponent grabbed the prize, state 0xBD), 0x1000 the opponent escaped the cage (set by state_C5_cage_escape, code); 0x01 / 0x04 by match_record_fall */
    u16  partner_action_flags;     /* copy of the partner's action_flags, made by wrestler_update */
    u16  wall_dirs;           /* +0x98: cleared every frame; state_01_stand stores walk_step's result here: the d-pad direction bits (0xF00) of the walls keep_in_bounds pushed the wrestler off (wall +0x26), so the place checks (climbing, apron moves, weapons, the cage) only run against a wall (code 2026-11-02); weapon grabs and AI modes read it */
    u16  wall_push_dirs;        /* +0x9A: the directions a push may move it along the wall it is working at (wall_push_mask: 0x300 x, 0xC00 z, 0xF00 both), for wrestler_move_step_b and the choice of wall set; states 0x0D, 0x6E, 0x6F, 0x71, 0x72, 0x9A, 0x9B; was climb_target until 2026-12-21 */
    u16  state_flags;         /* +0x9C: how the current state is going to end, zeroed by wrestler_set_state and often set by the other wrestler: for pins and holds the bits in state_flags:: (let go, escaped, rope break, defeated, broken up); other states use the low bits their own way */
    s16  slot;                /* its own slot index (the pair setters copy it into the partner's pair_other / opponent); also indexes the last-animation table at 0x801593A0 */
    s16  roster_id;           /* who is in this slot (-1 = empty); run_in_try copies a side's ally_id here (0x0601 for P2's ally, RAM) */
    s16  anim_frames_left;    /* +0xA2: frames left in the animation: set by wrestler_set_anim, counted down once a frame; states end a step at <= 0 */
    s16  anim_frame;          /* +0xA4: frames into the animation; handlers compare it with frame numbers (14, 45) */
    s16  anim_id;             /* current animation (archive file number, e.g. 12557); written by wrestler_set_anim */
    u16  state_timer;         /* frames in the current state: zeroed by wrestler_set_state, incremented by wrestler_update */
    s16  health;              /* 0 to health_max (255 at the start); changed by wrestler_add_health. Thresholds in code: 0 rolls a run-in for its side, < 49 gains 3 more spirit per exchange, < 50 the referee's count calls a sound, raised to 60 after a fall (fall_count_add), < 100 weakened hit reactions (+14: the slouched fall), AI checks < 64 and < 128 */
    s16  health_max;          /* +0xAC: wrestler_add_health caps health here */
    s16  spirit;              /* +0xAE: the attitude meter, 0-100 (wrestler_add_spirit, spirit_update): at 100 SPECIAL for 600 frames, at 0 empty for 300 frames */
    s16  spirit_timer;        /* +0xB0: frames left in the current meter mode (meter_flags & 7), or until the next drift step (120) */
    u16  count_timer;         /* countdown: the lock-up time limit (grapple_timer; R resets it to 0, i.e. lets go), the kick-catch window, 60 in state_2E_tko_check */
    s16  escape;              /* +0xB4: frames left before getting up (state_31_down, from escape_time op 0) or escaping a pin / hold (op 1); -1 a frame, -1 more per 4 counted presses (recover_tick; 8 in state 0x47; the pin has its own rule); 15 once the wrestler has lost the fall */
    s16  rebound_count;       /* +0xB6: rope rebounds in this run, one more each time it comes off the ropes (state_04_run_rebound); a whipped runner may try to stop only on the first and stands on the second. Zeroed by the whip (0x0C), the first hop-over and wrestler_reset */
    s16  hop_overs;           /* +0xB8: hop-overs (state 0x1E) since it last stood or went down: after the first one the rebounds start again from 0 and run_flags AfterHop stays on, after a later one neither. Was run_timer until 2026-12-24 */
    s16  pin_count;           /* pins taken this match: state_45_pin_defender adds 1 after each escape_time op 1, wrestler_reset clears it; each one adds 2 frames to the next pin's escape time (code) */
    s16  rebounds_left;       /* +0xBC: rope rebounds left before the run ends by itself: the run to a side (0xA5) allows 3, each rebound takes one, at 0 the run goes to its stop (0x03 step 3); -1 = no limit (an ordinary run). Was run_counter until 2026-12-24 */
    s16  last_damage;       /* +0xBE: the last hit's damage: wrestler_add_health modes 0 and 2 store |amount|; escape_time op 0 sets 180 when misc_flags 0x800 (Beaten); escape_time uses it (op 0 x 3, op 1 through the bands at 0x801461E4); was finisher_heat until 2026-12-21 */
    s16  hit_flash_timer;     /* +0xC0: hit_flash counts it down (meter_flags 0x20 while it runs), set by wrestler_add_health */
    u8   _pad0c2[2];          /* +0xC2: alignment padding before pickup_anims; no access in the code */
    u32  pickup_anims;        /* +0xC4: state_38_pickup_attacker's place in its animation row, an N64 address (0x8014DC50 / 0x8014DC78; read as a timer until 2026-11-03) */
    s16  regen_timer;         /* +0xC8: health_regen's frame counter (90, or 60) */
    s16  down_damage;      /* +0xCA: damage taken while down, summed by state_63; was down_hit_count until 2026-12-20 */
    s16  dir;                 /* +0xCC: a direction the current state works along: a ring side (0-3, ring_side, the angle table at 0x8014D1D8), a corner on the turnbuckle, or the side a cover or stir is taken from */
    s16  down_count;          /* +0xCE: knockdowns since it last stood: state_31_down adds one each time, standing (0x01) clears it; each one takes 80 frames off the time down (escape_time op 0) */
    u16  aux_timer;           /* +0xD0: a frame counter states use for their own purposes: d-pad held in a lock-up (grapple_walk switches to walking at 7), the frames left of each moving step of the area change in 0xBE, the referee count in 0xA6 */
    s16  slide_frames;        /* +0xD2: state_BD_ladder_grab_prize uses it as the mash count for the prize (40 - spirit / 5); else: frames of the slide into a lock-up (6; grapple_anim_attacker / grapple_defender_anim), counted by count_timer in lockup_slide_in; the cage and ladder grabs too */
    s16  _unused0d4;          /* +0xD4: never read or written by the match code */
    s16  fall_move;           /* +0xD6: what last beat it: the animation (g_move_anims) of the move that ended on it, stored by the attacker (move_chain_check, move_aftermath_check, the pin after a move), -1 for a plain cover; match_record_fall writes the loser's into the fall record. Was move_link until 2026-12-24 */
    s16  ally_id;             /* roster id of the wrestler who runs in for this one (run_in_try) */
    s16  run_target;          /* +0xDA: the ring side (0-3) ahead of the runner (side_point), set by run_inputs for state 0x71 */
    s16  tag_state;           /* +0xDC: frames the legal man has been in: tag_rules_check counts, tag_in and wrestler_reset clear; ai_wants_tag_out acts from 2701 */
    s16  tag_health;          /* +0xDE: health when the wrestler last came in (set with health at the start, and by tag_in); ai_wants_tag_out compares it with health (a drop of 51 or more). Named 2026-11-03 (was _unk0de) */
    s16  climb_counter;       /* +0xE0: C-up / cage climb counter (input_c_up, state_C4_cage_climb, walk_move) */
    u8   end_pose;            /* +0xE2: pose class the last move or animation ended in; state_30_settle switches on it to pick the next state */
    u8   hits_taken;          /* +0xE3: hits taken recently (strike_land adds, hits_taken_decay clears it 60 frames after the last strike landed; reset when down); the CPU's focus switch reads it */
    u8   fall_chance;         /* +0xE4: knockdown chance level for chance_roll kinds 16-18 (100 x this); set by the rope / corner / held states */
    u8   down_hits;       /* +0xE5: hits taken while down (state_63 adds 1 a hit; stays sitting only under 5); was down_hit_kind until 2026-12-20 */
    u8   _unused0e6;          /* +0xE6: never read or written. Was ai_e6: the two loads in ai_decide_in_ring / ai_decide_backstage go through a pointer 8 bytes into the record, so they read meter_flags */
    u8   weakest_region;      /* +0xE7: the weakest body region (apply_damage); picks hurt animations (walk_anim_pick) */
    u8   ally_attire;         /* +0xE8: the attire of ally_id, the wrestler who comes in for this one (its model, size, music and name banner; state_A3_run_in, elimination_record). Was run_in_e8 until 2026-12-24 */
    u8   role_flags;            /* 0x08 CPU-controlled (Z + a C button toggles it, wrestler_tick); 0x02 slot may take a run-in (run_in_try); bits 1 / 2 / 4 tested by stand (0x03) and 0x00; RAM: 0x10 the two wrestlers, 0x0A the spare slots; in a guest-referee match 0x18 the wrestlers and 0x04 the guest referee's slot (2) */
    u8   dive_flags;            /* +0xEA: the current dive: landed, hit standing, broke up a pin ...; every bit is named in dive_flags:: (nm_enums.h). Zeroed as a dive starts */
    u8   ground_side;         /* +0xEB: the ground grapple's set-up and outcome (0x46): at the head or legs, face up or down, the defender's one reversal try; bits in ground_side:: (nm_enums.h) */
    u8   frame_flags;         /* +0xEC: cleared by wrestler_update every frame; states set bits: 0x01 slumped in the corner (0x18; also 0x2D), 0x02 / 0x04 more corner-slump steps (0x18 sets 0x03 / 0x05), 0x08 held upside down (0x34) or knocked down (0x2D), 0x10 on the ropes (0x17). The corner set-up (0x3C) needs 0x01 without 0x02 (code 2026-11-02) */
    u8   press_kind;          /* +0xED: how A / B was pressed, from input_press_kind: held or tapped, which button, with a direction; bits in press_kind:: (nm_enums.h) */
    u8   meter_flags;            /* meter mode: 0x01 empty (spirit 0 for 300 frames, then 40), 0x02 SPECIAL (at 100, 600 frames, then 70), 0x04 finisher mode (a taunt while SPECIAL, spirit_update op 5: 600 frames, damage x1.2, health_eff reads health_max, then 60); 0x10 hit this frame (cleared every frame), 0x20 the hit flash: set with hit_flash_timer = 30 by wrestler_add_health modes 0 and 2 on a loss, kept by hit_flash while the timer runs (code 2026-11-02) */
    u8   weapon_flags;            /* +0xEF: the held weapon: 0x01 holding one, plus its family; see weapon_flags:: in nm_enums.h */
    u8   reversal_flags;            /* +0xF0: grapple and whip reversals: tried, passed, played; see reversal_flags:: in nm_enums.h. 0xF0 is never set */
    u8   entrant_flags;            /* +0xF1: run-ins and elimination entrants: 0x08 its ally has run in; see entrant_flags:: in nm_enums.h */
    u8   tag_place_flags;          /* +0xF2: out_of_place_timer, stand_flags_update, tag checks */
    u8   bonus_flags;         /* +0xF3: bit 0x02 has bled (state_2F_bleeding): regen every 90 frames by attrs +4, not 60 by +3 (health_regen), and spirit gains changed by attrs +5 (spirit_exchange); move_aftermath_check */
    u8   act_flags;           /* +0xF4: bits 0x0F in the air (grapple_attempt_resolve catches them); bit 0x02 (Perched) lets ai_press_focus_switch start from 0x0A */
    u8   call_flags;          /* +0xF5: 0x01 (call_flags::RefereeTaunt) the taunt 0x1B was started by the guest referee's C-left (input_c_left_held); cleared by wrestler_set_state */
    u8   stay_flags;          /* +0xF6: the guest referee's: counting a pin (0xA6) or watching a hold (0xA7); 0x05 keeps strikes and grapples off it; bits in stay_flags:: (nm_enums.h); cleared by wrestler_set_state */
    u8   cage_flags;            /* +0xF7: the cage wall: shaking or hitting a climber, hanging off it, on top; see cage_flags:: in nm_enums.h */
    u8   team_member;         /* +0xF8: which member of the slot's line-up is in now (code 2026-11-02): elimination_record moves it on after a fall (the next roster id from table 0x800BD4D0 by member; entrant_flags 0x04 at the last one); falls_left shows team_end - team_member under g_match_type 0x4000000 */
    u8   team_end;           /* +0xF9: end of the slot's line-up: one past its last team_member (the earlier slots' counts at 0x8009ED24 plus its own), set at match set-up; was team_size until 2026-12-21 */
    u8   _pad0fa[2];          /* +0xFA: alignment padding before pos; no access in the code */
    struct Vec3 pos;          /* position (x, y, z): ring_zone_of reads it; point_at_offset places a wrestler relative to the opponent's pos and facing */
    s32  tilt_x;              /* +0x108: with tilt_z the body's tilt in 1/4096 turns while on a ladder (location 0x08): model_pose_in_place passes both to model_animate, which turns them into the x and z angles of the model's rotation (code 2026-11-02) */
    s32  facing;              /* facing angle, used with pos by point_at_offset */
    s32  tilt_z;              /* +0x110: see tilt_x */
    struct Vec3 joint0;       /* +0x114: joint 0 of the list the code indexes by joint number (+0x114 + 12 x joint; point_120 is joint 1, joints[] 2-19). Joints start at 1, so it is never written */
    struct Vec3 point_120;    /* +0x120: the body's centre: wrestler_joints_update first copies model joint 1 here, then overwrites it with (model joint 1 + node 22's world point, model block +0xAFC) / 2 each frame; facing_to_opponent and opp_distance come from its own and the opponent's (RAM: 85 above pos at the start of a match) */
    struct Vec3 joints[18];   /* +0x12C: the model's world joint positions 2-19 (model block joint records, 124 bytes apart), copied by wrestler_joints_update each frame after joint 1 into point_120; airborne_fall_step takes the lowest y of point_120 and joints 0-17 (code 2026-11-02) */
    u8   _unk204[0x60];       /* +0x204: room for 8 more points after joint 19; nothing reads or writes it */
    struct Vec3 approach_pts[3]; /* +0x264: the three control points of ground_approach_plan's walk (the outer two lie beyond the start and the end: the curve runs from the midpoint of the first two to that of the last two), y = the walker's pos.y */
    struct Vec3 step_vec;     /* +0x288: the per-frame step of a run or of an area change (0xBE, leaving and coming in): run_start builds it from the run direction at walk_speed(w, 8) (the fast column doubled, 9.0-13.5) and run_step moves the wrestler by it every frame (code 2026-11-02); also set by state_BE_area_change */
    s32  _unused294;          /* +0x294: the x of a (x, y, z) turn whose y is turn_step; never read or written */
    s32  turn_step;           /* +0x298: a per-frame turn (or a direction) a state keeps: the run start (run_dir), the walk-in, the slide into a lock-up ((lockup_facing - facing) / slide_frames); state_97 too */
    s32  _unused29c;          /* +0x29C: the z of the same turn; never read or written */
    struct Vec3 dive_target;  /* +0x2A0: where a dive / aerial move aims (dive_aim: point_120 + the reach along the aim), read by aerial_step's flight (code 2026-11-03) */
    s32  saved_tilt_x;        /* +0x2AC: with saved_facing, saved_tilt_z: the double-team victim's pose at its start (0x85) */
    s32  saved_facing;        /* +0x2B0: its facing; on the attackers, where double_team_place turns them */
    s32  saved_tilt_z;        /* +0x2B4 */
    f32  opp_distance;        /* +0x2B8: distance from its point_120 to its opponent's, set every frame by wrestler_update; the strike state picks close / far moves and corner or table strikes with it */
    f32  approach_t;          /* +0x2BC: where along the approach curve the walker is (0..1; ground_approach_plan) */
    f32  approach_dt;         /* +0x2C0: the approach curve's step per frame (1 / (distance * speed factor / 6)) */
    f32  region[5];           /* +0x2C4: body-part condition, one per region (wrestler_region_condition reads it; 50 in finisher mode); apply_damage lowers each by the move's region damage and records the weakest in +0xE7 */
    f32  hold_dist;           /* +0x2D8: the whip keeps the pair this far apart (state_0B steps 0 / 4; code 2026-11-03) */
    f32  fall_vy;             /* +0x2DC: vertical speed while pose_flags 0x8000 (falling): airborne_fall_step adds it to pos.y each frame and adds fall_accel to it (code 2026-11-02) */
    f32  fall_accel;          /* +0x2E0: added to fall_vy each frame (gravity) */
    struct WrestlerAttrs *attrs;               /* +0x2E4: the slot's attribute record (A_ATTRS + 64 * slot) */
    struct AnimPlayer anim_player;   /* animation player state at +0x2E8, set by anim_player_set in wrestler_set_anim */
    u8   move_slot;           /* +0x304: slot whose move set the current move comes from (wrestler_start_move) */
    u8   _pad305;             /* +0x305: alignment padding */
    s16  move_repeat;         /* +0x306: 1, or +1 when the same move starts again */
    s16  move_num;            /* +0x308: current move number (0-547) */
    s16  move_anim;           /* +0x30A: its animation, from g_move_anims */
    s16  move_record_id;          /* +0x30C: its move-record index (not an animation), from g_move_record_ids; move_anim_offset looks it up */
    s16  move_record_id_prev;     /* +0x30E */
    struct MoveRecord *move;                /* +0x310: pointer to the current move record (36 bytes) in g_movesets; its +0x04 is a follow-up move, +0x20 flags (0x8000 -> misc_flags 0x01; 0x10, 0x80000, 0x1000000 tested by states) */
    u8   hit_by;              /* +0x314: slot (or object owner) of the last hit (object_hit_check); written only, no reader found */
    u8   _pad315;             /* +0x315: alignment padding */
    s16  hit_move_repeat;     /* +0x316: the attacker's move_repeat, copied by hit_move_copy with the rest */
    s16  hit_move_num;        /* +0x318: move number of the last hit taken (5 * type + 111 for a thrown object) */
    s16  hit_move_anim;       /* +0x31A: the attacker's move_anim */
    s16  hit_move_record_id;      /* +0x31C: the attacker's move_record_id */
    s16  hit_move_record_id_prev; /* +0x31E: the attacker's move_record_id_prev; apply_damage uses the alternate damage (+0x1B) when it equals hit_move.move_check */
    struct MoveRecord hit_move; /* +0x320: copy of the move record that hit it (hit_move_copy) */
    u32  damage_history;      /* +0x344: pointer to 30 (a, b) byte pairs; damage_history_ratio returns sum b / sum a, used by escape_time */
    struct Wall *zone_info;           /* +0x348: the arena collision segment the wrestler is against (code 2026-11-02): a quad of 4 s16 points, +0x18 the plane normal (floats), +0x24 the zone id (minus 1 becomes dir in 0xC8 / 0xCB), +0x26 / +0x28 flags (0x26: exit / direction bits, 0x28: 0x10 ring edge, 0x20 something to take with C-left (crowd weapons, the ring steps), 0x40 an edge a loose object can be picked up over, 0x100 a whip can slam a head into it (barrier, tables, ring sides from the floor, many backstage walls; not the ropes)), +0x2C the next segment; dword_8014D3B0[ring_zone] from state_01_stand, or the segment hit by move_hits_segment (which also writes +0x34C) */
    struct Wall *zone_info2;          /* +0x34C: of the two walls keep_in_bounds touched, the one faced less squarely (the same as zone_info when only one, or when move_hits_segment set them), code 2026-11-02; written only, no reader found */
    u32  bounds_override;     /* +0x350: per-state collision set for keep_in_bounds (0 = by location), zeroed by wrestler_set_state */
    struct Wall *grab_zone_info;      /* +0x354: copy of zone_info taken when a weapon grab starts (input_weapon_grab); state_8A reads the zone id at +0x24 */
};

/* Filled by wrestler_update for the slot being updated and passed to its state handler.
 * Checked in RAM 2026-11-01 (singles match, Rev 0 emulator, everything shifted by +0x1520). */
/* One joint record of a model block (124 bytes): record j of a block is at +0x7C * j, j = 1..22
 * (1-19 the skeleton joints, 20 and 21 the extra nodes on the head, 22 the one on joint 1). model_decode_frame /
 * model_decode_frame_interp write rot and pos from the animation (pos only for the parentless
 * joints 1, 2, 3, 7, 12, 14, 19; model_build_skin places the rest from the parent), model_build_skin
 * keeps the frame's rot / pos in prev_* for model_blend_prev, and model_animate fills the world
 * points from the render node's matrix (code 2026-11-02). */
struct ModelJoint {
    struct Vec3 rot;          /* +0x00: the joint's rotation, Euler angles in degrees (x, y, z) */
    struct Vec3 pos;          /* +0x0C: the joint's position in model space */
    struct Vec3 prev_rot;     /* +0x18: rot of the frame posed before (model_build_skin) */
    struct Vec3 prev_pos;     /* +0x24: pos of the frame posed before */
    struct Vec3 box_max;             /* +0x30: the largest x, y, z of the part's mesh vertices, in the node's space (model_part_bounds; vtx_bounds compares z against y's bounds, a slip in the original). wrestler_bbox takes the joint's hit radius from the box */
    struct Vec3 box_min;             /* +0x3C: the smallest x, y, z of the same vertices */
    struct Vec3 pt_a;         /* +0x48: the centre (mean) of the part's mesh vertices, in the node's space (model_part_bounds) */
    struct Vec3 pt_a_world;   /* +0x54: pt_a in world space with x mirrored: the part centres wrestler_joints_update copies as the wrestler's joint points, joint 1 the root model_animate anchors on an animation switch */
    struct Vec3 pt_b;                /* +0x60: the top of the part above its centre, in the node's space: (pt_a.x, box_max.y, pt_a.z) (model_part_bounds) */
    struct Vec3 pt_b_world;   /* +0x6C: pt_b in world space, x mirrored */
    f32  yaw;                 /* +0x78: rot.y plus the body's yaw (degrees) */
};

/* A wrestler's model block, 2852 bytes at 0x800A1130 + 2852 * slot: record 0 is the body, records
 * 1-22 the joints (struct ModelJoint). Posed by model_animate each frame (code 2026-11-02). */
struct ModelBlock {
    u8   _unused00[0xC];      /* the body's record is laid out as a ModelJoint, and only its pos and yaw are used: no access found to the rest */
    struct Vec3 translation;  /* +0x0C: where the model is drawn: (-pos.x, pos.y + the cage shake's offset for a wrestler on the cage wall, pos.z) */
    u8   _unused18[0x60];     /* as _unused00 */
    f32  yaw;                 /* +0x78: the body's yaw in degrees, -(facing + 2048) * 360 / 4096 */
    struct ModelJoint joint[22];  /* +0x7C: joint records 1-22 (joint[0] is record 1) */
};

/* A slot's animation stream, 192 bytes at 0x80069F20 + 192 * slot (anim_system_init, anim_stream_open,
 * anim_stream_fetch, anim_stream_advance, model_animate; code 2026-11-02). Keyframes (98 bytes) are
 * DMA'd from the ROM one at a time into two 128-byte heap buffers: buf[cur_buf] holds the keyframe
 * being posed, the other the next one. */
struct AnimStream {
    u8   first;               /* +0x00: 1 from anim_system_init until the slot's first model_animate: no root anchoring and no blend on the first animation */
    u8   same_anim;           /* +0x01: the animation just started is the one already streaming (a restart): no blend from the previous pose */
    u8   cur_buf;             /* +0x02: which of buf holds the current keyframe */
    u8   dma_pending;         /* +0x03: a keyframe DMA into buf[cur_buf ^ 1] has been started and not waited for */
    s16  anim;                /* +0x04: the animation streaming, -1 none */
    s16  frame;               /* +0x06: the frame posed last; -1 after an animation change */
    u32  buf[2];              /* +0x08: the two 128-byte keyframe buffers (heap addresses) */
    u32  rom_next;            /* +0x10: ROM address of the next keyframe to fetch */
    s32  bytes_left;          /* +0x14: bytes of the animation file still to fetch */
    f32  scale[16];           /* +0x18: the model's scale matrix (row-major 4 x 4), the root of the render tree */
    u8   dma_state[0x68];     /* +0x58: libultra state of the two DMAs: two OSMesgQueue (24 bytes each), two OSIoMesg (24 bytes each) and their message slots */
};

/* A display record: one drawn piece of a node, 184 bytes, from the pool at 0x80060B90 (draw_rec_alloc). A node's
 * records are chained. Typed 2026-12-24. */
struct DisplayRec {
    u32  kind;                /* +0x00: how it is drawn: 0 its node's display list, 1 vertices and a list kept here; bit 0x80 hides it */
    struct ModelNode *node;   /* +0x04: the node it belongs to */
    struct DisplayRec *next;  /* +0x08: the node's next record */
    struct Vec3 centre;       /* +0x0C: the centre of its vertices in the node's space (draw_rec_centre) */
    struct Vec3 screen;       /* +0x18: that centre projected (scene_depth_update) */
    f32  depth_bias;          /* +0x24: added to its depth for the draw order */
    f32  sort_key;            /* +0x28: the draw order, largest first (scene_nodes_sort) */
    s16  vertex_count;        /* +0x2C: how many vertices (disp_rec_set_verts) */
    s16  first_vertex;        /* +0x2E: the vertex slot they load from */
    u32  vertices;            /* +0x30: address of its vertices, 16 bytes each */
    u32  display_list;        /* +0x34: address of the display list drawn */
    u32  matrix[2][16];       /* +0x38: the node's screen matrix in the N64's fixed-point form, one a frame buffer */
};

/* A render node of the wrestler's model tree, 220 bytes; 28 per slot at 0x80091CC0 + 6160 * slot:
 * node 0 is the body (its world matrix is built by model_animate from the position, yaw and tilt
 * and the stream's scale), node j (1-22) the part on joint j. node_tree_update multiplies each
 * node's local matrix by its parent's world one (code 2026-11-02). */
struct ModelNode {
    u32  parent;              /* +0x00: the parent node's address, 0 at the root */
    u32  child;               /* +0x04: the first child's address, 0 none */
    u32  next;                /* +0x08: the next sibling's address, 0 none */
    u32  vertices;            /* +0x0C: address of the part's vertices, 16 bytes each (vtx_bounds) */
    u32  display_list;        /* +0x10: address of the node's display list (node_attach_display) */
    struct DisplayRec *display;             /* +0x14: address of the node's display record, whose first word's bit 0x80 hides it (node_attach_display) */
    u8   draw_mode;           /* +0x18: 0x80 hidden, else 0-5 how it is drawn (node_init, node_draw_mode_pick) */
    u8   overlay;             /* +0x19: 1 for full-screen and HUD nodes (hud_node_build, fade_quad_build): no tint, and sorted by depth_bias alone (scene_depth_update) */
    u8   light;               /* +0x1A: lighting: 0 none, else lit per vertex (node_tree_light); the low 4 bits pick the tint colours (node_light_set) */
    s8   vertex_count;        /* +0x1B: how many vertices (vtx_bounds) */
    f32  local[16];           /* +0x1C: the node's matrix in its parent's space (model_build_skin's skin matrix for a joint) */
    f32  world[16];           /* +0x5C: local x the parent's world (node_tree_update); for the root a copy of its own world matrix */
    f32  screen[16];          /* +0x9C: world x the camera's view-projection (scene_depth_update); the backdrop's node, never projected, keeps a word in +0xB0 */
};

/* g_objects (0x8016AE10): weapons and props, 180 bytes each, 7 records (0-6) seen in use.
 * Read in RAM 2026-11-01: a thrown stop sign (type 17) lying on the floor, a crowd weapon (type 5)
 * in P1's hand; the ring steps use records 4 and 5. */
struct Object {
    s32  type;                /* weapon type (crowd types from g_crowd_weapon_types; 17 = stop sign); -1 unused */
    s32  type2;               /* current form of the object; 25 is a standing ladder (input_ladder_climb); state_8A copies type into it */
    s32  holder;              /* slot holding it, -1 when loose */
    s32  owner;               /* slot that last held / threw it (object hit code uses its record) */
    s32  last_hit;            /* slot (or 100 + object) it last hit, -1 none */
    s32  climber0;            /* +0x14: slot climbing side 0 of a ladder (type2 25), -1 free */
    s32  climber1;            /* +0x18: slot climbing side 1, -1 free */
    s32  state_frames;        /* +0x1C: frames since a ladder was set up (it topples on frame 23 unless its owner is still setting it up), or frames a landed object has been spinning down (objects_update) */
    u16  flags;               /* 0 once picked up; 0x01 / 0x02 the object a move throws (object_spawn_for_move), 0x04 lying loose (RAM), 0x08 flying, 0x80 can hit while flying, 0x100 a standing ladder, 0x400 landed, 0x800 landing, 0x4000 falling (tested by block and 0xB8), 0x10 dropped (weapon_release 0, a thrown one that hit another object, a toppled ladder flying loose), 0x20 tossed aside (weapon_release 1, a failed catch; also the hanging prize), 0x8000 the ladder's legs are open (ladder_object_update) */
    u8   _pad22[2];           /* alignment padding */
    s32  shake_frames;        /* +0x24: frames of ladder shaking left (flags 0x2000) */
    struct Vec3 base;                /* +0x28: the resting position a ladder shakes about, or the foot it topples round (object_set_motion copies pos into it) */
    s32  base_angles[4];      /* +0x34: the angles at that moment, copied from +0x50 on; no reader found */
    struct Vec3 pos;          /* +0x44 world position */
    s32  tilt_z;              /* +0x50: tilt about one level axis (4096 a turn); a wrestler on a ladder takes its tilt_z from it (ladder_pose) */
    s32  tilt_x;              /* +0x54: tilt about the other; a wrestler on a ladder takes its tilt_x from it */
    s32  roll;                /* +0x58: added to yaw for a ladder's facing; settles to flat on a landed object (objects_update) */
    s32  yaw;                 /* +0x5C: the way it faces, turned by yaw_spin each frame; the heading of an object a move throws */
    struct Vec3 velocity;            /* +0x60: movement a frame */
    s32  spin[3];             /* +0x6C: what a toppling ladder adds to tilt_z, tilt_x and roll each frame (ladder_object_update) */
    s32  yaw_spin;            /* +0x78: added to yaw each frame while flying */
    struct Vec3 accel;               /* +0x7C: added to velocity each frame: gravity in y, drag in x and z */
    s32  spin_accel[3];       /* +0x88: added to spin each frame (a sixth of it, object_set_motion) */
    s32  yaw_spin_accel;      /* +0x94: added to yaw_spin each frame; only ever set to 0 */
    f32  throw_speed;         /* +0x98: speed along yaw of an object a move throws (flags 0x03, object_spawn_for_move) */
    f32  throw_accel;         /* +0x9C: added to throw_speed each frame */
    f32  throw_rise;          /* +0xA0: its speed upward */
    f32  throw_rise_accel;    /* +0xA4: added to throw_rise each frame */
    struct Vec3 release_pos;  /* +0xA8: where it came loose (weapon_release: the wrestler's point_120; a thrown one that hit an object: its pos; a toppled ladder: 90 above its pos); object_fly tests walls from here while flags 0x30; was prev_pos until 2026-12-21 */
};

/* Controller state as pads_read (0x80005818) leaves it, 0x8009EDA0 + 12 * controller port; the
 * code reads it from 0x8009EDA4 (held). Code 2026-11-02. */
struct Pad {
    u8   status_ptr[4];       /* address of the port's libultra OSContStatus, big-endian (pads_init) */
    u16  held;                /* +0x04: buttons down (N64 bit order) */
    u16  pressed;             /* +0x06: down now, up last read */
    u16  released;            /* +0x08: up now, down last read */
    s8   stick_x;             /* +0x0A */
    s8   stick_y;             /* +0x0B */
};

/* Per-slot input block, 0x80159518 + 56 * slot (code 2026-11-02: wrestler_tick fills the entry at
 * +0x28 from the slot's pad through input_remap, or from the AI block for a CPU slot; then
 * input_history_push shifts the histories and fills +0x00 / +0x14 / +0x32-+0x36). WrestlerCtx
 * copies the entry from +0x28. */
struct InputSlot {
    u16  held_hist[10];       /* +0x00: held buttons, this frame first, then the 9 frames before */
    u16  pressed_hist[10];    /* +0x14: newly pressed buttons, same order (input_press_kind does not read it) */
    u16  held;                /* +0x28: the entry: buttons held this frame (after input_remap) */
    u16  pressed;             /* +0x2A: newly pressed this frame */
    s16  stick_x;             /* +0x2C: control stick (from the pad's s8, or the AI block) */
    s16  stick_y;             /* +0x2E */
    u8   stick_pushed;        /* +0x30: 1 when |stick_x| or |stick_y| is past 40 (wrestler_tick) */
    u8   _pad31;
    u16  held2;               /* +0x32: held this frame or the frame before (WrestlerCtx.held2) */
    u16  pressed2;            /* +0x34: pressed this frame or the frame before (WrestlerCtx.pressed2) */
    u16  held_prev;           /* +0x36: held the frame before (WrestlerCtx.held_prev) */
};

/* The input entries copied into WrestlerCtx sit at 0x80159540 + 56 * slot, the tail of a 56-byte
 * per-slot block at 0x80159518 whose first 20 u16 are a button history (input_press_kind reads it
 * to tell taps from holds); see struct InputSlot. */
struct WrestlerCtx {
    s32 slot;                 /* the slot being updated (0-3) */
    s32 slot_a;               /* copy of the record's +0x08: the opponent it is working on (tag: the other team's legal man) */
    s32 slot_b;               /* copy of +0x0C: the tag partner (its own slot in singles) */
    s32  slot_c;              /* copy of +0x00, pair_other: the wrestler it is paired with in a move */
    s32  slot_d;              /* copy of +0x04, third_slot: the other man of a three-man move */
    s32 stick_pushed;              /* input entry +0x08 (a byte): 1 when the control stick (the taunt control: AI mode 50 pushes it to 80) is pushed past 40 on either axis (stick_x / stick_y, set in wrestler_tick's input copy, code 2026-11-02); state_01_stand clears it; the down / pin states wait while it is set */
    s32 stick_x;             /* input entry +0x04: control stick x (|x| > 40 sets stick_pushed) */
    s32 stick_y;             /* input entry +0x06: control stick y */
    u16 buttons;              /* input entry +0x00: buttons held (N64 bit order, B = 0x4000) */
    u16 pressed;              /* input entry +0x02: buttons newly pressed; handlers test A|B|L|R (0xC030), A (0x8000), R (0x10) */
    u16  held2;               /* input entry +0x0A: buttons held this frame or the frame before (InputSlot.held2) */
    u16 pressed2;                /* input entry +0x0C: newly pressed this frame or the frame before (InputSlot.pressed2); grapple code tests A / B (0xC000) in it: either for a move, both for a finisher */
    u16 held_prev;                /* input entry +0x0E: buttons held the frame before (InputSlot.held_prev) */
    u16 _pad2a;
    struct Wrestler *self;                 /* pointer to this slot's g_wrestlers record */
    struct Wrestler *rec_a;                /* records of slot_a .. slot_d, in the same order */
    struct Wrestler *rec_b;
    struct Wrestler *rec_c;
    struct Wrestler *rec_d;
};

/* One entry of a CPU move list (A_AI_LIST_A .. D, A_AI_LIST_FLOOR_A / B: per slot, filled at the match
   start from the move set's pairs and picked by ai_list_pick_*). */
struct AiListEntry {
    s16  move;                /* +0x00: move number */
    u8   fav;                 /* +0x02: nonzero for one of the wrestler's favourites */
    u8   _pad03;
};

/* One kind of move, filled in by move_metrics_measure (A_AI_MOVE_REACH, 17 a slot; kinds 15 and 16 are not measured). */
struct AiMoveReach {
    f32  reach;               /* +0x00: how far the move reaches */
    s16  frames;              /* +0x04: the animation's frames to the hit */
    s16  count;               /* +0x06: times used, balanced by ai_pick_strike_move */
};

/* A mesh part, 52 bytes: one body part or piece of scenery as loaded (mesh_part_load, mesh_part_alloc). A sprite's
 * record is the same size but uses +0x08 to +0x0C for its size. Typed 2026-12-24. */
struct MeshPart {
    u8   used;                /* +0x00: 1 once loaded */
    s8   tri_count;           /* +0x01: triangles */
    s8   vertex_count;        /* +0x02: vertices */
    s8   first_vertex;        /* +0x03: copied to DisplayRec.first_vertex */
    s8   seam_split;          /* +0x04: at a joint's seam, how many vertices stay with the first node (mesh_split_seam) */
    s8   seam_count;          /* +0x05: how many belong to the next one */
    u8   light;               /* +0x06: copied to ModelNode.light (0x80 or 0) */
    u8   _pad07;              /* +0x07: not used */
    s16  tex_width;           /* +0x08: sprites: texture width */
    s16  tex_height;          /* +0x0A: sprites: texture height */
    s32  tex_bytes;           /* +0x0C: sprites: bytes allocated for the texture (texture_load) */
    u32  block;               /* +0x10: address of the block holding the next three when they were allocated together */
    u32  vertices;            /* +0x14: address of its vertices */
    u32  material_list;       /* +0x18: address of its material commands, which branch to triangle_list */
    u32  triangle_list;       /* +0x1C: address of its triangle commands (mesh_tris_build) */
    u32  texture;             /* +0x20: address of its texture file */
    u32  palette;             /* +0x24: address of its palette */
    struct DisplayRec *seam_rec; /* +0x28: the seam's record on the first node (mesh_split_seam) */
    struct DisplayRec *seam_rec_b; /* +0x2C: its record on the next one */
    u32  pool;                /* +0x30: the pool the buffers came from, 0 the heap (then they are freed) */
};

/* The drawn model of a loose object, 140 bytes, 7 of them (A_OBJ_MODELS). Typed 2026-12-24. */
struct ObjectModel {
    u8   posed;               /* +0x00: cleared when the object changes form (object_model_update) */
    s8   probe_count;         /* +0x01: how many of probes the form uses (A_OBJ_PROBES) */
    s8   holder;              /* +0x02: the slot holding it, -1 loose */
    s8   type;                /* +0x03: the form it is drawn as, -1 none */
    struct Vec3 pos;          /* +0x04: its place in the hand, or in the arena when loose (x negated) */
    s32  angles[4];           /* +0x10: its angles, 4096 a turn */
    struct Vec3 hand_point;   /* +0x20: where the hand holds it, taken as pos on release */
    f32  probes[8][3];        /* +0x2C: the points tested for contact (object_contact_faces, weapon_mid_point) */
};

/* A CPU wrestler's state, 176 bytes a slot (g_ai_blocks 0x801596C0; A_AI_BLOCK points at the one being updated),
 * cleared by ai_state_init. nm_ai.cpp's AI_* offsets are taken from this struct. Typed 2026-12-24. */
struct AiBlock {
    s32  mode;                /* +0x00: the mode (index into g_ai_modes) */
    s32  step;                /* +0x04: the mode's step */
    s32  sub_step;            /* +0x08: the step within a step (ai_go_outside_steps); zeroed with step */
    u16  held;                /* +0x0C: buttons held this frame, copied into the slot's input */
    u16  pressed;             /* +0x0E: buttons pressed this frame */
    u16  pending;             /* +0x10: the buttons a mode will press next (or hold) */
    s8   stick_x;             /* +0x12: the control stick */
    s8   stick_y;             /* +0x13 */
    s8   stick_pending;       /* +0x14: the stick y a mode will push (ai_lockup_special: 80 for a special) */
    u8   _pad15[3];           /* alignment padding */
    s32  mode_timer;          /* +0x18: a mode's own timer */
    s32  level;               /* +0x1C: CPU level */
    s32  skill;               /* +0x20: skill 10-990 (ai_perceive's accuracy) */
    s32  sit_self;            /* +0x24: its own situation (ai_situation) */
    f32  regions[5];          /* +0x28: its own body regions, perceived */
    s16  health;              /* +0x3C: its own health, perceived */
    s16  spirit;              /* +0x3E: its own spirit, perceived */
    s16  quad_self;           /* +0x40: its own ring quarter (ring_quadrant) */
    s16  zone_self;           /* +0x42: its own ring zone (ring_zone_of) */
    s16  last_state;          /* +0x44: its own state last seen by ai_choose_mode's focus count */
    u8   _pad46[2];           /* alignment padding */
    s32  sit_opp;             /* +0x48: the opponent's situation */
    s16  opp_health;          /* +0x4C: the opponent's health, perceived */
    s16  opp_spirit;          /* +0x4E: the opponent's spirit, perceived */
    s16  opp_down;            /* +0x50: how long the opponent will stay down, perceived */
    s16  quad_opp;            /* +0x52: the opponent's ring quarter */
    s16  zone_opp;            /* +0x54: the opponent's ring zone */
    s16  opp_state;           /* +0x56: the opponent's state when the mode was set */
    s32  apron_time;          /* +0x58: frames the legal man has been on the apron */
    s16  run_time;            /* +0x5C: frames running without a target */
    s16  focus_count;         /* +0x5E: hurt states left before a following wrestler re-focuses (0-7) */
    f32  dist_p;              /* +0x60: the distance to the opponent, perceived */
    s32  angle;               /* +0x64: the angle to the opponent (point_120 to point_120) */
    f32  dist;                /* +0x68: the distance to the opponent */
    f32  corners[4];          /* +0x6C: distances to the four ring corners */
    f32  body_dist;           /* +0x7C: the distance to the opponent's body (as if lying) + 90 */
    u8   flags;               /* +0x80: 0x01 / 0x02 mode flags, 0x10 both can evade a whip, 0x20 an illegal man in tag, 0x40 over-the-top rules */
    u8   _pad81;              /* alignment padding */
    u16  where;               /* +0x82: the where-class, both wrestlers' places */
    u16  target_bits;         /* +0x84: how its finisher is done, from the finisher's class (ai_finisher_class, table 0x80145924) */
    s16  return_mode;         /* +0x86: the mode to come back to after a detour */
    struct MoveRecord *moveset; /* +0x88: the slot's move set (g_movesets + 19728 * slot) */
    struct AiMoveReach *reaches; /* +0x8C: the slot's 17 measured moves (A_AI_MOVE_REACH) */
    f32  height_diff;         /* +0x90: the height between the two wrestlers' point_120, perceived */
    s8   joints[6];           /* +0x94: the joints a dive will reach, which mode 47 blocks */
    s16  joint_count;         /* +0x9A: how many */
    s32  mode_value;          /* +0x9C: a mode's own number: a side, direction or d-pad mask, or whether it is walking round a wall (mode 39) */
    f32  mode_dist;           /* +0xA0: a mode's own float: the reach of the move it runs in with, or a frame count (ladder modes) */
    struct Vec3 tag_spot;     /* +0xA4: where on the apron to walk to for the tag (mode 118) */
};
