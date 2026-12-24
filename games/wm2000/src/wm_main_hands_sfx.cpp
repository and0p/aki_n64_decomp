// wm_main_hands_sfx.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_hands_sfx.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x80015E3C: plays sound `id` for wrestler `slot`. Ids under 256 are samples as given. From 256, e = id - 256:
// - with a row 0x80041B7F[e] and the slot's flag 0x80090298 set: rumble_pattern_set(pad - 1, count 0x80041B78[row],
//   on 0x80041B68[row], off 0x80041B70[row]), pad from A_SLOT_PAD_IN;
// - the model's +0x10 (A_MODELS + 2480 x slot) under 90.0 (on the floor): e 6 / 13 become 0, 24-27 become 8 and
//   28-29 become 9; else e 24-29 also ring_bounce_start(e - 24);
// - e 45-63: sample 0x80041AC8[e] played at once (unless negative or its last handle still plays) and e becomes 0;
// - the sample 0x80041AC8[e]; e 33 / 34: none while that sample's last handle plays.
// Then samples under 150 start (volume 128, pan 128, restart 0, priority -1), the handle kept in 0x80073A70[n]; for
// a slot whose name (0x80073800) is under 2560 and not 0x10A: sample 33 also starts 149 when 0x8009D9C8[slot] is
// under 20; sample 35 also starts 147. Samples 40 / 41 end with wobble_timer_set(20).
// No Mercy: sfx_play_slot (0x80017780). Much simpler here: no camera distance volume (always 128), no arena reverb
// (sfx_reverb_set), no slot_is_female test; no e < 57 bound on the rumble table and the human flag is tested after
// the row; the floor test is the model's height (No Mercy point_in_ring_area); e 45-63 play directly (No Mercy
// 69-88 through crowd_sfx_play); no 127 bound on the sample table; no sample 46 / 171+ checks; extra samples 149 /
// 147 (No Mercy 180 / 179, 33 -> 35); the wobble is on 40 / 41 (No Mercy 38 / 39).
void sfx_play_slot(s32 slot, s32 id) {
    s32 s0 = id;
    s32 s1;
    if ((s16)id >= 256) {
        s0 = id - 256;
        u32 row = mem_u8(0x80041B7F + (u32)(s32)(s16)s0);  // rumble row per event (no bound check)
        if (row != 0) {
            s32 sl = (s16)slot;
            if (mem_u8(0x80090298 + (u32)sl) != 0) {  // per-slot flag (No Mercy g_human_flags)
                s32 count = mem_s8(0x80041B78 + row);
                s32 pad = mem_s32(A_SLOT_PAD_IN + 4u * (u32)sl);
                s32 on = mem_s8(0x80041B68 + row);
                s32 off = mem_s8(0x80041B70 + row);
                rumble_pattern_set((s8)(pad - 1), count, on, off);
            }
        }
        f32 h = mem_f32(A_MODELS + 0x10 + 2480u * (u32)(s32)(s16)slot);  // 0x80097500: the model's height
        if ((f64)h < 90.0) {  // 0x8004AD68
            s32 e = (s16)s0;
            if (e == 6 || e == 13)
                s0 = 0;
            else if ((u16)(s0 - 24) < 6)
                s0 = (e < 28) ? 8 : 9;
        } else {
            if ((u16)(s0 - 24) < 6)
                ring_bounce_start((u16)(s0 - 24));
        }
        if ((u16)(s0 - 45) < 19) {
            s32 e = (s16)s0;
            if (e > 0) {
                s32 n = mem_s16(0x80041AC8 + 2u * (u32)e);  // sample table
                if (n >= 0) {
                    u32 slot_h = 0x80073A70 + 4u * (u32)n;  // last handle per sample
                    if ((s16)sfx_is_playing(mem_u32(slot_h)) != 1)
                        mem_w32(slot_h, sfx_start_ex(n, 128, 128, 0, -1));
                }
            } else {
                // ? unreachable: e is 45-63 here. Translated literally: the same start-up as in
                // rumble_patterns_update.
                if (mem_u32(0x80041EC4) == 0) {
                    mem_w32(0x80041EC4, sfx_start(51));
                    for (s32 k = 149; k >= 0; k--)
                        mem_w32(0x80073A70 + 4u * (u32)k, 0);
                }
            }
            s0 = 0;
        }
        s1 = mem_u16(0x80041AC8 + 2u * (u32)(s32)(s16)s0);  // lhu; used as s16 below (no bound check)
        if ((u16)(s0 - 33) < 2) {
            if ((s16)sfx_is_playing(mem_u32(0x80073A70 + 4u * (u32)(s32)(s16)s1)) == 1)
                s1 = -1;
        }
    } else {
        s1 = s0;
    }
    s32 n = (s16)s1;
    if (n < 0)
        return;
    if (n < 150) {
        u32 h = sfx_start_ex(n, 128, 128, 0, -1);
        s32 sl = (s16)slot;
        s32 who = mem_s16(0x80073800 + 2u * (u32)sl);  // the slot's model name (wrestler_models_load_tick step 0)
        mem_w32(0x80073A70 + 4u * (u32)n, h);
        if (who < 2560 && who != 0x10A) {
            if (n == 33) {
                if (mem_s8(0x8009D9C8 + (u32)sl) < 20) {
                    s1 = 149;
                    mem_w32(0x80073CC4, sfx_start_ex(149, 128, 128, 0, -1));  // handle of sample 149
                }
            }
            if ((s16)s1 == 35) {
                s1 = 147;
                mem_w32(0x80073CBC, sfx_start_ex(147, 128, 128, 0, -1));  // handle of sample 147
            }
        }
    }
    if ((u16)(s1 - 40) < 2)
        wobble_timer_set(20);
}

