// ovl_a 0x800E7C18-0x800E8F74 (the copy loaded beside ovl_c, the menus): the create-a-wrestler moveset editor's
// helpers (decoding a roster wrestler into a 614-byte edit record, the move pages and the slots shown on each, the
// slot value / move record / move name lookups) and the Controller Pak save / load prompt screens with their status
// step. Static decomp from the asm, not yet run against a recording.
#include "nm_ovla_13.h"
#include "nm_libultra.h"
#include "nm_main_attires.h"
#include "nm_main_pads.h"

namespace nm {

namespace {

enum : u32 {
    // Pointers (ovl_a bss) to the moveset decode buffers, shared with profile_block_decode (nm_main_attires.cpp).
    MOVES_BUF = 0x80104D28,    // pointer: 1752-byte unpacked moveset, 292 6-byte entries (s16 +0 value, s8 +2/+3/+4)
    ATTRS_BUF = 0x80106520,    // pointer: 55-byte unpacked attribute record (s16 entries)
    SLOT_VALS = 0x8010665C,    // pointer: u16[176] decoded slot values (0xFFF position, 0x2000/0x4000/0x8000 marks)
    SLOT_LISTS = 0x8010644C,   // pointer: 704 bytes, per slot (0-175) 4 move list numbers into *MOVE_LISTS
    SLOT_LISTS_SAVE = 0x80106494, // pointer: 704-byte copy of *SLOT_LISTS kept across edit_wrestler_decode
    EDIT_VALS = 0x801064A8,    // pointer: u16[176] the slot values being edited (same bit layout as SLOT_VALS, 0x1000 set)
    MARK_COUNTS = 0x801064AC,  // u8[2]: slots with mark 0x2000, slots with mark 0x4000 (edit_slot_marks_count)
    CHOICE_IDS = 0x80106678,   // pointer: u16[] the current slot's choices as move list indices (into *LIST_RECORD)
    CHOICE_VALS = 0x8010642C,  // pointer: u16[] the same choices as slot values (sorted; edit_choice_find)
    CHOICE_COUNT = 0x80106448, // u16: number of choices
    PAGE_SLOTS = 0x80105B64,   // pointer: u8[] the slots shown on a page (edit_page_slots_build)
    PAGE_SLOT_COUNT = 0x80106430, // s32: their count
    GROUP_PAGES = 0x801056B8,  // u8[]: the non-empty pages of a group (edit_group_pages_build)
    GROUP_PAGE_COUNT = 0x80106484, // s32: their count
    SCROLL = 0x801056D0,       // s32: the value scroll_approach moves (a scroll position, guess)

    // Pointers to loaded files (set elsewhere; 106-111 by ovla_800E7188).
    NAME_FILES = 0x800F87EC,   // u32[5]: archive files 106-110, move name offset tables (u16 offsets from the file start)
    NAME_FILE_111 = 0x800F8800, // u32: archive file 111, the same form, indexed directly
    LIST_RECORD = 0x800F8804,  // pointer: u16 per move list index, its move record number (into *MOVE_RECORDS)
    MOVE_LISTS = 0x800F8808,   // pointer: u16 N; N x {u16 +2 start, u16 +4 count}; then u16 entries from +2+4N
    MOVE_RECORDS = 0x800F880C, // pointer: 8-byte move records (s8 +1, s8 +2, u32 +4 flags)

    // ovl_a data (read from the ovl_c image).
    PAGES = 0x800F6600,        // 33 x {u16 title text 0xF2A9.., u16 slot count, u32 u8 slot list}; page 32 untitled
    GROUPS = 0x800F6708,       // 6 x {u8 first page, u8 page count, u16 title text}: pages 0 / 1-10 / 11-21 / 22-24 / 25-30 / 31
    SLOT_PAIRS = 0x800F6724,   // u8 (slot, partner) pairs, 0-ended: (22,24) (34,36) (52,54) (53,54) (58,60) (59,60)
    CLASS_VALUES = 0x800F6734, // u16[]: per class (edit_code_class)
    LIST_CLASS = 0x800F6768,   // u8[138]: per move list, its class
    UNMARKED_SLOTS = 0x800F67F0, // u8[]: slots edit_slot_mark_mask gives no marks: 17-21, 85-92, 128-138, 159, 113, 174
    HALF_LIST = 0x800F65A8,    // u8[87] slots (page 32's list); slot 114 starts the second half
    HALF_LIST_COUNT = 0x800F6702, // u16: 87
    SLOT_ENTRY = 0x800F6850,   // u16[176]: per slot, its entry index in the 292-entry moveset
    SLOT_IDS = 0x800F69B0,     // u8[]: the decoded slots, 0-ended (an ovl_a copy of the main segment's 0x8004795C)
    MOVE_CODES = 0x800F6EE4,   // u16 per move record: its move code (13225, 13231, ...; 0 = none)
    SCREENS = 0x800F8B28,      // u32[26]: message screens, each a 0-ended list of 10-byte text items

