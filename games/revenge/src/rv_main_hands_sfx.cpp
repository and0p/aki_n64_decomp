// rv_main_hands_sfx.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_hands_sfx.cpp; checked
// against the machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x8000E0CC: plays sound `id` for a wrestler slot. Ids from 256 first set the slot's pad rumbling (table
// 0x80030E53[id - 256], only for a slot with 0x8006A2A0 set), are remapped while the wrestler is low (model +0x10
// under 90.0: 6 dropped, 24-27 -> 8, 28-29 -> 9, 13 -> 0), 45-63 start a crowd sample (0x80030D38[id]) when it is not
// already playing, and the result goes through the sample table 0x80030D38 (33 / 34: skipped while their sample is
// still playing). Ids under 256 are samples already. The sample (under 151) is started with a volume from the
// distance between the camera point (camera_eye_get) and the wrestler (48 + 80 x (1 - (d - 500) x 0.0004), at most
// 128), its handle kept in 0x800566F0[sample]; with the roster word 0x8006A2A4[slot] under 2304, sample 34 adds
// 150 (when the spirit shown, 0x80075468[slot], is under 20) and 36 adds 148.
// No Mercy: sfx_play_slot (0x80017780). Same plan, simpler: the remap tests the wrestler's height (No Mercy: inside the
// ring or not, with a ring bounce), the crowd ids are 45-63 (No Mercy 69-88), the volume is 48 + 80 x (No Mercy
// 96 + 32 x), and there are no female samples, arena reverb or cage shake. Pan 128 in both. All tables and
// addresses are Revenge's.
void sfx_play_slot(s32 slot, s32 id) {
    s32 eff = id;  // s0
    s32 sample;    // s3
    if ((s16)id >= 256) {
        eff = id - 256;
        u8 pat = mem_u8(0x80030E53 + (u32)(s32)(s16)eff);  // u8[]: rumble pattern per effect id
        if (pat != 0 && mem_u8(0x8006A2A0 + (u32)(s32)(s16)slot) != 0) {  // 0x8006A2A0: No Mercy's g_human_flags
            // Pad = the slot's controller (1-4) - 1; a slot set up for the CPU (0) gives -1 only
            // after a player took it over: 0x8006A2A0 is 0 while the CPU controls it. Not checked.
            rumble_pattern_set((s8)(mem_s32(A_SLOT_PAD_IN + 4u * (u32)(s32)(s16)slot) - 1),
                               mem_s8(0x80030E4C + pat),   // pulse count
                               mem_s8(0x80030E3C + pat),   // on frames
                               mem_s8(0x80030E44 + pat));  // off frames
        }
        // The model block's +0x10 (translation y): near the floor.
        if ((f64)mem_f32(A_MODELS + 2852u * (u32)(s32)(s16)slot + 0x10) < 90.0) {
            s16 e = (s16)eff;
            if (e == 6)
                eff = -1;
            else if ((u16)(eff - 24) < 6)
                eff = (e < 28) ? 8 : 9;
            else
                eff = eff & -(s32)(e != 13);  // 13 -> 0
        }
        if ((u16)(eff - 45) < 19) {
            if ((s16)eff > 0) {
                s16 crowd = mem_s16(0x80030D38 + 2u * (u32)(s32)(s16)eff);  // s16[]: sample per effect id
                if (crowd >= 0) {
                    u32 handle = 0x800566F0 + 4u * (u32)(s32)crowd;  // u32[151]: each sample's voice handle
                    if ((s16)sfx_is_playing(mem_u32(handle)) != 1)
                        mem_w32(handle, sfx_start_ex(crowd, 128, 128, 0, -1));
                }
            } else {
                // ? Unreachable ((s16)eff is 45-63 here); the same start of effect 52 and handle clear as
                // rumble_patterns_update's.
                if (mem_u32(0x80036738) == 0) {
                    mem_w32(0x80036738, sfx_start(52));
                    u32 a = 0x80056948;
                    for (s32 n = 150; n >= 0; n--, a -= 4)
                        mem_w32(a, 0);
                }
            }
            eff = 0;
        }
        sample = (s32)mem_u16(0x80030D38 + (u32)((s32)(s16)eff * 2));  // eff -1 reads 0x80030D36
        if ((u16)(eff - 33) < 2) {
            if ((s16)sfx_is_playing(mem_u32(0x800566F0 + (u32)((s32)(s16)sample * 4))) == 1)
                sample = -1;
        }
    } else {
        sample = id;
    }
    s32 s = (s16)sample;  // s1
    if (s < 0)
        return;
    f32 cx, cy, cz;
    camera_eye_get(&cx, &cy, &cz);  // the camera point (0x80048580)
    s32 sl = (s16)slot;
    u32 model = A_MODELS + 2852u * (u32)sl;
    f32 dx = cx - mem_f32(model + 0xD0);  // joint-0 world point x
    f32 dz = cz + mem_f32(model + 0xD8);  // joint-0 world point z (added)
    f32 sq = dx * dx;
    f32 dist = sqrtf_n64(sq + dz * dz);
    s32 vol = (s32)((1.0 - ((f64)dist - 500.0) * 0.0004) * 80.0);
    vol += 48;
    if (vol >= 129)
        vol = 128;
    if (s >= 151)
        return;
    s16 v16 = (s16)vol;
    mem_w32(0x800566F0 + 4u * (u32)s, sfx_start_ex((s16)s, v16, 128, 0, -1));
    if (mem_s16(0x8006A2A4 + 2u * (u32)sl) >= 2304)  // s16 per slot: the roster word; groups 9 and up stop here
        return;
    if (s == 34) {
        if (mem_s8(0x80075468 + (u32)sl) < 20) {  // s8 per slot: the spirit shown (hud_panels_draw)
            sample = 150;
            mem_w32(0x80056948, sfx_start_ex(150, v16, 128, 0, -1));  // handle slot of sample 150
        }
    }
    if ((s16)sample == 36)
        mem_w32(0x80056940, sfx_start_ex(148, (s16)vol, 128, 0, -1));  // handle slot of sample 148
}

