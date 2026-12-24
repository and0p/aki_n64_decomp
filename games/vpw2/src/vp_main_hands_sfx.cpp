// vp_main_hands_sfx.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_hands_sfx.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x80015EAC: a crowd / event sound (id from sfx_play_slot's event sounds):
// No Mercy: crowd_sfx_play (0x80017568). No crowd_volume and no volume set on the started sound (func_80027884 in
// No Mercy); the id <= 0 path is an inline loop start (sfx_start(51) into 0x80040878, then 227 handles cleared)
// instead of crowd_loop_update; the rate-limited sample is 45 (not 70).
// - id <= 0: unless the loop handle 0x80040878 is set, starts sound 51 into it and clears the 227 handles 0x8007F6A0.
// - the sample s16 0x80040438[id]; none when negative.
// - sample 45: only while s32 0x8004087C is negative: started (128, 128, 0, -1) into the next of three handles
//   0x80070810, the wait 0x8004087C = 20, the ring index 0x8004088E advanced mod 3.
// - any other: unless its last handle (0x8007F6A0[sample]) still plays, started (128, 128, 0, -1) and kept.
void crowd_sfx_play(s32 id) {
    s32 n = (s16)id;
    if (n <= 0) {
        if (mem_u32(0x80040878) != 0)  // crowd loop handle (No Mercy A_CROWD_HANDLE)
            return;
        mem_w32(0x80040878, sfx_start(51));
        for (u32 i = 0; i < 227; i++)
            mem_w32(0x8007F6A0 + 4 * i, 0);  // sound handles (No Mercy A_SFX_HANDLES)
        return;
    }
    s32 smp = mem_s16(0x80040438 + 2 * (u32)n);  // sample per event sound (No Mercy A_SFX_SAMPLE)
    if (smp < 0)
        return;
    if (smp == 45) {
        if (mem_s32(0x8004087C) >= 0)  // wait before the next (No Mercy A_CROWD70_WAIT)
            return;
        u32 h = sfx_start_ex(45, 128, 128, 0, -1);
        s32 cur = mem_s16(0x8004088E);  // ring index (No Mercy A_CROWD70_NEXT)
        s32 next = (s16)(cur + 1);
        mem_w32(0x8004087C, 20);
        mem_w32(0x80070810 + 4 * (u32)cur, h);  // three handles (No Mercy A_CROWD70_HANDLES)
        mem_w16(0x8004088E, (u16)(next % 3));
        return;
    }
    u32 slotp = 0x8007F6A0 + 4 * (u32)smp;
    if ((s16)sfx_is_playing(mem_u32(slotp)) == 1)
        return;
    mem_w32(slotp, sfx_start_ex(smp, 128, 128, 0, -1));
}

// N64 0x80017EF4: loads the hand meshes once until they are freed (0x80040888 0 -> 1; 0x80018158 clears it);
// nothing if already loaded.
// No Mercy: hand_meshes_load (0x8001692C). Pool 1900 vertices / 928 commands (not 1582 / 848); the second mesh set is
// 2 x 4 x 3 (not 2 x 2 x 5); addresses differ.
// - Lights: light0_color_set(128, 128, 128, 255) when the low 16 bits of `a0` are set, else lights_init.
// - The pool 0x8007FA68 (gfx_pool_alloc).
// - 2 x 11 meshes 0x8007FF90 + 176 i + 16 j from files (*0x80040604[i])[j].
// - 2 x 4 x 3 meshes 0x8007FE10 + 192 i + 48 j + 16 k from files (*(*0x8004066C[i])[j])[k].
// - 4 x 4 texture records 0x8007FCD0 + 80 slot + 20 part: tex_file_load(file + 1, file) with file u16 0x80040674[part].
// - 4 x 4 vertex rings 0x8007FA90 + 144 slot + 36 part (vtx_ring_init).
void hand_meshes_load(s32 a0) {
    if (mem_s32(0x80040888) != 0)  // hand meshes loaded (No Mercy A_HAND_MESHES_LOADED)
        return;
    mem_w32(0x80040888, 1);
    if ((a0 & 0xFFFF) != 0)
        light0_color_set(128, 128, 128, 255);
    else
        lights_init();
    gfx_pool_alloc(0x8007FA68, 1900, 928);  // hand pool (No Mercy A_HAND_POOL)
    for (u32 i = 0; i < 2; i++) {
        for (u32 j = 0; j < 11; j++) {
            u32 files = mem_u32(0x80040604 + 4 * i);  // re-read per j, as the asm does
            mesh_load(0x8007FF90 + 176 * i + 16 * j, 0x8007FA68, (u16)mem_s16(files + 2 * j));
        }
    }
    for (u32 i = 0; i < 2; i++) {
        for (u32 j = 0; j < 4; j++) {
            for (u32 k = 0; k < 3; k++) {
                // The two table words are re-read for every k, as the asm does (pure reads).
                u32 files = mem_u32(mem_u32(0x8004066C + 4 * i) + 4 * j);
                mesh_load(0x8007FE10 + 192 * i + 48 * j + 16 * k, 0x8007FA68, (u16)mem_s16(files + 2 * k));
            }
        }
    }
    for (u32 s = 0; s < 4; s++) {
        for (u32 p = 0; p < 4; p++) {
            u16 pal = mem_u16(0x80040674 + 2 * p);
            tex_file_load(0x8007FCD0 + 80 * s + 20 * p, (u16)(s16)(pal + 1), (u16)(s16)pal);
        }
    }
    for (u32 s = 0; s < 4; s++)
        for (u32 p = 0; p < 4; p++)
            vtx_ring_init(0x8007FA90 + 144 * s + 36 * p);
}

