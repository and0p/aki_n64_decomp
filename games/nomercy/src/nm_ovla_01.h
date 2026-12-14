// Declarations for nm_ovla_01.cpp: the start of ovl_a (0x800D9960-0x800DACD4), the shared base the menu-side
// overlays (ovl_b / ovl_c / ovl_d) run on: its entry and session loop, set-up / teardown, the per-frame tick and
// draw, the menu pad reader, the 175-bit save flag block and the 9 flag tables. Static decomp, not yet run against a
// recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void ovla_entry();
void ovla_run();
void item_flag_set(s32 n);
u8 item_flag_test(s32 n);
s32 item_table_check(s32 kind, s32 id, s32 sub);
void item_table_load(s32 file);
void item_flag_clear(s32 n);
void item_flags_clear_all();
void item_flags_set_all();
void item_flags_empty_loop();
s32 item_table_list(s32 kind, s32 id, u32 out);
void item_flags_load();
void item_flags_save();
void ovla_setup();
void ovla_session_end();
void ovla_scene_build();
void ovla_scene_free();
s32 wrestlers_mean_depth();
void time_usec_sample();
s32 frames_elapsed();
void ovla_frame_draw();
void sfx_volume_set_clamped(s32 handle, s32 vol);
s32 menu_loop_sfx(s32 vol);
void pads_merge(s32 mode);
void menu_pad_update();
s32 ovla_frame();
void tab16_offsets_get(s32 i, u32 a, u32 b);
void tab16_offsets_apply(s32 i, u32 a, u32 b);

// Not decompiled yet (main segment or another file):
unsigned long long osGetTime();                                 // 0x80037890: libultra, the CPU count as 64 bits
unsigned long long func_80040130(unsigned long long n, unsigned long long d);             // 0x80040130: unsigned 64-bit divide (a0:a1 / a2:a3, v0:v1)
void ovla_800E2C7C();                              // 0x800E2C7C: copies 25 bytes save buffer (*0x800F6134) + 27495 -> 0x800BD910
void ovla_800E2C44();                              // 0x800E2C44: copies 0x800BD910 (25 bytes) into the save buffer, flash_save_write
void ovla_800E7238();                              // 0x800E7238
void ovla_800DF1F0();                              // 0x800DF1F0
void ovla_800E49FC();                              // 0x800E49FC
void ovla_800E347C();                              // 0x800E347C
void ovla_800E30DC();                              // 0x800E30DC
void ovla_800E3664();                              // 0x800E3664
void ovla_800E451C();                              // 0x800E451C
void ovla_800E19BC(u32 frames);                    // 0x800E19BC: given the two frame records 0x801059E0
void ovla_800DEAAC();                              // 0x800DEAAC
void ovla_800DD1EC();                              // 0x800DD1EC
void ovla_800DF608(s32 a0);                        // 0x800DF608
void ovla_800E4AC0();                              // 0x800E4AC0
void ovla_800DD298();                              // 0x800DD298
void ovla_800DEC5C();                              // 0x800DEC5C: an empty function (jr ra)
void ovla_800E7404();                              // 0x800E7404
void ovla_800E5C30();                              // 0x800E5C30
void ovla_800E5D50();                              // 0x800E5D50
void ovla_800E2388(u32 frame);                     // 0x800E2388: given this frame's record (0x801059E0 + 8 x index)
void ovla_800DEA70();                              // 0x800DEA70
void ovla_800E6274(s32 slot, s32 frame_count);     // 0x800E6274
void ovla_800DEC8C(s32 depth, s16 a1);             // 0x800DEC8C
void ovla_800E6EBC();                              // 0x800E6EBC
void ovla_800DF744();                              // 0x800DF744
void ovla_800DD668(s32 frames, s32 a1, s32 a2);    // 0x800DD668
void ovla_800DEC64(s32 frame_count);               // 0x800DEC64
void ovla_800E1A54(s32 a0);                        // 0x800E1A54
void ovlc_80106760();                              // 0x80106760: the partner overlay's set-up (whichever of ovl_b / c / d is loaded)
void ovlc_8010677C();                              // 0x8010677C: the partner overlay's teardown
s32 ovlc_80106798();                               // 0x80106798: the partner overlay's frame; nonzero = done (ovl_c: calls 0x80108C54)

}  // namespace nm
