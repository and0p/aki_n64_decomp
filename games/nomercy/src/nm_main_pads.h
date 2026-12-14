// Main segment 0x80005818-0x80006B3C: controller reading, the Rumble Pak driver, and the bit-packer that writes a
// wrestler's moveset into its save buffer. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void pads_read(s32 a0);                                                // 0x80005818
void pads_read_mask_set(s32 mode);                                          // 0x80005BD8
u32 pads_lock();                                                       // 0x80005BE4
void pads_unlock();                                                    // 0x80005C28
void rumble_probe(s32 ch);                                             // 0x80005C54
void rumble_start(s32 ch);                                             // 0x80005D34
void rumble_stop(s32 ch);                                              // 0x80005D64
void rumble_reset(s32 mode);                                           // 0x80005DA4
void pfs_link_stub();                                                  // 0x80005DE8
void wrestler_pack(u32 moves, u32 moves_out, u32 attrs, u32 attrs_out);      // 0x80005EC0
void wrestler_unpack(u32 moves_in, u32 moves, u32 attrs_in, u32 attrs);      // 0x80005EFC
s32 bits_write(u32 buf, s32 unused, unsigned long long value, s32 n, s32 go); // 0x80005F50
void moveset_pack(u32 moves, u32 out, u32 sel);                        // 0x800067CC

} // namespace nm
