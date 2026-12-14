// ovl_a 0x800F0748-0x800F1B8F (shared menu / mode code, first overlay slot): the keyframed image layouts (seven
// screens of animated / scaled / rotated images), the large font (file 474, 24-pixel glyphs) rendered into text slots,
// the "Chapter N" string, a text squeezed to a width, a 4-pixel-wide line as a quad, an integer to decimal string, and
// a value plate (texture 473 with numbers). Static decomp, not yet run against a recording; nothing calls these yet.
#pragma once
#include "nm_funcs.h"

namespace nm {

void anim_layout_draw(u32 *dl);                                                      // 0x800F0748
s32 bigfont_char_index(u8 c);                                                         // 0x800F0B10
u32 bigfont_glyph(u8 c);                                                              // 0x800F0B4C
u8 bigfont_char_width(u8 c);                                                          // 0x800F0B84
void bigfont_text_measure(u32 slot);                                                  // 0x800F0BA4
s32 bigfont_glyph_blit(u8 c, u32 bitmap, s32 x, s32 pitch);                           // 0x800F0C50
void bigfont_text_render(u32 slot);                                                   // 0x800F0D58
u32 bigfont_text_get(u32 key);                                                        // 0x800F0DB8
void bigfont_text_draw(u32 *dl, u32 key, s32 x, s32 y, s32 scale, u32 flags);        // 0x800F0EA0
u32 chapter_str_format(u32 out, s32 n);                                               // 0x800F1138
u32 chapter_str_get(s32 n);                                                           // 0x800F117C
void text_draw_plain(u32 *dl, s32 key, s32 x, s32 y, s32 tflags, s32 flags);         // 0x800F11E0
void text_draw_squeeze(u32 *dl, s32 key, s32 x, s32 y, s32 right, u32 tflags, u32 flags);  // 0x800F1240
void line_quad_draw(u32 *dl, s32 x0, s32 x1, s32 y0, s32 y1);                         // 0x800F13C4
u32 int_to_str(s32 n);                                                                // 0x800F1634
void value_plate_draw(u32 *dl, s32 x, s32 y, u32 flags);                              // 0x800F1760
void link_line_draw(u32 *dl, s32 x, s32 y, s32 cell, u32 counts);                     // 0x800F1B00

// Not decompiled yet (main segment or another file):
// ovl_a (0x800D9960-0x800F2940)
void ovla_800F04B8(u32 out, u32 entry, u32 track);  // 0x800F04B8: steps a layout entry's keyframe track: writes the
                                                    // 6-byte pose at `out` (+0 s16 x, +2 u8 y, +3 s8 angle in degrees,
                                                    // +4 u8 shrink) interpolated between keyframe track[+2] and the
                                                    // next by track[+0] / duration, then advances the s16 pair `track`
u32 ovla_800F068C(s32 frame, u32 *pixels, u32 *palette);  // 0x800F068C: image 403 + frame % 60 (ovla_800E0680), after
                                                          // acquiring 403 + (frame + 1) % 60 for the next frame
u32 ovla_800E0680(s32 id, u32 *pixels, u32 *palette);  // 0x800E0680: resource image: *palette = data + 16, *pixels after
                                                       // it; returns the texture header (+4 u16 w, +6 u16 h) or 0
u32 ovla_800E06D8(u32 *dl, s32 file);                  // 0x800E06D8: loads texture `file` into the list; 0 if not ready
u32 ovla_800DF3BC(s32 key, u32 flags);                 // 0x800DF3BC: resource acquire (key >= 0 file, < 0 text);
                                                       // returns its data (a text slot for a text) or 0
u32 ovla_800DF4F0(u32 text);                           // 0x800DF4F0: puts an already-made text slot in the resource
                                                       // cache; returns it (0 with the cache full)
s32 ovla_800DF040(s32 x, s32 y);                       // 0x800DF040: direction of (x, y) in 4096ths of a turn
void ovla_800DACD8(u32 *dl, u32 img, s32 siz, s32 x, s32 y, s32 stride, s32 rows, s32 cols,
                   s32 draw_h);                        // 0x800DACD8: image as texrects, stretched vertically only
void ovla_800DB2A4(u32 *dl, u32 img, s32 siz, s32 cx, s32 cy, s32 cols, s32 rows, s32 draw_w, s32 draw_h,
                   s32 stride, s32 angle);             // 0x800DB2A4: image scaled and rotated (tenths of a degree)
                                                       // about its centre (cx, cy)
void ovla_800DB9E8(u32 *dl, u32 img, s32 siz, s32 x, s32 y, s32 cols, s32 rows, s32 draw_w, s32 draw_h,
                   s32 stride);                        // 0x800DB9E8: image scaled, top-left at (x, y)
void ovla_800DC6F0(u32 *dl, s32 key, s32 x, s32 y, s32 stretch, u32 tflags,
                   u32 flags);                         // 0x800DC6F0: text drawn at its own width, stretched vertically

}  // namespace nm
