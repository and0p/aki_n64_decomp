// Declarations for nm_main_save.cpp: the flash save manager (log-structured 120-byte chunks on 128-byte flash pages),
// the Transfer Pak (Game Boy cartridge) read / write wrappers, int_abs and pads_init. Static decomp, not yet run
// against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

s32 flash_sector_erase_retry(s16 page);                   // 0x800044D8
s16 flash_write_header(s16 sector_ref);                   // 0x80004534
s16 flash_write_chunk(s16 chunk, s16 prev_page, s16 sector_ref);  // 0x8000461C
s16 flash_save_full(s16 sector_ref);                      // 0x80004714
s16 flash_write_chunk_changed(s16 chunk, s16 prev_page);  // 0x80004858
s16 flash_save_changed();                                 // 0x800049E8
s16 flash_read_chunk(s16 page, s16 chunk, s16 len);       // 0x80004B7C
s32 flash_save_open(u32 data, u32 size);                  // 0x80004C28
s32 flash_save_close();                                   // 0x80004CCC
s32 flash_format();                                       // 0x80004CE4
s32 flash_save_load();                                    // 0x80004DD8
s32 flash_save_write();                                   // 0x80004EE8
s32 gbpak_cart_check();                                   // 0x80004FE0
s32 gbpak_open(s32 channel);                              // 0x80005034
void gbpak_close();                                       // 0x8000512C
s32 gbpak_range_ok(s32 addr, s32 len);                    // 0x8000516C
s32 gbpak_mbc_ram_enable();                               // 0x800051A8
s32 gbpak_read(s32 channel, u32 buf, s32 addr, s32 len);  // 0x80005248
s32 gbpak_write(s32 channel, u32 buf, s32 addr, s32 len); // 0x80005390
s32 gbpak_last_error();                                   // 0x800054C0
u8 gbpak_last_status();                                   // 0x800054CC
s32 int_abs(s32 x);                                       // 0x800056A4
s32 pads_init();                                          // 0x800056C0

}  // namespace nm
