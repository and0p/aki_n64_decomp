// ovl_a 0x800E347C-0x800E459F (as loaded beside ovl_c): moving menu data between the game's RAM tables and the save
// image (the buffer whose address ovl_a keeps at 0x800F6134; flash_save_write puts it on flash). Bit-packed with
// bits_read_lsb / bits_write_lsb and per-field width tables in ovl_a's data. Static decomp, not yet run against a recording.
//
// Save image layout as these functions use it (offsets from *0x800F6134):
//   0      83 x 276: per wrestler 1-83, 4 saved attires of 68 bytes (attire_unpack, 0x800E28C8)
//   9200   per wrestler, 220 bytes at 9200 + (w - 1) * 220; only wrestlers 65-83 are loaded (216 bytes each)
//   27523  u8 -> 0x800A9350, 27524 u32 -> 0x80090B94 (the money counter, capped at 99999990: a guess from the cap)
//   27600  24 x 4-byte set-up presets <-> 0x801582C8
//   27996  u16 node of the saved Championship (story) run (save_area_6D5C_ptr; champ_saved_path 0x800ECE78)
//   28200  14 x 4 bytes: the rule-option presets, one per match style (0x800F5E04 gives each its option kind)
//   28256  249 bytes: the Pay Per View: two 20-char names (7-bit packed), 3 bytes, 15 card entries of 14 bytes
//   28560  136 bytes: the saved tournament (category, title, round, rules, 16 entrants, 16 matches)
//   28696  7 x 38 bytes: the seven title records of 0x800A3EB0 (a guess: seven belts)
#include "nm_ovla_09.h"
#include "nm_ovla_08.h"      // rules_preset_pack / _unpack, attire_unpack, block216_copy
#include "nm_ovla_17.h"      // champ_saved_path
#include "nm_libultra.h"
#include "nm_main_attires.h"
#include "nm_main_boot.h"
#include "nm_main_save.h"
#include "nm_main_text.h"
#include "nm_strings.h"

namespace nm {

namespace {

enum : u32 {
    A_SAVE_BUF = 0x800F6134,        // ovl_a u32: the save image's address (run-time; 0 in the image)
    A_ORDER_BUF = 0x800F612C,       // ovl_a u32: 1020-byte heap block (wrestler_order_alloc)
    A_ORDER_IDX = 0x800F6130,       // ovl_a u32: 102-byte heap block, filled with 0..101 (one byte per wrestler index)

    // ovl_a field-width tables (bit counts), constant data
    T_OPT_KIND = 0x800F5E04,        // u8[14]: rule-preset index -> option kind {0,1,2,3,4,4,2,2,1,0,1,2,3,5}
    T_MATCH_BITS = 0x800F5E1C,      // u8[6]: tournament match fields {5,5,6,6,4,8}
    T_CARD_KIND_OPT = 0x800F5E24,   // u8[17]: card match kind -> option kind {0,1,5,2,3,4,4,4,4,4,2,2,1,0,1,2,3}
    T_CARD_BITS = 0x800F5E38,       // u8[13]: card entry fields {5, 7,2, 7,2, 7,2, 7,2, 6,6,4,8}
    T_TITLE_BITS = 0x800F5E48,      // u8[5]: title record entry fields {7,2,7,2,7}