// N64 0x80016F3C: loads the hand meshes (0x80041EC8 0 -> 1; hand_meshes_free clears it); nothing if already loaded.
// - Lights: light0_color_set(128, 128, 128, 255) when the low 16 bits of `mode` are set, else lights_init.
// - The pool 0x80073CD8 (gfx_pool_alloc: 1912 vertices, 928 commands).
// - 2 x 11 meshes 0x80074250 + 176 i + 16 j from files (*0x80041C5C[i])[j].
// - 2 x 3 x 4 meshes 0x800740D0 + 192 i + 64 j + 16 k from files (*(*0x80041CAC[i])[j])[k].
// - 4 x 4 texture records 0x80073F40 + 80 s + 20 p: tex_file_load(file + 1, palette file 0x80041CB4[p]).
// - 4 more 0x80074080 + 20 p: tex_file_load(file + 1, palette file 0x80041CBC[p]).
// - 4 x 4 vertex rings 0x80073D00 + 144 s + 36 p (vtx_ring_init).
// No Mercy: hand_meshes_load (0x8001692C). Pool 1912 / 928 (No Mercy 1582 / 848); the second mesh set is 2 x 3 x 4 (No
// Mercy 2 x 2 x 5); an extra row of four texture records from a second palette table.
void hand_meshes_load(s32 mode) {
    if (mem_s32(0x80041EC8) != 0)  // scene loaded (No Mercy A_HAND_MESHES_LOADED)
        return;
    mem_w32(0x80041EC8, 1);
    if ((mode & 0xFFFF) != 0)
        light0_color_set(128, 128, 128, 255);
    else
        lights_init();
    const u32 POOL = 0x80073CD8;  // the shared mesh pool (No Mercy A_HAND_POOL)
    gfx_pool_alloc(POOL, 1912, 928);
    for (u32 i = 0; i < 2; i++) {
        for (u32 j = 0; j < 11; j++) {
            u32 files = mem_u32(0x80041C5C + 4 * i);  // re-read each j, as the asm
            mesh_load(0x80074250 + 176 * i + 16 * j, POOL, mem_s16(files + 2 * j));
        }
    }
    for (u32 i = 0; i < 2; i++) {
        for (u32 j = 0; j < 3; j++) {
            for (u32 k = 0; k < 4; k++) {
                // The two table words are re-read for every k, as the asm does (pure reads).
                u32 files = mem_u32(mem_u32(0x80041CAC + 4 * i) + 4 * j);
                mesh_load(0x800740D0 + 192 * i + 64 * j + 16 * k, POOL, mem_s16(files + 2 * k));
            }
        }
    }
    for (u32 s = 0; s < 4; s++) {
        for (u32 p = 0; p < 4; p++) {
            u16 pal = mem_u16(0x80041CB4 + 2 * p);
            tex_file_load(0x80073F40 + 80 * s + 20 * p, (s16)(pal + 1), (s16)pal);
        }
    }
    for (u32 p = 0; p < 4; p++) {
        u16 pal = mem_u16(0x80041CBC + 2 * p);
        tex_file_load(0x80074080 + 20 * p, (s16)(pal + 1), (s16)pal);
    }
    for (u32 s = 0; s < 4; s++)
        for (u32 p = 0; p < 4; p++)
            vtx_ring_init(0x80073D00 + 144 * s + 36 * p);
}

