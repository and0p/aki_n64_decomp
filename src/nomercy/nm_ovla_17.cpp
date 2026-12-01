// ovl_a 0x800EBB68-0x800ECEF0 (shared menu / mode code, first overlay slot): the Championship mode's path map (8
// paths of up to 10 levels of nodes, the per-node bits, % complete, the map's scroll) and the set-up of a node's
// entrants (roster records / match slots, attire bank, CPU level, pad, carried-over condition records). Static port
// from the asm (ovl_c IDA build), not yet run against a recording.
#include "nm_ovla_17.h"
#include "nm_libultra.h"

namespace nm {

namespace {

enum : u32 {
    // main segment: the Championship state (runtime data; zero in the image)
    A_PATH = 0x80097ED1,          // u8: the current path (0-7; 0-6 are the seven title paths, 7 a short linear one)
    A_NODE = 0x80097ED4,          // u16: the current node (1-333; ovla_800ED130 sets it with A_NODE_DESC)
    A_STEP = 0x80097ED6,          // s16: the Championship screen's step (champ_step_set)
    A_CODES = 0x80097EEC,         // u16[4]: wrestler codes (id & 0xFFF): [0] the player, [1] the partner,
                                  //   [2] 0x80097EF0 and [3] 0x80097EF2 (a guess: the title holder(s))
    A_PARTNER = 0x80097EEE,       // u16: A_CODES[1]
    A_HOLDER = 0x80097EF0,        // u16: A_CODES[2] (a guess: the title holder)
    A_HOLDER2 = 0x80097EF2,       // u16: A_CODES[3] (set with A_HOLDER on paths 1 and 6: a second holder)
    A_HOLDER_PREV = 0x80097EF4,   // u16: A_HOLDER before the last champ_holder_set
    A_BANKS = 0x80097EFC,         // u8[4]: the attire bank (0-3) of each A_CODES entry
    A_HOLDER_BANK = 0x80097EFE,   // u8: A_BANKS[2]
    A_HOLDER2_BANK = 0x80097EFF,  // u8: A_BANKS[3]
    A_HOLDER_BANK_PREV = 0x80097F00, // u8: A_HOLDER_BANK before the last champ_holder_set
    A_PLAYER_REC = 0x80097F04,    // u8[2][8]: the player's (+0) and partner's (+8) carried-over condition records
    A_NODE_DESC = 0x80097F14,     // u32: the current node's 18-byte descriptor (0x800F8FA4 + 18 * node)
    A_TEAMS = 0x80097F18,         // 10 x 10-byte teams: u16 codes[4], u8 kind (+8), u8 variant (+9)
    A_NODE_BITS = 0x80097F86,     // u8[]: one bit per node (bit n & 7 of byte n >> 3; set by champ_node_bit_set)
    A_RESULTS = 0x80097FB8,       // u8[4][8]: each slot's condition record (health, five regions, bonus, weakest region)
    A_SLOT_LEVEL = 0x8009ED10,    // s16[4]: each slot's CPU level
    A_SLOT_NAME = 0x800A4038,     // s32[4]: each slot's name id (-1 / 0 empty)
    A_SLOT_PADS_IN = 0x800A6028,      // s32[4]: the pad driving each slot (0 = CPU)
    A_SLOT_BANK = 0x800A8958,     // s32[4]: each slot's name / attire bank
    A_ROSTER_BANK = 0x800A9358,   // u8[101]: each roster record's bank
    A_CATEGORY = 0x800A957C,      // u32: the match category word (match_rules.md)
    A_ROSTER_LEVEL = 0x800A98E0,  // u8[101]: each roster record's CPU level
    A_ROSTER_ID = 0x800BD4D0,     // u16[101]: each roster record's name id (the first four are the match slots)
    // ovl_a data
    A_HEALTH_PRESETS = 0x800F8BC4, // u8[8]: 255, 60, 64, 100, 128, 150, 180, 200 (condition byte 0 by word bits 8-11)
    A_REGION_PRESETS = 0x800F8BCC, // u8[8]: 50, 25, 30, 40, 45, 0, 0, 0 (condition bytes 1-5 by word bits 12-15)
    A_TRIOS = 0x800F8BD4,         // 6-byte records: three wrestler codes (champ_trio_pick)
    A_PAIRS = 0x800F8C04,         // 4-byte records {u16 key, u16 code}, key 0 ends (champ_pair_lookup)
    A_POOLS = 0x800F8D84,         // u32[16]: pointers to 0-terminated code lists; only 0-4 are pointers (5-15 are data)
    A_PATH_UNLOCK = 0x800F8DBC,   // u8[8]: each path's unlock flag (168-174 for paths 0-6, 0 for path 7)
    A_PATH_LEVELS = 0x800F8E94,   // 8 x 28 bytes: u16 first node of levels 0-9, then the end (+20), then 3 more u16
    A_STEP_PANELS = 0x800F8F70,   // 6-byte records {u16 step, u16 panel a, u16 panel b}, step 12 ends
    A_NODES = 0x800F8FA4,         // 18-byte node descriptors: +2 node, +8 u16 link index, +10 word?, +11 u8 CPU level,
                                  //   +16 u16 flags (bit 0x1: keep the condition records)
    A_LINKS = 0x800FA720,         // 8-byte links: u8 more (+0, non-zero: the next record belongs to the node too),
                                  //   u16 target node (+4; 0 / 0xFFFF none)
    A_ENTRIES = 0x800FBE68,       // 12-byte entrant entries: u16 candidates[5] (+0), u16 preset word (+10)
    A_SEL_INIT = 0x80103660,      // s32[4]: zeros (the initial member selection of champ_team_member)
    A_TEAM_CASES = 0x80103670,    // u32[20]: champ_team_member's jump table (by team kind)
    // ovl_a bss: the path map
    A_MAP_LEVEL_START = 0x80104CF0, // u8[10]: each level's first cell in A_MAP_CELLS
    A_MAP_MAX_ROWS = 0x80105530,  // u8: the most nodes in one level
    A_SCROLL_ROW_SPD = 0x801056C8, // u16: the row scroll's step (grows by 1 a frame while moving)
    A_MAP_LEVELS = 0x801059F0,    // u8: how many levels have nodes
    A_SCROLL_LEVEL_SPD = 0x80105A20, // u16: the level scroll's step
    A_SCROLL_ROW_TGT = 0x80105B58, // s16: the row scroll's target (16 per half row)
    A_SCROLL_LEVEL_TGT = 0x80106144, // s16: the level scroll's target (32 per level)
    A_MAP_CELLS = 0x80106160,     // u8[256]: per level, its links as (row << 4) | next-level row, then 255
    A_MAP_ROWS = 0x80106374,      // u8[10]: nodes in each level
    A_SCROLL_ROW_CUR = 0x80106434, // s16: the row scroll now
    A_SCROLL_LEVEL_CUR = 0x801064D8, // s16: the level scroll now
    A_PAD_HELD = 0x8010663C,      // u16: menu pad buttons held (0x8 C-up, 0x4 C-down, 0x2 C-left, 0x1 C-right)
    // ovl_c bss
    A_SCREEN = 0x80159F68,        // the Championship screen record: +4 s16, +10 s16 button mode, +20 u32 panel block
    // Stand-ins for the original's stack buffers (the callees take N64 addresses); the host picks these. Not
    // overlapping the other stand-ins (0x807FF000..+0x110 nm_match, 0x807FF600.. nm_ovla_10, 0x807FFC00, 0x807FFE00).
    A_STK_REC = 0x807FF480,       // champ_condition_records sp+16: an 8-byte condition record
    A_STK_ORDER = 0x807FF4C0,     // champ_pool_pick sp+16: up to 72 bytes of shuffled indices (sp+15 is read when empty)
};

} // namespace

// N64 0x800EBB68: sets the Championship screen's step (0x80097ED6 = step) and its panels. Looks step up in the
// records at 0x800F8F70 ({step, a, b}; steps 0, 1, 2, 7, 6, 10, 8, 11, then 12 ends): for the first match, the two
// 136-byte objects at panel block (*0x80159F7C) + 74 and + 210 get a / b: a non-zero value is stored at the object's
// +22 (its image / text id; 0x61A, 0x619, 0x629 or 0xFFFF) and clears flag bits 0-3 (+0), zero sets flag bit 0
// (hidden, a guess). The third object (+346) always gets flag bit 0. Then 0x80159F72 = 1 for step 2, 2 for step 0,
// else 0 (a guess: which buttons the screen offers), and 0x80159F6C = 0. Returns what v0 holds: 1 for step 2 or any
// step other than 0, 2 for step 0.
s32 champ_step_set(s32 step) {
    u32 rec = A_STEP_PANELS;
    mem_w16(A_STEP, (u16)step);
    const u32 block = mem_u32(A_SCREEN + 20);
    u16 key = mem_u16(rec);
    while (key != 12) {
        if ((s32)key == step) {
            u32 obj = block + 74;
            for (s32 i = 0; i < 2; i++) {
                const u16 v = mem_u16(rec + 2);
                u16 flags;
                if (v != 0) {
                    flags = mem_u16(obj);
                    mem_w16(obj + 22, v);
                    flags &= 0xFFF0;
                } else {
                    flags = (u16)(mem_u16(obj) | 0x1);
                }
                mem_w16(obj, flags);
                rec += 2;
                obj += 136;
            }
            break;
        }
        rec += 6;
        key = mem_u16(rec);
    }
    const u32 b = mem_u32(A_SCREEN + 20);
    mem_w16(b + 346, (u16)(mem_u16(b + 346) | 0x1));
    s32 ret;
    if (step == 2) {
        ret = 1;
        mem_w16(A_SCREEN + 10, 1);
    } else if (step != 0) {
        ret = 1;
        mem_w16(A_SCREEN + 10, 0);
    } else {
        ret = 2;
        mem_w16(A_SCREEN + 10, 2);
    }
    mem_w16(A_SCREEN + 4, 0);
    return ret;
}

// N64 0x800EBC40: the slots' 8-byte condition records (0x80097FB8 + 8 * slot: health, five regions, bonus, weakest
// region) before / after a node's match, for slot `slot` (-1 = slots 0-3). Slots whose name id (0x800A4038) is <= 0
// are skipped.
//  - save_back != 0 (after the match): a slot holding the player (0x80097EEC) or the partner (0x80097EEE) copies its
//    record to 0x80097F04 / 0x80097F0C; when the node's flags (descriptor +16) lack bit 0x1 the slot's record is reset
//    to fresh (ovlc_80109238) first, so nothing carries over.
//  - else (before the match) the slot's record is filled: when word & 0xFF00, from the presets: health
//    0x800F8BC4[(word >> 8) & 15], the five regions 0x800F8BCC[(word >> 12) & 15], bonus 0 (byte 7 is left as the
//    stack held it); else from carried-over record `rec` (0x80097F04 + 8 * rec) when rec >= 0, else a fresh record.
// Indices 8-15 of the preset tables read past their 8 bytes (into the next table and beyond).
void champ_condition_records(s32 slot, s32 word, s32 save_back, s32 rec) {
    s32 i, end;
    if (slot < 0) {
        i = 0;
        end = 4;
    } else {
        i = slot;
        end = slot + 1;
    }
    if (!(i < end))
        return;
    const u32 hi = ((u32)word >> 8) & 0xF;
    const u32 ri = ((u32)word >> 12) & 0xF;
    u32 out = A_RESULTS + 8u * (u32)i;
    u32 name = A_SLOT_NAME + 4u * (u32)i;
    do {
        const s32 id = mem_s32(name);
        if (id > 0) {
            if (save_back != 0) {
                u32 dst = 0;
                if (id == (s32)mem_u16(A_CODES))
                    dst = A_CODES + 24;  // 0x80097F04: the player's record
                else if (id == (s32)mem_u16(A_CODES + 2))
                    dst = A_CODES + 32;  // 0x80097F0C: the partner's record
                if (dst != 0) {
                    if ((mem_u16(mem_u32(A_NODE_DESC) + 16) & 0x1) == 0)
                        ovlc_80109238(out);
                    mem_copy(out, dst, 8);
                }
            } else {
                u32 src;
                if (((u32)word & 0xFF00) != 0) {
                    src = A_STK_REC;
                    mem_w8(A_STK_REC + 0, mem_u8(A_HEALTH_PRESETS + hi));
                    const u8 r = mem_u8(A_REGION_PRESETS + ri);
                    mem_w8(A_STK_REC + 6, 0);
                    mem_w8(A_STK_REC + 5, r);
                    mem_w8(A_STK_REC + 4, r);
                    mem_w8(A_STK_REC + 3, r);
                    mem_w8(A_STK_REC + 2, r);
                    mem_w8(A_STK_REC + 1, r);
                    // byte 7 (sp+23) is not written: whatever the stack held is copied.
                } else if (rec >= 0) {
                    src = A_PLAYER_REC + ((u32)rec << 3);
                } else {
                    src = A_STK_REC;
                    ovlc_80109238(A_STK_REC);
                }
                if (src != 0)
                    mem_copy(src, out, 8);
            }
        }
        out += 8;
        i++;
        name += 4;
    } while (i < end);
}

// N64 0x800EBE0C: sets 0x80097EF0 (a guess: the path's title holder) to code & 0xFFF with bank (code >> 12) & 3 at
// 0x80097EFE, keeping the old pair in 0x80097EF4 / 0x80097F00; on paths 1 and 6 also 0x80097EF2 / 0x80097EFF from
// code2 (a second holder: a tag title, a guess). Nothing when the id is already there.
void champ_holder_set(s32 code, s32 code2) {
    const u16 cur = mem_u16(A_HOLDER);
    const s32 id = code & 0xFFF;
    if (id == (s32)cur)
        return;
    mem_w16(A_HOLDER_PREV, cur);
    mem_w16(A_HOLDER, (u16)id);
    const u8 bank_prev = mem_u8(A_HOLDER_BANK);
    const u8 path = mem_u8(A_PATH);
    mem_w8(A_HOLDER_BANK, (u8)((code >> 12) & 3));
    mem_w8(A_HOLDER_BANK_PREV, bank_prev);
    if (path == 1 || path == 6) {
        mem_w16(A_HOLDER2, (u16)(code2 & 0xFFF));
        mem_w8(A_HOLDER2_BANK, (u8)((code2 >> 12) & 3));
    }
}

// N64 0x800EBE94: 0 when code is one of the 101 roster name ids (0x800BD4D0; in_roster != 0) or of the four
// Championship codes 0x80097EEC (in_roster == 0), else -1. Compares the whole argument with the u16 entries.
s32 champ_code_find(s32 code, s32 in_roster) {
    if (in_roster != 0) {
        for (s32 i = 0; i < 101; i++)
            if (code == (s32)mem_u16(A_ROSTER_ID + 2u * (u32)i))
                return 0;
        return -1;
    }
    for (s32 i = 0; i < 4; i++)
        if (code == (s32)mem_u16(A_CODES + 2u * (u32)i))
            return 0;
    return -1;
}

// N64 0x800EBEF8: the wrestler paired with `code` (a guess: its usual tag partner / ally) from the records at
// 0x800F8C04 ({key, code}: 0x702 -> 0x101, 0x703 -> 0x102, 0x704 -> 0x203, 0x1704 -> 0x202, 0x701 -> 0x204,
// 0x706 -> 0x608, 0x705 -> 0x304, 0x804 -> 0x604, 0x801 -> 0x306). The key is code & 0xFFF, or code & 0x1FFF for id
// 0x704 (whose bank 1 has its own record). Unlisted codes get the end record's 0x307, or the code after it (0x305)
// when 0x307 is already taken (champ_code_find(0x307, in_roster) == 0).
u16 champ_pair_lookup(u32 code, s32 in_roster) {
    const u32 key = (code & 0xFFF) == 1796 ? (code & 0x1FFF) : (code & 0xFFF);
    u32 rec = A_PAIRS;
    for (;;) {
        const u16 k = mem_u16(rec);
        if (k == 0) {
            if (champ_code_find(mem_u16(rec + 2), in_roster) != 0)
                return mem_u16(rec + 2);
            return mem_u16(rec + 6);
        }
        if ((u32)k == key)
            return mem_u16(rec + 2);
        rec += 4;
    }
}

// N64 0x800EBF70: picks from the three codes of record idx at 0x800F8BD4 (6 bytes each) the first whose id is
// neither the player (0x80097EEC) nor the partner (0x80097EEE); the third is taken without a check.
u16 champ_trio_pick(s32 idx) {
    const u32 rec = A_TRIOS + 6u * (u32)idx;
    const u16 player = mem_u16(A_CODES);
    const u16 partner = mem_u16(A_PARTNER);
    u16 c = mem_u16(rec);
    if ((c & 0xFFF) != player && (c & 0xFFF) != partner)
        return c;
    c = mem_u16(rec + 2);
    if ((c & 0xFFF) != player && (c & 0xFFF) != partner)
        return c;
    return mem_u16(rec + 4);
}

// N64 0x800EBFDC: member code & 3 of a 10-byte team (u16 codes[4], u8 kind +8, u8 variant +9; 0x80097F18), through
// a selection sel[4] (start {0, 0, 0, 0} from 0x80103660) set by kind (jump table 0x80103670; kind >= 20 keeps it):
//  kinds 0, 4, 5, 10, 14, 15, 17: variant 2: sel {1, 0, 0, 0}; else {0, 0, 1, 0}
//  kinds 1, 6:                    variant 2: {2, 3, 0, 1}; else {0, 1, 2, 3}
//  kinds 2, 7, 11:                sel[0] by variant & 3 (2 -> 1, 3 -> 2, else 0); sel[2] by variant & 0xC (4 -> 0,
//                                 8 -> 1, else 2)
//  kinds 3, 8, 12, 16, 18, 19:    variant 2: {2, 0, 0, 1}; else {0, 1, 2, 0}
//  kinds 9, 13:                   variant 0: {0, 0, 0, 0}; else {0, 1, 3, 2}
// Returns codes[sel[code & 3]].
u16 champ_team_member(s32 code, u32 team) {
    s32 sel[4];
    for (s32 i = 0; i < 4; i++)
        sel[i] = mem_s32(A_SEL_INIT + 4u * (u32)i);
    const u8 kind = mem_u8(team + 8);
    if (kind < 20) {
        const u32 target = mem_u32(A_TEAM_CASES + 4u * kind);
        const u8 variant = mem_u8(team + 9);
        switch (target) {
        case 0x800EC034:
            if (variant == 2) {
                sel[0] = 1;
                sel[2] = 0;
            } else {
                sel[0] = 0;
                sel[2] = 1;
            }
            break;
        case 0x800EC05C:
            if (variant == 2) {
                sel[1] = 3;
                sel[0] = 2;
                sel[2] = 0;
                sel[3] = 1;
            } else {
                sel[1] = 1;
                sel[0] = 0;
                sel[2] = 2;
                sel[3] = 3;
            }
            break;
        case 0x800EC098: {
            const u8 lo = variant & 0x3;
            if (lo == 2)
                sel[0] = 1;
            else if (lo == 3)
                sel[0] = 2;
            else
                sel[0] = 0;
            const u8 mid = mem_u8(team + 9) & 0xC;
            if (mid == 4)
                sel[2] = 0;
            else if (mid == 8)
                sel[2] = 1;
            else
                sel[2] = 2;
            break;
        }
        case 0x800EC0F4:
            if (variant == 2) {
                sel[0] = 2;
                sel[2] = 0;
                sel[3] = 1;
            } else {
                sel[0] = 0;
                sel[1] = 1;
                sel[2] = 2;
            }
            break;
        case 0x800EC120:
            if (variant != 0) {
                sel[1] = 1;
                sel[2] = 3;
                sel[0] = 0;
                sel[3] = 2;
            }
            break;
        default:
            break;
        }
    }
    return mem_u16(team + 2u * (u32)sel[code & 3]);
}

// N64 0x800EC168: a member of team (code & 0xF0) >> 4 (0x80097F18 + 10 * team): codes[code & 0xF] directly, or
// through champ_team_member when code bit 0x4 is set.
u16 champ_team_pick(s32 code) {
    const u32 team = A_TEAMS + 10u * (u32)((code & 0xF0) >> 4);
    if ((code & 0x4) == 0)
        return mem_u16(team + 2u * (u32)(code & 0xF));
    return champ_team_member(code, team);
}

// N64 0x800EC1C4: 0 when id code & 0xFFF is already used: one of the four Championship codes (0x80097EEC, whole
// u16), a member of the ten teams (0x80097F18, id & 0xFFF) or a roster name id (0x800BD4D0, 101); else -1.
s32 champ_code_in_use(s32 code) {
    const s32 id = code & 0xFFF;
    for (s32 i = 0; i < 4; i++)
        if (id == (s32)mem_u16(A_CODES + 2u * (u32)i))
            return 0;
    for (s32 t = 0; t < 10; t++)
        for (s32 m = 0; m < 4; m++)
            if (id == (s32)(mem_u16(A_TEAMS + 10u * (u32)t + 2u * (u32)m) & 0xFFF))
                return 0;
    for (s32 i = 0; i < 101; i++)
        if (id == (s32)mem_u16(A_ROSTER_ID + 2u * (u32)i))
            return 0;
    return -1;
}

// N64 0x800EC268: a random unused code from pool code & 0xF (pointer table 0x800F8D84; pools 0-4 exist, 0x8200-0x8204
// words): counts the pool's codes (up to the 0), writes the indices 0..n-1 to a stack buffer, shuffles it n times
// (shuffle_bytes: 2n rng_main draws each), then returns the first code in that order that champ_code_in_use says is
// free, else the last one in the order. An empty pool reads the stack byte below the buffer (sp+15) as the index.
u16 champ_pool_pick(s32 code) {
    const u32 pool = mem_u32(A_POOLS + 4u * (u32)(code & 0xF));
    s32 n = 0;
    if (mem_u16(pool) != 0) {
        u32 p = pool;
        do {
            p += 2;
            mem_w8(A_STK_ORDER + (u32)n, (u8)n);
            n++;
        } while (mem_u16(p) != 0);
    }
    for (s32 i = 0; i < n; i++)
        shuffle_bytes(A_STK_ORDER, n);
    for (s32 k = 0; k < n; k++) {
        if (champ_code_in_use(mem_u16(pool + 2u * mem_u8(A_STK_ORDER + (u32)k))) != 0)
            return mem_u16(pool + 2u * mem_u8(A_STK_ORDER + (u32)k));
    }
    return mem_u16(pool + 2u * mem_u8(A_STK_ORDER + (u32)n - 1));
}

// N64 0x800EC354: puts a wrestler in roster record e (and, for e 0-3, match slot e) from an entrant word:
//  - word without bit 0x8000: the code itself (id & 0xFFF, bank bits 12-13)
//  - 0x8000 | i (i = word & 7): Championship code i (0x80097EEC[i] with bank 0x80097EFC[i]; 0 the player, 1 the
//    partner); for 0x8000 / 0x8001 the carried-over record rec = 0 / 1 is used (champ_condition_records)
//  - 0x8100 | k: champ_trio_pick(k & 0xF); 0x8200 | k: champ_pool_pick; 0x8300 | ...: champ_team_pick
//  - 0x8400 | i: champ_pair_lookup(slot i & 3's name id & 0xFFF | its bank << 12, roster)
//  - other 0x8xxx: code 0
// Then (e >= 0): roster id 0x800BD4D0[e], bank 0x800A9358[e], CPU level 0x800A98E0[e] = level; for e < 4 also
// the slot's pad 0x800A6028[e] = pad, bank 0x800A8958[e], CPU level 0x8009ED10[e], name id 0x800A4038[e], and its
// condition record (champ_condition_records(e, preset, 0, rec)). Returns the code.
s32 champ_entrant_set(s32 e, s32 word, s32 pad, s32 level, s32 preset) {
    s32 code = 0;
    s32 rec = -1;
    if ((word & 0x8000) == 0) {
        code = word;
    } else {
        const s32 kind = word & 0x8F00;
        switch (kind) {
        case 0x8000: {
            const s32 i = word & 0x7;
            code = (s32)(((u32)mem_u16(A_CODES + 2u * (u32)i) & 0xFFF) | ((u32)mem_u8(A_BANKS + (u32)i) << 12));
            if (!(0x8001 < word))
                rec = word - kind;
            break;
        }
        case 0x8100:
            code = champ_trio_pick(word & 0xF);
            break;
        case 0x8200:
            code = champ_pool_pick(word);
            break;
        case 0x8300:
            code = champ_team_pick(word);
            break;
        case 0x8400: {
            const u32 i = (u32)(word & 0x3);
            const u32 c = (mem_u32(A_SLOT_NAME + 4u * i) & 0xFFF) | (mem_u32(A_SLOT_BANK + 4u * i) << 12);
            code = champ_pair_lookup(c, 1);
            break;
        }
        default:
            break;
        }
    }
    if (e < 0)
        return code;
    const u32 idp = A_ROSTER_ID + 2u * (u32)e;
    mem_w16(idp, (u16)(code & 0xFFF));
    mem_w8(A_ROSTER_BANK + (u32)e, (u8)((code >> 12) & 3));
    mem_w8(A_ROSTER_LEVEL + (u32)e, (u8)level);
    if (e < 4) {
        mem_w32(A_SLOT_PADS_IN + 4u * (u32)e, (u32)pad);
        const u16 id = mem_u16(idp);
        const u8 bank = mem_u8(A_ROSTER_BANK + (u32)e);
        const u8 lvl = mem_u8(A_ROSTER_LEVEL + (u32)e);
        mem_w32(A_SLOT_BANK + 4u * (u32)e, bank);
        mem_w16(A_SLOT_LEVEL + 2u * (u32)e, lvl);
        mem_w32(A_SLOT_NAME + 4u * (u32)e, id);
        champ_condition_records(e, preset, 0, rec);
    }
    return code;
}

// N64 0x800EC554: fills roster record / slot e from entrant entry `entry` (0x800FBE68 + 12 * entry: five candidate
// words, then the preset word at +10), at the CPU level of the current node (descriptor +11).
//  - First word with bit 0x8000: that word; 0x8000 (the player) gets pad 1, and so does 0x8001 (the partner) for
//    e == 1 when the match category (0x800A957C) has bit 0x2 or 0x8; anything else pad 0.
//  - Else the first of candidates 0-3 whose id is not excluded, or candidate 4. Excluded: the player (0x80097EEC),
//    on paths 0-6 0x80097EF0 (the holder, a guess), on path 1 the partner (0x80097EEE) and 0x80097EF2.
// Returns champ_entrant_set's result (left in v0).
s32 champ_entry_assign(s32 entry, s32 e) {
    s32 excl[4];
    excl[3] = 4095;
    excl[2] = 4095;
    excl[1] = 4095;
    excl[0] = mem_u16(A_CODES);
    const u8 path = mem_u8(A_PATH);
    const u32 rec = A_ENTRIES + 12u * (u32)entry;
    if (path == 1) {
        excl[2] = mem_u16(A_PARTNER);
        excl[3] = mem_u16(A_HOLDER2);
    }
    if (path < 7)
        excl[1] = mem_u16(A_HOLDER);
    s32 pad = 0;
    s32 pick = 0;
    const u16 first = mem_u16(rec);
    if (first & 0x8000) {
        if (first == 0x8000)
            pad = 1;
        else if (first == 0x8001 && (mem_u32(A_CATEGORY) & 0xA) != 0 && e == 1)
            pad = 1;
    } else {
        for (pick = 0; pick < 4; pick++) {
            const s32 id = mem_u16(rec + 2u * (u32)pick) & 0xFFF;
            s32 k = 0;
            while (k < 4 && id != excl[k])
                k++;
            if (k == 4)
                break;
        }
    }
    const u8 level = mem_u8(mem_u32(A_NODE_DESC) + 11);
    return champ_entrant_set(e, mem_u16(rec + 2u * (u32)pick), pad, level, mem_u16(rec + 10));
}

// N64 0x800EC6B4: the map's scroll targets for the current node (0x80097ED4): its level L and row r
// (champ_node_cell; 255 gives L 15, r 15). Row target 0x80105B58: 0 when level L has fewer than 6 nodes, else
// (2r + 1 - n) * 16 clamped to +-(n - 6) * 16 (centres the row; six fit). Level target 0x80106144: L * 32 - 64, at
// least 0, at most levels * 32 - 144 (0x801059F0).
void champ_map_scroll_target() {
    const s32 c = champ_node_cell(mem_u16(A_NODE));
    const s32 level = c >> 4;
    const u8 n = mem_u8(A_MAP_ROWS + (u32)level);
    const s32 row = c & 0xF;
    s32 y = 0;
    if (!(n < 6)) {
        y = ((row * 2 + 1) - n) << 4;
        const s32 lim = (n - 6) << 4;
        if (y < -lim)
            y = -lim;
        if (lim < y)
            y = lim;
    }
    s32 x = (level << 5) - 64;
    if (x < 0)
        x = 0;
    const s32 xmax = ((s32)mem_u8(A_MAP_LEVELS) << 5) - 144;
    if (xmax < x)
        x = xmax;
    mem_w16(A_SCROLL_ROW_TGT, (u16)y);
    mem_w16(A_SCROLL_LEVEL_TGT, (u16)x);
}

namespace {

// The approach both scrolls use in champ_map_scroll_update: the step grows by 1 each frame; it stops on the target.
void scroll_approach(u32 cur_a, u32 tgt_a, u32 spd_a) {
    const s16 cur = mem_s16(cur_a);
    const s16 tgt = mem_s16(tgt_a);
    if (cur == tgt)
        return;
    const s32 spd = (s32)mem_u16(spd_a) + 1;
    mem_w16(spd_a, (u16)spd);
    if (cur < tgt) {
        const s32 n = cur + spd;
        mem_w16(cur_a, (u16)n);
        if (!((s16)n < tgt))
            mem_w16(cur_a, (u16)tgt);
    } else {
        const s32 n = cur - spd;
        mem_w16(cur_a, (u16)n);
        if (!(tgt < (s16)n))
            mem_w16(cur_a, (u16)tgt);
    }
    if (mem_s16(cur_a) == mem_s16(tgt_a))
        mem_w16(spd_a, 0);
}

} // namespace

// N64 0x800EC76C: per frame, the map's scroll. At rest (both scrolls on target) the steps are cleared and the held
// C buttons move the targets by 16: C-up the level scroll back (while above 0), C-down forward (below levels * 32 -
// 144); with 7 or more rows in some level, C-left / C-right the row scroll within +-(rows - 6) * 16. Then each scroll
// moves toward its target by a step that grows by 1 a frame (0x80105A20 / 0x801056C8).
void champ_map_scroll_update() {
    const s16 xt = mem_s16(A_SCROLL_LEVEL_TGT);
    const s16 xc = mem_s16(A_SCROLL_LEVEL_CUR);
    if (xc == xt && mem_s16(A_SCROLL_ROW_CUR) == mem_s16(A_SCROLL_ROW_TGT)) {
        const u16 pad = mem_u16(A_PAD_HELD);
        mem_w16(A_SCROLL_LEVEL_SPD, 0);
        mem_w16(A_SCROLL_ROW_SPD, 0);
        if ((pad & 0x8) && xc > 0)
            mem_w16(A_SCROLL_LEVEL_TGT, (u16)(xt - 16));
        if (mem_u16(A_PAD_HELD) & 0x4) {
            const s16 t = mem_s16(A_SCROLL_LEVEL_TGT);
            if (t < ((s32)mem_u8(A_MAP_LEVELS) << 5) - 144)
                mem_w16(A_SCROLL_LEVEL_TGT, (u16)(t + 16));
        }
        const u8 rows = mem_u8(A_MAP_MAX_ROWS);
        if (!(rows < 7)) {
            if (mem_u16(A_PAD_HELD) & 0x2) {
                const s16 t = mem_s16(A_SCROLL_ROW_TGT);
                if (-((rows - 6) << 4) < t)
                    mem_w16(A_SCROLL_ROW_TGT, (u16)(t - 16));
            }
            if (mem_u16(A_PAD_HELD) & 0x1) {
                const s16 t = mem_s16(A_SCROLL_ROW_TGT);
                if (t < (((s32)mem_u8(A_MAP_MAX_ROWS) - 6) << 4))
                    mem_w16(A_SCROLL_ROW_TGT, (u16)(t + 16));
            }
        }
    }
    scroll_approach(A_SCROLL_LEVEL_CUR, A_SCROLL_LEVEL_TGT, A_SCROLL_LEVEL_SPD);
    scroll_approach(A_SCROLL_ROW_CUR, A_SCROLL_ROW_TGT, A_SCROLL_ROW_SPD);
}

// N64 0x800EC9EC: builds the map of the current path (0x80097ED1; levels 0x800F8E94 + 28 * path). For each of the 10
// levels: its first cell offset (0x80104CF0[L]) and node count (0x80106374[L], the maximum in 0x80105530); then for
// each node of the level, each of its links (0x800FA720 + 8 * descriptor +8, a chain while byte +0 is non-zero)
// with a target other than 0 / 0xFFFF adds the cell (row << 4) | (target - next level's first node) to 0x80106160
// unless the level already has it; each level ends with 255 (an empty level is just the 255). 0x801059F0 counts the
// non-empty levels. Then the scroll targets (champ_map_scroll_target), with the scroll put straight on them.
void champ_map_build() {
    const u8 path = mem_u8(A_PATH);
    mem_w8(A_MAP_LEVELS, 0);
    mem_w8(A_MAP_MAX_ROWS, 0);
    u32 lv = A_PATH_LEVELS + 28u * path;
    mem_zero(A_MAP_CELLS, 256);
    s32 t0 = 0;
    for (u32 L = 0; L < 10; L++, lv += 2) {
        mem_w8(A_MAP_LEVEL_START + L, (u8)t0);
        const u16 first = mem_u16(lv);
        const u16 next = mem_u16(lv + 2);
        if (first == next) {
            mem_w8(A_MAP_ROWS + L, 0);
        } else {
            const s32 n = (s32)next - (s32)first;
            mem_w8(A_MAP_ROWS + L, (u8)n);
            if (mem_u8(A_MAP_MAX_ROWS) < (u8)n)
                mem_w8(A_MAP_MAX_ROWS, (u8)n);
            s32 node = mem_u16(lv);
            if (node < (s32)mem_u16(lv + 2)) {
                do {
                    u32 link = A_LINKS + 8u * mem_u16(A_NODES + 8 + 18u * (u32)node);
                    u8 more;
                    do {
                        const u16 target = mem_u16(link + 4);
                        if (target != 0 && target != 0xFFFF) {
                            const s32 cell = ((node - (s32)mem_u16(lv)) << 4) | ((s32)target - (s32)mem_u16(lv + 2));
                            s32 k = mem_u8(A_MAP_LEVEL_START + L);
                            while (k < t0 && (s32)mem_u8(A_MAP_CELLS + (u32)k) != cell)
                                k++;
                            if (k == t0) {
                                mem_w8(A_MAP_CELLS + (u32)t0, (u8)cell);
                                t0++;
                            }
                        }
                        more = mem_u8(link);
                        link += 8;
                    } while (more != 0);
                    node++;
                } while (node < (s32)mem_u16(lv + 2));
            }
            mem_w8(A_MAP_LEVELS, (u8)(mem_u8(A_MAP_LEVELS) + 1));
        }
        mem_w8(A_MAP_CELLS + (u32)t0, 255);
        t0++;
    }
    champ_map_scroll_target();
    const u16 row_t = mem_u16(A_SCROLL_ROW_TGT);
    const u16 lev_t = mem_u16(A_SCROLL_LEVEL_TGT);
    mem_w16(A_SCROLL_LEVEL_SPD, 0);
    mem_w16(A_SCROLL_ROW_SPD, 0);
    mem_w16(A_SCROLL_ROW_CUR, row_t);
    mem_w16(A_SCROLL_LEVEL_CUR, lev_t);
}

// N64 0x800ECC00: where node sits in the current path's map: (level << 4) | (node - level's first node), or 255
// when it is in none of the 10 levels (the search stops at the first empty level).
s32 champ_node_cell(s32 node) {
    u32 lv = A_PATH_LEVELS + 28u * mem_u8(A_PATH);
    for (s32 L = 0; L < 10; L++, lv += 2) {
        const u16 first = mem_u16(lv);
        const u16 next = mem_u16(lv + 2);
        if (first == next)
            return 255;
        if (node < (s32)next && !(node < (s32)first))
            return (L << 4) | (node - (s32)first);
    }
    return 255;
}

// N64 0x800ECC70: the node at row `row` of level `level` of the current path (its first node + row).
s32 champ_cell_node(s32 level, s32 row) {
    const u32 i = 14u * mem_u8(A_PATH) + (u32)level;
    return (s32)mem_u16(A_PATH_LEVELS + 2u * i) + row;
}

// N64 0x800ECCA0: node's bit in 0x80097F86 (non-zero when set; a guess: the node has been reached / won).
s32 champ_node_bit(s32 node) {
    return mem_u8(A_NODE_BITS + (u32)(node >> 3)) & (1 << (node & 7));
}

// N64 0x800ECCC4: sets node's bit in 0x80097F86. Returns the bit mask (left in v0).
s32 champ_node_bit_set(s32 node) {
    const u32 a = A_NODE_BITS + (u32)(node >> 3);
    const s32 bit = 1 << (node & 7);
    mem_w8(a, (u8)(mem_u8(a) | bit));
    return bit;
}

// N64 0x800ECCF4: the percentage of path `path`'s nodes whose bit is set (100 * set / count, truncated; 0 for an
// empty path).
s32 champ_path_percent(s32 path) {
    const u32 rec = A_PATH_LEVELS + 28u * (u32)path;
    s32 node = mem_u16(rec);
    s32 count = 0;
    s32 set = 0;
    while (node < (s32)mem_u16(rec + 20)) {
        set += champ_node_bit(node) != 0;
        node++;
        count++;
    }
    if (count == 0)
        return 0;
    return (set * 100) / count;
}

// N64 0x800ECDCC: which path and level node is in, searching all 8 paths: (path << 4) + level; 0 when not found or
// for node 0 / node >= 334 (also the answer for path 0 level 0).
s32 champ_node_locate(s32 node) {
    if ((u32)node < 1 || !(node < 334))
        return 0;
    u32 rec = A_PATH_LEVELS;
    for (s32 p = 0; p < 8; p++, rec += 28) {
        if (node < (s32)mem_u16(rec))
            continue;
        if (!(node < (s32)mem_u16(rec + 20)))
            continue;
        for (s32 k = 0; k < 10; k++) {
            if (!(node < (s32)mem_u16(rec + 2u * (u32)k + 2)))
                continue;
            if (!(node < (s32)mem_u16(rec + 2u * (u32)k)))
                return (p << 4) + k;
        }
    }
    return 0;
}

// N64 0x800ECE78: the path of the node kept in the save (u16 at save + 0x6D5C, save_area_6D5C_ptr): -1 when none is
// kept (0) or its path is 7 or above.
s32 champ_saved_path() {
    const u16 node = mem_u16(save_area_6D5C_ptr());
    if (node == 0)
        return -1;
    const s32 p = (s32)(((u32)champ_node_locate(node) >> 4) & 0xF);
    if (p < 7)
        return p;
    return -1;
}

// N64 0x800ECEC8: whether path `path` is unlocked: its save flag (0x800F8DBC: 168-174 for paths 0-6) is set
// (item_flag_test; which way round the flag reads is ovla_01's open question).
u8 champ_path_unlocked(s32 path) {
    return item_flag_test(mem_u8(A_PATH_UNLOCK + (u32)path));
}

} // namespace nm
