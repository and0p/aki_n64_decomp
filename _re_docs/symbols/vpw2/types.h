/*
 * Virtual Pro Wrestling 2: Oudou Keishou (Japan) - structures recovered from the original game.
 *
 * Reverse-engineering reference only, not the port's own types. Pointers are 32-bit on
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

/* One wrestler, 788 (0x314) bytes; g_wrestlers[4] at 0x8016C450 (No Mercy's is 0x358 bytes). The
 * order is not No Mercy's: the slot and the animation and state words come first here. */
struct Wrestler {
    s16  slot;                   /* +0x00: No Mercy's slot (+0x9E there); 61 of 61 votes */
    u8   _unk02[0x2];
    s32  pair_other;             /* +0x04: No Mercy's pair_other (+0x0 there); 5 of 5 votes */
    s32  slot_d;                 /* +0x08: No Mercy's slot_d (+0x4 there); 5 of 5 votes */
    s32  opponent;               /* +0x0C: No Mercy's opponent (+0x8 there); 17 of 17 votes */
    s32  partner;                /* +0x10: No Mercy's partner (+0xC there); 6 of 6 votes */
    s32  runner_slot;            /* +0x14: No Mercy's runner_slot (+0x10 there); 6 of 6 votes */
    u8   _unk18[0x2];
    s16  anim_frames_left;       /* +0x1A: No Mercy's anim_frames_left (+0xA2 there); 67 of 67 votes */
    s16  anim_frame;             /* +0x1C: No Mercy's anim_frame (+0xA4 there); 17 of 17 votes */
    s16  anim_id;                /* +0x1E: No Mercy's anim_id (+0xA6 there); 41 of 41 votes */
    s16  state;                  /* +0x20: No Mercy's state (+0x14 there) (s32 there); 44 of 44 votes */
    s16  state_step;             /* +0x22: No Mercy's state_step (+0x18 there) (s32 there); 376 of 377 votes */
    u8   _unk24[0x2];
    s16  health;                 /* +0x26: No Mercy's health (+0xAA there); 9 of 9 votes */
    u8   _unk28[0x2];
    s16  spirit;                 /* +0x2A: No Mercy's spirit (+0xAE there); 6 of 7 votes */
    s16  spirit_timer;           /* +0x2C: No Mercy's spirit_timer (+0xB0 there); 2 of 2 votes */
    u16  count_timer;            /* +0x2E: No Mercy's count_timer (+0xB2 there); 51 of 51 votes */
    s16  escape;                 /* +0x30: No Mercy's escape (+0xB4 there); 40 of 40 votes */
    s16  rebound_count;          /* +0x32: No Mercy's rebound_count (+0xB6 there); 2 of 2 votes */
    s16  run_timer;              /* +0x34: No Mercy's run_timer (+0xB8 there); 2 of 2 votes */
    u8   _unk36[0x2];
    s16  run_counter;            /* +0x38: No Mercy's run_counter (+0xBC there); 7 of 7 votes */
    s16  finisher_heat;          /* +0x3A: No Mercy's finisher_heat (+0xBE there); 2 of 2 votes */
    s16  hit_flash_timer;        /* +0x3C: No Mercy's hit_flash_timer (+0xC0 there); 4 of 4 votes */
    u8   _unk3E[0x2];
    u32  pickup_anims;           /* +0x40: No Mercy's pickup_anims (+0xC4 there); 11 of 11 votes */
    s16  regen_timer;            /* +0x44: No Mercy's regen_timer (+0xC8 there); 4 of 4 votes */
    u8   _unk46[0x2];
    u32  strike_flags;           /* +0x48: No Mercy's strike_flags (+0x70 there); 6 of 6 votes */
    u32  hit_flags;              /* +0x4C: No Mercy's hit_flags (+0x74 there); 30 of 30 votes */
    u32  flags78;                /* +0x50: No Mercy's flags78 (+0x78 there); 100 of 102 votes */
    u32  counter_bits;           /* +0x54: No Mercy's counter_bits (+0x7C there); 7 of 7 votes */
    u16  state_counter;          /* +0x58: No Mercy's state_counter (+0x84 there); 64 of 68 votes. Used as flag bits in the running states (0x02 leapfrog / run dodge; 0x200 set on a striker whose blow was dodged, where No Mercy sets flags8e 0x40), and state_04_run_rebound reads +0x58 and flags86 as one 32-bit word (pilot port, 2026-11-27) */
    u16  flags86;                /* +0x5A: No Mercy's flags86 (+0x86 there); 34 of 34 votes */
    u16  flags5c;               /* +0x5C: No Mercy's location (+0x82 there, 160 of 162 votes) and most of its flags80 (+0x80 there, 97 of 117; the other 17 land on the byte at +0x72). One word here; the bit values are not No Mercy's (before the bell, bit 0x10 here picks the idle No Mercy picks with location 2). Read masks from this game's code. */
    u16  flags88;                /* +0x5E: No Mercy's flags88 (+0x88 there); 20 of 20 votes */
    u16  flags8a;                /* +0x60: No Mercy's flags8a (+0x8A there); 133 of 134 votes */
    u16  flags8c;                /* +0x62: No Mercy's flags8c (+0x8C there); 28 of 29 votes */
    u8   _unk64[0x4];
    u16  end_flags;              /* +0x68: No Mercy's end_flags (+0x94 there); 24 of 24 votes */
    u8   flags_e9;               /* +0x6A: No Mercy's flags_e9 (+0xE9 there); 42 of 43 votes */
    u8   flags_ea;               /* +0x6B: No Mercy's flags_ea (+0xEA there); 15 of 15 votes */
    u8   ground_side;            /* +0x6C: No Mercy's ground_side (+0xEB there); 14 of 14 votes */
    u8   frame_flags;            /* +0x6D: No Mercy's frame_flags (+0xEC there); 19 of 19 votes */
    u8   press_kind;             /* +0x6E: No Mercy's press_kind (+0xED there); 8 of 8 votes */
    u8   flags_ee;               /* +0x6F: No Mercy's flags_ee (+0xEE there); 27 of 27 votes */
    u8   flags_ef;               /* +0x70: ? No Mercy's flags_ef (+0xEF there; 3 of 6 votes): bit 0 holding a weapon (state_33_settle tests it where No Mercy tests flags_ef 0x01; the weapon drop 0x801509CC clears bits 0-1). From the pilot port, 2026-11-27 */
    u8   flags_f0;               /* +0x71: No Mercy's flags_f0 (+0xF0 there); 36 of 36 votes */
    u8   _unk72[0x1];
    u8   flags_f1;               /* +0x73: No Mercy's flags_f1 (+0xF1 there); 5 of 5 votes */
    u8   idle_flags;             /* +0x74: No Mercy's idle_flags (+0xF2 there); 5 of 5 votes */
    u8   bonus_flags;            /* +0x75: No Mercy's bonus_flags (+0xF3 there); 2 of 2 votes */
    u8   act_flags;              /* +0x76: No Mercy's act_flags (+0xF4 there); 8 of 8 votes */
    u8   end_pose;               /* +0x77: No Mercy's end_pose (+0xE2 there); 10 of 10 votes */
    u8   hits_taken;             /* +0x78: No Mercy's hits_taken (+0xE3 there); 3 of 3 votes */
    u8   fall_chance;            /* +0x79: No Mercy's fall_chance (+0xE4 there); 8 of 8 votes */
    u8   _unk7A[0x2];
    u8   weakest_region;         /* +0x7C: No Mercy's weakest_region (+0xE7 there); 4 of 4 votes */
    u8   _unk7D[0x5];
    s16  ring_zone;              /* +0x82: No Mercy's ring_zone (+0x60 there) (s32 there); 23 of 23 votes */
    s16  dir;                    /* +0x84: No Mercy's dir (+0xCC there); 75 of 75 votes */
    s16  down_count;             /* +0x86: No Mercy's down_count (+0xCE there); 3 of 3 votes */
    u16  aux_timer;              /* +0x88: No Mercy's aux_timer (+0xD0 there); 18 of 19 votes */
    s16  slide_frames;           /* +0x8A: No Mercy's slide_frames (+0xD2 there); 4 of 4 votes */
    u8   _unk8C[0x2];
    s16  move_link;              /* +0x8E: No Mercy's move_link (+0xD6 there); 2 of 2 votes */
    u8   _unk90[0x4];
    s16  tag_state;              /* +0x94: No Mercy's tag_state (+0xDC there); 3 of 3 votes */
    u8   _unk96[0x6];
    s32  run_dir_copy;           /* +0x9C: No Mercy's run_dir_copy (+0x28 there); 2 of 2 votes */
    s32  lockup_facing;          /* +0xA0: No Mercy's lockup_facing (+0x2C there); 39 of 40 votes */
    s32  dpad_held;              /* +0xA4: No Mercy's dpad_held (+0x98 there) (u16 there); 4 of 4 votes */
    struct Vec3 pos;             /* +0xA8: No Mercy's pos (+0xFC there); 29 of 30 votes */
    s32  facing;                 /* +0xB4: No Mercy's facing (+0x10C there); 133 of 133 votes */
    u8   _unkB8[0x10];
    struct Vec3 point_120;       /* +0xC8: No Mercy's point_120 (+0x120 there); 20 of 20 votes */
    u8   _unkD4[0x178];
    struct Vec4 approach_pts[3]; /* +0x24C: No Mercy's approach_pts (+0x264 there; 4 of 4 votes), but 16 bytes a point here, not 12: ground_approach_plan writes them at +0x24C / +0x25C / +0x26C (audit of batch 2, 2026-11-27) */
    struct Vec3 step_vec;        /* +0x27C: No Mercy's step_vec (+0x288 there); 20 of 20 votes */
    s32  turn_step;              /* +0x288: No Mercy's turn_step (+0x298 there); 27 of 27 votes */
    struct Vec3 dive_target;     /* +0x28C: No Mercy's dive_target (+0x2A0 there); 7 of 7 votes */
    s32  saved_facing;           /* +0x298: No Mercy's saved_facing (+0x2B0 there); 3 of 3 votes */
    u8   _unk29C[0x1C];
    u8   partner_flags80;        /* +0x2B8: No Mercy's partner_flags80 (+0x96 there) (u16 there); 5 of 5 votes */
    u8   _unk2B9[0x1];
    u16  state_flags;            /* +0x2BA: No Mercy's state_flags (+0x9C there); 141 of 142 votes */
    s32  pair_slot;              /* +0x2BC: No Mercy's pair_slot (+0x30 there); 4 of 4 votes */
    u8   _unk2C0[0x4];
    u32  attrs;                  /* +0x2C4: No Mercy's attrs (+0x2E4 there); 28 of 28 votes */
    u8 anim_player[28];          /* +0x2C8: No Mercy's anim_player (+0x2E8 there); 2 of 2 votes */
    u8   move_slot;              /* +0x2E4: No Mercy's move_slot (+0x304 there); 4 of 4 votes */
    u8   _unk2E5[0x3];
    s16  move_num;               /* +0x2E8: No Mercy's move_num (+0x308 there); 25 of 25 votes */
    u8   _unk2EA[0x6];
    u32  move;                   /* +0x2F0: No Mercy's move (+0x310 there); 37 of 38 votes */
    u8   _unk2F4[0x4];
    u32  damage_history;         /* +0x2F8: No Mercy's damage_history (+0x344 there); 3 of 3 votes */
    u8   _unk2FC[0x8];
    s32  dive_hit;               /* +0x304: No Mercy's dive_hit (+0x50 there); 6 of 6 votes */
    u8   _unk308[0xC];
};