// N64 0x8000DEE4: plays sound `id` (ids 1025-1067 first mapped through the u16 table read at 0x800306A0 + 2 x id)
// at volume and pan 128, restart 0, priority -1, if the sample is 0-150, then sets the handle's reverb to 0 with
// sfx_reverb_set. Returns the handle, 0 when nothing played.
// No Mercy: sfx_play (0x800173C0). The remap range is 43 ids (No Mercy 44), the sample limit 151 (No Mercy 181),
// restart is 0 (No Mercy 1), and the handle is passed to sfx_reverb_set(handle, 0) before it is returned.
s32 sfx_play(s32 id) {
    s32 handle = 0;
    s16 n;
    if ((u16)(id - 1025) < 43)
        n = (s16)mem_u16(0x800306A0 + (u32)((s32)(s16)id << 1));  // the sound remap table (No Mercy A_SFX_REMAP)
    else
        n = (s16)id;
    if (n >= 0 && n < 151) {
        handle = (s32)sfx_start_ex(n, 128, 128, 0, -1);
        sfx_reverb_set(handle, 0);
    }
    return handle;
}

// N64 0x8000E09C: stops the sound handle kept at 0x80036738 (started by the hands / sfx code with
// sfx_start(52)) with speed 30 and clears it. The argument is not read.
// No Mercy: sfx_stop_all (0x800176E8). Medium confidence.
void crowd_loop_stop(s32 unused) {
    (void)unused;
    u32 handle = mem_u32(0x80036738);  // the running sound handle, 0 when none
    if (handle != 0) {
        func_80013CA4(handle, 30);
        mem_w32(0x80036738, 0);
    }
}

// N64 0x8000E4FC: wrestler `slot`'s voice sound `n`: the roster name (0x8006A2A4[slot]) picks a row of s16
// voice indices (0x80031060[bank], two per wrestler), whose entry n indexes the s16 sound table 0x80030DD4.
s16 wrestler_voice_sound(s16 slot, s16 n) {
    const u32 name = mem_u16(0x8006A2A4 + 2 * (u32)(s32)slot);
    const u32 index = (name & 0x1F) - 1;
    const u32 bank4 = (name >> 6) & 0x7C;
    const u32 row = mem_u32(0x80031060 + bank4);
    const s32 v = mem_s16(row + 2 * (2 * index + (u32)(s32)n));
    return mem_s16(0x80030DD4 + 2 * (u32)v);
}
}  // namespace revenge
