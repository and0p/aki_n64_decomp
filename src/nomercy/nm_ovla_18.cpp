// ovl_a 0x800ECEF0-0x800EE1F0 (shared menu / mode code, first overlay slot, read in the ovl_c build): the Championship
// mode's progress block at 0x80097ED0 (loaded from / stored to the save, set up when a title path starts), the set-up
// of a scene's entrants, and the branch conditions that choose the next stage from the last match's result.
// Static port from the asm, not yet run against a recording.
#include "nm_ovla_18.h"
#include "nm_libultra.h"
#include "nm_main_attires.h"
#include "nm_main_text_objects.h"

namespace nm {

namespace {

enum : u32 {
    // The Championship progress block (main-segment bss, kept across overlays and saved by champ_progress_save).
    A_COLUMN = 0x80097ED0,        // u8: the current column of the path's branch map + 1 (1 at the start)
    A_PATH = 0x80097ED1,          // u8: the title path (0-6; index of the title record 0x800A3EB0 and of 0x800F8E90)
    A_ED2 = 0x80097ED2,           // u8: tested 0-3 by champ_cond_result's masks 0x10000-0x40000 (set elsewhere)
    A_ED3 = 0x80097ED3,           // u8: cleared at the start of a path
    A_STAGE = 0x80097ED4,         // u16: the current stage (index of 0x800F8FA4); 0 in the save = no progress
    A_STEP = 0x80097ED6,          // u16: the Championship screen's step (11 tested by champ_start; 0 / 2 set here)
    A_ED8 = 0x80097ED8,           // u32: cleared at the start of a path; saved as a u16 (meaning not known here)
    A_EEA = 0x80097EEA,           // u16: the scene record's u16 +2 (champ_scene_setup)
    A_WORDS = 0x80097EEC,         // u16[8]: wrestler ids (12 bits): [0] the player, [1] the partner (paths 1 / 6),
                                  //   [2] / [3] the opponents (the title holders), [4] the previous opponent
    A_ATTIRES = 0x80097EFC,       // u8[8]: the attire (0-3) of each A_WORDS entry
    A_RESULTS = 0x80097F04,       // 2 x 8-byte results records (reset by ovlc_80109238)
    A_DESC = 0x80097F14,          // u32: pointer to the current stage's 18-byte descriptor (0x800F8FA4 + 18 x stage)
    A_COLUMNS = 0x80097F18,       // 10 x 10-byte column records (100 bytes; 0x80097F0E + 10 x A_COLUMN is the current)
    A_F7C = 0x80097F7C,           // u8[10]: set to 255 at the start of a path
    A_SEEN = 0x80097F86,          // u8[49]: the stages seen bits (ovla_800ECCC4)
    A_PROFILES = 0x80097FE0,      // 101 x 276-byte wrestler profiles (profile_fill)
    // main segment
    A_RUMBLE_COUNT = 0x800457AC,  // s32: Royal Rumble entrants (match_init copies it to 0x80159210)
    A_LAST_ARENA = 0x8009FDF1,         // u8: the last match's arena (match_record_fall)
    A_MINUTES = 0x8009FDF2,       // u8: the last match's clock, minutes
    A_STATS_A = 0x8009FDF8,       // u16[4][4]: attacks landed by slot (row) on slot (column)
    A_STATS_C = 0x8009FE38,       // u16[4][4]: the third statistics table (move_event codes)
    A_FALL_TIMES = 0x8009FE58,    // s32[4]: each loser's fall time in seconds
    A_RESULT_FLAGS = 0x8009FE68,  // u32: result bits (bonus bits per slot)
    A_RESULT_CAUSE = 0x800A10EC,  // u32: the last fall's cause word: bits 0-3 the winning slots, 4-7 the losing
                                  //   slots, 0x4000 pin, 0x2000 submission, 0x10000 count-out, 0x80000 over the top
    A_PROMPT_PARAM = 0x800A10D4,  // s32: the menu prompt's parameter
    A_TALLY_WINS_A = 0x800A3DC2,  // u8: slot 0's fall tally +0x02 (wins, column A); 28 bytes a slot
    A_TALLY_WINS_B = 0x800A3DD6,  // u8: slot 0's fall tally +0x16 (wins, column B)
    A_TALLY_ENTRANT = 0x800A3DD8, // s32: slot 0's fall tally +0x18: the entrant the slot holds
    A_TITLES = 0x800A3EB0,        // 7 x 52-byte title records: +2 / +3 the holders' wrestler indexes, +4 / +5 attires
    A_SLOT_NAME = 0x800A4038,     // s32[4]: each slot's roster word (-1 empty)
    A_SLOT_BANK = 0x800A8958,     // s32[4]: each slot's attire (name bank)
    A_SCENE_STEP = 0x800A872C,    // s32: the menu step machine's step (41 set here)
    A_ENTRANT_ATTIRE = 0x800A9358,// u8[]: each entrant's attire
    A_MENU_RESULT = 0x800A93C4,   // s32: the menu step machine's result word
    A_PATH_PICK = 0x800A9579,     // u8: the title path chosen in the menu
    A_CATEGORY = 0x800A957C,      // u32: the match category word (match_rules.md: 0x04 triple threat, 0x08 handicap)
    A_ENTRY0 = 0x800A95A0,        // 12-byte entrant entries: u16 +0 roster word, u8 +2 attire
    A_TITLE_SEL = 0x800AA084,     // s32: a title index (-1 here)
    A_ENTRANT_NAME = 0x800BD4D0,  // u16[101]: each entrant's roster word (0xFFFF empty)
    A_ARENA_ID = 0x800BD5A0,      // u8: the arena to build
    A_BD5A2 = 0x800BD5A2,         // u8[4]: per-slot byte from the roster-set entry's u16 +10
    A_TOKEN_NAMES = 0x800BD900,   // u16[8]: the text 'C' tokens' names (id | bank << 12)
    // ovl_a data
    A_PATH_TABLE = 0x800F8E90,    // 7 x 28 bytes: u16 +0 the path's first stage, +2 the first stage when the player
                                  //   already holds the path's title, then the column bounds (ovla_800ECDCC)
    A_PATH_UNLOCK = 0x800F8DBC,   // u8[7]: the unlock flag of each path (168-174)
    A_STAGE_DESC = 0x800F8FA4,    // 18-byte stage descriptors: u8 +10 low nibble the arena, u8 +12 bit 0x10
    A_ROSTER_SETS = 0x800FBE68,   // 12-byte roster-set entries (ovla_800EC554); u16 +10 read here
    A_SCENES = 0x80102030,        // 6-byte scene records: u16 +0 first roster-set entry, u16 +2, u8 +4 count
    A_SLOT_ORDER = 0x801036C0,    // s32[4] {0, 1, 2, 3}: champ_rumble_order's starting order
};

inline u32 path_byte() { return mem_u8(A_PATH); }

} // namespace

// N64 0x800ECEF0: loads the Championship progress from the save record (ovla_800E3934, save + 0x6D5C) when its u16 +0
// (the stage) is non-zero: the stage; the path and column from ovla_800ECDCC(stage) ((path << 4) | column); the eight
// line-up words +2.. (12-bit id, bits 12-13 the attire); +18 the u16 0x80097ED8; +20 the 100 column bytes; +120 the
// two results records; +136 the 10 bytes 0x80097F7C. The 49 stages-seen bytes +146 are copied in either case (an
// empty record's too). Returns the stage (0 = no saved progress).
u16 champ_progress_load() {
    const u32 rec = ovla_800E3934();
    if (mem_u16(rec + 0) != 0) {
        mem_w16(A_STAGE, mem_u16(rec + 0));
        const u32 loc = (u32)ovla_800ECDCC((s32)mem_u16(rec + 0));
        mem_w8(A_PATH, (u8)((loc >> 4) & 0xF));
        mem_w8(A_COLUMN, (u8)((loc & 0xF) + 1));
        for (u32 i = 0; i < 8; i++) {
            mem_w16(A_WORDS + 2 * i, (u16)(mem_u16(rec + 2 + 2 * i) & 0xFFF));
            mem_w8(A_ATTIRES + i, (u8)((mem_u16(rec + 2 + 2 * i) >> 12) & 3));
        }
        mem_w32(A_ED8, mem_u16(rec + 18));
        mem_copy(rec + 20, A_COLUMNS, 100);
        mem_copy(rec + 120, A_RESULTS, 16);
        mem_copy(rec + 136, A_F7C, 10);
    }
    mem_copy(rec + 146, A_SEEN, 49);
    return mem_u16(rec + 0);
}

// N64 0x800ECFFC: the reverse of champ_progress_load: the stage, the eight words (id | attire << 12), 0x80097ED8 as
// a u16, the column bytes, the results records, 0x80097F7C and the stages-seen bytes into the save record, then
// writes the save (ovla_800E3944; its result is returned). The argument register is not read.
s32 champ_progress_save() {
    const u32 rec = ovla_800E3934();
    mem_w16(rec + 0, mem_u16(A_STAGE));
    for (u32 i = 0; i < 8; i++) {
        const u32 k = i & 7;
        mem_w16(rec + 2 + 2 * i, (u16)((mem_u16(A_WORDS + 2 * k) & 0xFFF) | ((u32)mem_u8(A_ATTIRES + k) << 12)));
    }
    mem_w16(rec + 18, (u16)mem_u32(A_ED8));
    mem_copy(A_COLUMNS, rec + 20, 100);
    mem_copy(A_RESULTS, rec + 120, 16);
    mem_copy(A_F7C, rec + 136, 10);
    mem_copy(A_SEEN, rec + 146, 49);
    return ovla_800E3944();
}

// N64 0x800ED0D8: entering the Championship screen: with saved progress (champ_progress_load), step 0 and the next
// step's code from ovla_800EEE28 (then font 6); without, step 2 and 22.
s32 champ_resume() {
    s32 r = 22;
    if (champ_progress_load() != 0) {
        mem_w16(A_STEP, 0);
        r = ovla_800EEE28();
        font_load(6);
        return r;
    }
    mem_w16(A_STEP, 2);
    return r;
}

// N64 0x800ED130: makes `stage` the current stage: 0x80097ED4 and its descriptor pointer 0x800F8FA4 + 18 x stage.
void champ_stage_set(s32 stage) {
    mem_w16(A_STAGE, (u16)stage);
    mem_w32(A_DESC, A_STAGE_DESC + 18u * (u32)stage);
}

// N64 0x800ED15C: the current holder of path `path`'s title as a word (wrestler_roster_word of the holder's index
// | attire << 12), or 0 while the path's unlock flag (ovla_800ECEC8) is clear. Path 7 means the second holder of
// title 1 (the tag titles: +3 / +5); other paths the first holder of their title (+2 / +4).
s32 champ_title_holder_word(s32 path) {
    const s32 title = (path == 7) ? 1 : path;
    s32 word = 0;
    if (ovla_800ECEC8(title) != 0) {
        const u32 rec = A_TITLES + 52u * (u32)title;
        s32 id;
        u32 attire;
        if (path == 7) {
            id = wrestler_roster_word(mem_u8(rec + 3)) & 0xFFF;
            attire = mem_u8(rec + 5);
        } else {
            id = wrestler_roster_word(mem_u8(rec + 2)) & 0xFFF;
            attire = mem_u8(rec + 4);
        }
        word = id | (s32)(attire << 12);
    }
    return word;
}

// N64 0x800ED210: the path's title is won: the first time (unlock flag 0x800F8DBC[path] clear) sets that flag and
// stores the flags in the save (ovla_800E2C44); then makes the player and the partner (words [0] / [1], attires
// read as signed bytes) the title's holders (ovla_800E665C).
void champ_title_won() {
    if (ovla_800ECEC8((s32)mem_u8(A_PATH)) == 0) {
        ovla_800D9A10((s32)mem_u8(A_PATH_UNLOCK + mem_u8(A_PATH)));
        ovla_800E2C44();
    }
    ovla_800E665C((s32)mem_u8(A_PATH), (s32)mem_u16(A_WORDS + 0), (s32)mem_s8(A_ATTIRES + 0),
                  (s32)mem_u16(A_WORDS + 2), (s32)mem_s8(A_ATTIRES + 1));
}

// N64 0x800ED28C: starts a title path (font 6 first). At step 11 only sets the screen to 11. Otherwise: column 1,
// 0x80097ED8 / ED3 cleared, the path from the menu (0x800A9579); the eight words and attires cleared, then the
// player = entrant 0 (0x800A95A0); the partner = entrant 1 on path 1 (tag), or the player's pair
// (ovla_800EBEF8) on path 6. Both results records reset. For paths 0-6 the opponents ([2] / [3]) are the title's
// holders (champ_title_holder_word; path 1 also its second holder, 7), or when the path is still locked a default
// pick (ovla_800EBF70; path 6 the pair of [2]). When the player (or on path 1 the team: the partner holding one
// belt counts as the player) already holds the title, the opponents are the player's team and the path starts at
// its alternate first stage (0x800F8E90 + 28 x path, +2); otherwise at +0. Then screen 2, the column records
// cleared, 0x80097F7C-85 set to 255 and the branch map built. Returns 23.
s32 champ_start() {
    font_load(6);
    if (mem_u16(A_STEP) == 11) {
        ovla_800EBB68(11);
        return 23;
    }
    mem_w8(A_COLUMN, 1);
    mem_w32(A_ED8, 0);
    mem_w8(A_ED3, 0);
    mem_w8(A_PATH, mem_u8(A_PATH_PICK));
    for (u32 i = 0; i < 8; i++) {
        mem_w8(A_ATTIRES + i, 0);
        mem_w16(A_WORDS + 2 * i, 0);
    }
    const u16 player = mem_u16(A_ENTRY0 + 0);
    const u8 player_attire = mem_u8(A_ENTRY0 + 2);
    mem_w16(A_WORDS + 0, player);
    mem_w8(A_ATTIRES + 0, player_attire);
    if (path_byte() == 1) {
        mem_w16(A_WORDS + 2, mem_u16(A_ENTRY0 + 12 + 0));
        mem_w8(A_ATTIRES + 1, mem_u8(A_ENTRY0 + 12 + 2));
    } else if (path_byte() == 6) {
        const u32 pair = ovla_800EBEF8((u32)((player & 0xFFF) | ((u32)player_attire << 12)), 0) & 0xFFFF;
        mem_w16(A_WORDS + 2, (u16)(pair & 0xFFF));
        mem_w8(A_ATTIRES + 1, (u8)(((s32)pair >> 12) & 3));
    }
    ovlc_80109238(A_RESULTS + 0);
    ovlc_80109238(A_RESULTS + 8);

    u32 first;  // u16 read from the path table
    const u32 path = path_byte();
    if (path >= 7) {
        first = mem_u16(A_PATH_TABLE + 28u * path + 0);
    } else {
        s32 s0 = champ_title_holder_word((s32)path);
        bool holds;
        if (path_byte() == 1) {
            // Tag titles: a holder equal to the partner counts as the player.
            if ((u32)(s0 & 0xFFF) == mem_u16(A_WORDS + 0)) {
                holds = true;
            } else {
                if ((u32)(s0 & 0xFFF) == mem_u16(A_WORDS + 2)) {
                    s0 = (s32)((mem_u16(A_WORDS + 0) & 0xFFF) | ((u32)mem_u8(A_ATTIRES + 0) << 12));
                } else {
                    s0 = champ_title_holder_word(7);
                    if ((u32)(s0 & 0xFFF) == mem_u16(A_WORDS + 2))
                        s0 = (s32)((mem_u16(A_WORDS + 0) & 0xFFF) | ((u32)mem_u8(A_ATTIRES + 0) << 12));
                }
                holds = (u32)(s0 & 0xFFF) == mem_u16(A_WORDS + 0);
            }
        } else {
            holds = (u32)(s0 & 0xFFF) == mem_u16(A_WORDS + 0);
        }
        if (holds) {
            // The player's team defends: the opponents' words are the player's and the partner's.
            mem_w16(A_WORDS + 4, mem_u16(A_WORDS + 0));
            mem_w8(A_ATTIRES + 2, mem_u8(A_ATTIRES + 0));
            mem_w16(A_WORDS + 6, mem_u16(A_WORDS + 2));
            mem_w8(A_ATTIRES + 3, mem_u8(A_ATTIRES + 1));
            first = mem_u16(A_PATH_TABLE + 28u * path_byte() + 2);
        } else {
            s32 s1 = 0;
            s0 = champ_title_holder_word((s32)path_byte());
            if (s0 != 0) {
                if (path_byte() == 1)
                    s1 = champ_title_holder_word(7);
                else if (path_byte() == 6)
                    s1 = ovla_800EBEF8((u32)s0, 0) & 0xFFFF;
            } else {
                s0 = ovla_800EBF70((s32)path_byte()) & 0xFFFF;
                if (path_byte() == 1)
                    s1 = ovla_800EBF70(7) & 0xFFFF;
                else if (path_byte() == 6)
                    s1 = ovla_800EBEF8((u32)s0, 0) & 0xFFFF;
            }
            mem_w16(A_WORDS + 4, (u16)(s0 & 0xFFF));
            mem_w8(A_ATTIRES + 2, (u8)((s0 >> 12) & 3));
            if (s1 != 0) {
                mem_w16(A_WORDS + 6, (u16)(s1 & 0xFFF));
                mem_w8(A_ATTIRES + 3, (u8)((s1 >> 12) & 3));
            }
            first = mem_u16(A_PATH_TABLE + 28u * path_byte() + 0);
        }
    }
    champ_stage_set((s32)first);
    ovla_800EBB68(2);
    mem_zero(A_COLUMNS, 100);
    for (s32 i = 9; i >= 0; i--)  // 0x80097F85 down to 0x80097F7C
        mem_w8(A_F7C + (u32)i, 255);
    ovla_800EC9EC();
    return 23;
}

// N64 0x800ED628: sets up scene `scene` (record 0x80102030 + 6 x scene: u16 +0 the first roster-set entry, u16 +2,
// u8 +4 the number of entrants): the four slots' roster words 0x800A4038 = -1, the 101 profiles cleared, the 101
// entrant words 0x800BD4D0 = 0xFFFF and the eight text-token names cleared; then for each entrant i: ovla_800EC554
// (entry + i, i) fills it; token name i & 7 = its id | attire << 12; its profile 0x80097FE0 + 276 x i
// (profile_fill); for i < 4 the byte 0x800BD5A2[i] = the entry's u16 +10. Finally 0x80097EEA = the record's u16 +2,
// the title index 0x800AA084 = -1, the cause word, menu result and prompt parameter cleared, the menu step 41 and the
// arena 0x800BD5A0 = the stage descriptor's byte +10 & 15.
void champ_scene_setup(s32 scene) {
    const u32 rec = A_SCENES + 6u * (u32)scene;
    mem_w32(A_SLOT_NAME + 12, 0xFFFFFFFFu);
    mem_w32(A_SLOT_NAME + 8, 0xFFFFFFFFu);
    mem_w32(A_SLOT_NAME + 4, 0xFFFFFFFFu);
    mem_w32(A_SLOT_NAME + 0, 0xFFFFFFFFu);
    mem_zero(A_PROFILES, 27876);  // 101 x 276
    for (s32 i = 100; i >= 0; i--)
        mem_w16(A_ENTRANT_NAME + 2u * (u32)i, 0xFFFF);
    for (s32 i = 7; i >= 0; i--)
        mem_w16(A_TOKEN_NAMES + 2u * (u32)i, 0);
    for (s32 i = 0; i < (s32)mem_u8(rec + 4); i++) {
        ovla_800EC554((s32)mem_u16(rec + 0) + i, i);
        const u32 k = (u32)i & 7;
        mem_w16(A_TOKEN_NAMES + 2u * (u32)i,
                (u16)((mem_u16(A_ENTRANT_NAME + 2 * k) & 0xFFF) | ((u32)mem_u8(A_ENTRANT_ATTIRE + k) << 12)));
        profile_fill((s32)mem_u16(A_ENTRANT_NAME + 2u * (u32)i), (s32)mem_u8(A_ENTRANT_ATTIRE + (u32)i),
                     A_PROFILES + 276u * (u32)i);
        if (i < 4) {
            const u32 entry = (u32)mem_u16(rec + 0) + (u32)i;
            mem_w8(A_BD5A2 + (u32)i, (u8)mem_u16(A_ROSTER_SETS + 10 + 12u * entry));
        }
    }
    mem_w16(A_EEA, mem_u16(rec + 2));
    const u8 arena = mem_u8(mem_u32(A_DESC) + 10);
    mem_w32(A_TITLE_SEL, 0xFFFFFFFFu);
    mem_w32(A_RESULT_CAUSE, 0);
    mem_w32(A_SCENE_STEP, 41);
    mem_w32(A_MENU_RESULT, 0);
    mem_w32(A_PROMPT_PARAM, 0);
    mem_w8(A_ARENA_ID, (u8)(arena & 0xF));
}

// N64 0x800ED820: the slot (0-3) whose roster word 0x800A4038 is the player's (word [0]); 0 when none is.
s32 champ_player_slot() {
    const u32 player = mem_u16(A_WORDS + 0);
    for (s32 k = 0; k < 4; k++) {
        if (mem_u32(A_SLOT_NAME + 4u * (u32)k) == player)
            return k;
    }
    return 0;
}

// N64 0x800ED860: a match result code (1 / 2; a guess: 1 the player's side won, 2 lost) made the player's: in a
// triple threat (category 0x04) 1 when the player is in slot k (0-2) and result & 3 is k + 1, else 2; in a handicap
// match (0x08) with the player in slot 2 (the single side) 1 and 2 swap; otherwise the result unchanged.
s32 champ_result_for_player(s32 result) {
    const u32 cat = mem_u32(A_CATEGORY);
    if (cat & 4) {
        const u32 player = mem_u16(A_WORDS + 0);
        if (mem_u32(A_SLOT_NAME + 0) == player && (result & 3) == 1)
            return 1;
        if (mem_u32(A_SLOT_NAME + 4) == player && (result & 3) == 2)
            return 1;
        if (mem_u32(A_SLOT_NAME + 8) != player)
            return 2;
        if ((result & 3) == 3)
            return 1;
        return 2;
    }
    if (!(cat & 8))
        return result;
    if (mem_u32(A_SLOT_NAME + 8) != mem_u16(A_WORDS + 0))
        return result;
    if (result == 1)
        return 2;
    if (result != 2)
        return result;
    return 1;
}

// N64 0x800ED91C: the result unchanged when slot 0 holds the first opponent (word [2]); otherwise 1 and 2 swap.
s32 champ_result_vs_opponent(s32 result) {
    if (mem_u32(A_SLOT_NAME + 0) == mem_u16(A_WORDS + 4))
        return result;
    if (result == 1)
        return 2;
    if (result != 2)
        return result;
    return 1;
}

// N64 0x800ED958: one branch condition of a stage, by its mask (one value; result = the match's result code): -1
// when met, 1 when not (also for a mask not listed: 0, 3, 0x8000000, ...).
//   1 / 2: champ_result_for_player == 1 / == 2; 4: it is not 2; 5: champ_result_vs_opponent is not 2;
//   6: champ_result_vs_opponent == 2 and the cause word has 0x20000 or 0x80000 (over the top);
//   0x1000 / 0x2000: the match lasted under 3 / 5 minutes (0x8009FDF2);
//   0x10000 / 0x20000 / 0x30000 / 0x40000: the byte 0x80097ED2 is 0 / 1 / 2 / 3;
//   0x100000 / 0x400000 / 0x800000: the cause word's winner bit of slot 0 / 1 / 2 (0x1 / 0x2 / 0x4);
//   0x200000 / 0x1000000: its loser bit of slot 0 / 2 (0x10 / 0x40);
//   0x2000000: a losing slot k (bit 0x10 << k) whose result flag 0x8009FE68 bit 0x4 << k is set;
//   0x4000000: result flag 0x40; 0x10000000: the arena (0x8009FDF1) is 23; 0x20000000: a pinfall (0x4000);
//   0x40000000 / 0x80000000: the path is / is not 100% complete (ovla_800ECCF4).
s32 champ_cond_result(u32 mask, s32 result) {
    s32 r = 1;
    switch (mask) {
    case 1:
        if (champ_result_for_player(result) != 1)
            return 1;
        r = -1;
        break;
    case 2:
        if (champ_result_for_player(result) != 2)
            return 1;
        r = -1;
        break;
    case 4:
        if (champ_result_for_player(result) == 2)
            return 1;
        r = -1;
        break;
    case 5:
        if (champ_result_vs_opponent(result) == 2)
            return 1;
        r = -1;
        break;
    case 6:
        if (champ_result_vs_opponent(result) != 2)
            return 1;
        if ((mem_u32(A_RESULT_CAUSE) & 0xA0000) == 0)
            return 1;
        r = -1;
        break;
    case 0x1000:
        if (mem_u8(A_MINUTES) >= 3)
            return 1;
        r = -1;
        break;
    case 0x2000:
        if (mem_u8(A_MINUTES) >= 5)
            return 1;
        r = -1;
        break;
    case 0x10000:
        if (mem_u8(A_ED2) != 0)
            return 1;
        r = -1;
        break;
    case 0x20000:
        if (mem_u8(A_ED2) != 1)
            return 1;
        r = -1;
        break;
    case 0x30000:
        if (mem_u8(A_ED2) != 2)
            return 1;
        r = -1;
        break;
    case 0x40000:
        if (mem_u8(A_ED2) != 3)
            return 1;
        r = -1;
        break;
    case 0x100000:
        if ((mem_u32(A_RESULT_CAUSE) & 0x1) == 0)
            return 1;
        r = -1;
        break;
    case 0x200000:
        if ((mem_u32(A_RESULT_CAUSE) & 0x10) == 0)
            return 1;
        r = -1;
        break;
    case 0x400000:
        if ((mem_u32(A_RESULT_CAUSE) & 0x2) == 0)
            return 1;
        r = -1;
        break;
    case 0x800000:
        if ((mem_u32(A_RESULT_CAUSE) & 0x4) == 0)
            return 1;
        r = -1;
        break;
    case 0x1000000:
        if ((mem_u32(A_RESULT_CAUSE) & 0x40) == 0)
            return 1;
        r = -1;
        break;
    case 0x2000000: {
        const u32 cause = mem_u32(A_RESULT_CAUSE);
        if ((cause & 0x10) && (mem_u32(A_RESULT_FLAGS) & 0x4))
            return -1;
        if ((cause & 0x20) && (mem_u32(A_RESULT_FLAGS) & 0x8))
            return -1;
        if ((cause & 0x40) && (mem_u32(A_RESULT_FLAGS) & 0x10))
            return -1;
        if (!(cause & 0x80))
            return 1;
        if ((mem_u32(A_RESULT_FLAGS) & 0x20) == 0)
            return 1;
        r = -1;
        break;
    }
    case 0x4000000:
        if ((mem_u32(A_RESULT_FLAGS) & 0x40) == 0)
            return 1;
        r = -1;
        break;
    case 0x10000000:
        if (mem_u8(A_LAST_ARENA) != 23)
            return 1;
        r = -1;
        break;
    case 0x20000000:
        if ((mem_u32(A_RESULT_CAUSE) & 0x4000) == 0)
            return 1;
        r = -1;
        break;
    case 0x40000000:
        if (ovla_800ECCF4((s32)mem_u8(A_PATH)) != 100)
            return 1;
        r = -1;
        break;
    case 0x80000000u:
        if (ovla_800ECCF4((s32)mem_u8(A_PATH)) == 100)
            return 1;
        r = -1;
        break;
    default:
        return 1;
    }
    return r;
}

// N64 0x800EDD84: a Royal Rumble branch condition: -1 when met, 1 when not (other masks too). place = the entrants
// (0x800457AC) minus every slot's wins in both tally columns (+0x16, +0x02), plus 1 when slot 0 did not win the last
// fall (roughly the player's finishing place; a guess). 16: slot 0 won the last fall; 32 / 48 / 64: place under
// 13 / 16 / 25.
s32 champ_cond_rumble(u32 mask) {
    s32 r = 1;
    s32 place = mem_s32(A_RUMBLE_COUNT);
    for (u32 k = 0; k < 4; k++) {
        place -= (s32)mem_u8(A_TALLY_WINS_B + 28 * k);
        place -= (s32)mem_u8(A_TALLY_WINS_A + 28 * k);
    }
    const u32 won = mem_u32(A_RESULT_CAUSE) & 1;
    place += (won == 0) ? 1 : 0;
    switch (mask) {
    case 16:
        if (won != 0)
            r = -1;
        break;
    case 32:
        if (place < 13)
            r = -1;
        break;
    case 48:
        if (place < 16)
            r = -1;
        break;
    case 64:
        if (place < 25)
            r = -1;
        break;
    default:
        break;
    }
    return r;
}

// N64 0x800EDE48: a statistics branch condition: -1 when met, 1 when not. Row = the player's slot
// (champ_player_slot) of table 0x8009FE38 with mask 0x400, else of 0x8009FDF8 (attacks landed); n = the row's sum
// over the losing slots (cause bits 0x10 << k), or, without mask 0x800, the smallest of those cells. mask & 0x300:
// 0x100 n != 0; 0x200 n >= 5; 0x300 n >= 10; 0 n == 0. (A count-down loop from 2 to -1 with no effect sits after the
// slot lookup: a compiled empty loop.)
s32 champ_cond_stats(u32 mask) {
    s32 r = 1;
    const s32 slot = champ_player_slot();
    // 0x800EDE68-0x800EDE74: a0 = 3; a0 -= 1 while >= 0 (no stores).
    u32 row = (mask & 0x400) ? A_STATS_C : A_STATS_A;
    row += 8u * (u32)slot;
    s32 n = 0;
    {
        const u32 cause = mem_u32(A_RESULT_CAUSE);
        for (s32 k = 0; k < 4; k++) {
            if (cause & (16u << k))
                n += (s32)mem_u16(row + 2u * (u32)k);
        }
    }
    if (!(mask & 0x800)) {
        const u32 cause = mem_u32(A_RESULT_CAUSE);
        for (s32 k = 0; k < 4; k++) {
            if (cause & (16u << k)) {
                const s32 c = (s32)mem_u16(row + 2u * (u32)k);
                if (c < n)
                    n = c;
            }
        }
    }
    switch (mask & 0x300) {
    case 0x100:
        if (n == 0)
            return r;
        r = -1;
        break;
    case 0x200:
        if (n < 5)
            return r;
        r = -1;
        break;
    case 0x300:
        if (n < 10)
            return r;
        r = -1;
        break;
    default:
        if (n != 0)
            return r;
        r = -1;
        break;
    }
    return r;
}

// N64 0x800EDFBC: after a match: unless the stage descriptor's byte +12 has bit 0x10 or the cause word has 0x20000
// / 0x80000 (over the top), picks the next opponent from the current column's record (0x80097F0E + 10 x column):
// ovla_800EBFDC(4, rec), and on path 1 (tag) its partner ovla_800EBFDC(5, rec); ovla_800EBE0C makes them the
// opponents. carry_s3: on other paths the second argument is the caller's s3 left over (ovla_800EBE0C reads it on
// paths 1 and 6, so on path 6 the partner word is whatever the caller had in s3).
void champ_opponent_next(s32 carry_s3) {
    if (mem_u8(mem_u32(A_DESC) + 12) & 0x10)
        return;
    if (mem_u32(A_RESULT_CAUSE) & 0xA0000)
        return;
    const u32 rec = A_COLUMNS - 10 + 10u * (u32)mem_u8(A_COLUMN);  // 0x80097F0E + 10 x column
    const s32 s1 = ovla_800EBFDC(4, rec);
    s32 s3 = carry_s3;
    if (mem_u8(A_PATH) == 1)
        s3 = ovla_800EBFDC(5, A_COLUMNS - 10 + 10u * (u32)mem_u8(A_COLUMN));
    ovla_800EBE0C(s1, s3);
}

// N64 0x800EE084: a Royal Rumble result record: the four slots sorted by fall time (0x8009FE58, unsigned, the longest
// first; a selection sort over {0, 1, 2, 3} from 0x801036C0), then rec's four u16 words +0.. = each slot's wrestler
// (id | attire << 12): with 5 or more entrants (0x800457AC) the entrant the slot holds (tally +0x18, & 7) from the
// entrant lists 0x800BD4D0 / 0x800A9358, else the slot's own roster word and attire (0x800A4038 / 0x800A8958);
// rec[9] = 1. Returns 1 (v0 is left at 1).
s32 champ_rumble_order(u32 rec) {
    s32 order[4];
    for (u32 i = 0; i < 4; i++)
        order[i] = mem_s32(A_SLOT_ORDER + 4 * i);
    for (s32 i = 0; i < 3; i++) {  // (the asm also checks i < 4 first: always true)
        for (s32 j = i; j < 4; j++) {
            const s32 a = order[i];
            const s32 b = order[j];
            if (mem_u32(A_FALL_TIMES + 4u * (u32)a) < mem_u32(A_FALL_TIMES + 4u * (u32)b)) {
                order[i] = b;
                order[j] = a;
            }
        }
    }
    const bool few = mem_s32(A_RUMBLE_COUNT) < 5;
    for (u32 i = 0; i < 4; i++) {
        u32 id;
        u32 attire;
        if (!few) {
            const u32 e = mem_u32(A_TALLY_ENTRANT + 28u * (u32)order[i]) & 7;
            id = mem_u16(A_ENTRANT_NAME + 2 * e) & 0xFFF;
            attire = mem_u8(A_ENTRANT_ATTIRE + e);
        } else {
            const u32 k = (u32)order[i] & 3;
            id = mem_u32(A_SLOT_NAME + 4 * k) & 0xFFF;
            attire = mem_u32(A_SLOT_BANK + 4 * k);
        }
        mem_w16(rec + 2 * i, (u16)(id | (attire << 12)));
    }
    mem_w8(rec + 9, 1);
    return 1;
}

} // namespace nm