// N64 0x800173AC: per frame, while the hand meshes are loaded (0x80041EC8), for each slot whose model word
// (u32 at 0x8009E1D4 + 600 x slot) has bit 0x04 clear: the four hand parts follow the slot's hand pose
// (0x80073CE8[slot]). Then, with hand pose 19, stamps one layer on the slot's part record 16.
// No Mercy: hand_meshes_update (0x80016D2C). Differs in more than addresses:
// - the slot test is bit 0x04 of a u32 (No Mercy: bit 0x08 of a byte), and the bit is never set here;
// - a part is skipped when its current mesh equals the per-part byte 0x80041D38[i] (no such test in No Mercy);
// - there is no mesh_node_bind branch: mesh 0 is drawn with vtx_ring_draw like any other (mesh base + 0);
// - the texture record is 0x80074080 + 20 i (one shared set) under hand pose 19, else 0x80073F40 + 80 slot + 20 i;
// - the pose-19 step is one texture_stamp_layer on part record 16 (files 4654 / 4653, band 224, 32 colours) for
//   every slot, with no roster-name test and no flag set.
// - per part i: wanted mesh = (s8)(*(0x80041D20 + 4 i))[pose]; nothing when the current byte
//   0x80073CF0[slot][i] equals 0x80041D38[i] or the wanted mesh; else the current byte = wanted, and
//   vtx_ring_draw(ring 0x80073D00 + 144 slot + 36 i, render node 0x80041D34[i] of the slot, mesh, texture record)
//   with mesh = 0x80074250 + 176 row + 16 want for odd parts, 0x800740D0 + 192 row + 64 var + 16 want for even
//   parts (row = (s8)0x80041D30[i], var = (s8)0x80041CC4[(s16)0x8006E280[slot]]).
void hand_meshes_update() {
    if (mem_u32(0x80041EC8) == 0)  // hand meshes loaded (No Mercy A_HAND_MESHES_LOADED)
        return;
    s16 slot = 0;  // fp
    do {
        const s32 s = slot;
        if ((mem_u32(0x8009E1D4 + 600 * (u32)s) & 0x4) == 0) {  // per-slot model word (No Mercy A_MODEL_FLAGS)
            const s32 pose = mem_s8(0x80073CE8 + (u32)s);  // hand pose (No Mercy A_HAND_POSE)
            for (u32 i = 0; i < 4; i++) {
                const u32 cur_at = 0x80073CF0 + 4 * (u32)s + i;  // current hand mesh (No Mercy A_HAND_CUR)
                const s32 cur = mem_s8(cur_at);
                if (cur == mem_s8(0x80041D38 + i))  // 3, 10, 3, 10: pose 19's hands (parts 0, 1) stay on
                    continue;
                // hand pose tables (No Mercy A_HAND_POSE_TABLES)
                const s32 want = mem_s8(mem_u32(0x80041D20 + 4 * i) + (u32)pose);
                if (want == cur)
                    continue;
                mem_w8(cur_at, (u8)want);
                u32 mesh;
                if (i & 1) {
                    const s32 row = mem_s8(0x80041D30 + i);  // hand row (No Mercy A_HAND_ROW)
                    mesh = 176 * (u32)row + 0x80074250;      // odd-part meshes (No Mercy A_HAND_MESH_B)
                } else {
                    const s32 row = mem_s8(0x80041D30 + i);
                    const s32 bt = mem_s16(0x8006E280 + 2 * (u32)s);  // body type word (No Mercy A_BODY_TYPE_WORD)
                    const s32 var = mem_s8(0x80041CC4 + (u32)bt);     // skin row (No Mercy A_SKIN_ROW)
                    mesh = 192 * (u32)row + ((u32)var << 6) + 0x800740D0;  // even-part meshes (No Mercy A_HAND_MESH_A)
                }
                u32 tex;
                if ((s8)pose != 19)
                    tex = 80 * (u32)s + 20 * i + 0x80073F40;  // hand texture records (No Mercy A_HAND_TEX)
                else
                    tex = 20 * i + 0x80074080;  // ? one shared set of texture records under pose 19
                const u32 ring = 144 * (u32)s + 36 * i + 0x80073D00;  // hand vertex rings (No Mercy A_HAND_RINGS)
                const s32 n = mem_s8(0x80041D34 + i);                  // hand render node (No Mercy A_HAND_NODES)
                vtx_ring_draw(ring, A_MODEL_NODES + 5500 * (u32)s + 220 * (u32)n, mesh + ((u32)want << 4), tex);
            }
            if ((s8)pose == 19) {
                // part record 16 of the slot (part records 0x8009B0D0 + 1300 slot, 52 bytes each)
                texture_stamp_layer(0x8009B410 + 1300 * (u32)s, 4654, 4653, 224, 32, 0, 0);
            }
        }
        slot = (s16)(slot + 1);
    } while (slot < 4);
}

