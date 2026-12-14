// Declarations for nm_main_text.cpp: main-segment text helpers (0x80007FB8-0x800090CC): string walking, the 40-slot
// string buffer pool, 7-bit packing, glyph lookup, measuring and drawing glyphs into 4-bit text bitmaps.
// Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"
#include "nm_strings.h"

namespace nm {

// The 8-byte bit reader / writer of bitstream_init (0x800266D0); the original keeps it on the stack.
struct BitStream {
    u32 buf;   // +0 N64 address of the bytes
    u8 size;   // +4 length in bytes
    u8 bit;    // +5 bit within the current byte (0-7)
    u16 byte;  // +6 current byte
};

u32 str_cat(u32 dst, u32 src);
u32 text_next_line(u32 s);
s32 text_line_count(u32 s);
u32 text_put_gap(u32 out, s32 px);
u32 text_buf_find(u32 key_a, u32 key_b);
u32 text_buf_get(u32 key_a, u32 key_b);
void text_buf_free(u32 buf);
s32 text_char_find(u32 ch);
u32 text_char_lookup(u32 ch);
void bits_write_lsb(u32 value, s32 n, u32 buf, s32 *pos);   // 0x800082A8 (renamed from bits_write: 0x80005F50 has that name)
u32 bits_read_lsb(s32 n, u32 buf, s32 *pos);                // 0x80008350 (renamed from bits_read: 0x80006154 has that name)
void text_pack7(u32 dst, u32 src, s32 n);
void text_unpack7(u32 dst, u32 src, s32 n);
u32 glyph_get(u32 str, u32 flags);
s32 glyph_width(u32 str, u32 flags);
s32 base36_digit(u8 c);
void text_key_hash(u32 rec);
s32 text_token_name_id(u32 tok);
s32 text_token_name_bank(u32 tok);
s32 text_token_width(u32 tok, u32 flags);
s32 text_token_draw(u32 tok, u32 bitmap, s32 x, s32 y, s32 pitch, u32 flags);
s32 text_color_code(u32 c);
s32 glyph_draw(u32 str, u32 bitmap, s32 x, s32 y, s32 pitch, u32 flags);
u32 big_digit_glyph(s32 i);
s32 big_digit_draw(u8 c, u32 bitmap, s32 x, s32 y, s32 pitch, u32 flags);
void text_measure(u32 rec, u32 flags);

}  // namespace nm