// N64 0x80018590: while the hand meshes are loaded (0x80040888), gives the slot's four hand texture records
// (0x8007FCD0 + 80 x slot + 20 x i) the wrestler's own skin: for hand part n = s8 0x800406EC[i], copies the part
// record's texture (+32, the texture record's size +4 bytes) and its 512-byte palette (+36) into the record's
// buffers (+12, +16); then the hand pose 0x8007FA78[slot] = 0 and 0x8007FA80[slot][i] = -1.
// No Mercy: hand_skin_copy (0x80017190). No difference found.
void hand_skin_copy(s32 slot) {
    if (mem_u32(0x80040888) == 0)  // hand meshes loaded (No Mercy A_HAND_MESHES_LOADED)
        return;
    s32 s = (s16)slot;
    for (u32 i = 0; i < 4; i++) {
        u32 tex = 0x8007FCD0 + 80 * (u32)s + 20 * i;  // hand texture record (No Mercy A_HAND_TEX)
        u32 part = 0x800A0740 + 1300 * (u32)s + 52 * (u32)(s32)mem_s8(0x800406EC + i);  // part record (A_HAND_NODES)
        mem_copy(mem_u32(part + 32), mem_u32(tex + 12), mem_u32(tex + 4));
        part = 0x800A0740 + 1300 * (u32)s + 52 * (u32)(s32)mem_s8(0x800406EC + i);
        mem_copy(mem_u32(part + 36), mem_u32(tex + 16), 512);
        mem_w8(0x8007FA78 + (u32)s, 0);           // hand pose (No Mercy A_HAND_POSE)
        mem_w8(0x8007FA80 + 4 * (u32)s + i, 0xFF);  // current hand mesh (No Mercy A_HAND_CUR)
    }
}

// N64 0x80015DC0: plays sound `id` (ids 1025-1052 first mapped through the u16 table at 0x8003FD98 + 2 x id) at
// volume and pan 128, restart 0, priority -1, if the sample is 0-226, then sets the started voices' reverb to 0
// (sfx_reverb_set(handle, 0)). Returns the handle, 0 when nothing played.
// No Mercy: sfx_play (0x800173C0). The remapped range is 28 ids (No Mercy 44), the sample limit 227 (No Mercy 181),
// restart is 0 (No Mercy 1), and sfx_reverb_set(handle, 0) follows the start (not in No Mercy).
s32 sfx_play(s32 id) {
    s32 handle = 0;
    s32 n;
    if ((u16)(id - 1025) < 28)
        n = (s16)mem_u16(0x8003FD98 + 2u * (u32)(s32)(s16)id);  // the remap table (No Mercy A_SFX_REMAP)
    else
        n = (s16)id;
    if (n >= 0 && n < 227) {
        handle = (s32)sfx_start_ex(n, 128, 128, 0, -1);
        sfx_reverb_set(handle, 0);
    }
    return handle;
}

// N64 0x80018158: frees the hand meshes hand_meshes_load loaded (0x80040888 1 -> 0; nothing if not loaded): the 2 x 11
// meshes 0x8007FF90 and the 2 x 4 x 3 meshes 0x8007FE10 (mesh_free), the 4 x 4 texture records 0x8007FCD0
// (tex_file_free), the 4 x 4 vertex rings 0x8007FA90 (vtx_ring_free), then the pool 0x8007FA68 (gfx_pool_free).
// No Mercy: hand_meshes_free (0x80016B94). The second mesh set is 2 x 4 x 3 at strides 192 / 48 / 16 (No Mercy
// 2 x 2 x 5); the addresses are this game's.
void hand_meshes_free() {
    if (mem_s32(0x80040888) == 0)  // hand meshes loaded (No Mercy A_HAND_MESHES_LOADED)
        return;
    mem_w32(0x80040888, 0);
    for (u32 i = 0; i < 2; i++)
        for (u32 j = 0; j < 11; j++)
            mesh_free(0x8007FF90 + 176u * i + 16u * j);
    for (u32 i = 0; i < 2; i++)
        for (u32 j = 0; j < 4; j++)
            for (u32 k = 0; k < 3; k++)
                mesh_free(0x8007FE10 + 192u * i + 48u * j + 16u * k);
    for (u32 s = 0; s < 4; s++)
        for (u32 p = 0; p < 4; p++)
            tex_file_free(0x8007FCD0 + 80u * s + 20u * p);
    for (u32 s = 0; s < 4; s++)
        for (u32 p = 0; p < 4; p++)
            vtx_ring_free(0x8007FA90 + 144u * s + 36u * p);  // No Mercy vtx_ring_free
    gfx_pool_free(0x8007FA68);  // hand pool (No Mercy A_HAND_POOL)
}

