// Main segment 0x80002FA4-0x800044D8 (nm_main_gfx_audio.cpp): the graphics thread loop and its frame handshake, the
// framebuffer clear, the sound / music front end over the music library, the archive file table, file_read and its
// LZSS unpacker, and the Flash save pages (checksum, read, write, the page cursor, the save-root search).
#pragma once
#include "nm_funcs.h"

namespace nm {

s16 gfx_group_submit(u32 frame, s16 fb, s16 part);                       // 0x80002FA4
void gfx_frame_clear(u32 a, u32 b);                                      // 0x80003044: a, b unused
void gfx_sync(u32 frame);                                               // 0x80003050
void gfx_sync_none();                                                   // 0x80003094
void gfx_sync_end();                                                    // 0x800030D8
void gfx_sync_reset();                                                  // 0x800030F4
void gfx_thread_main(u32 arg);                                          // 0x80003138: never returns
void gfx_thread_main_tail();                                            // 0x80003388
void framebuffers_clear();                                              // 0x800033B8
void audio_init();                                                      // 0x80003420
u32 sfx_start(s32 n);                                                   // 0x80003644
u32 sfx_start_ex(s32 n, s32 vol, s32 pan, s32 restart, s32 prio);       // 0x8000367C
void audio_stop_all();                                                  // 0x800036DC
void main_80003714(s32 a0);                                             // 0x80003714
s32 sfx_is_playing(u32 handle);                                         // 0x80003734
u32 music_song_start(u32 song);                                         // 0x80003754
void music_stop(s32 speed);                                             // 0x800037BC
u32 music_effect_start(s32 n);                                          // 0x800037EC
u32 music_effect_start_ex(s32 n, s32 vol, s32 pan, s32 restart, s32 prio);  // 0x80003848
s32 music_is_playing();                                                 // 0x8000390C
void music_master_volume_set(s32 v);                                    // 0x80003944
s32 music_master_volume_get();                                          // 0x8000399C
s32 music_volume_get();                                                 // 0x800039B0
void music_volume_set(s32 vol);                                         // 0x800039BC
void sfx_master_volume_set(s32 v);                                      // 0x80003A38
s32 sfx_master_volume_get();                                            // 0x80003A90
void file_table_init();                                                 // 0x80003AB0
u32 *file_read(u32 *info, u16 id, u32 dest);                            // 0x80003C94
void lzss_decode(u32 src, u32 dst);                                     // 0x80003D64
s32 save_page_sector(s16 page);                                         // 0x80003E90
s32 save_sector_page(s16 sector);                                       // 0x80003EA4
s16 save_sector_distance(s16 from, s16 to);                             // 0x80003EB0
void save_page_first_set(s16 page);                                     // 0x80003F18
void save_page_last_set(s16 page);                                      // 0x80003F24
void save_page_cursor_set(s16 page);                                    // 0x80003F30
s16 save_cursor_next_sector();                                          // 0x80003F3C
s16 save_page_next();                                                   // 0x80003F84
u32 save_page_checksum(u32 page);                                       // 0x8000401C
s32 save_page_write(s32 page);                                          // 0x80004054
s32 save_page_read(s32 page);                                           // 0x80004148
s32 save_index_build();                                                 // 0x8000423C
s32 save_header_check(u32 hdr);                                         // 0x80004368
s32 save_root_find();                                                   // 0x800043D0

}  // namespace nm
