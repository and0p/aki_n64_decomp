// Main segment 0x80006B40-0x80007F94: converting a wrestler's packed data to and from the 55 edit-screen choices,
// unpacking a packed move set into a 292-entry list, and small text helpers (font codes, Shift-JIS, hex digits).
// A static decomp from the asm; not yet run against a recording.
#include "nm_main_wrestler_data.h"
#include "nm_main_pads.h"

namespace nm {

namespace {

enum : u32 {
    // Bit tables of wrestler_data_from_choices / _to_choices: choice -> bit of the attribute flags (record +52).
    A_FLAG_T0 = 0x80045728,   // u32[2]: 0x1, 0x2                                (choice 0)
    A_FLAG_T1 = 0x80045730,   // u32[5]: 0x8, 0x20, 0x10, 0x80, 0x200            (choice 1)
    A_FLAG_T2 = 0x80045744,   // u32[3]: 0x400, 0x800, 0x1000                    (choice 2)
    A_FLAG_T5 = 0x80045750,   // u32[2]: 0x2000, 0                               (choice 5)
    A_BYTE_T11 = 0x80045758,  // u8[4]: 2, 4, 6, 0  -> record +3                 (choice 11)
    A_BYTE_T12 = 0x8004575C,  // u8[4]: 1, 2, 3, 0  -> record +2                 (choice 12)
    A_FLAG_T8 = 0x80045760,   // u32[6]: 0, 0x8000, 0x10000 ... 0x80000          (choice 8)
    A_FLAG_T9 = 0x80045778,   // u32[4]: 0x100000, 0x200000, 0x400000, 0         (choice 9)
    A_FLAG_T15 = 0x80045788,  // u32[2]: 0x800000, 0x1000000                     (choice 15)
    A_FLAG_T16 = 0x80045790,  // u32[2]: 0x2000000, 0x4000000                    (choice 16)
    A_FLAG_T39 = 0x80045798,  // u32[2]: 0x8000000, 0                            (choice 39)

    // Move-set packing (shared with the overlay's moveset_unpack).
    A_MOVE_LISTS = 0x800442DC,   // u32[2]: the slot lists (10-byte entries: s16 dest, s16 list[4]; -1 ends)
    A_LIST_WIDTHS = 0x800442E4,  // s16[]: bits of an index into each list
    A_LIST_PTRS = 0x80045500,    // u32[]: each list's s16 move ids

    // Text.
    A_FONT_CHARS = 0x800457C0,  // u8[]: the character set (" ,.:?! ... 0-9 A-Z ..."), 0-terminated
    A_FONT_CODES = 0x80067C60,  // u8[2] per character: its 2-byte font code (filled at run time)
    A_HEX_DIGITS = 0x80045964,  // "0123456789ABCDEF.,"

