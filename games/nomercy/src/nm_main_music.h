// Declarations for nm_main_music.cpp: main segment 0x80017C64-0x80018A3C: the music player (music_update and the
// music volume option), eight empty leftover stubs, the per-pad rumble patterns (voices_*, rumble_pattern_set), the
// model-part code decoder and the appearance helpers appearance_build calls. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void music_update(s32 track, s32 fade, s32 level);                      // 0x80017C64: track 0-79, fade frames, 0 = silence
s16 music_option_volume();                                              // 0x800181F4: the music volume option's volume
s32 main_80018210();                                                    // 0x80018210: returns 0
void nullsub_2();                                                       // 0x80018218
s32 main_80018220();                                                    // 0x80018220: returns -1
void nullsub_3();                                                       // 0x80018228
s32 main_80018238();                                                    // 0x80018238: returns -1
s32 main_80018240();                                                    // 0x80018240: returns 0
void nullsub_4();                                                       // 0x80018248
s32 main_80018250();                                                    // 0x80018250: returns -1
void rumble_patterns_clear();                                                    // 0x80018258
void rumble_patterns_stop();                                                     // 0x800182C0
void rumble_patterns_update(s32 paused);                                         // 0x80018338
void rumble_pattern_set(s32 pad, s32 count, s32 on, s32 off);           // 0x80018480
s32 part_code_field(u32 code, s32 field);                               // 0x80018510
// rec: the 624-byte model record (N64 address); colours / app / item: host pointers into appearance_build's stack copy.
void appearance_item_parts(u32 rec, const u8 *colours, s32 variant, s32 item);  // 0x8001858C
void appearance_body(const u8 *app, u32 rec, u32 meshes, u32 textures); // 0x800186D4
void appearance_meshes(u32 rec, u32 meshes, u32 slots);                 // 0x800187B0
void appearance_layers(const u8 *item, u32 dst, u32 list, u32 slots);   // 0x80018808
void appearance_tattoos(u32 rec, const u8 *app);                        // 0x80018888
void appearance_alt_head(u32 rec, const u8 *app, s32 variant, s32 index);  // 0x800188FC

}  // namespace nm
