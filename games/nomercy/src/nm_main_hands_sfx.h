// Declarations for nm_main_hands_sfx.cpp (main segment 0x8001692C-0x80017C64): the wrestlers' swappable hand meshes (set-up,
// teardown, the per-frame swap by hand pose, the skin copy), the roster name setter, the face event of animations,
// and the sound front end (sfx_play, sfx_play_slot, the crowd sounds and loop, sfx_stop_all). Static decomp, not yet
// run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void scene_setup(s32 a0);                                              // 0x8001692C
void hand_meshes_free();                                                   // 0x80016B94
void scene_draw();                                                     // 0x80016D2C
void roster_name_id_set(s32 slot, s32 id);                             // 0x80017148
void hand_skin_copy(s32 slot);                                         // 0x80017190
void anim_event_special(s32 slot, s32 kind);                           // 0x800172D4
s32 main_800173B8();                                                   // 0x800173B8
s32 sfx_play(s32 id);                                                  // 0x800173C0
void sfx_stop_if_playing(u32 handle);                                  // 0x80017444
void sfx_voices_reset();                                               // 0x8001747C
void crowd_loop_update();                                              // 0x8001749C
void crowd_sfx_play(s32 id);                                           // 0x80017568
void sfx_stop_all(s32 a0);                                             // 0x800176E8: a0 unused
void sfx_play_slot(s32 slot, s32 id);                                  // 0x80017780
s32 main_80017C5C();                                                   // 0x80017C5C

}  // namespace nm
