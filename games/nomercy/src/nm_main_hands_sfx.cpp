// Main segment 0x8001692C-0x80017C64: the wrestlers' swappable hand meshes (loaded once per scene, swapped each
// frame by the hand pose that animation events 176-195 set, given the wrestler's skin texture), the roster name
// setter, the face event of animations, and the sound front end (sfx_play, sfx_play_slot, the crowd sounds and the
// looping crowd / ambience sound, sfx_stop_all).
#include "nm_funcs.h"
#include "nm_main_hands_sfx.h"
#include "nm_libultra.h"
#include "nm_main_anim_setup.h"
#include "nm_main_cam_material.h"
#include "nm_main_gfx_audio.h"
#include "nm_main_mesh_tex.h"
#include "nm_main_model_tex.h"
#include "nm_main_models.h"
#include "nm_main_music.h"
#include "nm_main_textures.h"

namespace nm {

namespace {

enum : u32 {
    A_SCENE_READY = 0x800484EC,    // s32: 1 while the hand meshes are loaded (scene_setup .. hand_meshes_free)
    A_HAND_POOL = 0x80076578,      // 16-byte pair record: vertex / command pool of the hand meshes (1582 / 848)
    A_HAND_FILES_B = 0x80048418,   // u32[2]: s16[11] mesh file tables (0x800483E8: 5211.., 0x80048400: 5212..)
    A_HAND_FILES_A = 0x80048460,   // u32[2]: each u32[2] of s16[5] mesh file tables (5191-5208)
    A_HAND_TEX_FILE = 0x80048468,  // u16[4]: the hand palette file per hand part (10581 for all; texture = +1)
    A_SKIN_ROW = 0x80048470,       // s8[]: per body-type word, the variant 0-4 of the even hand meshes (a guess: skin)
    A_HAND_POSE_TABLES = 0x800484CC,  // u32[4]: per hand part, an s8[20] table: pose -> mesh (0 the model's own)
    A_HAND_ROW = 0x800484DC,       // s8[4]: per hand part, the mesh table row (1, 1, 0, 0)
    A_HAND_NODES = 0x800484E0,     // s8[4]: per hand part, the render node / part record index (17, 18, 9, 10)
    A_CROWD_HANDLE = 0x800484E4,   // u32: the looping sound 87's handle (0 none); also the base of A_AREA_FX
    A_AREA_FX = 0x800484E4,        // s8 [arena]: read for arenas 20 and up (0x800484F8: 20, 15, 30, 25, 10 for 20-24,
                                   // 0 for 25-27; no upper limit, 30 would read a byte of MUSIC_STREAM 0x80048500)
    A_CROWD70_WAIT = 0x800484E8,   // s32: sound 70 plays only while this is negative; set to 20 when it plays
    A_CROWD_VOL = 0x800484F2,      // s16: the volume last given to the loop (initially -1)
    A_CROWD70_NEXT = 0x800484F4,   // s16: next entry 0-2 of A_CROWD70_HANDLES
    A_SFX_SAMPLE = 0x80048238,     // s16[127]: event sound id -> sample (mostly id - 1; -1 none)
    A_SFX_REMAP = 0x80047B8C,      // s16 at + 2 x id for ids 1025-1068 (to samples 127-170)
    A_RUMBLE_KIND = 0x80048350,    // u8[57]: per animation event sound 0-56, 0 or a row 1-6 of the three tables below
    A_RUMBLE_A = 0x80048348,       // s8[]: rumble_pattern_set's a1 per row
    A_RUMBLE_B = 0x80048338,       // s8[]: a2 per row
    A_RUMBLE_C = 0x80048340,       // s8[]: a3 per row
    A_NAME_ID = 0x80076264,        // s16[4]: roster name id per slot (roster_name_id)
    A_SFX_HANDLES = 0x80076280,    // u32[181]: the last handle per sample
    A_CROWD70_HANDLES = 0x80076558,  // u32[3]: sound 70's last three handles (4 words stopped)
    A_HAND_POSE = 0x80076588,      // s8[4]: each slot's hand pose 0-19 (anim_hand_pose_set)
    A_HAND_CUR = 0x80076590,       // s8[4][4]: the mesh each hand part shows now (-1: rebind)
    A_HAND_RINGS = 0x800765A0,     // 36-byte vertex rings: [slot][part] (144 a slot)
    A_HAND_TEX = 0x800767E0,       // 20-byte texture records: [slot][part] (80 a slot): +4 size, +12 pixels, +16 palette
    A_HAND_MESH_A = 0x80076920,    // 16-byte mesh records [row 2][mesh 2][variant 5] (even hand parts)
    A_HAND_MESH_B = 0x80076A60,    // 16-byte mesh records [row 2][mesh 11] (odd hand parts)
    A_HAND_DEFAULT = 0x80076BC0,   // 16-byte mesh records [slot][part] (64 a slot): the model's own hand meshes
    A_FACE_BUFS = 0x80076CF8,      // u32[2] per slot: two 2056-byte face textures (model_load_parts)
    A_BODY_TYPE_WORD = 0x80070D0A, // s16[4]: per slot, the body type's word (wrestler_model_build)
    A_PARTS = 0x800A4050,          // part records: 28 of 52 bytes per slot (+32 texture, +36 palette)
    A_MODEL_FLAGS = 0x800A8BD4,    // u8 per slot (624-byte model records at 0x800A8980, +0x254): flags
    A_SPIRIT_COPY = 0x800A84F0,    // s8[4]: the spirit shown (nm_hud_panels.cpp)
};
enum : u32 { NODE_SIZE = 220, SLOT_NODES = 6160, PART_SIZE = 52, SLOT_PARTS = 1456, REC_SIZE = 624 };

// The crowd sounds' volume by arena: 128 under 20, 112 at 20, 80 above (shared by 0x8001749C / 0x80017568).
inline s32 crowd_volume() {
    s32 arena = mem_s16(A_ARENA_ID);
    if (arena < arena_id::FirstSharedArea)
        return 128;
    return (arena == arena_id::Area20 ? 0x70 : 0) | 0x50;
}

}  // namespace

// N64 0x8001692C: loads the hand meshes once per scene (A_SCENE_READY 0 -> 1); nothing if already loaded.
// - Lights: light0_color_set(128, 128, 128, 255) when the low 16 bits of `a0` are set, else lights_init.
// - The pool A_HAND_POOL (gfx_pool_alloc: 1582 vertices, 848 commands).
// - 2 x 11 meshes A_HAND_MESH_B[i][j] from files (*A_HAND_FILES_B[i])[j] (5211-5234).
// - 2 x 2 x 5 meshes A_HAND_MESH_A[i][j][k] from files (*(*A_HAND_FILES_A[i])[j])[k] (5191-5208).
// - 4 x 4 texture records A_HAND_TEX[slot][part]: tex_file_load(texture file + 1, palette file A_HAND_TEX_FILE[part]).
// - 4 x 4 vertex rings A_HAND_RINGS[slot][part] (vtx_ring_init).
// The symbol's older description (arena parts, crowd, ring posts, shadows) was a guess from the call graph.
void scene_setup(s32 a0) {
    if (mem_s32(A_SCENE_READY) != 0)
        return;
    mem_w32(A_SCENE_READY, 1);
    if ((a0 & 0xFFFF) != 0)
        light0_color_set(128, 128, 128, 255);
    else
        lights_init();
    gfx_pool_alloc(A_HAND_POOL, 1582, 848);
    for (u32 i = 0; i < 2; i++) {
        u32 files = mem_u32(A_HAND_FILES_B + 4 * i);
        for (u32 j = 0; j < 11; j++)
            mesh_load(A_HAND_MESH_B + 176 * i + 16 * j, A_HAND_POOL, (u16)mem_s16(files + 2 * j));
    }
    for (u32 i = 0; i < 2; i++) {
        for (u32 j = 0; j < 2; j++) {
            for (u32 k = 0; k < 5; k++) {
                // The two table words are re-read for every k, as the asm does (pure reads).
                u32 files = mem_u32(mem_u32(A_HAND_FILES_A + 4 * i) + 4 * j);
                mesh_load(A_HAND_MESH_A + 160 * i + 80 * j + 16 * k, A_HAND_POOL, (u16)mem_s16(files + 2 * k));
            }
        }
    }
    for (u32 s = 0; s < 4; s++) {
        for (u32 p = 0; p < 4; p++) {
            u16 pal = mem_u16(A_HAND_TEX_FILE + 2 * p);
            tex_file_load(A_HAND_TEX + 80 * s + 20 * p, (u16)(s16)(pal + 1), (u16)(s16)pal);
        }
    }
    for (u32 s = 0; s < 4; s++)
        for (u32 p = 0; p < 4; p++)
            vtx_ring_init(A_HAND_RINGS + 144 * s + 36 * p);
}

// N64 0x80016B94: frees what scene_setup loaded (A_SCENE_READY 1 -> 0; nothing if not loaded): the 2 x 11 and
// 2 x 2 x 5 hand meshes (mesh_free), the 4 x 4 texture records (tex_file_free), the 4 x 4 vertex rings (vtx_ring_free),
// then the pool (gfx_pool_free).
void hand_meshes_free() {
    if (mem_s32(A_SCENE_READY) == 0)
        return;
    mem_w32(A_SCENE_READY, 0);
    for (u32 i = 0; i < 2; i++)
        for (u32 j = 0; j < 11; j++)
            mesh_free(A_HAND_MESH_B + 176 * i + 16 * j);
    for (u32 i = 0; i < 2; i++)
        for (u32 j = 0; j < 2; j++)
            for (u32 k = 0; k < 5; k++)
                mesh_free(A_HAND_MESH_A + 160 * i + 80 * j + 16 * k);
    for (u32 s = 0; s < 4; s++)
        for (u32 p = 0; p < 4; p++)
            tex_file_free(A_HAND_TEX + 80 * s + 20 * p);
    for (u32 s = 0; s < 4; s++)
        for (u32 p = 0; p < 4; p++)
            vtx_ring_free(A_HAND_RINGS + 144 * s + 36 * p);
    gfx_pool_free(A_HAND_POOL);
}

// N64 0x80016D2C: per frame (match_draw), while the hand meshes are loaded, for each slot whose model flags
// (A_MODEL_FLAGS, bit 0x08) are clear: the four hand parts (render nodes 17, 18, 9, 10) follow the slot's hand pose
// (A_HAND_POSE, set by animation events 176-195):
// - part i's wanted mesh = (*A_HAND_POSE_TABLES[i])[pose]; nothing when it equals A_HAND_CUR[slot][i], else stored.
// - 0: the model's own hand back (mesh_node_bind of the node, its part record and A_HAND_DEFAULT[slot][i]).
// - m > 0: vtx_ring_draw(ring [slot][i], node, mesh, texture record [slot][i]) with mesh, by row A_HAND_ROW[i],
//   A_HAND_MESH_B[row][m - 1] for odd parts, A_HAND_MESH_A[row][m - 1][variant] for even parts (variant
//   A_SKIN_ROW[body type word]).
// Then with hand pose 19 and roster name 6 or 8 (who these are is not known here): stamps layers on part records
// 16, 17 and 18 (texture_stamp_layer: files 7 / 6, 9 / 8, 9 / 8, band 192, 32 colours) and sets flag 0x08, which
// stops all of this for the slot from then on.
void scene_draw() {
    if (mem_s32(A_SCENE_READY) == 0)
        return;
    s16 slot = 0;  // sp+38
    do {
        s32 s = slot;
        if (!(mem_u8(A_MODEL_FLAGS + REC_SIZE * (u32)s) & 0x08)) {
            s32 pose = mem_s8(A_HAND_POSE + (u32)s);  // sp+52 (byte copy at sp+47)
            for (u32 i = 0; i < 4; i++) {
                s32 want = mem_s8(mem_u32(A_HAND_POSE_TABLES + 4 * i) + (u32)pose);
                u32 cur = A_HAND_CUR + 4 * (u32)s + i;
                if (want == mem_s8(cur))
                    continue;
                mem_w8(cur, (u8)want);
                if (want != 0) {
                    u32 mesh;
                    if (i & 1) {
                        s32 row = mem_s8(A_HAND_ROW + i);
                        mesh = (A_HAND_MESH_B - 16) + 176 * (u32)row + 16 * (u32)want;  // 0x80076A50
                    } else {
                        s32 row = mem_s8(A_HAND_ROW + i);
                        s32 bt = mem_s16(A_BODY_TYPE_WORD + 2 * (u32)s);
                        s32 var = mem_s8(A_SKIN_ROW + (u32)bt);
                        mesh = (A_HAND_MESH_A - 80) + 160 * (u32)row + 80 * (u32)want + 16 * (u32)var;  // 0x800768D0
                    }
                    u32 ring = A_HAND_RINGS + 144 * (u32)s + 36 * i;
                    u32 tex = A_HAND_TEX + 80 * (u32)s + 20 * i;
                    s32 n = mem_s8(A_HAND_NODES + i);
                    vtx_ring_draw(ring, A_MODEL_NODES + SLOT_NODES * (u32)s + NODE_SIZE * (u32)n, mesh, tex);
                } else {
                    s32 n = mem_s8(A_HAND_NODES + i);
                    mesh_node_bind(A_MODEL_NODES + SLOT_NODES * (u32)s + NODE_SIZE * (u32)n,
                                   A_PARTS + SLOT_PARTS * (u32)s + PART_SIZE * (u32)n,
                                   A_HAND_DEFAULT + 64 * (u32)s + 16 * i);
                }
            }
            if ((s8)pose == 19) {
                s32 name = mem_s16(A_NAME_ID + 2 * (u32)s);
                if (name == 6 || name == 8) {
                    u32 parts = A_PARTS + SLOT_PARTS * (u32)s;
                    texture_stamp_layer(parts + 16 * PART_SIZE, 7, 6, 192, 32, 0, 0);
                    texture_stamp_layer(parts + 17 * PART_SIZE, 9, 8, 192, 32, 0, 0);
                    texture_stamp_layer(parts + 18 * PART_SIZE, 9, 8, 192, 32, 0, 0);
                    u32 f = A_MODEL_FLAGS + REC_SIZE * (u32)s;
                    mem_w8(f, (u8)(mem_u8(f) | 0x08));
                }
            }
        }
        slot = (s16)(slot + 1);
    } while (slot < 4);
}

// N64 0x80017148: the slot's roster name id (A_NAME_ID[slot] = id, a halfword).
void roster_name_id_set(s32 slot, s32 id) {
    mem_w16(A_NAME_ID + 2 * (u32)(s32)(s16)slot, (u16)id);
}

// N64 0x80017190: while the hand meshes are loaded, gives the slot's four hand texture records the wrestler's own
// skin: for each hand part i (node / part record n = 17, 18, 9, 10), copies the part record's texture (+32, the
// record's size +4 bytes) and its 512-byte palette (+36) into the record's buffers (+12, +16); then hand pose 0 and
// A_HAND_CUR[slot][i] = -1, so scene_draw rebinds every part.
void hand_skin_copy(s32 slot) {
    if (mem_s32(A_SCENE_READY) == 0)
        return;
    s32 s = (s16)slot;
    for (u32 i = 0; i < 4; i++) {
        u32 tex = A_HAND_TEX + 80 * (u32)s + 20 * i;
        u32 part = A_PARTS + SLOT_PARTS * (u32)s + PART_SIZE * (u32)(s32)mem_s8(A_HAND_NODES + i);
        mem_copy(mem_u32(part + 32), mem_u32(tex + 12), mem_u32(tex + 4));
        part = A_PARTS + SLOT_PARTS * (u32)s + PART_SIZE * (u32)(s32)mem_s8(A_HAND_NODES + i);
        mem_copy(mem_u32(part + 36), mem_u32(tex + 16), 512);
        mem_w8(A_HAND_POSE + (u32)s, 0);
        mem_w8(A_HAND_CUR + 4 * (u32)s + i, 0xFF);
    }
}

// N64 0x800172D4: animation events 170-175 (anim_frame_events passes code - 170):
// - 1 / 2: model_morph_start(0, +0.25 / -0.25, 1): the face morph, always on slot 0 (not `slot`).
// - 3 / 4: copies the slot's second / first 2056-byte face texture (A_FACE_BUFS + 4 / + 0) over part 20's texture
//   (+32 of part record 20: the face), when that buffer exists.
// - 0, 5: nothing.
void anim_event_special(s32 slot, s32 kind) {
    s32 k = (s16)kind;
    if (k == 1 || k == 2) {
        model_morph_start(0, k == 2 ? -0.25f : 0.25f, 1);  // lui 0xBE80 / 0x3E80
        return;
    }
    if (k != 3 && k != 4)
        return;
    s32 s = (s16)slot;
    u32 src = mem_u32(A_FACE_BUFS + 8 * (u32)s + (k == 3 ? 4 : 0));
    if (src == 0)
        return;
    mem_copy(src, mem_u32(A_PARTS + SLOT_PARTS * (u32)s + 20 * PART_SIZE + 32), 2056);
}

// N64 0x800173B8: returns 0 (an empty stub in this build).
s32 main_800173B8() { return 0; }

// N64 0x800173C0: plays sound `id` (ids 1025-1068 first mapped through A_SFX_REMAP to samples 127-170) at volume
// and pan 128, restart 1, priority -1, if the sample is 0-180. Returns its handle, 0 when nothing played.
s32 sfx_play(s32 id) {
    s32 n;
    if ((u16)(id - 1025) < 44)
        n = (s16)mem_u16(A_SFX_REMAP + 2 * (u32)(s32)(s16)id);
    else
        n = (s16)id;
    if (n >= 0 && n < 181)
        return (s32)sfx_start_ex(n, 128, 128, 1, -1);
    return 0;
}

// N64 0x80017444: stops `handle` (func_80027778 speed 2) if it is playing (low 16 bits of sfx_is_playing).
void sfx_stop_if_playing(u32 handle) {
    if ((sfx_is_playing(handle) & 0xFFFF) != 0)
        func_80027778(handle, 2);
}

// N64 0x8001747C: audio_voices_set(1, 4).
void sfx_voices_reset() { audio_voices_set(1, 4); }

// N64 0x8001749C: keeps looping sound 87 going (a guess: the crowd / area ambience) at crowd_volume (128 for arenas
// under 20, the rings and the areas behind them; 112 for 20, 80 above): with a handle, a changed volume goes to
// func_80027884 and A_CROWD_VOL; without one (or if the handle reads 0 afterwards), starts 87 (volume, pan 128,
// restart 1, priority -1), keeps the handle and clears all 181 A_SFX_HANDLES. A_CROWD_VOL is not updated on a start.
void crowd_loop_update() {
    s32 vol = crowd_volume();  // s0
    u32 h = mem_u32(A_CROWD_HANDLE);
    if (h != 0) {
        if (vol != mem_s16(A_CROWD_VOL)) {
            func_80027884(h, (s16)vol);
            mem_w16(A_CROWD_VOL, (u16)vol);
        }
        if (mem_u32(A_CROWD_HANDLE) != 0)
            return;
    }
    mem_w32(A_CROWD_HANDLE, sfx_start_ex(87, vol, 128, 1, -1));
    for (u32 i = 0; i < 181; i++)
        mem_w32(A_SFX_HANDLES + 4 * i, 0);
}

// N64 0x80017568: a crowd sound (sfx_play_slot's event sounds 69-88), at crowd_volume:
// - id <= 0: crowd_loop_update instead.
// - the sample A_SFX_SAMPLE[id]; none when negative.
// - sample 70 (event 71): only while A_CROWD70_WAIT is negative; started (128, 128, restart 0, priority -1) into
//   the next of three A_CROWD70_HANDLES, its volume set (func_80027884), A_CROWD70_WAIT = 20.
// - any other: unless its last handle (A_SFX_HANDLES) is still playing, started (128, 128, 0, -1), the handle kept,
//   its volume set.
void crowd_sfx_play(s32 id) {
    s32 vol = crowd_volume();  // s1
    s32 n = (s16)id;
    if (n <= 0) {
        crowd_loop_update();
        return;
    }
    s32 smp = mem_s16(A_SFX_SAMPLE + 2 * (u32)n);
    if (smp < 0)
        return;
    if (smp == 70) {
        if (mem_s32(A_CROWD70_WAIT) >= 0)
            return;
        u32 h = sfx_start_ex(70, 128, 128, 0, -1);
        mem_w32(A_CROWD70_HANDLES + 4 * (u32)(s32)mem_s16(A_CROWD70_NEXT), h);
        func_80027884(h, (s16)vol);
        s32 next = (s16)(mem_u16(A_CROWD70_NEXT) + 1);
        mem_w32(A_CROWD70_WAIT, 20);
        mem_w16(A_CROWD70_NEXT, (u16)(next % 3));
        return;
    }
    u32 slotp = A_SFX_HANDLES + 4 * (u32)smp;
    if ((s16)sfx_is_playing(mem_u32(slotp)) == 1)
        return;
    u32 h = sfx_start_ex(smp, 128, 128, 0, -1);
    mem_w32(slotp, h);
    func_80027884(h, (s16)vol);
}

// N64 0x800176E8: stops every sound: the loop (speed 30, handle cleared), then each of the 181 A_SFX_HANDLES and the
// four words at A_CROWD70_HANDLES (speed 2; zero handles too; the words are not cleared). `a0` is not read.
void sfx_stop_all(s32 a0) {
    (void)a0;
    u32 h = mem_u32(A_CROWD_HANDLE);
    if (h != 0) {
        func_80027778(h, 30);
        mem_w32(A_CROWD_HANDLE, 0);
    }
    for (u32 i = 0; i < 181; i++)
        func_80027778(mem_u32(A_SFX_HANDLES + 4 * i), 2);
    for (u32 i = 0; i < 4; i++)
        func_80027778(mem_u32(A_CROWD70_HANDLES + 4 * i), 2);
}

// N64 0x80017780: plays sound `id` on wrestler `slot`. Ids under 256 are samples as given. Ids from 256 are
// animation event sounds (anim_frame_events: code | 0x100), e = id - 256:
// - for a human-controlled slot (g_human_flags) and e < 57 with a row in A_RUMBLE_KIND: rumble_pattern_set on the slot's
//   pad (a guess: a rumble).
// - inside the ring (point_in_ring_area of the model root's x / z is 1): e 24-29 also ring_bounce_start(e - 24) (a
//   guess: the ring bounce). Outside: e 6 and 13 become 0 (no sound), 24-27 become 8 and 28-29 become 9 (the floor
//   versions of the mat impacts, a guess from the numbers).
// - e 69-88: crowd_sfx_play(e) and e becomes 0.
// - the sample A_SFX_SAMPLE[e] for e < 127, else none; e 33 / 34 none while that sample's last handle plays.
// Then for every id: sample 46 none while its last handle plays; samples from 171 none when slot_is_female(slot)
// (model flag 0x10 clear). The volume is 128 for sample 21, else 96 + trunc((1 - (dist - 500) x 0.0004) x 32)
// capped at 128, dist the x / z distance from the camera eye to the model root (the z term adds the eye's z and the
// root's: as the asm). Samples under 181 start (volume, pan 128, restart 0, priority -1; 33 becomes 35 when
// slot_is_female), the handle kept in A_SFX_HANDLES, then audio_sfx_start(handle, A_AREA_FX[arena]) for arenas 20 and
// up with a nonzero value. Sample 32 on a slot with spirit under 20 also plays 180 (179 when slot_is_female is 0).
// Samples 38 / 39 end with wobble_timer_set(20).
void sfx_play_slot(s32 slot, s32 id) {
    s32 s0 = id;
    s32 s1;
    if ((s16)id >= 256) {
        s32 sl = (s16)slot;
        u8 human = g_human_flags[sl];
        s0 = id - 256;
        if (human != 0 && (u16)s0 < 57) {
            u32 row = mem_u8(A_RUMBLE_KIND + (u32)(s32)(s16)s0);
            if (row != 0)
                rumble_pattern_set(mem_s8(A_SLOT_PAD + 4 * (u32)sl + 3), mem_s8(A_RUMBLE_A + row), mem_s8(A_RUMBLE_B + row),
                              mem_s8(A_RUMBLE_C + row));
        }
        const Vec3 &root = g_models[sl].joint[0].pt_a_world;  // 0x800A1200 / 0x800A1208 + 2852 x slot
        if ((point_in_ring_area(root.x, root.z) & 0xFFFF) != 0) {
            if ((u16)(s0 - 24) < 6)
                ring_bounce_start((u16)(s0 - 24));
        } else {
            s32 e = (s16)s0;
            if (e == 6 || e == 13)
                s0 = 0;
            else if ((u16)(s0 - 24) < 6)
                s0 = (e < 28) ? 8 : 9;
        }
        if ((u16)(s0 - 69) < 20) {
            crowd_sfx_play((s16)s0);
            s0 = 0;
        }
        if ((u16)s0 < 127)
            s1 = mem_u16(A_SFX_SAMPLE + 2 * (u32)(s32)(s16)s0);  // lhu; used as s16 below
        else
            s1 = -1;
        if ((u16)(s0 - 33) < 2) {
            if ((s16)sfx_is_playing(mem_u32(A_SFX_HANDLES + 4 * (u32)(s32)(s16)s1)) == 1)
                s1 = -1;
        }
    } else {
        s1 = s0;
    }
    if ((s16)s1 == 46) {
        if ((s16)sfx_is_playing(mem_u32(A_SFX_HANDLES + 4 * 46)) == 1)
            s1 = -1;
    }
    if ((s16)s1 >= 171) {
        if (slot_is_female((s16)slot) != 0)
            s1 = -1;
    }
    if ((s16)s1 < 0)
        return;
    s32 fx = 0;  // s7
    s32 arena = mem_s16(A_ARENA_ID);
    if (arena >= arena_id::FirstSharedArea)
        fx = mem_s8(A_AREA_FX + (u32)arena);
    s32 vol;  // s2
    if ((s16)s1 == 21) {
        vol = 128;
    } else {
        f32 ex, ey, ez;
        camera_eye_get(&ex, &ey, &ez);
        const Vec3 &root = g_models[(s16)slot].joint[0].pt_a_world;
        f32 dx = ex - root.x;
        f32 dz = ez + root.z;  // add.s, as the asm
        f32 d = sqrtf_n64(dx * dx + dz * dz);
        // Doubles 0x80055C90 500.0, 0x80055C98 0.0004, 0x80055CA0 1.0, 0x80055CA8 32.0; trunc.w.d.
        vol = (s32)((1.0 - ((f64)d - 500.0) * 0.0004) * 32.0) + 96;
        if (!((s16)vol < 129))
            vol = 128;
    }
    if ((s16)s1 < 181) {
        if ((s16)s1 == 33 && slot_is_female((s16)slot) != 0)
            s1 = 35;
        s32 n = (s16)s1;   // s0
        s32 v = (s16)vol;  // s4
        u32 h = sfx_start_ex(n, v, 128, 0, -1);
        mem_w32(A_SFX_HANDLES + 4 * (u32)n, h);
        s32 fxs = (s16)fx;  // s2
        if (fxs != 0)
            audio_sfx_start((s32)h, fxs);
        if (n == 32 && mem_s8(A_SPIRIT_COPY + (u32)(s32)(s16)slot) < 20) {
            s1 = 180;  // set in the call's delay slot
            if (slot_is_female((s16)slot) == 0)
                s1 = 179;
            n = (s16)s1;
            h = sfx_start_ex(n, v, 128, 0, -1);
            mem_w32(A_SFX_HANDLES + 4 * (u32)n, h);
            if (fxs != 0)
                audio_sfx_start((s32)h, fxs);
        }
    }
    if ((u16)(s1 - 38) < 2)
        wobble_timer_set(20);
}

// N64 0x80017C5C: returns 0 (an empty stub in this build).
s32 main_80017C5C() { return 0; }

}  // namespace nm
