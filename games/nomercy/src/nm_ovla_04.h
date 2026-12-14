// Declarations for nm_ovla_04.cpp: ovl_a (shared menu / mode code) text items and formatted text
// (0x800DD298-0x800DE4D4): the 64-entry text-item queue and its 96-entry fade-in table, text id -> string lookup,
// cached minutes:seconds, date, clock and attendance strings, and full-screen fill / fade / letterbox / background
// display lists. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void text_queue_free();                                                  // 0x800DD298
s32 text_fade_rate(u32 flags, s32 base);                                 // 0x800DD2C8
s32 text_fade_touch(u32 item, u32 flags);                                // 0x800DD328
void tagged_list_clear(u32 list);                                        // 0x800DD438
u32 text_queue_put(u32 text, s32 x, s32 y, u32 attr);                    // 0x800DD490
u32 text_queue_put_by_text(u32 text, s32 x, s32 y, u32 attr);            // 0x800DD520
s32 text_item_add(u32 text, s32 x, s32 y, u32 attr, u32 flags);          // 0x800DD5A4
s32 text_item_add_b(u32 text, s32 x, s32 y, u32 attr, u32 flags);        // 0x800DD614
s32 text_item_add_res(u32 text, s32 x, s32 y, u32 attr, u32 flags);      // 0x800DD634
s32 ovla_return_zero();                                                  // 0x800DD668
u32 text_id_load_bitmap(u32 *dl, u32 id, u32 arg);                              // 0x800DD670
u32 text_id_resource(u32 id, u32 sub);                                   // 0x800DD6C4
u32 string_file_entry(u32 file, s32 index);                              // 0x800DD6F4
u32 text_id_string(u32 id);                                              // 0x800DD740
u32 text_id_copy(u32 out, u32 id);                                       // 0x800DD7E8
u32 time_mmss_format(u32 out, u32 secs);                                 // 0x800DD81C
u32 time_mmss_text(s32 mins, s32 secs);                                  // 0x800DD91C
u32 date_format(u32 out, s32 date, s32 pad);                             // 0x800DD994
u32 date_text(u32 date, s32 pad);                                        // 0x800DDAE4
u32 clock_format(u32 out, s32 v, s32 pad);                               // 0x800DDB74
u32 clock_text(s32 v, s32 pad);                                          // 0x800DDC50
u32 attendance_format(u32 out, s32 v, s32 approx);                       // 0x800DDCE8
u32 attendance_text(s32 v, s32 approx);                                  // 0x800DDE18
void dl_fill_rect_strips(u32 *dl, s32 x0, s32 y0, s32 x1, s32 y1);       // 0x800DDEA4
void dl_screen_fill(u32 *dl, s32 r, s32 g, s32 b, s32 a);                // 0x800DDFA4
void dl_letterbox(u32 *dl, s32 v);                                       // 0x800DE058
void dl_screen_fade(u32 *dl, s32 v);                                     // 0x800DE14C
void dl_background_image(u32 *dl, s32 opaque);                           // 0x800DE1E0
void dl_screen_tint(u32 *dl, s32 unused_a1, u32 rgb);                    // 0x800DE424

// Not decompiled yet (main segment or another file):
u32 ovla_800DF3BC(s32 id, u16 sub);  // 0x800DF3BC: resource cache lookup; returns the entry's data (+4) or 0
u32 ovla_800E0E04(u32 *dl, u32 key, u32 arg);  // 0x800E0E04: loads text `key`'s 4-bit bitmap as a texture; the slot or 0
void ovla_800DACD8(u32 *dl, u32 image, s32 a2, s32 a3, s32 s0, s32 s1, s32 s2, s32 s3, s32 s4);  // 0x800DACD8:
                                       // image blit; called (img, 2, 0, 0, 480, 240, 480, 240)
void ovla_800DB9E8(u32 *dl, u32 image, s32 a2, s32 a3, s32 s0, s32 s1, s32 s2, s32 s3, s32 s4, s32 s5);
                                       // 0x800DB9E8: scaled image blit; called (img, 2, n, n, 480, 240, 480-2n,
                                       // 240-2n, 480)

}  // namespace nm