// N64 0x800182F0: per frame, while the hand meshes are loaded (0x80040888), for each slot whose model record flags
// (u32 +584 of 0x800A35D0 + 624 x slot) have neither 0x4 nor 0x400: the four hand parts follow the slot's hand pose
// (s8 0x8007FA78[slot]):
// - part i's wanted mesh m = s8 (*0x800406D8[i])[pose]; nothing when it equals the current one (0x8007FA80[slot][i]),
//   else stored.
// - mesh: odd parts 0x8007FF90 + 176 x row + 16 x m, even parts 0x8007FE10 + 192 x row + 48 x variant + 16 x m
//   (row = s8 0x800406E8[i]; variant = s8 0x8004067C[s16 0x80079EB4[slot]]).
// - vtx_ring_draw(ring 0x8007FA90 + 144 x slot + 36 x i, node A_MODEL_NODES + 5500 x slot + 220 x n (n = s8
//   0x800406EC[i]), mesh, texture record 0x8007FCD0 + 80 x slot + 20 x i).
// No Mercy: hand_meshes_update (0x80016D2C) does this (not paired by the group). Here the skip flags are 0x4 / 0x400 of the
// record's +584 word, mesh 0 is drawn like any other (index m, not m - 1; No Mercy rebinds the model's own hand for
// 0), and there is no pose-19 layer stamping.
void hand_meshes_update() {
    if (mem_s32(0x80040888) == 0)  // hand meshes loaded (No Mercy A_HAND_MESHES_LOADED)
        return;
    s16 slot = 0;  // fp
    do {
        s32 s = slot;
        u32 flags = mem_u32(0x800A3818 + 624u * (u32)s);  // model record +584 (0x800A35D0 + 624 x slot)
        if (!(flags & 0x4) && !(flags & 0x400)) {
            s32 pose = mem_s8(0x8007FA78 + (u32)s);  // t3: hand pose (No Mercy A_HAND_POSE)
            for (u32 i = 0; i < 4; i++) {
                s32 want = mem_s8(mem_u32(0x800406D8 + 4 * i) + (u32)pose);  // u32[4]: per part, s8[] pose -> mesh
                u32 cur = 0x8007FA80 + 4u * (u32)s + i;                       // current mesh (No Mercy A_HAND_CUR)
                if (want == mem_s8(cur))
                    continue;
                mem_w8(cur, (u8)want);
                u32 base;  // t0
                if (i & 1) {
                    s32 row = mem_s8(0x800406E8 + i);  // s8[4]: per part, mesh table row (No Mercy A_HAND_ROW)
                    base = 0x8007FF90 + 176u * (u32)row;
                } else {
                    s32 row = mem_s8(0x800406E8 + i);
                    s32 var = mem_s8(0x8004067C + (u32)(s32)mem_s16(0x80079EB4 + 2u * (u32)s));  // ? per-slot variant
                    base = 0x8007FE10 + 192u * (u32)row + 48u * (u32)var;
                }
                s32 node = mem_s8(0x800406EC + i);  // s8[4]: per part, render node (No Mercy A_HAND_NODES)
                vtx_ring_draw(0x8007FA90 + 144u * (u32)s + 36u * i,
                              A_MODEL_NODES + 5500u * (u32)s + 220u * (u32)node,
                              base + (u32)(want * 16),
                              0x8007FCD0 + 80u * (u32)s + 20u * i);
            }
        }
        slot = (s16)(slot + 1);
    } while (slot < 4);
}

// N64 0x8001600C: stops the sound handle kept at 0x80040878 (func_80023EA8 with 30) and clears it, if set. The
// argument is not read.
void crowd_loop_stop(s32 a0) {
    (void)a0;
    u32 handle = mem_u32(0x80040878);  // u32: ? a playing music / sound handle
    if (handle != 0) {
        func_80023EA8(handle, 30);
        mem_w32(0x80040878, 0);
    }
}