    // A stand-in for the N64 stack: wrestler_data_to_choices unpacks into a 64-byte record on its stack (sp+16), which
    // has no address here, and wrestler_data_unpack writes RAM. Not overlapping the other stand-ins (0x807FF000..+0x110
    // in nm_match.cpp, 0x807FFE00 in nm_ladder / nm_ai). The original never writes these 64 bytes.
    A_REC_SCRATCH = 0x807FFC00,
};

// The 64-byte attribute record (the layout of wrestler_data_unpack), kept host-side by wrestler_data_from_choices
// (on the N64 it is at sp+24). Big-endian like RAM.
struct Rec64 {
    u8 b[64];
    u16 r16(u32 o) const { return (u16)(b[o] << 8 | b[o + 1]); }
    void w16(u32 o, u16 v) {
        b[o] = (u8)(v >> 8);
        b[o + 1] = (u8)v;
    }
    u32 r32(u32 o) const { return (u32)b[o] << 24 | (u32)b[o + 1] << 16 | (u32)b[o + 2] << 8 | b[o + 3]; }
    void w32(u32 o, u32 v) {
        b[o] = (u8)(v >> 24);
        b[o + 1] = (u8)(v >> 16);
        b[o + 2] = (u8)(v >> 8);
        b[o + 3] = (u8)v;
    }
};

// The 27 byte fields at the record's start, in write order, with their packed widths (as wrestler_data_unpack).
const u8 kByteFieldBits[27] = {3, 4, 3, 4, 4, 3, 3, 3, 5, 6, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 3, 5, 3, 3, 4, 3, 3};

}  // namespace

// N64 0x80006B40: packs the 55 edit-screen choices (s16 each at `choices`) into a wrestler's packed data at `out`
// (32 bytes, cleared first): the inverse of wrestler_data_to_choices. Each choice either stores into a field of a
// 64-byte attribute record or ORs a bit from a table into its flags word (+52); then the record is written field by
// field with the bit writer bits_write 0x80005F50, nm_main_pads.cpp (same widths and order wrestler_data_unpack reads). Record +4 is derived:
// (s8)+3 / 2; +46 non-zero sets flags 0x10000000; +56 and +60 are never set (packed as 0). Choice 6 ORs its raw value
// into the flags. Byte fields are passed sign-extended (s8 / s16) to the writer, which does not mask a field that
// fits in the current byte, so a negative value would spill into the earlier bits of that byte.
// Returns the packed length in bytes (the writer's last return, left in v0).
s32 wrestler_data_from_choices(u32 choices, u32 out) {
    for (s16 i = 0; i < 32; i++)
        mem_w8(out + (u32)(s32)i, 0);
    Rec64 rec;  // sp+24
    for (u32 i = 0; i < 64; i++)
        rec.b[i] = 0;

    auto or_flag = [&](u32 table, u32 p) { rec.w32(52, rec.r32(52) | mem_u32(table + 4u * (u32)(s32)mem_s16(p))); };

    u32 p = choices;
    for (s16 i = 0; i < 55; i++, p += 2) {
        switch (i) {
        case 0: or_flag(A_FLAG_T0, p); break;
        case 1: or_flag(A_FLAG_T1, p); break;
        case 2: or_flag(A_FLAG_T2, p); break;
        case 3: rec.b[0] = (u8)(mem_u8(p + 1) + 1); break;  // lbu of the low byte, +1
        case 4: rec.b[1] = (u8)mem_u16(p); break;
        case 5: or_flag(A_FLAG_T5, p); break;
        case 6: rec.w32(52, rec.r32(52) | (u32)(s32)mem_s16(p)); break;  // the raw value, sign-extended
        case 7: rec.b[22] = (u8)mem_u16(p); break;
        case 8: or_flag(A_FLAG_T8, p); break;
        case 9: or_flag(A_FLAG_T9, p); break;
        case 10: rec.b[23] = (u8)mem_u16(p); break;
        case 11: rec.b[3] = mem_u8(A_BYTE_T11 + (u32)(s32)mem_s16(p)); break;
        case 12: rec.b[2] = mem_u8(A_BYTE_T12 + (u32)(s32)mem_s16(p)); break;
        case 13: rec.b[5] = (u8)mem_u16(p); break;
        case 14: rec.b[7] = (u8)(mem_u8(p + 1) + 1); break;
        case 15: or_flag(A_FLAG_T15, p); break;
        case 16: or_flag(A_FLAG_T16, p); break;
        case 17: rec.b[20] = (u8)mem_u16(p); break;
        case 18: rec.b[6] = (u8)mem_u16(p); break;
        case 19: rec.b[9] = (u8)mem_u16(p); break;  // 19 and 20 cross over (jump table 0x80055860)
        case 20: rec.b[8] = (u8)mem_u16(p); break;
        case 21: case 22: case 23: case 24: case 25: case 26: case 27: case 28: case 29: case 30:
            rec.b[10 + (i - 21)] = (u8)mem_u16(p);  // record +10 .. +19
            break;
        case 31: case 32: case 33: case 34:
            rec.w16(40 + 2u * (u32)(i - 31), mem_u16(p));  // record +40 .. +46
            break;
        case 35: case 36: case 37: case 38:
            rec.b[48 + (i - 35)] = (u8)mem_u16(p);  // record +48 .. +51
            break;
        case 39: or_flag(A_FLAG_T39, p); break;
        case 40: rec.b[21] = (u8)mem_u16(p); break;
        case 41: rec.b[62] = (u8)mem_u16(p); break;
        case 42: rec.b[24] = (u8)mem_u16(p); break;
        case 43: rec.b[25] = (u8)mem_u16(p); break;
        case 44: rec.b[26] = (u8)mem_u16(p); break;
        case 45: rec.w16(28, mem_u16(p)); break;
        case 46: rec.b[30] = (u8)mem_u16(p); break;
        case 47: rec.b[31] = (u8)mem_u16(p); break;
        case 48: rec.w16(32, mem_u16(p)); break;
        case 49: case 50: case 51: case 52: case 53: case 54:
            rec.b[34 + (i - 49)] = (u8)mem_u16(p);  // record +34 .. +39
            break;
        default: break;
        }
    }
    rec.b[4] = (u8)((s8)rec.b[3] / 2);  // signed halving, rounds toward zero
    if ((s16)rec.r16(46) != 0)
        rec.w32(52, rec.r32(52) | 0x10000000);

    bits_write(0, 0, 0, 0, 0);  // restart the writer (a0, a2:a3, go all 0; a1 is never read)
    s32 n = 0;
    for (u32 k = 0; k < 27; k++)
        n = bits_write(out, 0, (unsigned long long)(int64_t)(s8)rec.b[k], kByteFieldBits[k], 1);
    n = bits_write(out, 0, (unsigned long long)(int64_t)(s16)rec.r16(28), 9, 1);
    n = bits_write(out, 0, (unsigned long long)(int64_t)(s8)rec.b[30], 4, 1);
    n = bits_write(out, 0, (unsigned long long)(int64_t)(s8)rec.b[31], 4, 1);
    n = bits_write(out, 0, (unsigned long long)(int64_t)(s16)rec.r16(32), 9, 1);
    n = bits_write(out, 0, (unsigned long long)(int64_t)(s8)rec.b[34], 4, 1);
    n = bits_write(out, 0, (unsigned long long)(int64_t)(s8)rec.b[35], 3, 1);
    n = bits_write(out, 0, (unsigned long long)(int64_t)(s8)rec.b[36], 3, 1);
    n = bits_write(out, 0, (unsigned long long)(int64_t)(s8)rec.b[37], 4, 1);
    n = bits_write(out, 0, (unsigned long long)(int64_t)(s8)rec.b[38], 4, 1);
    n = bits_write(out, 0, (unsigned long long)(int64_t)(s8)rec.b[39], 3, 1);
    for (u32 k = 0; k < 4; k++)
        n = bits_write(out, 0, (unsigned long long)(int64_t)(s16)rec.r16(40 + 2 * k), 12, 1);
    for (u32 k = 0; k < 4; k++)
        n = bits_write(out, 0, (unsigned long long)(int64_t)rec.b[48 + k], 3, 1);  // lbu: zero-extended
    n = bits_write(out, 0, (unsigned long long)(int64_t)rec.r32(52), 32, 1);  // the flags, zero-extended
    n = bits_write(out, 0, (unsigned long long)(int64_t)rec.r32(56), 1, 1);
    n = bits_write(out, 0, (unsigned long long)(int64_t)rec.r16(60), 1, 1);
    n = bits_write(out, 0, (unsigned long long)(int64_t)rec.b[62], 4, 1);
    return n;
}

// N64 0x800075DC: unpacks a packed move set at `data` into `out`, 292 entries of 6 bytes (u16 move id, then three
// u8 flags at +2 / +3 / +4), cleared first. The edit-screen counterpart of the overlay's moveset_unpack: the slot list
// is 0x800442DC[*which] (`which` the N64 address of an s16 picking list 0 or 1). Per list entry (10 bytes: s16 dest,
// s16 list[4]; -1 ends): width = the largest bit width (0x800442E4) of its four lists; read width + 5 bits; bits
// width .. width+1 pick one of the four lists, the low `width` bits (as s16) index that list's move ids (0x80045500);
// the top three bits set the flags +2 (bit 0), +3 (bit 1), +4 (bit 2) of the destination entry.
// Its caller wrestler_unpack (0x80005EFC) passes the choices wrestler_data_to_choices just wrote, so *which is choice
// 0 (attribute flag 0x1 -> list 0, 0x2 -> list 1); the overlay's moveset_unpack picks the same list by attrs+52 & 2.
void moveset_unpack_entries(u32 data, u32 out, u32 which) {
    for (s16 i = 0; i < 292; i++) {
        u32 e = out + 6u * (u32)(s32)i;
        mem_w16(e, 0);
        mem_w8(e + 2, 0);
        mem_w8(e + 3, 0);
        mem_w8(e + 4, 0);
    }
    bits_read(0, 0, 0);
    u32 e = mem_u32(A_MOVE_LISTS + 4u * (u32)(s32)mem_s16(which));
    while (mem_s16(e) != -1) {
        s16 width = 0;
        for (s16 k = 0; k < 4; k++) {
            s16 w = mem_s16(A_LIST_WIDTHS + 2u * (u32)(s32)mem_s16(e + 2 + 2u * (u32)k));
            if (width < w)
                width = w;
        }
        unsigned long long v = bits_read(data, width + 5, 1);
        unsigned long long mask = 0;  // `width` ones, built a bit at a time
        for (s16 k = 0; k < width; k++)
            mask = (mask << 1) | 1;
        u32 pick = (u32)(v >> (width & 63)) & 3;
        s32 list = mem_s16(e + 2 + 2u * pick);
        u32 ids = mem_u32(A_LIST_PTRS + 4u * (u32)list);
        s32 index = (s16)(u32)(v & mask);  // the low word, as s16
        u32 dest = out + 6u * (u32)(s32)mem_s16(e);
        mem_w16(dest, mem_u16(ids + 2u * (u32)index));
        u32 f = (u32)(v >> ((width + 2) & 63));
        if (f & 1)
            mem_w8(out + 6u * (u32)(s32)mem_s16(e) + 2, 1);
        if (f & 2)
            mem_w8(out + 6u * (u32)(s32)mem_s16(e) + 3, 1);
        if (f & 4)
            mem_w8(out + 6u * (u32)(s32)mem_s16(e) + 4, 1);
        e += 10;
    }
}

// N64 0x800078B8: unpacks a wrestler's packed data at `data` into the 55 edit-screen choices (s16 each at `out`,
// cleared first): wrestler_data_unpack into a 64-byte record on the stack, then one choice per record field or flag
// group (jump table 0x80055940). Flag groups map a bit to a choice; when several bits are set the last test wins;
// none set leaves 0 unless noted. Byte fields come back sign-extended (s8), +40..+46 / +28 / +32 as u16, +48..+51 and
// +62 zero-extended. Choice 6 always reads 0 (the encoder ORs it raw into the flags). Choice 8: no bit of 0xF8000 ->
// 0, 0x8000..0x80000 -> 1..5 (the encoder's table 0x80045760 is 0, 0x8000..0x80000, so this round-trips).
// TODO: the record lives at sp+16 on the N64; here it is a RAM stand-in at 0x807FFC00 (64 bytes the original never
// writes) because wrestler_data_unpack (nm_model.cpp) only writes RAM. Switch to a host buffer once it has a
// host-buffer variant.
void wrestler_data_to_choices(u32 data, u32 out) {
    for (s16 i = 0; i < 55; i++)
        mem_w16(out + 2u * (u32)(s32)i, 0);
    const u32 rec = A_REC_SCRATCH;  // sp+16
    wrestler_data_unpack(rec, data);
    auto s8f = [&](u32 off) { return (u16)(s16)mem_s8(rec + off); };  // lbu, sll 24 / sra 24

    u32 o = out;
    for (s16 i = 0; i < 55; i++, o += 2) {
        const u32 f = mem_u32(rec + 52);  // re-read per test on the N64; nothing writes it in between
        switch (i) {
        case 0:
            if (f & 0x1) mem_w16(o, 0);
            if (f & 0x2) mem_w16(o, 1);
            break;
        case 1:
            if (f & 0x8) mem_w16(o, 0);
            if (f & 0x20) mem_w16(o, 1);
            if (f & 0x10) mem_w16(o, 2);
            if (f & 0x80) mem_w16(o, 3);
            if (f & 0x200) mem_w16(o, 4);
            break;
        case 2:
            if (f & 0x400) mem_w16(o, 0);
            if (f & 0x800) mem_w16(o, 1);
            if (f & 0x1000) mem_w16(o, 2);
            break;
        case 3: mem_w16(o, (u16)(mem_s8(rec + 0) - 1)); break;
        case 4: mem_w16(o, s8f(1)); break;
        case 5: mem_w16(o, (f & 0x2000) ? 0 : 1); break;
        case 6: mem_w16(o, 0); break;
        case 7: mem_w16(o, s8f(22)); break;
        case 8:
            if (f & 0xF8000) {
                if (f & 0x8000) mem_w16(o, 1);
                if (f & 0x10000) mem_w16(o, 2);
                if (f & 0x20000) mem_w16(o, 3);
                if (f & 0x40000) mem_w16(o, 4);
                if (f & 0x80000) mem_w16(o, 5);
            } else {
                mem_w16(o, 0);
            }
            break;
        case 9:
            if (f & 0x700000) {
                if (f & 0x100000) mem_w16(o, 0);
                if (f & 0x200000) mem_w16(o, 1);
                if (f & 0x400000) mem_w16(o, 2);
            } else {
                mem_w16(o, 3);
            }
            break;
        case 10: mem_w16(o, s8f(23)); break;
        case 11: {  // record +3: 2 -> 0, 4 -> 1, 6 -> 2, other: unchanged (0)
            s32 v = mem_s8(rec + 3);
            if (v == 4) mem_w16(o, 1);
            else if (v < 5) { if (v == 2) mem_w16(o, 0); }
            else if (v == 6) mem_w16(o, 2);
            break;
        }
        case 12: {  // record +2: 1 -> 0, 2 -> 1, 3 -> 2, 0 -> 3, other: unchanged (0)
            s32 v = mem_s8(rec + 2);
            if (v == 1) mem_w16(o, 0);
            else if (v < 2) { if (v == 0) mem_w16(o, 3); }
            else if (v == 2) mem_w16(o, 1);
            else if (v == 3) mem_w16(o, 2);
            break;
        }
        case 13: mem_w16(o, s8f(5)); break;
        case 14: mem_w16(o, (u16)(mem_s8(rec + 7) - 1)); break;
        case 15:
            if (f & 0x800000) mem_w16(o, 0);
            if (f & 0x1000000) mem_w16(o, 1);
            break;
        case 16:
            if (f & 0x2000000) mem_w16(o, 0);
            if (f & 0x4000000) mem_w16(o, 1);
            break;
        case 17: mem_w16(o, s8f(20)); break;
        case 18: mem_w16(o, s8f(6)); break;
        case 19: mem_w16(o, s8f(9)); break;  // 19 and 20 cross over, as in the encoder
        case 20: mem_w16(o, s8f(8)); break;
        case 21: case 22: case 23: case 24: case 25: case 26: case 27: case 28: case 29: case 30:
            mem_w16(o, s8f(10 + (u32)(i - 21)));  // record +10 .. +19
            break;
        case 31: case 32: case 33: case 34:
            mem_w16(o, mem_u16(rec + 40 + 2u * (u32)(i - 31)));  // record +40 .. +46
            break;
        case 35: case 36: case 37: case 38:
            mem_w16(o, mem_u8(rec + 48 + (u32)(i - 35)));  // record +48 .. +51
            break;
        case 39: mem_w16(o, (f & 0x8000000) ? 0 : 1); break;
        case 40: mem_w16(o, s8f(21)); break;
        case 41: mem_w16(o, mem_u8(rec + 62)); break;
        case 42: mem_w16(o, s8f(24)); break;
        case 43: mem_w16(o, s8f(25)); break;
        case 44: mem_w16(o, s8f(26)); break;
        case 45: mem_w16(o, mem_u16(rec + 28)); break;
        case 46: mem_w16(o, s8f(30)); break;
        case 47: mem_w16(o, s8f(31)); break;
        case 48: mem_w16(o, mem_u16(rec + 32)); break;
        case 49: case 50: case 51: case 52: case 53: case 54:
            mem_w16(o, s8f(34 + (u32)(i - 49)));  // record +34 .. +39
            break;
        default: break;
        }
    }
}

// N64 0x80007E40: the index of character `c` (u8) in the character set 0x800457C0 (0-terminated; the terminator is
// never matched), or 0 (the set's first character, a space) when absent.
s32 charset_index(s32 c) {
    const u8 ch = (u8)c;
    u32 t = A_FONT_CHARS;
    s32 i = 0;
    u8 b = mem_u8(t);
    do {
        if (b == ch)
            return i;
        t++;
        b = mem_u8(t);
        i++;
    } while (b != 0);
    return 0;
}

// N64 0x80007E7C: converts up to `max` (u8) characters of the string at `str` to 2-byte font codes at `out`
// (0x80067C60 + 2 x charset_index), stopping after a character followed by a 0; the first character is converted
// even when it is 0 (if max > 0). Writes one 0 byte after the codes and returns its address.
u32 str_to_font_codes(u32 out, u32 str, s32 max) {
    const s32 n = (u8)max;
    if (n > 0) {
        s32 i = 0;
        for (;;) {
            u32 k = 2u * (u32)charset_index(mem_u8(str));
            mem_w8(out, mem_u8(A_FONT_CODES + k));
            mem_w8(out + 1, mem_u8(A_FONT_CODES + 1 + k));
            str++;
            out += 2;
            if (mem_u8(str) == 0)
                break;
            i++;
            if (!(i < n))
                break;
        }
    }
    mem_w8(out, 0);
    return out;
}

// N64 0x80007F34: the byte length of the character at `p`: 2 for a Shift-JIS lead byte (high nibble 0x8, 0x9, 0xE or
// 0xF), else 1.
s32 sjis_char_len(u32 p) {
    const u32 hi = mem_u8(p) & 0xF0u;
    if (hi == 0x90)
        return 2;
    if (hi < 145)
        return hi == 0x80 ? 2 : 1;
    if (hi == 0xE0)
        return 2;
    return hi == 0xF0 ? 2 : 1;
}

// N64 0x80007F80: the address of the hex digit character for the low nibble of `v` in "0123456789ABCDEF" (0x80045964).
u32 hex_digit_ptr(s32 v) {
    return A_HEX_DIGITS + ((u32)v & 0xFu);
}

}  // namespace nm
