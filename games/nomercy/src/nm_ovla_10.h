// Declarations for nm_ovla_10.cpp (ovl_a 0x800E45A0-0x800E58E0): the save buffer's set-up and defaults, the flash
// save reset, and the Controller Pak driver that keeps the 18 created wrestlers in an 8960-byte "NO MERCY" note.
// Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void save_image_defaults();                          // 0x800E45A0
void save_flash_reformat();                          // 0x800E49B0
void save_init();                                    // 0x800E49FC
void save_buffer_free();                             // 0x800E4AC0
u32 save_checksum(u32 p, s32 len);                   // 0x800E4AF0
void save_checksum_store(u32 dst, u32 p, s32 len);   // 0x800E4B30
u32 be32_read(u32 p);                                // 0x800E4B78
void cpak_lock();                                    // 0x800E4BA4
void cpak_unlock();                                  // 0x800E4BC8
void cpak_nop();                                     // 0x800E4BEC (nullsub_11)
u32 cpak_name_decode(u32 src, u32 dst, s32 n);       // 0x800E4BF4
void ovla_nop_800E4C60();                            // 0x800E4C60 (nullsub_12)
void cpak_label_read();                              // 0x800E4C68
void cpak_label_scramble();                          // 0x800E4CE8
void cpak_label_scramble_test();                     // 0x800E4DD8
s32 cpak_select(s32 channel);                        // 0x800E4E1C
s32 cpak_open(s32 channel);                          // 0x800E4E6C
s32 cpak_dir_read(s32 channel);                      // 0x800E4F80
void cpak_dir_free();                                // 0x800E511C
u32 cpak_entry_name(s32 i);                          // 0x800E514C
u32 cpak_entry_size(s32 i);                          // 0x800E518C
s32 cpak_files_used();                               // 0x800E51C8
s32 cpak_max_files();                                // 0x800E51D4
s32 cpak_free_bytes();                               // 0x800E51E0
s32 cpak_entry_delete(u32 entry);                    // 0x800E51EC
s32 cpak_file_delete(s32 i);                         // 0x800E522C
s32 cpak_repair();                                   // 0x800E52A0
s32 rumble_pak_check(s32 channel);                   // 0x800E52EC
s32 cpak_init_pak(s32 channel);                      // 0x800E5324
void save_buffer_free_2();                           // 0x800E5398
s32 cpak_probe(s32 channel);                         // 0x800E53C8
s32 cpak_open_locked(s32 channel);                   // 0x800E543C
s32 cpak_file_write();                               // 0x800E547C
s32 cpak_file_create(s32 unused);                    // 0x800E54D8
void cpak_image_build();                             // 0x800E5534
s32 cpak_save(s32 unused);                           // 0x800E5660
s32 cpak_file_read();                                // 0x800E56DC
s32 cpak_load(s32 channel);                          // 0x800E5744

// Not decompiled yet (main segment or another file):
s32 func_8003BF40(u32 mq, s32 channel, u16 block, u32 buf);             // 0x8003BF40: likely __osContRamRead (32 bytes)
s32 func_8003C130(u32 mq, s32 channel, u16 block, u32 buf, s32 force);  // 0x8003C130: likely __osContRamWrite (32 bytes)

}  // namespace nm