// N64 0x8001606C: plays animation sound `id` for slot `slot`, its volume falling off with the camera's distance.
// - id < 256: the sound is `id`.
// - id >= 256: e = id - 256. If the rumble table byte 0x8004054B[e] is set and the slot's byte 0x8009B0CC is set,
//   rumble_pattern_set on the slot's pad (A_SLOT_PAD_IN - 1) with the table's three bytes.
//   - On the ground (model y < 90) and away from the ring centre (|x| or |z| >= 280): e 6 or 13 becomes 0, e 24-29
//     becomes 8 (24-27) or 9 (28, 29). Otherwise e 24-29 starts ring_bounce_start(e - 24).
//   - e 45-63: crowd_sfx_play(e) and e becomes 0.
//   - The sound is the table entry u16 0x80040438[e]; for e 33 / 34 none (-1) while that sound's last handle is
//     still playing.
// - Volume = (1 - (distance - 500) x 0.0004) x 80 + 48, at most 128, from the camera eye's ground distance to the
//   model (x difference, z sum); sounds 0-226 play with pan 128, the handle kept in 0x8007F6A0[sound]. Sound 33
//   also plays 217 when the slot's spirit (0x800A3178) is below 20; sound 35 also plays 215.
void sfx_play_slot(s16 slot, s16 id) {
    s32 ev = id;    // s0
    s32 sound;      // s3
    if (id < 256) {
        sound = id;
    } else {
        ev = id - 256;
        u8 rumble = mem_u8(0x8004054B + (s16)ev);  // u8[]: rumble kind per event (0 none)
        if (rumble != 0 && mem_u8(0x8009B0CC + slot) != 0) {  // u8[4]: 1 while the slot is player controlled
            rumble_pattern_set((s8)(mem_s32(A_SLOT_PAD_IN + 4 * slot) - 1),
                          mem_s8(0x80040544 + rumble), mem_s8(0x80040534 + rumble), mem_s8(0x8004053C + rumble));
        }
        u32 model = 2480 * (u32)(s32)slot;
        bool bounce = true;  // take the ring_bounce_start test (L80016228)
        if ((f64)mem_f32(A_MODEL_TRANS_Y + model) < 90.0) {
            f32 mx = mem_f32(0x8009D6F0 + model);  // g_models + 0xD0: model x
            f32 mz = mem_f32(0x8009D6F8 + model);  // g_models + 0xD8: model z
            bool centre = false;
            if ((f64)absf_b(mx) < 280.0)
                centre = (f64)absf_b(mz) < 280.0;
            if (!centre) {
                bounce = false;
                s16 e = (s16)ev;
                if (e == 6 || e == 13)
                    ev = 0;
                else if ((u16)(ev - 24) < 6)
                    ev = (e >= 28) ? 9 : 8;
            }
        }
        if (bounce) {
            u16 b = (u16)(ev - 24);
            if (b < 6)
                ring_bounce_start(b);
        }
        if ((u16)(ev - 45) < 19) {
            crowd_sfx_play((s16)ev);
            ev = 0;
        }
        sound = mem_u16(0x80040438 + 2 * (s16)ev);  // u16[]: sound per event
        if ((u16)(ev - 33) < 2) {
            if ((s16)sfx_is_playing(mem_u32(0x8007F6A0 + 4 * (s16)sound)) == 1)
                sound = -1;
        }
    }
    s32 snd = (s16)sound;  // s1
    if (snd < 0)
        return;
    f32 ex, ey, ez;
    camera_eye_get(&ex, &ey, &ez);
    u32 model = 2480 * (u32)(s32)slot;
    f32 dx = ex - mem_f32(0x8009D6F0 + model);
    f32 dz = ez + mem_f32(0x8009D6F8 + model);  // add.s: the sum, as the asm
    f32 dist = sqrtf_n64(dx * dx + dz * dz);
    s32 vol = (s32)((1.0 - ((f64)dist - 500.0) * 0.0004) * 80.0) + 48;  // trunc.w.d
    if ((s16)vol >= 129)
        vol = 128;
    if (snd >= 227)
        return;
    s32 v = (s16)vol;
    mem_w32(0x8007F6A0 + 4 * snd, sfx_start_ex(snd, v, 128, 0, -1));  // u32[227]: last handle per sound
    if (snd == 33) {
        if (mem_s8(0x800A3178 + slot) < 20) {  // the spirit shown
            sound = 217;
            mem_w32(0x8007FA04, sfx_start_ex(217, v, 128, 0, -1));  // u32: ? the handle of sound 217
        }
    }
    if ((s16)sound == 35)
        mem_w32(0x8007F9FC, sfx_start_ex(215, (s16)vol, 128, 0, -1));  // u32: ? the handle of sound 215
}
}  // namespace vpw2