/* The context a state handler is called with (No Mercy's WrestlerCtx, 16 bytes longer here: the
 * record pointers start at +0x3C, not +0x2C). */
struct WrestlerCtx {
    s32  slot;                   /* +0x00: No Mercy's slot (+0x0 there); 59 of 59 votes */
    s32  slot_a;                 /* +0x04: No Mercy's slot_a (+0x4 there); 6 of 6 votes */
    u8   _unk08[0xC];
    s32  in_byte;                /* +0x14: No Mercy's in_byte (+0x14 there); 19 of 19 votes */
    u8   _unk18[0x4];
    s32  in_s16_b;               /* +0x1C: No Mercy's in_s16_b (+0x1C there); 2 of 2 votes */
    u16  buttons;                /* +0x20: No Mercy's buttons (+0x20 there); 43 of 44 votes */
    u16  pressed;                /* +0x22: No Mercy's pressed (+0x22 there); 37 of 37 votes */
    u16  in_0a;                  /* +0x24: No Mercy's in_0a (+0x24 there); 2 of 2 votes */
    u8   _unk26[0xA];
    f32  opp_distance;           /* +0x30: the distance to the opponent: state_03_run compares it with 120.0 where No Mercy reads the wrestler record's opp_distance. From the pilot port, 2026-11-27 */
    u8   _unk34[0x4];
    s32  facing_to_opponent;     /* +0x38: the angle to the opponent: state_03_run's dodge test, where No Mercy reads the wrestler record's facing_to_opponent. From the pilot port, 2026-11-27 */
    struct Wrestler *self;                 /* +0x3C: No Mercy's self (+0x2C there); 916 of 917 votes */
    struct Wrestler *rec_a;                 /* +0x40: No Mercy's rec_a (+0x30 there); 249 of 249 votes */
    struct Wrestler *rec_b;      /* +0x44: ? No Mercy's rec_b by its place (+0x34 there); 1 vote */
    struct Wrestler *rec_c;                 /* +0x48: No Mercy's rec_c (+0x38 there); 7 of 7 votes */
    struct Wrestler *rec_d;                 /* +0x4C: No Mercy's rec_d (+0x3C there); 3 of 3 votes */
};