    // Prompts and the Controller Pak status.
    PAD_PRESSED = 0x8010663E,  // u16: the menu's buttons (N64 bits: A 0x8000, B 0x4000, START 0x1000, D-up/down
                               // 0x0C00), read as pressed this frame (guess)
    YESNO_CURSOR = 0x80104BF0, // s32: yes_no_prompt's cursor (0 = top line, 1 = bottom)
    PAK_CHANNEL = 0x80104BF8,  // s32: the Controller Pak channel passed to cpak_open_locked
    PAK_LOAD_OP = 0x80104BFC,  // s32: 1 when the status word has 0x200 (the operation's kind bit; cpak_status_step)
    MENU_SFX = 0x80104C00,     // s32: a sound id for the menu to play (1027 / 1029 / 1030; guess from the values)
    MSG_SHOWN = 0x80104C04,    // s32: set to 1 by msg_screen_wait
    // main segment
    PAK_STATUS = 0x800A93C4,   // u32: the Controller Pak result word (low byte a code, 0x100 / 0x200 the operation,
                               // 0x400 codes 1025-1034); the menus also use it for other results (nm_ovla_15.cpp)
    PAK_STATUS_CODE = 0x800A93C7, // u8: its low byte
    SCENE_STEP = 0x800A872C,   // s32: the menu step machine's step (71 / 72 / 73 here)
    SCENE_FLAGS = 0x800A9418,  // s32: here gets the last yes / no answer (1, -1 or 0)
};

} // namespace

// N64 0x800E7C18: decodes the roster wrestler of an edit record into it (a mirror of profile_block_decode,
// nm_main_attires.cpp, with ovl_a's own slot tables). The record: u32 +0 flags, u16[292] +4 move codes, u16 +588 /
// +590 / +592 slot values 127 / 128 / 129, u16 +594 flags, s16 +612 roster word.
// - Clears the 1752-byte moveset *MOVES_BUF and the 55-byte attributes *ATTRS_BUF and unpacks the roster word's
//   216-byte block into them (wrestler_unpack: moveset 184 bytes, attributes 32).
// - +0 = 1 | by attribute s16 +2: 1 -> 0x20, 2 -> 0x10, 3 -> 0x80, 4 -> 0x200, else 0x08; | 0x400 when attribute
//   s16 +4 is 0, else 0x800; | by attribute u16 +16 (1-5): 0x8000, 0x10000, 0x20000, 0x40000, 0x80000 (jump table
//   0x80103330), nothing for other values.
// - Saves *SLOT_LISTS (704 bytes) to *SLOT_LISTS_SAVE, rebuilds it with ovla_800E76D0(0, 0), clears *SLOT_VALS and
//   for each slot of SLOT_IDS stores the position of its moveset entry's value in the slot's lists (ovla_800E74B8),
//   or-ing in 0x2000 / 0x4000 / 0x8000 for the entry's bytes +2 / +3 / +4.
// - Copies slot values 127-129 to +588-592; +594 = 2 when slot 127's move record has flag 0x1000000, | 1 for slot 129.
// - Clears the 584 bytes at +4 and fills them with each slot's move code (ovla_800E7B54), then restores *SLOT_LISTS.
void edit_wrestler_decode(u32 rec) {
    mem_zero(mem_u32(MOVES_BUF), 1752);
    mem_zero(mem_u32(ATTRS_BUF), 55);
    u32 block = roster_blocks_ptr(mem_s16(rec + 612));
    wrestler_unpack(block, mem_u32(MOVES_BUF), block + 184, mem_u32(ATTRS_BUF));
    mem_w32(rec + 0, 1);
    u32 flags;
    switch (mem_s16(mem_u32(ATTRS_BUF) + 2)) {
    case 1: flags = 33; break;
    case 2: flags = 17; break;
    case 3: flags = 129; break;
    case 4: flags = 513; break;
    default: flags = mem_u32(rec + 0) | 0x8; break;
    }
    mem_w32(rec + 0, flags);
    if (mem_s16(mem_u32(ATTRS_BUF) + 4) == 0)
        mem_w32(rec + 0, mem_u32(rec + 0) | 0x400);
    else
        mem_w32(rec + 0, mem_u32(rec + 0) | 0x800);
    s32 k = (s16)(mem_u16(mem_u32(ATTRS_BUF) + 16) - 1);
    if ((u32)k < 5) {
        static const u32 kBits[5] = {0x8000, 0x10000, 0x20000, 0x40000, 0x80000};
        mem_w32(rec + 0, mem_u32(rec + 0) | kBits[k]);
    }

    mem_copy(mem_u32(SLOT_LISTS), mem_u32(SLOT_LISTS_SAVE), 704);
    ovla_800E76D0(0, 0);
    mem_zero(mem_u32(SLOT_VALS), 352);
    u32 ids = SLOT_IDS;
    do {
        u32 id = mem_u8(ids);
        u32 entry = mem_u32(MOVES_BUF) + 6u * (u32)mem_u16(SLOT_ENTRY + 2u * id);
        s32 v = ovla_800E74B8((s32)id, mem_s16(entry + 0));
        u32 table = mem_u32(SLOT_VALS);
        mem_w16(table + 2u * (u32)mem_u8(ids), (u16)v);
        if (mem_s8(entry + 2) != 0) {
            u32 p = table + 2u * (u32)mem_u8(ids);
            mem_w16(p, (u16)(mem_u16(p) | 0x2000));
        }
        if (mem_s8(entry + 3) != 0) {
            u32 p = mem_u32(SLOT_VALS) + 2u * (u32)mem_u8(ids);
            mem_w16(p, (u16)(mem_u16(p) | 0x4000));
        }
        if (mem_s8(entry + 4) != 0) {
            u32 p = mem_u32(SLOT_VALS) + 2u * (u32)mem_u8(ids);
            mem_w16(p, (u16)(mem_u16(p) | 0x8000));
        }
        ids++;
    } while (mem_u8(ids) != 0);

    u32 vals = mem_u32(SLOT_VALS);
    mem_w16(rec + 588, mem_u16(vals + 254));
    mem_w16(rec + 590, mem_u16(vals + 256));
    u16 v129 = mem_u16(vals + 258);
    mem_w16(rec + 594, 0);
    mem_w16(rec + 592, v129);
    if (edit_move_flags(127, mem_u16(vals + 254) & 0xFFF) & 0x1000000)
        mem_w16(rec + 594, (u16)(mem_u16(rec + 594) | 0x2));
    if (edit_move_flags(129, mem_u16(mem_u32(SLOT_VALS) + 258) & 0xFFF) & 0x1000000)
        mem_w16(rec + 594, (u16)(mem_u16(rec + 594) | 0x1));
    mem_zero(rec + 4, 584);
    ovla_800E7B54(SLOT_IDS, rec + 4);
    mem_copy(mem_u32(SLOT_LISTS_SAVE), mem_u32(SLOT_LISTS), 704);
}

// N64 0x800E7F70: lists the slots of move page `page` (PAGES entry) that have a move list (byte 0 of the slot's
// 4 in *SLOT_LISTS non-zero) into *PAGE_SLOTS; returns their count (also left in PAGE_SLOT_COUNT).
s32 edit_page_slots_build(s32 page) {
    u32 e = PAGES + 8u * (u32)page;
    u32 list = mem_u32(e + 4);
    mem_w32(PAGE_SLOT_COUNT, 0);
    for (s32 i = 0; i < (s32)mem_u16(e + 2); i++) {
        u32 slot = mem_u8(list + (u32)i);
        if (mem_u8(mem_u32(SLOT_LISTS) + 4u * slot) != 0) {
            mem_w8(mem_u32(PAGE_SLOTS) + mem_u32(PAGE_SLOT_COUNT), (u8)slot);
            mem_w32(PAGE_SLOT_COUNT, mem_u32(PAGE_SLOT_COUNT) + 1);
        }
    }
    return mem_s32(PAGE_SLOT_COUNT);
}

// N64 0x800E801C: lists the pages of group `group` (GROUPS: first page, page count) that show any slot
// (edit_page_slots_build, which leaves the last page's slots in *PAGE_SLOTS) into GROUP_PAGES, as offsets from the
// group's first page; returns their count (also left in GROUP_PAGE_COUNT).
s32 edit_group_pages_build(s32 group) {
    u32 g = GROUPS + 4u * (u32)group;
    mem_w32(GROUP_PAGE_COUNT, 0);
    for (s32 i = 0; i < (s32)mem_u8(g + 1); i++) {
        if (edit_page_slots_build((s32)mem_u8(g + 0) + i) != 0) {
            mem_w8(GROUP_PAGES + mem_u32(GROUP_PAGE_COUNT), (u8)i);
            mem_w32(GROUP_PAGE_COUNT, mem_u32(GROUP_PAGE_COUNT) + 1);
        }
    }
    return mem_s32(GROUP_PAGE_COUNT);
}

// N64 0x800E80E0: walks the entries of the slot's 4 move lists (*SLOT_LISTS, counts in *MOVE_LISTS) with a running
// position; at the first entry whose position is not below n, returns that position minus the number of the list it
// is in (0-3). 0 when the lists hold n or fewer entries. (Mechanical; what the caller uses it for is not known.)
s32 edit_slot_entry_offset(s32 slot, s32 n) {
    u32 lists = mem_u32(SLOT_LISTS);
    u32 file = mem_u32(MOVE_LISTS);
    s32 pos = 0;
    for (s32 k = 0; k < 4; k++) {
        u32 count = mem_u16(file + 4u * (u32)mem_u8(lists + 4u * (u32)slot + (u32)k) + 4);
        if (count == 0)
            continue;
        s32 i = 0;
        do {
            if (!(pos < n))
                return pos - k;
            i++;
            pos++;
        } while (i < (s32)count);
    }
    return 0;
}

// N64 0x800E815C: sets edit slot `slot` to choice `idx` of the current choice lists.
// - EDIT_VALS[slot] = its 0x8000 bit | CHOICE_VALS[idx] & 0xFFF. Unless the choice's move record (CHOICE_IDS[idx]
//   through *LIST_RECORD) has a flag of 0x1E80 (+4), its s8 +2 adds mark 0x2000 and its s8 +1 mark 0x4000. Then
//   0x1000 (set by the editor).
// - A slot with a partner in SLOT_PAIRS (the first pair that names it) sets the partner too, to the same choice
//   (choice 1 when this one is 0).
// - Slots 45 and 46 go together: choice 0 (none) on one clears the other when it is set; another choice on one
//   gives the other choice 1 when it is empty.
void edit_slot_set(s32 slot, s32 idx) {
    u32 rec = edit_move_record(-1, mem_u16(mem_u32(CHOICE_IDS) + 2u * (u32)idx));
    u32 p = mem_u32(EDIT_VALS) + 2u * (u32)slot;
    u32 v = mem_u16(p) & 0x8000;
    mem_w16(p, (u16)v);
    v |= mem_u16(mem_u32(CHOICE_VALS) + 2u * (u32)idx) & 0xFFF;
    mem_w16(p, (u16)v);
    if ((mem_u32(rec + 4) & 0x1E80) == 0) {
        if (mem_s8(rec + 2) != 0)
            mem_w16(p, (u16)(v | 0x2000));
        if (mem_s8(rec + 1) != 0) {
            u32 q = mem_u32(EDIT_VALS) + 2u * (u32)slot;
            mem_w16(q, (u16)(mem_u16(q) | 0x4000));
        }
    }
    u32 q = mem_u32(EDIT_VALS) + 2u * (u32)slot;
    mem_w16(q, (u16)(mem_u16(q) | 0x1000));
    s32 pidx = idx != 0 ? idx : 1;
    if (mem_u8(SLOT_PAIRS) != 0) {
        u32 off = 0;
        u32 e = SLOT_PAIRS;
        u32 s = mem_u8(e);
        do {
            e += 2;
            if ((s32)s == slot) {
                edit_slot_set(mem_u8(SLOT_PAIRS + 1 + off), pidx);
                break;
            }
            s = mem_u8(e);
            off += 2;
        } while (s != 0);
    }
    if (slot == 45) {
        u32 other = mem_u16(mem_u32(EDIT_VALS) + 92) & 0xFFF;
        if (idx == 0) {
            if (other != 0)
                edit_slot_set(46, 0);
        } else if (other == 0) {
            edit_slot_set(46, 1);
        }
    } else if (slot == 46) {
        u32 other = mem_u16(mem_u32(EDIT_VALS) + 90) & 0xFFF;
        if (idx == 0) {
            if (other != 0)
                edit_slot_set(45, 0);
        } else if (other == 0) {
            edit_slot_set(45, 1);
        }
    }
}

// N64 0x800E834C: where `value` sits in the sorted CHOICE_VALS (CHOICE_COUNT entries): its index when present, the
// index before the first larger entry otherwise (-1 when the first is larger), CHOICE_COUNT when all are smaller.
s32 edit_choice_find(s32 value) {
    s32 n = mem_u16(CHOICE_COUNT);
    s32 i = 0;
    if (n <= 0)
        return 0;
    u32 p = mem_u32(CHOICE_VALS);
    do {
        s32 e = mem_u16(p);
        if (e == value)
            return i;
        if (value < e)
            return i - 1;
        i++;
        p += 2;
    } while (i < n);
    return i;
}

// N64 0x800E83A0: the name string of a move, as an N64 address; 0 when files 106-111 are not all in
// (ovla_800E7188) or both arguments are negative.
// - pos < 0: entry `slot` of file 111's offset table (*NAME_FILE_111 + its u16 offset).
// - slot >= 0: the move record of position `pos` in the slot's lists (ovla_800E75E0); slot < 0: *LIST_RECORD[pos].
//   Record r names file 106 + (r >> 9) (NAME_FILES) and its offset table entry r & 0x1FF.
u32 edit_move_name(s32 slot, s32 pos) {
    if (ovla_800E7188() == 0 || (slot < 0 && pos < 0))
        return 0;
    u32 base;
    u32 r;
    if (pos < 0) {
        base = mem_u32(NAME_FILE_111);
        return base + mem_u16(2u * (u32)slot + base);
    }
    if (slot >= 0)
        r = (u32)ovla_800E75E0(slot, pos);
    else
        r = mem_u16(mem_u32(LIST_RECORD) + 2u * (u32)pos);
    base = mem_u32(NAME_FILES + 4u * (u32)((s32)r >> 9));
    return base + mem_u16(2u * (r & 0x1FF) + base);
}

// N64 0x800E845C: slot < 0: the move code (MOVE_CODES) of move list index `pos`'s record; slot >= 0 and pos >= 0:
// the move code of position `pos` in the slot's lists; slot >= 0, pos < 0: the list entry (move list index) of the
// slot's current edit value (ovla_800E7558 with EDIT_VALS[slot] & 0xFFF), not a move code. 0 = no move.
s32 edit_move_code(s32 slot, s32 pos) {
    u32 r;
    if (slot < 0) {
        r = mem_u16(mem_u32(LIST_RECORD) + 2u * (u32)pos);
    } else {
        if (pos < 0)
            return ovla_800E7558(slot, mem_u16(mem_u32(EDIT_VALS) + 2u * (u32)slot) & 0xFFF);
        r = (u32)ovla_800E75E0(slot, pos);
    }
    return mem_u16(MOVE_CODES + 2u * r);
}

// N64 0x800E84CC: 0 for code 0. Else rounds the code toward zero to a multiple of 10, finds the last of the 138 move
// lists (*MOVE_LISTS) holding that value and returns CLASS_VALUES[LIST_CLASS[list]].
// Leftover register: when no list holds it, the class index is whatever the caller left in t2 (carry_t2).
s32 edit_code_class(s32 code, u32 carry_t2) {
    if (code == 0)
        return 0;
    s32 r = code % 10;
    if (r != 0)
        code -= r;
    u32 file = mem_u32(MOVE_LISTS);
    u32 skip = 2u * (u32)mem_u16(file + 0);
    u32 cls = carry_t2;
    for (s32 l = 0; l < 138; l++) {
        u32 e = file + 4u * (u32)l;
        u32 count = mem_u16(e + 4);
        u32 p = file + 2u * (skip + mem_u16(e + 2) + 1);
        for (u32 i = 0; i < count; i++, p += 2) {
            if ((s32)mem_u16(p) == code) {
                cls = mem_u8(LIST_CLASS + (u32)l);
                break;
            }
        }
    }
    return mem_u16(CLASS_VALUES + 2u * cls);
}

// N64 0x800E859C: the address of a move record (8 bytes, *MOVE_RECORDS). slot >= 0: the record of position `pos`
// in the slot's lists (ovla_800E75E0), plus 1 for slots 39-43; slot < 0: *LIST_RECORD[pos].
u32 edit_move_record(s32 slot, s32 pos) {
    u32 r;
    if (slot >= 0) {
        r = (u32)ovla_800E75E0(slot, pos);
        if (slot < 44)
            r += (u32)(slot >= 39);
    } else {
        r = mem_u16(mem_u32(LIST_RECORD) + 2u * (u32)pos);
    }
    return mem_u32(MOVE_RECORDS) + 8u * r;
}

// N64 0x800E8608: a move record's u32 flags (+4). slot >= 0: as edit_move_record(slot, pos); slot < 0: of move list
// index `pos`, 0 when its move code is 0 (no move).
u32 edit_move_flags(s32 slot, s32 pos) {
    if (slot >= 0)
        return mem_u32(edit_move_record(slot, pos) + 4);
    if (edit_move_code(-1, pos) == 0)
        return 0;
    u32 r = mem_u16(mem_u32(LIST_RECORD) + 2u * (u32)pos);
    return mem_u32(mem_u32(MOVE_RECORDS) + 8u * r + 4);
}

// N64 0x800E867C: finds the slot of HALF_LIST whose moveset entry (SLOT_ENTRY) is `entry`: 0 when it comes before
// slot 114 in the list, 1 at or after it, -1 when no slot of the list has that entry.
s32 edit_entry_list_half(s32 entry) {
    s32 n = mem_u16(HALF_LIST_COUNT);
    s32 half = 0;
    for (s32 i = 0; i < n; i++) {
        u32 s = mem_u8(HALF_LIST + (u32)i);
        if (s == 114)
            half = 1;
        if (entry == (s32)mem_u16(SLOT_ENTRY + 2u * s))
            return half;
    }
    return -1;
}

// N64 0x800E86EC: the marks (0x2000 | 0x4000) a slot may take: 0 when it has no move (edit_move_code(slot, -1) 0)
// or is one of UNMARKED_SLOTS, else 0x6000.
s32 edit_slot_mark_mask(s32 slot) {
    if (edit_move_code(slot, -1) == 0)
        return 0;
    for (u32 p = UNMARKED_SLOTS; mem_u8(p) != 0; p++) {
        if ((s32)mem_u8(p) == slot)
            return 0;
    }
    return 0x6000;
}

// N64 0x800E8754: returns 0.
s32 ovla_ret0_800E8754() { return 0; }

// N64 0x800E875C: counts the edit slots 1-175 carrying mark 0x2000 (MARK_COUNTS[0]) and mark 0x4000
// (MARK_COUNTS[1]). (Leaves v0 = 0.)
void edit_slot_marks_count() {
    u32 p = mem_u32(EDIT_VALS) + 2;
    mem_w8(MARK_COUNTS + 1, 0);
    mem_w8(MARK_COUNTS + 0, 0);
    for (s32 i = 1; i < 176; i++, p += 2) {
        if (mem_u16(p) & 0x2000)
            mem_w8(MARK_COUNTS + 0, (u8)(mem_u8(MARK_COUNTS + 0) + 1));
        if (mem_u16(p) & 0x4000)
            mem_w8(MARK_COUNTS + 1, (u8)(mem_u8(MARK_COUNTS + 1) + 1));
    }
}

// N64 0x800E87E0: moves SCROLL by `step` toward `target`, stopping on it. Returns 0 when it was already there,
// else -1.
s32 scroll_approach(s32 target, s32 step) {
    s32 cur = mem_s32(SCROLL);
    if (cur == target)
        return 0;
    if (target < cur) {
        s32 v = cur - step;
        mem_w32(SCROLL, (u32)v);
        if (v < target)
            mem_w32(SCROLL, (u32)target);
    } else {
        s32 v = cur + step;
        mem_w32(SCROLL, (u32)v);
        if (target < v)
            mem_w32(SCROLL, (u32)target);
    }
    return -1;
}

// N64 0x800E883C: places message screen `screen` (0-25, SCREENS): each 10-byte item {u16 text id, s16 x, s16 y,
// u16 attr, u16 flags} (0-ended) through ovla_800DD5A4. Screens 0-12 and 16-25 are one to four lines centred at
// x 240 (attr 48, flags 0xC00); 13-15 are placed lines (flags 1). Screen 0 = text 0xF5E7 (cpak_save_prompt),
// 2 = 0xF5F9 / 0xF5FA (msg_screen_wait(2) in the load prompt), 3 = 0xF5CF, 4 = 0xF5F4, 5 = 0xF5E5 / 0xF5E6 (status
// screens). (The return value is left over from the last call; no caller here reads it.)
void msg_screen_draw(u32 screen) {
    if (!(screen < 26))
        return;
    u32 e = mem_u32(SCREENS + 4u * screen);
    while (mem_u16(e) != 0) {
        ovla_800DD5A4(mem_u16(e), mem_s16(e + 2), mem_s16(e + 4), mem_u16(e + 6), mem_u16(e + 8));
        e += 10;
    }
}

// N64 0x800E88AC: a two-line yes / no prompt (`text` holds both lines, 14 apart) at y = row * 20, with the cursor
// text 0xF15B (flags 257) on line YESNO_CURSOR; x 155 for text 0xF5F3, else 224. Buttons (PAD_PRESSED): D-up / down
// toggles the cursor (sound 1030); A on the top line returns 1 (sound 1029), on the bottom -1 (1027); B on the top
// line moves to the bottom (1030), on the bottom returns -1 (1027). Else 0. Draws after reading the buttons.
s32 yes_no_prompt(u32 text, s32 row) {
    u32 b = mem_u16(PAD_PRESSED);
    s32 result = 0;
    if (b & 0xC00) {
        mem_w32(MENU_SFX, 1030);
        mem_w32(YESNO_CURSOR, mem_u32(YESNO_CURSOR) ^ 1);
    } else if (b & 0x8000) {
        if (mem_s32(YESNO_CURSOR) == 0) {
            mem_w32(MENU_SFX, 1029);
            result = 1;
        } else {
            mem_w32(MENU_SFX, 1027);
            result = -1;
        }
    } else if (b & 0x4000) {
        if (mem_s32(YESNO_CURSOR) != 0) {
            result = -1;
            mem_w32(MENU_SFX, 1027);
        } else {
            mem_w32(YESNO_CURSOR, 1);
            mem_w32(MENU_SFX, 1030);
        }
    }
    s32 y = row * 20;
    s32 x;
    if (text == 0xF5F3) {
        ovla_800DD5A4(0xF5F3, 155, y, 48, 0);
        x = 155;
    } else {
        ovla_800DD5A4(text, 224, y, 48, 0);
        x = 224;
    }
    ovla_800DD5A4(0xF15B, x, y + mem_s32(YESNO_CURSOR) * 14, 48, 257);
    return result;
}

// N64 0x800E8A14: sets MSG_SHOWN, places message screen `screen` (none for 0) and waits for a button: 1 for A or B,
// -1 for START, else 0.
s32 msg_screen_wait(u32 screen) {
    mem_w32(MSG_SHOWN, 1);
    if (screen != 0)
        msg_screen_draw(screen);
    u32 b = mem_u16(PAD_PRESSED);
    if (b & 0xC000)
        return 1;
    return (b & 0x1000) ? -1 : 0;
}

// N64 0x800E8A60: the "save to the Controller Pak?" step: screen 0 and the yes / no prompt 0xF5C2 on row 7.
// No (-1) -> 1. Yes -> cpak_save (ovla_800E5660(0)) into PAK_STATUS: 0 -> -1; else SCENE_STEP 71 and PAK_STATUS |=
// 0x200 when PAK_LOAD_OP, else 0x100; returns 0. Undecided -> 0.
s32 cpak_save_prompt() {
    msg_screen_draw(0);
    s32 r = yes_no_prompt(0xF5C2, 7);
    if (r == -1)
        return 1;
    if (r != 1)
        return 0;
    u32 v = (u32)ovla_800E5660(0);
    mem_w32(PAK_STATUS, v);
    if (v == 0)
        return -1;
    mem_w32(SCENE_STEP, 71);
    if (mem_s32(PAK_LOAD_OP) != 0)
        mem_w32(PAK_STATUS, v | 0x200);
    else
        mem_w32(PAK_STATUS, v | 0x100);
    return 0;
}

// N64 0x800E8B14: the load step: screen 2 until a button (msg_screen_wait(2); 0 while none), then
// ovla_800E2C0C() into PAK_STATUS: 0 -> -1; else SCENE_STEP 71, PAK_STATUS |= 0x200 (PAK_LOAD_OP) or 0x100, -> 1.
s32 cpak_load_prompt() {
    mem_w32(MSG_SHOWN, 1);
    if (msg_screen_wait(2) == 0)
        return 0;
    u32 v = (u32)ovla_800E2C0C();
    mem_w32(PAK_STATUS, v);
    if (v == 0)
        return -1;
    mem_w32(SCENE_STEP, 71);
    mem_w32(PAK_STATUS, mem_s32(PAK_LOAD_OP) != 0 ? v | 0x200 : v | 0x100);
    return 1;
}

// N64 0x800E8BA0: msg_screen_wait(2).
s32 cpak_load_retry_wait() { return msg_screen_wait(2); }

// N64 0x800E8BBC: one frame of the Controller Pak status screens, by PAK_STATUS (PAK_LOAD_OP = its 0x200 bit) and
// SCENE_STEP. Returns 1 for any status not listed (and as the listed paths say), else the screen's result.
// - 257 / 513 (and 320 / 576 after screen 3): screen 4; at step 71 cpak_load_prompt, else 0.
// - 261 / 517: screen 5; step 71 cpak_save_prompt; step 72 cpak_load_retry_wait (PAK_LOAD_OP) or cpak_load_prompt;
//   else 0.
// - 263 / 264 / 519 / 520: msg_screen_wait(6 for code 7, else 7).
// - 259 / 260 / 266 / 267 / 515 / 516 / 522 / 523: step 72 msg_screen_wait(9); step 73 msg_screen_wait(10);
//   step 71: screen 12 for code 11, else 8, and the yes / no prompt 0xF5F3 on row 6: no -> SCENE_FLAGS 0, 1; yes ->
//   cpak_repair (ovla_800E52A0): 0 -> step 72, 0; else PAK_STATUS = cpak_open_locked(PAK_CHANNEL) | its old 0xF00
//   bits, step 71 for codes below 3, 5-9 or 12 and up, 73 for 3, 4, 10, 11, YESNO_CURSOR 1, 0; undecided 0.
//   Other steps 0.
// - 1025 / 1026: msg_screen_wait(24 / 25).
// - 1027 / 1028 / 1030 / 1031-1034: screen 23 / 21 / 22 / 19 and the prompt 0xF5C2 on row 7; its answer goes to
//   SCENE_FLAGS and is returned.
s32 cpak_status_step() {
    s32 result = 0;
    mem_w32(PAK_LOAD_OP, (mem_u32(PAK_STATUS) & 0x200) ? 1 : 0);
    s32 st = mem_s32(PAK_STATUS);
    u32 screen;
    switch (st) {
    case 320:
    case 576:
        msg_screen_draw(3);
        // fall through
    case 257:
    case 513:
        msg_screen_draw(4);
        if (mem_s32(SCENE_STEP) != 71)
            return result;
        return cpak_load_prompt();
    case 261:
    case 517: {
        msg_screen_draw(5);
        s32 step = mem_s32(SCENE_STEP);
        if (step == 71)
            return cpak_save_prompt();
        if (step != 72)
            return result;
        if (mem_s32(PAK_LOAD_OP) != 0)
            return cpak_load_retry_wait();
        return cpak_load_prompt();
    }
    case 263:
    case 264:
    case 519:
    case 520:
        screen = mem_u8(PAK_STATUS_CODE) == 7 ? 6 : 7;
        return msg_screen_wait(screen);
    case 259:
    case 260:
    case 266:
    case 267:
    case 515:
    case 516:
    case 522:
    case 523: {
        s32 step = mem_s32(SCENE_STEP);
        if (step == 72)
            return msg_screen_wait(9);
        if (step == 73)
            return msg_screen_wait(10);
        if (step != 71)
            return result;
        msg_screen_draw(mem_u8(PAK_STATUS_CODE) == 11 ? 12 : 8);
        s32 r = yes_no_prompt(0xF5F3, 6);
        if (r == -1) {
            mem_w32(SCENE_FLAGS, 0);
            return 1;
        }
        if (r != 1)
            return result;
        result = ovla_800E52A0();
        if (result == 0) {
            mem_w32(SCENE_STEP, 72);
            return result;
        }
        u32 v = (u32)ovla_800E543C(mem_s32(PAK_CHANNEL)) | (mem_u32(PAK_STATUS) & 0xF00);
        s32 code = (s32)(v & 0xFF);
        mem_w32(PAK_STATUS, v);
        s32 step2;
        if (code < 3)
            step2 = 71;
        else if (code < 5)
            step2 = 73;
        else if (!(code < 12))
            step2 = 71;
        else if (code < 10)
            step2 = 71;
        else
            step2 = 73;
        mem_w32(SCENE_STEP, (u32)step2);
        mem_w32(YESNO_CURSOR, 1);
        return 0;
    }
    case 1025:
    case 1026:
        return msg_screen_wait(st == 1025 ? 24 : 25);
    case 1027: screen = 23; break;
    case 1028: screen = 21; break;
    case 1030: screen = 22; break;
    case 1031:
    case 1032:
    case 1033:
    case 1034: screen = 19; break;
    default:
        return 1;
    }
    msg_screen_draw(screen);
    s32 r = yes_no_prompt(0xF5C2, 7);
    mem_w32(SCENE_FLAGS, (u32)r);
    return r;
}

} // namespace nm