    // main-segment globals
    A_RULE_OPTS = 0x800AA044,       // u8 kind, then the rule option bytes 0x800AA045-0x800AA04F (match_rules.md)
    A_CATEGORY = 0x800A957C,        // u32: the match category word (match_rules.md)
    A_TOUR_91C88 = 0x80091C88,      // u32: saved as a byte with the tournament (meaning not known)
    A_TOUR_ROUND = 0x800A958A,      // u16: saved as (low byte - 1), loaded as byte + 1 (a round / stage counter?)
    A_TITLE_AT_STAKE = 0x80097EC8,  // s32: a title record index 0-6, or -1 (a guess: the belt at stake)
    A_ENTRANTS = 0x800A95A0,        // 16 x 12 bytes (24 in tag: two 12-byte entries): u16 roster word, u8 +2, u8 +3
    A_MATCHES = 0x800A84F8,         // 16 x 8 bytes: the tournament's matches
    A_PPV_CARD = 0x800BD5A8,        // 15 x 34 bytes: the Pay Per View card (match_rules.md)
    A_TITLE_RECS = 0x800A3EB0,      // 7 x 52 bytes
    A_A9350 = 0x800A9350,           // u8: saved beside the money word (meaning not known)
    A_MONEY = 0x80090B94,           // s32 (a guess: the SmackDown Mall money)
    A_WORD_TABLE = 0x801582C8,      // 24 x 4-byte set-up presets ([0] style, [1] title, [2] entrant count; PRESETS in nm_ovlc_06)
};

constexpr u32 OFF_ATTIRES = 0;
constexpr u32 OFF_BLOCKS = 9200;
constexpr u32 OFF_A9350 = 27523;
constexpr u32 OFF_MONEY = 27524;
constexpr u32 OFF_WORDS = 27600;
constexpr u32 OFF_6D5C = 27996;
constexpr u32 OFF_PRESETS = 28200;
constexpr u32 OFF_PPV = 28256;
constexpr u32 OFF_PPV_NAME2 = 28274;
constexpr u32 OFF_PPV_BYTES = 28502;
constexpr u32 OFF_PPV_CARD = 28292;
constexpr u32 OFF_TOUR = 28560;
constexpr u32 OFF_TITLES = 28696;

inline u32 save_buf() { return mem_u32(A_SAVE_BUF); }

}  // namespace

// N64 0x800E347C: loads the saved wrestler edits. For wrestlers 1-83: the 4 attires from save + (w - 1) * 276 +
// a * 68 into attire_ptr(w, a) (attire_unpack, 0x800E28C8); then wrestler_blocks_ptr(w) is fetched for every w, but only
// wrestlers 65-83 get their 216-byte block copied from save + 9200 + (w - 1) * 220 (block216_copy, 0x800E2A7C).
void save_wrestlers_load() {
    u32 base = save_buf() + OFF_ATTIRES;  // s4
    u32 boff = OFF_BLOCKS;                // s3
    for (s32 w = 1; w < 84; w++) {        // s2
        u32 rec = base;                   // s1
        for (s32 a = 0; a < 4; a++) {
            attire_unpack(rec, attire_ptr(w, a));
            rec += 68;
        }
        u32 blocks = wrestler_blocks_ptr(w);
        if (w >= 65)
            block216_copy(save_buf() + boff, blocks);
        boff += 220;
        base += 276;
    }
}

// N64 0x800E3534: unpacks rule preset `preset` (0-13, save + 28200 + preset * 4) into the rule options 0x800AA044.
void save_rule_preset_load(s32 preset) {
    rules_preset_unpack(save_buf() + (u32)(preset * 4 + (s32)OFF_PRESETS), A_RULE_OPTS);
}

// N64 0x800E3568: packs the rule options 0x800AA044 into preset `preset`, with the option kind 0x800F5E04[preset].
// The 14 presets follow the card's match kinds: single, tag, triple, handicap, cage, ladder, guest referee x3,
// ironman x4, Royal Rumble (option kinds 0,1,2,3,4,4,2,2,1,0,1,2,3,5).
void save_rule_preset_store(s32 preset) {
    rules_preset_pack(save_buf() + (u32)(preset * 4 + (s32)OFF_PRESETS), A_RULE_OPTS,
                  mem_u8(T_OPT_KIND + (u32)preset));
}

// N64 0x800E35A8: the address of slot `slot` of a 52-byte title record (six 8-byte entries): slot < 0 means the
// record's count (u16 +48); slot 0 -> entry 0, 1-6 -> entry slot - 1, 7 and up -> entry 5 (+40).
u32 record_slot_ptr(u32 rec, s32 slot) {
    if (slot < 0)
        slot = mem_u16(rec + 48);
    if (slot == 0)
        return rec;
    if (slot < 7)
        return rec + (u32)(slot * 8 - 8);
    return rec + 40;
}

// N64 0x800E35E4: where title record `rec` is in use: 16 when a saved PPV card entry's byte +0 is rec (15 entries
// of 14 bytes at save + 28292), else 1 when the saved tournament's title byte (save + 28561) is rec, else 2 when
// the saved Championship run's path (champ_saved_path, 0x800ECE78) is rec, else 0.
s32 title_record_use(s32 rec) {
    u32 p = save_buf() + OFF_PPV_CARD;  // v1
    for (s32 i = 0; i < 15; i++) {
        if ((s32)mem_u8(p) == rec)
            return 16;
        p += 14;
    }
    if ((s32)mem_u8(save_buf() + OFF_TOUR + 1) == rec)
        return 1;
    return (champ_saved_path() == rec) ? 2 : 0;
}

// N64 0x800E3664: loads the seven title records (0x800A3EB0, 52 bytes each, zeroed first) from save + 28696 (38
// bytes each). Per record: u16 +48 = saved byte +36 & 0x7F (the entry count, see record_slot_ptr), u16 +50 =
// title_record_use(k); six entries of 8 bytes from six 6-byte saved entries: u16 +0 from saved bytes +4 (low),
// +5 (high), then from a bitstream at the saved entry's start with widths 0x800F5E48: +2 (7 bits), +4 (2), +3 (7),
// +5 (2), u16 +6 (7). The 7-bit fields fit wrestler indices; what each is, is not known.
void save_title_records_load() {
    u32 rec = A_TITLE_RECS;                // s7
    mem_zero(rec, 364);
    u32 src = save_buf() + OFF_TITLES;     // s5
    for (s32 k = 0; k < 7; k++) {          // sp+28
        u32 s1 = src;
        u32 e = rec;
        mem_w16(rec + 48, (u16)(mem_u8(src + 36) & 0x7F));
        mem_w16(rec + 50, (u16)title_record_use(k));
        for (s32 j = 0; j < 6; j++) {
            mem_w16(e, (u16)(mem_u8(s1 + 4) | (mem_u8(s1 + 5) << 8)));
            s32 pos = 0;
            mem_w8(e + 2, (u8)bits_read_lsb(mem_u8(T_TITLE_BITS + 0), s1, &pos));
            mem_w8(e + 4, (u8)bits_read_lsb(mem_u8(T_TITLE_BITS + 1), s1, &pos));
            mem_w8(e + 3, (u8)bits_read_lsb(mem_u8(T_TITLE_BITS + 2), s1, &pos));
            mem_w8(e + 5, (u8)bits_read_lsb(mem_u8(T_TITLE_BITS + 3), s1, &pos));
            mem_w16(e + 6, (u16)bits_read_lsb(mem_u8(T_TITLE_BITS + 4), s1, &pos));
            s1 += 6;
            e += 8;
        }
        rec += 52;
        src += 38;
    }
}

// N64 0x800E37D4: the inverse: zeroes save + 28696 (266 bytes), packs the seven title records into it (byte +36 =
// low byte of u16 +48 & 0x7F; u16 +50 is not saved), then flash_save_write.
void save_title_records_store() {
    u32 dst = save_buf() + OFF_TITLES;     // s5
    u32 rec = A_TITLE_RECS;                // s7
    mem_zero(dst, 266);
    for (s32 k = 0; k < 7; k++) {          // fp
        u32 s1 = dst;
        u32 e = rec;
        mem_w8(dst + 36, (u8)(mem_u8(rec + 49) & 0x7F));
        for (s32 j = 0; j < 6; j++) {
            mem_w8(s1 + 4, (u8)mem_u16(e));
            mem_w8(s1 + 5, (u8)(mem_u16(e) >> 8));
            s32 pos = 0;
            bits_write_lsb(mem_u8(e + 2), mem_u8(T_TITLE_BITS + 0), s1, &pos);
            bits_write_lsb(mem_u8(e + 4), mem_u8(T_TITLE_BITS + 1), s1, &pos);
            bits_write_lsb(mem_u8(e + 3), mem_u8(T_TITLE_BITS + 2), s1, &pos);
            bits_write_lsb(mem_u8(e + 5), mem_u8(T_TITLE_BITS + 3), s1, &pos);
            bits_write_lsb(mem_u16(e + 6), mem_u8(T_TITLE_BITS + 4), s1, &pos);
            e += 8;
            s1 += 6;
        }
        rec += 52;
        dst += 38;
    }
    flash_save_write();
}

// N64 0x800E3934: save + 27996 (0x6D5C): the u16 node of the saved Championship (story) run, read by
// champ_saved_path (0x800ECE78); 0 = none.
u32 save_area_6D5C_ptr() {
    return save_buf() + OFF_6D5C;
}

// N64 0x800E3944: flash_save_write; its result is left in v0 and so returned.
s32 save_write() {
    return flash_save_write();
}

// N64 0x800E3960: loads the saved tournament's header (save + 28560): the category word 0x800A957C = byte +0 (only
// its low byte survives a save), 0x80091C88 = byte +2, u16 0x800A958A = byte +3 + 1, and 0x80097EC8 = byte +1
// when it is below 8 (unsigned), else -1. Returns byte +0.
u8 save_tournament_header_load() {
    u32 s = save_buf();
    mem_w32(A_CATEGORY, mem_u8(s + OFF_TOUR + 0));
    mem_w32(A_TOUR_91C88, mem_u8(s + OFF_TOUR + 2));
    mem_w16(A_TOUR_ROUND, (u16)(mem_u8(s + OFF_TOUR + 3) + 1));
    u32 t = mem_u8(s + OFF_TOUR + 1);
    if (t < 8)
        mem_w32(A_TITLE_AT_STAKE, t);
    else
        mem_w32(A_TITLE_AT_STAKE, (u32)-1);
    return mem_u8(s + OFF_TOUR);
}

// N64 0x800E39C0: unpacks the saved tournament's rule options (save + 28564) into 0x800AA044.
void save_tournament_rules_load() {
    rules_preset_unpack(save_buf() + OFF_TOUR + 4, A_RULE_OPTS);
}

// N64 0x800E39EC: unpacks 16 saved entrants (3 bytes each from src: two wrestler indices and a byte of 2-bit
// fields) into 0x800A95A0. In a tag category (0x800A957C bit 0x02) an entrant is a team, 24 bytes: entry A
// (+0) gets roster word(src[0]), +2 = src[2] & 3, +3 = (src[2] >> 4) & 3; entry B (+12) gets roster word(src[1]),
// +2 = (src[2] >> 2) & 3. Otherwise the stride is 12 and B is A, so src[1] and bits 2-3 overwrite A's +0 / +2.
void tournament_entrants_unpack(u32 src) {
    u32 tag = (mem_u32(A_CATEGORY) >> 1) & 1;
    u32 off = tag * 12;                       // v0
    u32 stride = off + 12;                    // s5
    u32 a = A_ENTRANTS;                       // s3
    u32 b = off + A_ENTRANTS;                 // s1
    u32 s4 = src;
    u32 s0 = src + 2;
    for (s32 i = 0; i < 16; i++) {
        mem_w16(a, (u16)wrestler_roster_word(mem_u8(s4)));
        mem_w8(a + 2, (u8)(mem_u8(s0) & 3));
        s32 w2 = mem_u8(s0 - 1);
        s4 += 3;
        mem_w16(b, (u16)wrestler_roster_word(w2));
        mem_w8(b + 2, (u8)((mem_u8(s0) >> 2) & 3));
        mem_w8(a + 3, (u8)((mem_u8(s0) >> 4) & 3));
        a += stride;
        b += stride;
        s0 += 3;
    }
}

// N64 0x800E3AD8: the inverse: packs 0x800A95A0's 16 entrants into 3 bytes each at dst (wrestler indices by
// roster_wrestler_index from A +0 and B +0, then A+2 & 3 | (B+2 & 3) << 2 | (A+3 & 3) << 4).
void tournament_entrants_pack(u32 dst) {
    u32 tag = (mem_u32(A_CATEGORY) & 2) != 0 ? 1 : 0;
    u32 off = tag * 12;
    u32 stride = off + 12;                    // s5
    u32 a = A_ENTRANTS;                       // s3
    u32 b = off + A_ENTRANTS;                 // s0
    u32 s4 = dst;
    for (s32 i = 0; i < 16; i++) {
        mem_w8(s4, (u8)roster_wrestler_index(mem_s16(a)));
        mem_w8(s4 + 1, (u8)roster_wrestler_index(mem_s16(b)));
        u32 v = (mem_u8(a + 2) & 3) | ((mem_u8(b + 2) & 3) << 2) | ((mem_u8(a + 3) & 3) << 4);
        mem_w8(s4 + 2, (u8)v);
        a += stride;
        b += stride;
        s4 += 3;
    }
}

// N64 0x800E3BC4: unpacks 16 tournament matches (5 bytes each, a fresh bitstream per match, widths 0x800F5E1C
// {5,5,6,6,4,8}) into 0x800A84F8 (8 bytes each) in the order +6, +7, +0, +1, +2, u16 +4. The 5-bit fields +6 / +7
// (s8) read 31 for none and become -1 (entrant slots of the bracket? a guess).
void tournament_matches_unpack(u32 src) {
    u32 m = A_MATCHES;                        // s2; s0 = m + 7
    for (s32 i = 0; i < 16; i++) {
        s32 pos = 0;
        mem_w8(m + 6, (u8)bits_read_lsb(mem_u8(T_MATCH_BITS + 0), src, &pos));
        mem_w8(m + 7, (u8)bits_read_lsb(mem_u8(T_MATCH_BITS + 1), src, &pos));
        mem_w8(m + 0, (u8)bits_read_lsb(mem_u8(T_MATCH_BITS + 2), src, &pos));
        mem_w8(m + 1, (u8)bits_read_lsb(mem_u8(T_MATCH_BITS + 3), src, &pos));
        mem_w8(m + 2, (u8)bits_read_lsb(mem_u8(T_MATCH_BITS + 4), src, &pos));
        u32 v = bits_read_lsb(mem_u8(T_MATCH_BITS + 5), src, &pos);
        s8 e6 = mem_s8(m + 6);
        mem_w16(m + 4, (u16)v);
        if (e6 == 31)
            mem_w8(m + 6, (u8)-1);
        if (mem_s8(m + 7) == 31)
            mem_w8(m + 7, (u8)-1);
        src += 5;
        m += 8;
    }
}

// N64 0x800E3CE0: the inverse: packs 0x800A84F8's 16 matches into 5 bytes each at dst. +6, +7 and +2 are read
// signed (lb), so -1 is written as all ones (31 in 5 bits).
void tournament_matches_pack(u32 dst) {
    u32 m = A_MATCHES;                        // s2; s1 = m + 4
    for (s32 i = 0; i < 16; i++) {
        s32 pos = 0;
        bits_write_lsb((u32)(s32)mem_s8(m + 6), mem_u8(T_MATCH_BITS + 0), dst, &pos);
        bits_write_lsb((u32)(s32)mem_s8(m + 7), mem_u8(T_MATCH_BITS + 1), dst, &pos);
        bits_write_lsb(mem_u8(m + 0), mem_u8(T_MATCH_BITS + 2), dst, &pos);
        bits_write_lsb(mem_u8(m + 1), mem_u8(T_MATCH_BITS + 3), dst, &pos);
        bits_write_lsb((u32)(s32)mem_s8(m + 2), mem_u8(T_MATCH_BITS + 4), dst, &pos);
        bits_write_lsb(mem_u16(m + 4), mem_u8(T_MATCH_BITS + 5), dst, &pos);
        dst += 5;
        m += 8;
    }
}

// N64 0x800E3DD0: loads the whole saved tournament (save + 28560): the header as save_tournament_header_load, the
// entrants (+8), the matches (+56) and the rule options (+4, into 0x800AA044).
void save_tournament_load() {
    u32 s = save_buf();
    mem_w32(A_CATEGORY, mem_u8(s + OFF_TOUR + 0));
    mem_w32(A_TOUR_91C88, mem_u8(s + OFF_TOUR + 2));
    mem_w16(A_TOUR_ROUND, (u16)(mem_u8(s + OFF_TOUR + 3) + 1));
    u32 t = mem_u8(s + OFF_TOUR + 1);
    u32 base = s + OFF_TOUR;                  // s0
    if (t < 8)
        mem_w32(A_TITLE_AT_STAKE, t);
    else
        mem_w32(A_TITLE_AT_STAKE, (u32)-1);
    tournament_entrants_unpack(base + 8);
    tournament_matches_unpack(base + 56);
    rules_preset_unpack(base + 4, A_RULE_OPTS);
}

// N64 0x800E3E64: saves the tournament: zeroes save + 28560 (136 bytes); +0 = category byte, +1 = 0x80097EC8,
// +2 = 0x80091C88, +3 = low byte of 0x800A958A - 1; entrants at +8, matches at +56; the rule options at +4 with
// option kind 4 for a ladder (category 0x40) or cage (0x10), else 1 for tag (0x02), else 0. Then flash_save_write.
void save_tournament_store() {
    u32 s = save_buf();                       // s0
    u32 base = s + OFF_TOUR;                  // s2
    mem_zero(base, 136);
    mem_w8(s + OFF_TOUR + 0, (u8)mem_u32(A_CATEGORY));
    mem_w8(s + OFF_TOUR + 1, (u8)mem_u32(A_TITLE_AT_STAKE));
    mem_w8(s + OFF_TOUR + 2, (u8)mem_u32(A_TOUR_91C88));
    mem_w8(s + OFF_TOUR + 3, (u8)(mem_u8(A_TOUR_ROUND + 1) - 1));
    tournament_entrants_pack(s + OFF_TOUR + 8);
    tournament_matches_pack(s + OFF_TOUR + 56);
    u32 cat = mem_u32(A_CATEGORY);
    s32 kind;
    if (cat & 0x40)
        kind = 4;
    else if (cat & 0x10)
        kind = 4;
    else
        kind = (cat & 0x2) != 0 ? 1 : 0;
    rules_preset_pack(base + 4, A_RULE_OPTS, kind);
    flash_save_write();
}

// N64 0x800E3F28: clears the saved tournament (136 bytes at save + 28560), sets its title byte +1 to 255 (none:
// loads as -1), and flash_save_write.
void save_tournament_clear() {
    mem_zero(save_buf() + OFF_TOUR, 136);
    mem_w8(save_buf() + OFF_TOUR + 1, 255);
    flash_save_write();
}

// N64 0x800E3F64: unpacks a saved PPV card entry (one bitstream, widths 0x800F5E38) into a 34-byte card entry:
// +14 the match kind (5 bits); four times a wrestler index (7 bits, stored as its roster word at u16 +2 + 2i) and
// a 2-bit byte +10 + i; then +28 (6 bits), +29 (6), +30 (4) and u16 +32 (8): a roster word from a wrestler index
// for a Royal Rumble (kind 2) unless +30 is 5, else the raw value.
void ppv_card_entry_unpack(u32 src, u32 entry) {
    s32 pos = 0;
    mem_w8(entry + 14, (u8)bits_read_lsb(mem_u8(T_CARD_BITS + 0), src, &pos));
    for (s32 i = 0; i < 4; i++) {
        u32 w = bits_read_lsb(mem_u8(T_CARD_BITS + 1 + 2 * i), src, &pos);
        mem_w16(entry + 2 + 2 * i, (u16)wrestler_roster_word((s32)w));
        mem_w8(entry + 10 + i, (u8)bits_read_lsb(mem_u8(T_CARD_BITS + 2 + 2 * i), src, &pos));
    }
    mem_w8(entry + 28, (u8)bits_read_lsb(mem_u8(T_CARD_BITS + 9), src, &pos));
    mem_w8(entry + 29, (u8)bits_read_lsb(mem_u8(T_CARD_BITS + 10), src, &pos));
    mem_w8(entry + 30, (u8)bits_read_lsb(mem_u8(T_CARD_BITS + 11), src, &pos));
    u32 v = bits_read_lsb(mem_u8(T_CARD_BITS + 12), src, &pos);
    if (mem_u8(entry + 14) != 2 || mem_u8(entry + 30) == 5)
        mem_w16(entry + 32, (u16)v);
    else
        mem_w16(entry + 32, (u16)wrestler_roster_word((s32)v));
}

// N64 0x800E40B8: the inverse: zeroes 9 bytes at dst and packs a card entry into them. The wrestlers are read
// signed (lh) for roster_wrestler_index, +32 unsigned (lhu).
void ppv_card_entry_pack(u32 dst, u32 entry) {
    s32 pos = 0;
    mem_zero(dst, 9);
    bits_write_lsb(mem_u8(entry + 14), mem_u8(T_CARD_BITS + 0), dst, &pos);
    for (s32 i = 0; i < 4; i++) {
        s32 w = roster_wrestler_index(mem_s16(entry + 2 + 2 * i));
        bits_write_lsb((u32)w, mem_u8(T_CARD_BITS + 1 + 2 * i), dst, &pos);
        bits_write_lsb(mem_u8(entry + 10 + i), mem_u8(T_CARD_BITS + 2 + 2 * i), dst, &pos);
    }
    bits_write_lsb(mem_u8(entry + 28), mem_u8(T_CARD_BITS + 9), dst, &pos);
    bits_write_lsb(mem_u8(entry + 29), mem_u8(T_CARD_BITS + 10), dst, &pos);
    bits_write_lsb(mem_u8(entry + 30), mem_u8(T_CARD_BITS + 11), dst, &pos);
    u32 v;
    if (mem_u8(entry + 14) == 2 && mem_u8(entry + 30) != 5)
        v = (u32)roster_wrestler_index(mem_u16(entry + 32));
    else
        v = mem_u16(entry + 32);
    bits_write_lsb(v, mem_u8(T_CARD_BITS + 12), dst, &pos);
}

// N64 0x800E4218: saves the Pay Per View: zeroes save + 28256 (249 bytes); the 20-char strings at ppv +0 and +22
// 7-bit packed to +28256 / +28274; ppv bytes +44-46 to +28502-28504; then the 15 card entries of 0x800BD5A8 to
// 14-byte saved entries at +28292: +0 = card byte +0 (title record index, see title_record_use), +10 = the entry's
// rule options (card +15, option kind 0x800F5E24[card +14]), +1 = the packed entry. Then flash_save_write.
void save_ppv_store(u32 ppv) {
    u32 s = save_buf();                       // s1
    mem_zero(s + OFF_PPV, 249);
    text_pack7(s + OFF_PPV, ppv, 20);
    text_pack7(s + OFF_PPV_NAME2, ppv + 22, 20);
    mem_w8(s + OFF_PPV_BYTES + 0, mem_u8(ppv + 44));
    mem_w8(s + OFF_PPV_BYTES + 1, mem_u8(ppv + 45));
    mem_w8(s + OFF_PPV_BYTES + 2, mem_u8(ppv + 46));
    u32 card = A_PPV_CARD;                    // s3
    u32 out = s + OFF_PPV_CARD;               // s0
    for (s32 i = 0; i < 15; i++) {
        mem_w8(out, mem_u8(card));
        rules_preset_pack(out + 10, card + 15, mem_u8(T_CARD_KIND_OPT + mem_u8(card + 14)));
        ppv_card_entry_pack(out + 1, card);
        out += 14;
        card += 34;
    }
    flash_save_write();
}

// N64 0x800E430C: loads the Pay Per View: zeroes ppv (54 bytes) and the card 0x800BD5A8 (510), unpacks the two
// names and three bytes, then each of the 15 card entries (byte +0, the rule options at +15, the packed entry).
void save_ppv_load(u32 ppv) {
    u32 s = save_buf();                       // s0
    mem_zero(ppv, 54);
    u32 card = A_PPV_CARD;                    // s2
    mem_zero(card, 510);
    text_unpack7(ppv, s + OFF_PPV, 20);
    text_unpack7(ppv + 22, s + OFF_PPV_NAME2, 20);
    mem_w8(ppv + 44, mem_u8(s + OFF_PPV_BYTES + 0));
    mem_w8(ppv + 45, mem_u8(s + OFF_PPV_BYTES + 1));
    mem_w8(ppv + 46, mem_u8(s + OFF_PPV_BYTES + 2));
    u32 in = s + OFF_PPV_CARD;
    for (s32 i = 0; i < 15; i++) {
        mem_w8(card, mem_u8(in));
        rules_preset_unpack(in + 10, card + 15);
        ppv_card_entry_unpack(in + 1, card);
        in += 14;
        card += 34;
    }
}

// N64 0x800E43DC: saves set-up preset i (4 bytes at 0x801582C8 + i * 4) to save + 27600 + i * 4, then flash_save_write.
void save_word_table_store(s32 i) {
    u32 off = (u32)(i * 4);
    mem_copy(off + A_WORD_TABLE, save_buf() + (off + OFF_WORDS), 4);
    flash_save_write();
}

// N64 0x800E4420: loads the 24 set-up presets (save + 27600, 96 bytes) into 0x801582C8.
void save_word_table_load() {
    mem_copy(save_buf() + OFF_WORDS, A_WORD_TABLE, 96);
}

// N64 0x800E4450: allocates (once) a 1020-byte block 0x800F612C and a 102-byte block 0x800F6130, passes the first
// to nullsub_9 (an empty function: whatever filled it was compiled out), and fills the second with 0..101 (an
// identity order of the 102 wrestler indices).
void wrestler_order_alloc() {
    if (mem_u32(A_ORDER_BUF) == 0) {
        mem_w32(A_ORDER_BUF, heap_alloc(1020));
        mem_w32(A_ORDER_IDX, heap_alloc(102));
    }
    nullsub_9(mem_u32(A_ORDER_BUF));
    for (s32 i = 0; i < 102; i++)
        mem_w8(mem_u32(A_ORDER_IDX) + (u32)i, (u8)i);
}

// N64 0x800E44C0: frees the two blocks of wrestler_order_alloc when the first is allocated (the first pointer is
// cleared before the second is freed).
void wrestler_order_free() {
    u32 p = mem_u32(A_ORDER_BUF);
    if (p == 0)
        return;
    heap_free(p);
    u32 q = mem_u32(A_ORDER_IDX);
    mem_w32(A_ORDER_BUF, 0);
    heap_free(q);
    mem_w32(A_ORDER_IDX, 0);
}

// N64 0x800E4504: empty.
void nullsub_8() {}

// N64 0x800E450C: empty (wrestler_order_alloc passes it the 1020-byte block).
void nullsub_9(u32 buf) { (void)buf; }

// N64 0x800E4514: empty.
void nullsub_10() {}

// N64 0x800E451C: loads 0x800A9350 (byte, save + 27523) and the money word 0x80090B94 (save + 27524).
void save_money_load() {
    u32 s = save_buf();
    mem_w8(A_A9350, mem_u8(s + OFF_A9350));
    mem_w32(A_MONEY, mem_u32(s + OFF_MONEY));
}

// N64 0x800E4540: caps 0x80090B94 at 99999990 (signed compare), saves it and 0x800A9350 (save + 27524 / 27523),
// then flash_save_write; its result is left in v0 and so returned.
s32 save_money_store() {
    if (mem_s32(A_MONEY) > 99999990)
        mem_w32(A_MONEY, 99999990);
    mem_w8(save_buf() + OFF_A9350, mem_u8(A_A9350));
    mem_w32(save_buf() + OFF_MONEY, mem_u32(A_MONEY));
    return flash_save_write();
}

}  // namespace nm
