// Declarations for nm_main_text_objects.cpp: main-segment text objects (0x800090CC-0x8000A4DC): rendering a string into a
// 4-bit bitmap (colour codes, italics, outline / glow passes), number formatting, the 128-slot text table
// (create, release, discard), the text TLUT display list and the font file loader. Static decomp, not yet run
// against a recording.
#pragma once
#include "nm_funcs.h"
#include "nm_strings.h"

namespace nm {

void text_render(u32 text, u32 flags);                                    // 0x800090CC
u32 text_outline_edge(u32 text, s32 x, s32 y, u8 cur, s32 pitch);         // 0x80009444
u32 number_suffix(u32 flags);                                             // 0x80009594
s32 number_pow10(s32 value, u32 flags);                                   // 0x80009654
u32 number_format(u32 out, s32 value, u32 flags);                         // 0x800096D0
u32 text_extent(u32 str, u32 flags, s32 count);                           // 0x80009934
u32 text_layout(u32 str, u32 flags, u32 buf, s32 count);                  // 0x80009958
void text_italic(u32 text, u32 flags);                                    // 0x80009B30
void text_outline_pass(u32 text, u32 scratch, u8 colour);                 // 0x80009C94
void text_shade(u32 text, u32 scratch, s32 mode);                         // 0x80009DD0
u32 text_slot_find(u32 str, u32 flags);                                   // 0x80009E88
u32 text_create(u32 str, s32 flags);                                      // 0x80009F6C (host_text_create's original)
void text_release(u32 text);                                              // 0x8000A1BC (host_text_release's original)
void text_discard(u32 text);                                              // 0x8000A220
void texts_free_stale();                                                  // 0x8000A280
void texts_free_all();                                                    // 0x8000A2F8
s32 text_release_key(u32 str, u32 flags);                                 // 0x8000A358
s32 text_discard_key(u32 str, u32 flags);                                 // 0x8000A388
void text_dl_tlut(u32 *dl);                                               // 0x8000A3B8
void font_load(s32 n);                                                    // 0x8000A470

}  // namespace nm
