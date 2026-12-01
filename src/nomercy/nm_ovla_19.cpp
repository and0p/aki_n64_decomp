// ovl_a 0x800EE1F0-0x800EF478 (shared menu / mode code, first overlay slot; read in the ovl_c IDA build): the
// Championship mode (game mode 8, menu screen 1036): choosing the branch after a stage's match, building a stage's
// match (category word, line-up, run-ins, title holders, arena, rules preset), the prize-money count-up and the
// Championship screen's step machine. Static port from the asm, not yet run against a recording.
//
// The progress record (main segment, saved by ovla_800ECFFC from 0x80097ED4 on):
//   0x80097ED0 u8   history index (1-based: record k is at 0x80097F0E + 10 k, so record 1 is 0x80097F18; index 0
//                   would overlap the descriptor pointer 0x80097F14)
//   0x80097ED1 u8   the path / belt being contested (< 7 a path that ends in ovla_800ED210; 7 its own title rule;
//                   1 has two holder words)
//   0x80097ED2 u8   a choice the stage-skip test reads (descriptor +16 bits 0xF0)
//   0x80097ED3 u8   retries used on this stage (step 6 adds 1; the prize loses descriptor +15 hi-nibble tenths each)
//   0x80097ED4 u16  the current stage; 0x80097ED6 u16 the screen step (0-11, set by ovla_800EBB68)
//   0x80097ED8 s32  the money shown (counts up); 0x80097EDC s32 the amount to add; 0x80097EE0 s32 money at the start
//   0x80097EE4 u16  the next stage (0xFFFF: the path is finished); 0x80097EE8 u16 the scene to play next (0 none)
//   0x80097EEC u16[8] wrestler words (0x80097EF0 / 0x80097EF2: the title holders the set-up compares the slots with)
//   0x80097F0E + 10 k: history record: u16[4] slot words (name | bank << 12), +8 u8 category, +9 u8 result code
//   0x80097F14 u32  the stage descriptor (0x800F8FA4 + 18 * stage), 0x80097F7C u8[10] the cell chosen per column
// Stage descriptor (18 bytes): +2 u16 scene before the match, +6 u16 line-up entry (or Rumble set), +8 u16 branch
// list index (0x800FA720 + 8 n), +10 u8 arena (bits 0-3), arena variant (4-6), flag 0x80, +11 u8 CPU level of the
// Rumble's slot 0, +12 u8 title (bits 0-3, 1-based; 0x10 skips the title change), +13 u8 category (0-19),
// +14 u8 rules preset, +15 u8 retries allowed (bits 0-3) / prize penalty (4-7), +16 u16 skip test (bits 4-7).
// Branch record (8 bytes, list ends at +0 == 0): +0 u8 condition set (mask table 0x800F8DC4), +1 u8 item unlocked
// (0x800F8DAC), +2 u16 prize money, +4 u16 next stage (0 = the stage is lost), +6 u16 scene to play after.
#include "nm_ovla_19.h"
#include "nm_libultra.h"
#include "nm_main_hands_sfx.h"
#include "nm_main_text_objects.h"
#include "nm_ovla_01.h"
#include "nm_ovla_08.h"
#include "nm_ovla_09.h"

