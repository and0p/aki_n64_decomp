// ovl_a 0x800EA368-0x800EA774 (the copy loaded beside ovl_c, the menus): small helpers of the scene step machine
// at 0x800EA774 (step word 0x800A872C, step timer 0x8009ED18): the results tie check, revealing a text's lines one
// per timer tick, the two side names, the match card kind code and the per-scene music pick.
// Static decomp from the asm, not yet run against a recording.
#include "nm_ovla_15.h"
#include "nm_main_music.h"
#include "nm_main_text.h"
#include "nm_ovla_04.h"
#include "nm_ovlc_04.h"

namespace nm {

namespace {

enum : u32 {
    // ovl_a data (not the match's): the 2-byte result entries {rank, slot} 0x80145FC4 (ovl_c) fills in rank order,
    // one per entrant (count 0x800A958A); rank is 1-based and equal scores share a rank.
    RESULT_RANKS = 0x80104C08,   // u8 entry[i].rank at +2i, u8 entry[i].slot at +2i+1
    // main segment
    SCENE_FLAGS = 0x800A9418,    // u32: step machine flags (bits 1, 2, 4, 8 seen; meaning not settled)
    ENTRANT_COUNT = 0x800A958A,  // s16: number of result entries
    SCENE_TIMER = 0x8009ED18,    // s32: frames in the current step (0x800EA774 clamps it to 32767, steps reset it)
    MATCH_CATEGORY = 0x800A957C, // u32: match category word (match_rules.md: 0x01 single, 0x02 tag, 0x200 rumble ...)
    GAME_MODE = 0x800A9578,      // s8: game mode (0 Exhibition, 2 Pay Per View, ...; match_rules.md)
    PPV_CARD = 0x800BD5A8,       // Pay Per View card, 34-byte entries, s16 wrestler at +2 (0 = end of card)
    PPV_MATCH = 0x800A5710,      // s8: the card's current match index (guess, from its use here)
    SCENE_STEP = 0x800A872C,     // s32: the step machine's current step (0x800EA774's switch)
    SCENE_VALUE = 0x800A10D4,    // s32: also used as a text id by 0x800EA774; returned for steps 86 / 87
};

} // namespace

// N64 0x800EA368: the tie check after 0x80145FC4 ranks the entrants (0x800EA774 stores the result in 0x800A93C4).
// Starts from the top entry's slot (byte 0x80104C09). Under SCENE_FLAGS bit 0x2: entry 2 ranked 1st (three or more
// tied for first) -> -1; else entries 1 and 2 both ranked 2nd (a tie for second) -> -2. Without the bit: entry 1
// ranked 1st (a tie for first) -> -1. Then counts the entries of that tied rank (1 for -1, 2 for -2; none for a
// slot result) over ENTRANT_COUNT entries, and when exactly two tie sets SCENE_FLAGS bit 0x4. Returns the slot,
// -1 or -2.
s32 results_tie_check() {
    s32 result = mem_u8(RESULT_RANKS + 1);
    if (mem_u32(SCENE_FLAGS) & 0x2) {
        if (mem_u8(RESULT_RANKS + 4) == 1)
            result = -1;
        else if (mem_u8(RESULT_RANKS + 2) == 2 && mem_u8(RESULT_RANKS + 4) == 2)
            result = -2;
    } else if (mem_u8(RESULT_RANKS + 2) == 1) {
        result = -1;
    }
    s32 tied = 0;
    s32 n = mem_s16(ENTRANT_COUNT);
    u32 e = RESULT_RANKS;
    for (s32 i = 0; i < n; i++, e += 2) {
        if (result == -1 && mem_u8(e) == 1)
            tied++;
        else if (result == -2 && mem_u8(e) == 2)
            tied++;
    }
    if (tied == 2)
        mem_w32(SCENE_FLAGS, mem_u32(SCENE_FLAGS) | 0x4);
    return result;
}

// N64 0x800EA46C: empty (jr ra). 0x800EA774 calls it in place of 0x801100B4 when SCENE_FLAGS bit 0x2 is set.
void ovla_800EA46C() {}

// N64 0x800EA474: draws the two sides' captions and names, centred on x 240 (attr 0x8030, flags 0xC22): text
// 0xF664 at y 80 over side 0's name (side_name(0): a team's two names in a tag match) at y 120, text 0xF665 at
// y 150 over side 1's name at y 180. The ids get bit 0x10000000 (a text id, not a string) in text_item_add
// (0x800DD5A4); text_item_add_b (0x800DD614) is its wrapper that re-pushes the fifth (stack) argument.
void side_names_draw() {
    text_item_add(0xF664, 240, 80, 0x8030, 3106);
    text_item_add_b(side_name(0), 240, 120, 0x8030, 3106);
    text_item_add(0xF665, 240, 150, 0x8030, 3106);
    text_item_add_b(side_name(1), 240, 180, 0x8030, 3106);
}

// N64 0x800EA504: draws text `text`'s lines (text_id_string, 0x800DD740, looks the string up) from screen line
// `first_line` on, at x + 48 and y 42 + 14 per line (attr 49, flags 4), one more line for each tick of SCENE_TIMER:
// a line is drawn while its count (first_line, then +1 per drawn line) is <= the timer. Lines that start with '\n' (blank) are not
// drawn and not counted but still take their 14 pixels. Stops at the string's end.
void text_lines_reveal(u32 text, s32 x, s32 first_line) {
    u32 s = text_id_string(text);
    if (!s)
        return;
    u8 c = mem_u8(s);
    if (!c)
        return;
    s32 y = first_line * 14 + 42;
    s32 count = first_line;
    do {
        if (mem_s32(SCENE_TIMER) < count)
            return;
        if (c != 10) {
            text_item_add(s, x + 48, y, 49, 4);
            count++;
        }
        s = text_next_line(s);
        c = mem_u8(s);
        y += 14;
    } while (c);
}

// N64 0x800EA5D0: text_lines_reveal(text, 0, 0). 0x800EA774 calls it with SCENE_VALUE as the text id.
void text_lines_reveal_all(u32 text) {
    text_lines_reveal(text, 0, 0);
}

// N64 0x800EA5F0: a code for the coming match: (style << 8) | event. Event: 4 with MATCH_CATEGORY bit 0x100000,
// else by GAME_MODE: 0 (Exhibition) -> 1; 2 (Pay Per View) -> 3 for the card's last match, 2 for the one before,
// else the match index + 5 (the card's length counted up to 15 entries); other modes -> 0. Style from
// MATCH_CATEGORY & 0xFFF: 1 (single) -> 1, 2 (tag) -> 2, 0x200 (Royal Rumble) -> 3, anything else -> 4. Called by
// 0x800EA774 (what it picks with it is in that function).
s32 match_card_kind_code() {
    s32 event = 0;
    if (mem_u32(MATCH_CATEGORY) & 0x100000) {
        event = 4;
    } else {
        s8 mode = mem_s8(GAME_MODE);
        if (mode == 0) {
            event = 1;
        } else if (mode == 2) {
            s32 len = 0;
            u32 off = 0;
            do {
                if (mem_s16(PPV_CARD + 2 + off) == 0)
                    break;
                len++;
                off += 34;
            } while (len < 15);
            s32 cur = mem_s8(PPV_MATCH);
            if (cur == len - 1)
                event = 3;
            else if (cur == len - 2)
                event = 2;
            else
                event = cur + 5;   // the asm adds 5 in the branch delay slot
        }
    }
    u32 style = mem_u32(MATCH_CATEGORY) & 0xFFF;
    s32 kind;
    if (style == 2)
        kind = 2;
    else if (style < 3)
        kind = (style == 1) ? 1 : 4;
    else
        kind = (style == 512) ? 3 : 4;
    return event | (kind << 8);
}

// N64 0x800EA6DC: a per-step value for SCENE_STEP, by the jump table at 0x80103370 (steps 42-110; others take the
// default): 42 -> 10; 56-60, 80, 82, 85, 97-99 -> 0; 86, 87 -> SCENE_VALUE; 88 -> fades the music out over 8
// frames, -1; 109, 110 -> fades it out over 16 frames, -1; 89-96, 100-105, 107 -> -1; the rest (43-55, 61-79, 81,
// 83, 84, 106, 108 and anything outside 42-110) -> music_update(0, 0, 0) (silence; music_update raises a fade
// below 2 to its 2-frame minimum), -1. No direct caller in ovl_c
// (guess: a music track pick reached through a pointer, -1 = none).
s32 scene_music_pick() {
    s32 result = -1;
    switch ((u32)(mem_s32(SCENE_STEP) - 42)) {
    case 56 - 42: case 57 - 42: case 58 - 42: case 59 - 42: case 60 - 42: case 80 - 42: case 82 - 42:
    case 85 - 42: case 97 - 42: case 98 - 42: case 99 - 42:
        result = 0;
        break;
    case 86 - 42: case 87 - 42:
        return mem_s32(SCENE_VALUE);
    case 88 - 42:
        music_update(0, 8, 0);
        break;
    case 42 - 42:
        result = 10;
        break;
    case 109 - 42: case 110 - 42:
        music_update(0, 16, 0);
        break;
    case 89 - 42: case 90 - 42: case 91 - 42: case 92 - 42: case 93 - 42: case 94 - 42: case 95 - 42:
    case 96 - 42: case 100 - 42: case 101 - 42: case 102 - 42: case 103 - 42: case 104 - 42: case 105 - 42:
    case 107 - 42:
        break;
    default:
        music_update(0, 0, 0);
        break;
    }
    return result;
}

} // namespace nm