// N64 0x8001770C: while the hand meshes are loaded, gives the slot's four hand texture records (0x80073F40 + 80 slot
// + 20 i) the wrestler's own skin: for each hand part i (part record 0x80041D34[i] of the slot, 0x8009B0D0 + 1300 slot
// + 52 n), copies the part record's texture (+32, the texture record's size +4 bytes) and its 512-byte palette (+36)
// into the texture record's buffers (+12, +16); then hand pose 0 and the current hand mesh [slot][i] = -1.
// No Mercy: hand_skin_copy (0x80017190). No difference found beyond addresses and record sizes.
void hand_skin_copy(s32 slot) {
    if (mem_u32(0x80041EC8) == 0)  // hand meshes loaded (No Mercy A_HAND_MESHES_LOADED)
        return;
    const s32 s = (s16)slot;
    for (u32 i = 0; i < 4; i++) {
        const u32 tex = 0x80073F40 + 80 * (u32)s + 20 * i;  // hand texture record (No Mercy A_HAND_TEX)
        u32 part = 0x8009B0D0 + 1300 * (u32)s + 52 * (u32)(s32)mem_s8(0x80041D34 + i);  // part record (A_PARTS)
        mem_copy(mem_u32(part + 32), mem_u32(tex + 12), mem_u32(tex + 4));
        part = 0x8009B0D0 + 1300 * (u32)s + 52 * (u32)(s32)mem_s8(0x80041D34 + i);
        mem_copy(mem_u32(part + 36), mem_u32(tex + 16), 512);
        mem_w8(0x80073CE8 + (u32)s, 0);              // hand pose (No Mercy A_HAND_POSE)
        mem_w8(0x80073CF0 + 4 * (u32)s + i, 0xFF);   // current hand mesh = -1 (No Mercy A_HAND_CUR)
    }
}

// N64 0x80015C24: plays sound `id` (ids 1025-1067 first mapped through the u16 table read at 0x800413CC + 2 x id,
// i.e. entries from 0x80041BCE) at volume and pan 128, restart 0, priority -1, if the sample is 0-149, then calls
// the library's sfx_reverb_set(handle, 0). Returns the handle, 0 when nothing played.
// No Mercy: sfx_play (0x800173C0). Remapped range 1025-1067 (No Mercy 1025-1068); samples 0-149 (No Mercy 0-180);
// restart argument 0 (No Mercy 1); and the handle is passed on to sfx_reverb_set(handle, 0), which No Mercy
// does not call.
s32 sfx_play(s32 id) {
    s32 handle = 0;
    s32 n;
    if ((u16)(id - 1025) < 43)
        n = (s16)mem_u16(0x800413CC + 2u * (u32)(s32)(s16)id);  // the sound remap table (No Mercy's A_SFX_REMAP)
    else
        n = (s16)id;
    if (n >= 0 && n < 150) {
        handle = (s32)sfx_start_ex(n, 128, 128, 0, -1);
        sfx_reverb_set(handle, 0);
    }
    return handle;
}