namespace nm {

namespace {

enum : u32 {
    // main segment
    A_ENTRANT_COUNT = 0x800457AC,     // s32: the entrant count of the match being set up (copied to 0x80159210 elsewhere)
    A_MONEY = 0x80090B94,         // s32: the player's money (saved at +27524; capped at 99999990)
    A_HIST_IDX = 0x80097ED0,      // u8: history index (1-based)
    A_PATH = 0x80097ED1,          // u8: the path being played
    A_CHOICE = 0x80097ED2,        // u8: tested by champ_stage_skip
    A_RETRIES = 0x80097ED3,       // u8: retries used on the stage
    A_STAGE = 0x80097ED4,         // u16: the current stage
    A_STEP = 0x80097ED6,          // u16: the screen step
    A_MONEY_SHOWN = 0x80097ED8,   // s32: money shown while counting up
    A_MONEY_ADD = 0x80097EDC,     // s32: amount being added
    A_MONEY_START = 0x80097EE0,   // s32: money before the count-up
    A_NEXT_STAGE = 0x80097EE4,    // u16: next stage (0xFFFF: path done)
    A_NEXT_SCENE = 0x80097EE8,    // u16: scene to play next (0 none)
    A_WORDS = 0x80097EEC,         // u16[8]: wrestler words (EEC the player's? EF0 / EF2 title holders: guesses)
    A_HIST = 0x80097F0E,          // history records, 10 bytes, indexed 1-based by A_HIST_IDX
    A_DESC = 0x80097F14,          // u32: pointer to the stage descriptor
    A_CELLS = 0x80097F7C,         // u8[10]: cell chosen per column ((column << 4) | row; 255 none)
    A_RESULTS = 0x80097FB8,       // u8[4][8]: each slot's results record (health, five regions, two zero bytes)
    A_CPU_LEVEL = 0x8009ED10,     // s16[4]: each slot's CPU level
    A_LINEUP = 0x8009ED24,        // u8[4]: members in each pad's line-up
    A_CAUSE = 0x800A10EC,         // u32: the match's last-fall cause word (0: the match did not finish)
    A_MATCH_ARENA = 0x800A10F1,   // u8: the match's arena
    A_SLOT_NAME = 0x800A4038,     // s32[4]: each slot's name id (-1 empty)
    A_SLOT_CTRL = 0x800A6028,     // s32[4]: each slot's controller word
    A_TRANSITION = 0x800A872C,    // s32: the menu transition step (ovla_16's menu_transition_step)
    A_SLOT_BANK = 0x800A8958,     // s32[4]: each slot's name bank
    A_ROSTER_BANK = 0x800A9358,   // u8[]: roster records' name banks
    A_MENU_RESULT = 0x800A93C4,   // s32: per-step menu result word
    A_GAME_MODE = 0x800A9578,     // u8: game mode (8 Championship; 12 set when a path >= 7 ends)
    A_CATEGORY = 0x800A957C,      // u32: match category word (match_rules.md)
    A_ROSTER_CPU = 0x800A98E0,    // u8[]: roster records' CPU levels
    A_RUNIN = 0x800AA070,         // u32[4]: per-slot run-in condition words (match_rules.md reads 0x800AA078[side])
    A_TITLE_SEL = 0x800AA084,     // s32: the title at stake (-1 none)
    A_ROSTER_NAME = 0x800BD4D0,   // u16[101]: roster records' name ids (0xFFFF empty)
    A_ARENA_ID = 0x800BD5A0,      // u8: the arena to build
    A_BELTS = 0x800BD5A2,         // u8[4]: per slot, the title it holds + 1 (0 none)
    // ovl_a data / bss
    A_RUNIN_TABLE = 0x800F8BA0,   // u16[]: run-in condition words by id (0x10F = at 15 s, 0x2nn = in arena nn, ...)
    A_RUMBLE_LISTS = 0x800F8CB0,  // u32[2]: Royal Rumble line-up lists (u16 words; 0x800F8C30, 0x800F8C74)
    A_RUMBLE_COUNTS = 0x800F8CB8, // u8[2]: their lengths (33, 30)
    A_ENTRANTS = 0x800F8D98,      // u8[20]: entrants per category byte (2 4 3 3 2 2 4 3 3 36 3 4 4 4 4 4 3 2 4 4)
    A_UNLOCK_ITEMS = 0x800F8DAC,  // u8[]: item flag (ovla_01 item_flag_set) per branch record +1
    A_COND_MASKS = 0x800F8DC4,    // u32[]: condition bit sets per branch record +0
    A_BRANCHES = 0x800FA720,      // 8-byte branch records
    A_LINEUP_BYTES = 0x800FBE73,  // byte +11 of the 12-byte line-up entries 0x800FBE68: run-in condition id
    A_HELP_ID = 0x80102B38,       // s32: 8, or 15 in step 0 (read back through champ_help_id)
    A_MONEY_TICK = 0x80104C20,    // s32: amount counted so far
    A_RULE_FLAGS = 0x801064C4,    // u16: 1 = descriptor +10 bit 0x80, | 2 for run-in categories (match_rules.md:
                                  //   game mode 8 adds rules 0x200000 / 0x200 from it)
    A_PAD_PRESSED = 0x8010663E,   // u16: menu pad buttons pressed this frame (0x8000 A)
    A_PAD_REPEAT = 0x80106640,    // u16: auto-repeat (0x800 up, 0x400 down)
    A_TOGGLE = 0x801066D8,        // s16: the yes / no choice of the prompts in steps 1 and 6
    // ovl_c bss
    A_DIALOG_SEL = 0x80159F6C,    // u16
    A_DIALOG = 0x80159F7C,        // u32: the dialog object (its u16 +210 bit 0x1 set to close it, a guess)
};

u32 desc() { return mem_u32(A_DESC); }

}  // namespace

// N64 0x800EE1F0: picks the branch taken after the stage's match. First the history record of this stage (0x80097F0E
// + 10 * index) gets its result: Royal Rumble (category bit 0x200) lets ovla_800EE084 fill it, otherwise +9 = the
// result code ovlc_80138360 made from the cause word. Then it walks the stage's branch list (0x800FA720 + 8 *
// descriptor +8): for each record, the condition set +0 indexes the masks 0x800F8DC4 and each set bit 0-31 is a
// condition group: bit 0 mask 0x7, 1 0x3000, 2 0x70, 3 0xF00, 4 0x70000, 5-19 none (never tested), 20-31 the bit
// itself. Group 2 goes to ovla_800EDD84, group 3 to ovla_800EDE48, the others to ovla_800ED958 (with the result code).
// A condition answering 1 rejects the record; the record is taken when the last condition tested answered negative.
// Returns the taken record's address, or the list's terminator (+0 == 0).
u32 champ_branch_pick() {
    const u32 d = desc();
    const u32 hidx = mem_u8(A_HIST_IDX);
    u32 rec = A_BRANCHES + ((u32)mem_u16(d + 8) << 3);  // s3
    const u32 hist = A_HIST + hidx * 10;                // s0
    const s32 result = ovlc_80138360();                 // s4
    if (mem_u32(A_CATEGORY) & 0x200)
        ovla_800EE084(hist);
    else
        mem_w8(hist + 9, (u8)result);
    u32 set = mem_u8(rec);
    if (set == 0)
        return rec;
    s32 r = 0;  // a0
    for (;;) {
        const u32 mask = mem_u32(A_COND_MASKS + (set << 2));  // s1
        for (s32 bit = 0; bit < 32; ++bit) {
            u32 group;  // v1
            if (bit >= 20) {
                group = 1u << bit;
            } else if ((u32)bit < 5) {
                static const u32 kGroups[5] = {0x7, 0x3000, 0x70, 0xF00, 0x70000};  // jump table 0x801036D0
                group = kGroups[bit];
            } else {
                group = 0;
            }
            if ((mask & group) == 0)
                continue;
            if (bit == 2)
                r = ovla_800EDD84(mask & 0x70);
            else if (bit == 3)
                r = ovla_800EDE48(mask & 0xF00);
            else
                r = ovla_800ED958(mask & group, result);
            if (r == 1) {
                r = 0;  // rejected: on to the next record
                break;
            }
        }
        if (r < 0)
            return rec;
        rec += 8;
        set = mem_u8(rec);
        r = 0;
        if (set == 0)
            return rec;
    }
}

// N64 0x800EE3C4: the match arena from the descriptor's arena (bits 0-3 of +10) and variant (bits 4-6): variant 5 the
// arena itself, 6 the arena + 10, anything else 20 + the variant.
s32 champ_arena_variant(s32 base, s32 sel) {
    if (sel == 5)
        return base;
    if (sel == 6)
        return base + 10;
    return sel + 20;
}

// N64 0x800EE3EC: the Royal Rumble line-up `set` (lists 0x800F8CB0, lengths 0x800F8CB8: 33 and 30). Entrant 0 is the
// word 0x8000 (player-controlled, CPU level = descriptor +11). Each further list word gives the entrant's word in bits
// 0-13 and its CPU level in bits 14-15, except: a word whose low 12 bits match 0x80097EEC becomes 513 (0x201), and,
// once the placeholder 0x8002 has appeared in the list, one matching 0x80097EF0 becomes 516 (0x204); 0x8002 itself
// is kept whole. Returns the list length (the entrant count).
s32 champ_rumble_lineup(s32 set) {
    s32 seen_8002 = 0;  // s3
    u32 p = mem_u32(A_RUMBLE_LISTS + ((u32)set << 2));  // s0
    const s32 n = mem_u8(A_RUMBLE_COUNTS + (u32)set);   // s2
    ovla_800EC354(0, 0x8000, 1, mem_u8(desc() + 11), 0);
    for (s32 i = 1; i < n; ++i) {
        p += 2;
        const u32 w = mem_u16(p);
        const u32 id = w & 0xFFF;
        s32 code;
        if (id == mem_u16(A_WORDS)) {
            code = 513;
        } else if (seen_8002 != 0 && id == mem_u16(A_WORDS + 4)) {
            code = 516;
        } else {
            code = (s32)(w & 0x3FFF);
            if (w == 0x8002) {
                code = 0x8002;
                seen_8002 = -1;
            }
        }
        ovla_800EC354(i, code, 0, (s32)(mem_u16(p) >> 14), 0);
    }
    return n;
}

// N64 0x800EE4FC: a run-in condition word (stored in 0x800AA070[slot] for slots 2-3): id 16 = 0x200 | the stage's
// arena (descriptor +10 low nibble, "when the arena is n"), 17 = 0x200 | (that byte + 10) & 0xF, other ids from the
// u16 table 0x800F8BA0 (0x10F = at 15 s, 0x11E 30 s, ... 0x214-0x218 arenas 20-24).
u32 champ_runin_condition(s32 id) {
    if (id == 16)
        return (mem_u8(desc() + 10) & 0xF) | 0x200;
    if (id == 17)
        return ((mem_u8(desc() + 10) + 10) & 0xF) | 0x200;
    return mem_u16(A_RUNIN_TABLE + ((u32)id << 1));
}

// N64 0x800EE55C: swaps two slots' name ids (0x800A4038), name banks (0x800A8958), controller words (0x800A6028) and
// 8-byte results records (0x80097FB8, three mem_copy calls through a stack buffer).
void slots_swap(s32 a, s32 b) {
    const u32 oa = (u32)a << 2, ob = (u32)b << 2;
    u32 t = mem_u32(A_SLOT_NAME + oa);
    mem_w32(A_SLOT_NAME + oa, mem_u32(A_SLOT_NAME + ob));
    mem_w32(A_SLOT_NAME + ob, t);
    t = mem_u32(A_SLOT_BANK + oa);
    mem_w32(A_SLOT_BANK + oa, mem_u32(A_SLOT_BANK + ob));
    mem_w32(A_SLOT_BANK + ob, t);
    t = mem_u32(A_SLOT_CTRL + oa);
    mem_w32(A_SLOT_CTRL + oa, mem_u32(A_SLOT_CTRL + ob));
    mem_w32(A_SLOT_CTRL + ob, t);
    const u32 ra = A_RESULTS + ((u32)a << 3), rb = A_RESULTS + ((u32)b << 3);
    u8 tmp[8];  // mem_copy(ra, sp+16, 8)
    for (u32 i = 0; i < 8; ++i) tmp[i] = mem_u8(ra + i);
    mem_copy(rb, ra, 8);
    for (u32 i = 0; i < 8; ++i) mem_w8(rb + i, tmp[i]);  // mem_copy(sp+16, rb, 8)
}

// N64 0x800EE640 (+ fragment 0x800EE69C, cut by IDA after the history record is cleared): sets up the current stage's
// match from its descriptor. Steps:
//  - clears the history record's four slot words; the category byte c (+13) gives the category word 0x800A957C
//    (jump tables 0x801036E8 on c - 4 and 0x80103728 on c): 0 single 0x01, 1 tag 0x02, 2 triple threat 0x04,
//    3 handicap 0x08, 4 cage 0x10, 5-8 ladder 0x41 / 0x42 / 0x44 / 0x48, 9 Royal Rumble 0x200,
//    10-12 guest referee 0x81 / 0x84 / 0x88, 13 0x200, 14 / 15 single 0x01 with run-ins, 16 0x08, 17 ironman 0x101,
//    18 / 19 handicap 0x08 with run-ins (run-in categories set s7);
//  - the entrant count from 0x800F8D98[c] (Royal Rumble: 36), c into the history record +8, the four slots' name
//    ids to -1, the line-up bytes 0x8009ED24-27 to 0, all 101 roster name ids to 0xFFFF;
//  - 5 or more entrants: the Rumble line-up (champ_rumble_lineup on descriptor +6; its length becomes the count);
//    otherwise each slot from line-up entry +6 + slot (ovla_800EC554), and in run-in categories slots 2-3 also get a
//    run-in condition (champ_runin_condition of the entry's byte +11) in 0x800AA070[slot];
//  - 0x800457AC = the count; empty slots (name id <= 0) get controller, bank and name -1; the history record gets
//    each slot's word (name & 0xFFF | bank << 12); unused roster name ids (0, and every entry past the count) 0xFFFF;
//  - the title: 0x800AA084 = (+12 & 0xF) - 1; when set, 0x800BD5A2[slot] = title + 1 for the holders: path 7 puts it
//    on slots 2 and 3 in a tag match (category 0x2), else on slot 1; other paths on each slot whose name id equals
//    0x80097EF0 (path 1: or 0x80097EF2);
//  - arena 0x800BD5A0 = +10 & 0xF, match arena 0x800A10F1 = champ_arena_variant; 0x801064C4 = (+10 bit 0x80 ? 1 : 0)
//    | (run-in category ? 2 : 0); then rules preset +14 (rules_preset_load) and ovlc_80135728(0).
void champ_match_setup() {
    const u32 hist = A_HIST + (u32)mem_u8(A_HIST_IDX) * 10;  // s5
    mem_w16(hist + 6, 0);
    mem_w16(hist + 4, 0);
    mem_w16(hist + 2, 0);
    mem_w16(hist + 0, 0);

    // 0x800EE69C (fragment): the category word.
    s32 runins = 0;  // s7
    u32 cat = 0;     // v1
    u32 c = mem_u8(desc() + 13);
    switch (c - 4) {  // jump table 0x801036E8 (c 4-19)
    case 0: cat |= 0x10; break;
    case 1: case 2: case 3: case 4: cat |= 0x40; break;
    case 6: case 7: case 8: cat |= 0x80; break;
    case 13: cat |= 0x100; break;
    case 10: case 11: case 14: case 15: runins = -1; break;
    default: break;  // 5 (c 9), 9 (c 13), 12 (c 16) and c < 4
    }
    c = mem_u8(desc() + 13);
    switch (c) {  // jump table 0x80103728 (c 0-19)
    case 0: case 5: case 10: case 14: case 15: case 17: cat |= 0x1; break;
    case 1: case 6: cat |= 0x2; break;
    case 2: case 7: case 11: cat |= 0x4; break;
    case 3: case 8: case 12: case 16: case 18: case 19: cat |= 0x8; break;
    case 9: case 13: cat |= 0x200; break;
    default: break;  // 4 (cage) and c >= 20
    }
    mem_w32(A_CATEGORY, cat);
    c = mem_u8(desc() + 13);
    s32 count = mem_u8(A_ENTRANTS + (c & 0xFF));  // s4
    mem_w8(hist + 8, (u8)c);
    mem_w32(A_SLOT_NAME + 12, 0xFFFFFFFFu);
    mem_w32(A_SLOT_NAME + 8, 0xFFFFFFFFu);
    mem_w32(A_SLOT_NAME + 4, 0xFFFFFFFFu);
    mem_w32(A_SLOT_NAME + 0, 0xFFFFFFFFu);
    mem_w8(A_LINEUP + 3, 0);
    mem_w8(A_LINEUP + 2, 0);
    mem_w8(A_LINEUP + 1, 0);
    mem_w8(A_LINEUP + 0, 0);
    for (s32 i = 100; i >= 0; --i)  // from 0x800BD598 down
        mem_w16(A_ROSTER_NAME + ((u32)i << 1), 0xFFFF);

    if (count >= 5) {
        count = champ_rumble_lineup(mem_u16(desc() + 6));
    } else {
        s32 entry = mem_u16(desc() + 6);  // s0
        u32 eb = A_LINEUP_BYTES + (u32)entry * 12;  // s3 + 1
        for (s32 slot = 0; slot < count; ++slot) {
            ovla_800EC554(entry, slot);
            if (runins != 0 && slot >= 2)
                mem_w32(A_RUNIN + ((u32)slot << 2), champ_runin_condition(mem_u8(eb)));
            eb += 12;
            ++entry;
        }
    }
    mem_w32(A_ENTRANT_COUNT, (u32)count);

    for (u32 s = 0; s < 4; ++s) {
        if (mem_s32(A_SLOT_NAME + (s << 2)) <= 0) {
            mem_w32(A_SLOT_CTRL + (s << 2), 0xFFFFFFFFu);
            mem_w32(A_SLOT_BANK + (s << 2), 0xFFFFFFFFu);
            mem_w32(A_SLOT_NAME + (s << 2), 0xFFFFFFFFu);
        }
        const u32 k = (s & 3) << 2;
        mem_w16(hist + (s << 1),
                (u16)((mem_u32(A_SLOT_NAME + k) & 0xFFF) | (mem_u32(A_SLOT_BANK + k) << 12)));
    }

    s32 i = 0;
    if (count > 0) {
        for (; i < count; ++i)
            if (mem_u16(A_ROSTER_NAME + ((u32)i << 1)) == 0)
                mem_w16(A_ROSTER_NAME + ((u32)i << 1), 0xFFFF);
    }
    for (; i < 101; ++i)
        mem_w16(A_ROSTER_NAME + ((u32)i << 1), 0xFFFF);

    // The title at stake and its holders.
    mem_w8(A_BELTS + 3, 0);
    mem_w8(A_BELTS + 2, 0);
    mem_w8(A_BELTS + 1, 0);
    mem_w8(A_BELTS + 0, 0);
    const u32 title = mem_u8(desc() + 12) & 0xF;  // a0
    mem_w32(A_TITLE_SEL, title - 1);
    if ((s32)(title - 1) >= 0) {
        if (mem_u8(A_PATH) == 7) {
            if (mem_u32(A_CATEGORY) & 0x2) {
                mem_w8(A_BELTS + 2, (u8)title);
                mem_w8(A_BELTS + 3, (u8)title);
            } else {
                mem_w8(A_BELTS + 1, (u8)title);
            }
        } else {
            for (u32 s = 0; s < 4; ++s) {
                const u32 name = mem_u32(A_SLOT_NAME + (s << 2));
                if (name == mem_u16(A_WORDS + 4) ||
                    (mem_u8(A_PATH) == 1 && name == mem_u16(A_WORDS + 6)))
                    mem_w8(A_BELTS + s, (u8)(mem_s32(A_TITLE_SEL) + 1));
            }
        }
    }

    // Arena, rule flags, rules preset.
    const u32 arena = mem_u8(desc() + 10) & 0xF;
    mem_w8(A_ARENA_ID, (u8)arena);
    mem_w8(A_MATCH_ARENA, (u8)champ_arena_variant((s32)arena, (mem_u8(desc() + 10) >> 4) & 7));
    if (mem_u8(desc() + 10) & 0x80)
        mem_w16(A_RULE_FLAGS, 1);
    else
        mem_w16(A_RULE_FLAGS, 0);
    if (runins != 0)
        mem_w16(A_RULE_FLAGS, (u16)(mem_u16(A_RULE_FLAGS) | 0x2));
    rules_preset_load(mem_u8(desc() + 14));
    ovlc_80135728(0);
}

// N64 0x800EEB0C: whether the stage's match is skipped: descriptor +16 bits 0xF0 = 0x10 / 0x20 / 0x30 / 0x40 skip it
// (-1) when the choice byte 0x80097ED2 is 0 / 1 / 2 / 3; otherwise 0.
s32 champ_stage_skip() {
    const u32 v = mem_u16(desc() + 16) & 0xF0;
    u32 want;
    if (v == 32)
        want = 1;
    else if (v == 16)
        want = 0;
    else if (v == 48)
        want = 2;
    else if (v == 64)
        want = 3;
    else
        return 0;
    return mem_u8(A_CHOICE) == want ? -1 : 0;
}

// N64 0x800EEBAC: the end of a Championship path. Paths below 7 run ovla_800ED210 (returns 23); others set game mode
// 0x800A9578 = 12 and return 26. Then the money: reloads it from the save (save_money_load), and sets up the count-up
// of the run's winnings 0x80097ED8 onto it (0x80097EDC = the winnings, cut so the total stays <= 99999990;
// 0x80097EE0 = 0x80097ED8 = the money before), adds them to 0x80090B94 and saves it (save_money_store). Marks every
// chosen cell (0x80097F7C, 255 none) done (ovla_800ECCC4 of ovla_800ECC70(column, row)), stage 0, saves the progress
// (ovla_800ECFFC(1)) and sets step 11.
s32 champ_finish() {
    s32 ret = 23;  // s2
    if (mem_u8(A_PATH) < 7) {
        ovla_800ED210();
    } else {
        mem_w8(A_GAME_MODE, 12);
        ret = 26;
    }
    save_money_load();
    const u32 won = mem_u32(A_MONEY_SHOWN);
    const u32 money = mem_u32(A_MONEY);
    mem_w32(A_MONEY_ADD, won);
    mem_w32(A_MONEY_START, money);
    mem_w32(A_MONEY_SHOWN, money);
    if (0x05F5E0F5u < money + won)  // sltu: unsigned
        mem_w32(A_MONEY_ADD, 0x05F5E0F6u - money);
    mem_w32(A_MONEY_TICK, 0);
    mem_w32(A_MONEY, money + mem_u32(A_MONEY_ADD));
    save_money_store();
    for (s32 col = 0; col < 10; ++col) {
        const u32 cell = mem_u8(A_CELLS + (u32)col);
        if (cell == 255)
            continue;
        ovla_800ECCC4(ovla_800ECC70(col, (s32)(cell >> 4)));
    }
    mem_w16(A_STAGE, 0);
    ovla_800ECFFC(1);
    mem_w16(A_STEP, 11);
    return ret;
}

// N64 0x800EECE0: after a stage's match: picks the branch (champ_branch_pick), runs the title change for a title
// stage (descriptor +12 != 0: ovla_800EDFBC), unlocks the branch's item (+1: item_flag_set(0x800F8DAC[+1]) and saves
// the flags, save_bd910_store). A branch with a next stage (+4): results records reset (ovla_800EBC40(-1, -1, 1, -1)),
// next stage 0x80097EE4, the count-up from 0x80097ED8 of prize +2 * (10 - retries * (descriptor +15 >> 4)) / 10, the
// scene +6 to play; returns step 7. No next stage (lost): step 6 (retry prompt, choice reset) while retries
// 0x80097ED3 < descriptor +15 & 0xF, else step 10.
s32 champ_match_end() {
    const u32 rec = champ_branch_pick();  // s0
    if (mem_u8(desc() + 12) != 0)
        ovla_800EDFBC();
    const u32 item = mem_u8(rec + 1);
    if (item != 0) {
        item_flag_set(mem_u8(A_UNLOCK_ITEMS + item));
        save_bd910_store();
    }
    if (mem_u16(rec + 4) != 0) {
        ovla_800EBC40(-1, -1, 1, -1);
        mem_w16(A_NEXT_STAGE, mem_u16(rec + 4));
        const u32 d = desc();
        const u16 scene = mem_u16(rec + 6);
        mem_w32(A_MONEY_TICK, 0);
        mem_w32(A_MONEY_START, mem_u32(A_MONEY_SHOWN));
        mem_w16(A_NEXT_SCENE, scene);
        const s32 cut = (s32)mem_u8(A_RETRIES) * (s32)(mem_u8(d + 15) >> 4);
        const s32 prize = (s32)mem_u16(rec + 2) * (10 - cut);
        mem_w32(A_MONEY_ADD, (u32)(prize / 10));
        return 7;
    }
    if (mem_u8(A_RETRIES) < (u32)(mem_u8(desc() + 15) & 0xF)) {
        mem_w16(A_TOGGLE, 0);
        return 6;
    }
    return 10;
}

// N64 0x800EEE28: moves the Championship screen to its next step (rebuilding the branch map first, ovla_800EC9EC).
// By step 0x80097ED6: 0 loads the current stage's descriptor (ovla_800ED130) and shows step 0; 4 (the match) sets
// step 5, then either skips the match (champ_stage_skip: straight to champ_match_end's step) or sets it up
// (champ_match_setup, ovlc_80133FBC) and returns 21 (leave for the match); 5 (back from the match): cause word 0 (no
// result) shows step 2 again, else champ_match_end's step; 9: next stage 0xFFFF finishes the path (the column's cell
// recorded, champ_finish, step 11), else records the move (column / row of both stages into 0x80097F7B + index),
// loads the next stage, history index + 1, step 2. Other steps show themselves again. When the result is 23 (stay)
// the map scrolls to the stage (ovla_800EC6B4), the step is set (ovla_800EBB68) and font 6 loaded.
s32 champ_step_next() {
    s32 step = mem_u16(A_STEP);  // s0
    s32 ret = 23;                // s2
    ovla_800EC9EC();
    const u32 cur = mem_u16(A_STEP);
    if (cur == 4) {
        mem_w16(A_STEP, 5);
        if (champ_stage_skip() != 0) {
            step = champ_match_end();
        } else {
            ret = 21;
            champ_match_setup();
            ovlc_80133FBC();
        }
    } else if (cur == 0) {
        step = 0;
        ovla_800ED130(mem_u16(A_STAGE));
    } else if (cur == 5) {
        step = 2;
        if (mem_u32(A_CAUSE) != 0)
            step = champ_match_end();
    } else if (cur == 9) {
        if (mem_u16(A_NEXT_STAGE) == 0xFFFF) {
            step = 11;
            const s32 cell = ovla_800ECC00(mem_u16(A_STAGE));
            mem_w8(A_CELLS - 1 + mem_u8(A_HIST_IDX), (u8)((cell & 0xF) << 4));
            ret = champ_finish();
        } else {
            const s32 from = ovla_800ECC00(mem_u16(A_STAGE));
            const s32 to = ovla_800ECC00(mem_u16(A_NEXT_STAGE));
            mem_w8(A_CELLS - 1 + mem_u8(A_HIST_IDX), (u8)(((from & 0xF) << 4) | (to & 0xF)));
            step = 2;
            ovla_800ED130(mem_u16(A_NEXT_STAGE));
            mem_w8(A_HIST_IDX, (u8)(mem_u8(A_HIST_IDX) + 1));
        }
    }
    if (ret != 23)
        return ret;
    ovla_800EC6B4();
    ovla_800EBB68(step);
    font_load(6);
    return ret;
}

// N64 0x800EEFE0: the Championship screen's answer to a dialog choice `item` (other = item is not the dialog
// 0x80159F7C). By step (jump table 0x80103778): 0: other: choice 1 and step 1 (the quit prompt), else step 2 and the
// dialog closed; 1: choice 0 returns 22 (quit), else back to step 0; 2: the dialog itself: step 3, retries 0, plays
// the stage's scene (descriptor +2, kept in 0x80097EE8) through ovla_800ED628; other: sound 1043, saves the progress
// (ovla_800ECFFC(0)), dialog closed, 0x80159F6C = 0; 6 (retry prompt): choice 1 starts menu transition 42, else
// step 4 with one more retry and champ_step_next; 8: plays the scene 0x80097EE8 if any, else step 9 and
// champ_step_next; 10: menu transition 42; 3-5, 7, 9 and others: nothing. Returns 23 (stay) unless noted.
s32 champ_screen_event(u32 item) {
    const u32 dialog = mem_u32(A_DIALOG);
    const u32 step = mem_u16(A_STEP);
    const s32 other = -(s32)(item != dialog);  // a0
    s32 ret = 23;                              // s0
    if (step >= 11)
        return ret;
    switch (step) {
    case 0:
        if (other != 0) {
            mem_w16(A_TOGGLE, 1);
            ovla_800EBB68(1);
            return ret;
        }
        ovla_800EBB68(2);
        {
            const u32 dlg = mem_u32(A_DIALOG);
            mem_w16(dlg + 210, (u16)(mem_u16(dlg + 210) | 0x1));
        }
        return ret;
    case 1:
        if (mem_s16(A_TOGGLE) == 0)
            return 22;
        ovla_800EBB68(0);
        return ret;
    case 2:
        if (other == 0) {
            const u32 d = desc();
            mem_w16(A_STEP, 3);
            mem_w8(A_RETRIES, 0);
            const u16 scene = mem_u16(d + 2);
            mem_w16(A_NEXT_SCENE, scene);
            ovla_800ED628(scene);
            return ret;
        }
        sfx_play(1043);
        ovla_800ECFFC(0);
        {
            const u32 dlg = mem_u32(A_DIALOG);
            mem_w16(dlg + 210, (u16)(mem_u16(dlg + 210) | 0x1));
        }
        mem_w16(A_DIALOG_SEL, 0);
        return ret;
    case 6:
        if (mem_s16(A_TOGGLE) != 0) {
            mem_w32(A_TRANSITION, 42);
            mem_w32(A_MENU_RESULT, 0);
            return ret;
        }
        mem_w16(A_STEP, 4);
        mem_w8(A_RETRIES, (u8)(mem_u8(A_RETRIES) + 1));
        return champ_step_next();
    case 8: {
        const u32 scene = mem_u16(A_NEXT_SCENE);
        if (scene != 0) {
            ovla_800ED628((s32)scene);
            return ret;
        }
        mem_w16(A_STEP, 9);
        return champ_step_next();
    }
    case 10:
        mem_w32(A_TRANSITION, 42);
        mem_w32(A_MENU_RESULT, 0);
        return ret;
    default:  // 3, 4, 5, 7, 9
        return ret;
    }
}

// N64 0x800EF190: one frame of the money count-up: -1 when done (0x80104C20 == 0x80097EDC); A (0x8000) finishes it
// at once (the shown money 0x80097ED8 gets the rest; returns -1); otherwise 10 more counted and shown, with sound
// 1055 on every other tick (when the new count / 10 is odd), returning 0.
s32 champ_money_tick() {
    const s32 done = mem_s32(A_MONEY_TICK);  // a1
    const s32 add = mem_s32(A_MONEY_ADD);    // v1
    if (done == add)
        return -1;
    if (mem_u16(A_PAD_PRESSED) & 0x8000) {
        mem_w32(A_MONEY_TICK, (u32)add);
        mem_w32(A_MONEY_SHOWN, (u32)(mem_s32(A_MONEY_SHOWN) + (add - done)));
        return -1;
    }
    const s32 n = done + 10;
    mem_w32(A_MONEY_TICK, (u32)n);
    mem_w32(A_MONEY_SHOWN, (u32)(mem_s32(A_MONEY_SHOWN) + 10));
    if ((n / 10) & 1)
        sfx_play(1055);
    return 0;
}

// N64 0x800EF24C: returns 0x80102B38 (8, or 15 in step 0; set every frame by champ_screen_frame; its reader is
// outside this group, a guess: the help line / button guide shown).
s32 champ_help_id() { return mem_s32(A_HELP_ID); }

// N64 0x800EF258: the Championship screen's per-frame work by step (jump table 0x801037A8): 0x80102B38 = 8, then
// 0: 0x80102B38 = 15, page 1 (ovla_800F2860), map scroll (ovla_800EC76C); 1: page 2 and up / down (0xC00 repeat)
// flips the choice 0x801066D8; 2: map scroll, page 3; 3: page 3; 4 / 5: page 5; 6: page 8 and the choice flip;
// 7: the money count-up, when done step 8 (ovla_800EBB68), page 6; 8: page 6; 9: nothing; 10: page 9;
// 11: page 11 and the count-up, when done menu transition 109.
void champ_screen_frame() {
    const u32 step = mem_u16(A_STEP);
    mem_w32(A_HELP_ID, 8);
    if (step >= 12)
        return;
    switch (step) {
    case 0:
        mem_w32(A_HELP_ID, 15);
        ovla_800F2860(1);
        ovla_800EC76C();
        return;
    case 1:
    case 6:
        ovla_800F2860(step == 1 ? 2 : 8);
        if (mem_u16(A_PAD_REPEAT) & 0xC00)
            mem_w16(A_TOGGLE, (u16)(mem_u16(A_TOGGLE) ^ 0x1));
        return;
    case 2:
        ovla_800EC76C();
        ovla_800F2860(3);
        return;
    case 3:
        ovla_800F2860(3);
        return;
    case 4:
    case 5:
        ovla_800F2860(5);
        return;
    case 7:
        if (champ_money_tick() != 0)
            ovla_800EBB68(8);
        ovla_800F2860(6);
        return;
    case 8:
        ovla_800F2860(6);
        return;
    case 10:
        ovla_800F2860(9);
        return;
    case 11:
        ovla_800F2860(11);
        if (champ_money_tick() != 0)
            mem_w32(A_TRANSITION, 109);
        return;
    default:  // 9
        return;
    }
}

// N64 0x800EF384: puts a wrestler word (name id bits 0-11, bank bits 12-15) in slot `slot`: name id 0x800A4038 and
// roster record name 0x800BD4D0, bank 0x800A8958 / 0x800A9358, the results record 0x80097FB8 fresh (health 100, five
// regions 50, two zero bytes), CPU level 3 (0x8009ED10 and roster 0x800A98E0). Word 0 empties the slot (name -1,
// roster name 0xFFFF, bank 0). Either way controller word 0x800A6028 = 0.
void slot_wrestler_set(s32 slot, s32 word) {
    const u32 r = A_RESULTS + ((u32)slot << 3);
    const u32 o4 = (u32)slot << 2, o2 = (u32)slot << 1;
    if (word == 0) {
        mem_w32(A_SLOT_NAME + o4, 0xFFFFFFFFu);
        mem_w16(A_ROSTER_NAME + o2, 0xFFFF);
        mem_w32(A_SLOT_BANK + o4, 0);
    } else {
        const u32 name = (u32)word & 0xFFF;
        mem_w32(A_SLOT_NAME + o4, name);
        mem_w16(A_ROSTER_NAME + o2, (u16)name);
        const u32 bank = ((u32)word >> 12) & 0xF;
        mem_w32(A_SLOT_BANK + o4, bank);
        mem_w8(A_ROSTER_BANK + (u32)slot, (u8)bank);
        mem_w8(r + 0, 100);
        mem_w8(r + 5, 50);
        mem_w8(r + 4, 50);
        mem_w8(r + 3, 50);
        mem_w8(r + 2, 50);
        mem_w8(r + 1, 50);
        mem_w8(r + 7, 0);
        mem_w8(r + 6, 0);
        mem_w16(A_CPU_LEVEL + o2, 3);
        mem_w8(A_ROSTER_CPU + (u32)slot, 3);
    }
    mem_w32(A_SLOT_CTRL + o4, 0);
}

}  // namespace nm