// N64 0x800171F0: frees what hand_meshes_load loaded (the u32 flag 0x80041EC8 nonzero -> 0; nothing if not loaded): the
// 2 x 11 hand meshes at 0x80074250 and the 2 x 3 x 4 at 0x800740D0 (mesh_free), the 4 x 4 texture records at
// 0x80073F40 and 4 more at 0x80074080 (tex_file_free), the 4 x 4 vertex rings at 0x80073D00 (vtx_ring_free), then
// the pool 0x80073CD8 (gfx_pool_free).
// No Mercy: hand_meshes_free (0x80016B94). The second mesh block is 2 x 3 x 4 (strides 192 / 64 / 16; No Mercy
// 2 x 2 x 5), and four extra texture records (0x80074080, stride 20) are freed after the 4 x 4.
void hand_meshes_free() {
    if (mem_u32(0x80041EC8) == 0)  // u32: hand meshes loaded (No Mercy's A_HAND_MESHES_LOADED)
        return;
    mem_w32(0x80041EC8, 0);
    for (u32 i = 0; i < 2; i++)
        for (u32 j = 0; j < 11; j++)
            mesh_free(0x80074250 + 176u * i + 16u * j);  // No Mercy's A_HAND_MESH_B
    for (u32 i = 0; i < 2; i++)
        for (u32 j = 0; j < 3; j++)
            for (u32 k = 0; k < 4; k++)
                mesh_free(0x800740D0 + 192u * i + 64u * j + 16u * k);  // No Mercy's A_HAND_MESH_A
    for (u32 s = 0; s < 4; s++)
        for (u32 p = 0; p < 4; p++)
            tex_file_free(0x80073F40 + 80u * s + 20u * p);  // No Mercy's A_HAND_TEX
    for (u32 p = 0; p < 4; p++)
        tex_file_free(0x80074080 + 20u * p);  // 4 more texture records (none in No Mercy)
    for (u32 s = 0; s < 4; s++)
        for (u32 p = 0; p < 4; p++)
            vtx_ring_free(0x80073D00 + 144u * s + 36u * p);  // No Mercy's A_HAND_RINGS
    gfx_pool_free(0x80073CD8);  // No Mercy's A_HAND_POOL
}

// N64 0x80015DDC: stops the effect-51 loop whose handle 0x80041EC4 keeps (speed 30) and clears the handle. The
// argument is not read.
// No Mercy: sfx_stop_all (0x800176E8). Medium confidence.
void crowd_loop_stop(s32 a0) {
    (void)a0;
    const u32 handle = mem_u32(0x80041EC4);  // the effect-51 handle (crowd loop?)
    if (handle != 0) {
        func_800230D8(handle, 30);
        mem_w32(0x80041EC4, 0);
    }
}

// N64 0x800176AC: sets slot `slot`'s hand shape (s8 0x80073CE8[slot]) to `pose` when it is under 20. Pose 19 is
// kept only for the slot whose model name (s16 0x80073800[slot]) is 0x202; any other slot gets 0 instead.
// No Mercy: anim_hand_pose_set (0x80017160). Pose 19 is reserved for model name 0x202 here; No Mercy has no such
// check. The bound is an unsigned compare of the low 16 bits (a negative pose stores nothing).
void anim_hand_pose_set(s16 slot, s16 pose) {
    u16 shape = (u16)pose;  // a2
    if (pose == 19) {
        // the slot's model name (No Mercy A_ROSTER_NAME_ID); only 0x202 keeps hand shape 19
        if (mem_s16(0x80073800 + (u32)(2 * (s32)slot)) != 0x202)
            shape = 0;
    }
    if (shape < 20)
        mem_w8(0x80073CE8 + (u32)(s32)slot, (u8)shape);  // hand pose (No Mercy A_HAND_POSE)
}

}  // namespace wm2000
