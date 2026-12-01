// Main segment 0x8002585C-0x80026BD4: the ladder's models and the ladder-match prop (build / free), the weapon-off
// mask from the options, a per-wrestler attached model and a billboard quad, objects_draw (each draw: the objects'
// matrices, probe points and draw flags), the little-endian bit stream, and the game thread with its overlay loop.
// Static port from the asm, not yet run against a recording.
#include "nm_main_objects_draw.h"
#include "nm_libultra.h"
#include "nm_main_anim_setup.h"
#include "nm_main_arena_fx.h"
#include "nm_main_boot.h"
#include "nm_main_cam_material.h"
#include "nm_main_gfx_audio.h"
#include "nm_main_mesh_tex.h"
#include "nm_main_models.h"
#include "nm_main_object_fx.h"
#include "nm_main_object_models.h"
#include "nm_main_ropes.h"
#include "nm_main_save.h"
#include "nm_main_texdl.h"
#include "nm_main_unported.h"

namespace nm {

namespace {

enum : u32 {
    A_CONTEXT = 0x80097FD8,       // u8: the game's context (3 / 0 / 2 / 1 by the overlay pair game_thread loads)
    A_GAME_FLAGS = 0x800A10B0,    // u32: game_thread's overlay-pick flags (bits 0x1, 0x8, 0x40, 0x2)
    A_OBJ_NODES = 0x80084630,     // the objects' render nodes, 220 bytes each (7 objects; nodes 7 and 8 follow)
    A_NODE6 = 0x80084B58,         // object 6's node (the ladder)
    A_NODE7 = 0x80084C34,         // node 7: the ladder's first hinged half (ladder_hinge_update)
    A_NODE8 = 0x80084D10,         // node 8: its second half
    A_MODEL25_PARTS = 0x80085510, // model 25's part table (4 parts)
    A_MODEL25_DL = 0x80084E54,    // u32: model 25's display list (0x80084DF0 slot 25)
    A_LM_PARTS = 0x80088FF8,      // the ladder-match prop's part table (1 part)
    A_LM_DL = 0x8008902C,         // u32: its display list
    A_LM_NODE = 0x80088F18,       // its render node (matrix +28 at 0x80088F34, record pointer +20 at 0x80088F2C)
    A_HINGE_FOLD = 0x80089034,    // u16: ladder_hinge_update folds (nonzero) or opens
    A_HINGE_ON = 0x80089037,      // u8: the hinge is moving
    A_WEAPON_OFF = 0x8009FDEA,    // u16: weapon types switched off (bit i: type 0x80052D18[i]; weapon_type_allowed)
    A_OBJ_MODELS = 0x800A9C70,    // the objects' model records, 140 bytes (layout in nm_object.cpp)
    A_OBJ_DEBRIS = 0x80088268,    // s8 per object: the debris model pick
    A_PROBE_X = 0x80052914,       // s8[8] per object type: the probe points' x / y / z offsets
    A_PROBE_Y = 0x800529E4,
    A_PROBE_Z = 0x80052AB4,
    A_ARENA_MAIN = 0x800A8968,         // s16: the arena (under 10 the rings)
    A_Q_NODES = 0x80088278,       // 4 render nodes (220 bytes) drawing model 22: body_prop_set
    A_Q_SLOT = 0x8008826F,        // s8, 2 apart: the slot the q node hangs from, -1 none
    A_Q_NODEIX = 0x80088270,      // s8, 2 apart: which of that slot's model nodes (set to 3)
    A_Q_RINGS = 0x800885E8,       // 4 vertex rings (36 bytes)
    A_Q_MESHES = 0x80088678,      // 4 meshes (16 bytes)
    A_Q_TEXES = 0x800886B8,       // 4 textures (20 bytes)
    A_Q_POOLS = 0x80088708,       // 4 display-list pools (16 bytes)
    A_Q_MESH_FILE = 0x80052D00,   // u16 per body class: the q mesh file (35, 33, 32, 30, 31, 34, 29, 37, 38, 36, 28)
    A_Q_TEX_FILE = 0x80052CEC,    // u16 per kind 0-8: the palette file (39, 41, ... 55); the texture is the next file
    A_R_NODES = 0x80088748,       // 4 render nodes (220 bytes) drawing the billboard quad: anim_quad_show
    A_R_SHOWN = 0x80088F11,       // s8, 2 apart: 0 while shown, -1 hidden
    A_R_COUNT = 0x80088F10,       // u8, 2 apart: frames drawn (bit 1 picks the display list)
    A_R_VTX = 0x80088ED0,         // the quad's 4 Vtx
    A_R_DL = 0x80088AD0,          // its 2 display lists (512 bytes apart: textures 4329 / 4328, 4331 / 4330)
    A_MODEL_NODES = 0x80091CC0,   // the wrestlers' model nodes (220 bytes, 6160 per slot); +24 is the draw byte
    A_JOINT1_PTA = 0x800A1200,    // models[slot].joint[0].pt_a_world (joint record 1), 2852 per slot; x mirrored
    A_THREAD = 0x80089040,        // the game thread's OSThread
    A_THREAD_STACK = 0x8008D1F0,  // its stack top
    A_GAME_THREAD = 0x80026888,   // game_thread's address (the thread entry)
};

constexpr u32 MODEL_STRIDE = 6160;
constexpr u32 JOINT_STRIDE = 2852;
constexpr u32 NODE_SIZE = 220;
constexpr u32 OBJ_MODEL_SIZE = 140;

// game_thread's overlay descriptors: 9 words each, the arguments of overlay_load (ROM start / end, RAM, text, data,
// bss ranges). Values from the flat image.
enum : u32 {
    A_OVL_BASE = 0x80052DA0,  // ROM 0x57310-0x81210 at 0x800D9960 (text to 0x800F2940); loaded, never entered itself
    A_OVL_CTX3 = 0x80052DC4,  // ROM 0x81210-0xAE390 at 0x80106760
    A_OVL_CTX0 = 0x80052DE8,  // ROM 0xAE390-0xFD250 at 0x80106760
    A_OVL_CTX2 = 0x80052E30,  // ROM 0xFD250-0x144BE0 at 0x80106760
    A_OVL_CTX1 = 0x80052E0C,  // ROM 0x144BE0-0x1BD150 at 0x800D9960 (replaces the base)
};

void mtx_load(u32 addr, f32 *m) {
    for (u32 k = 0; k < 16; k++)
        m[k] = mem_f32(addr + 4 * k);
}

void mtx_store(u32 addr, const f32 *m) {
    for (u32 k = 0; k < 16; k++)
        mem_wf32(addr + 4 * k, m[k]);
}

// Sets / clears the hide flag 0x80 of a node's display record (record word +0; the record pointer is node +20).
inline void rec_hide(u32 node) {
    const u32 rec = mem_u32(node + 20);
    mem_w32(rec, mem_u32(rec) | 0x80);
}
inline void rec_show(u32 node) {
    const u32 rec = mem_u32(node + 20);
    mem_w32(rec, mem_u32(rec) & ~0x80u);
}

// One overlay_load from a descriptor (the asm reloads all 9 words for every call).
void ovl_load(u32 d) {
    overlay_load(mem_u32(d + 0), mem_u32(d + 4), mem_u32(d + 8), mem_u32(d + 12), mem_u32(d + 16), mem_u32(d + 20),
                 mem_u32(d + 24), mem_u32(d + 28), mem_u32(d + 32));
}
// overlay_entry (0x800007AC) with the same 9 words: it only spills a0-a3 (sp+24..36 of its 24-byte frame) and
// calls the loaded overlay's entry 0x800D9960 with a0-a3 unchanged, so the first four words are that entry's
// arguments. The five stack words (game_thread's sp+16..32) are not modelled: an entry reading a 5th argument at
// its own sp+16 would get overlay_entry's saved ra, not these (they sit at its sp+40..56), so this assumes the
// overlay entries take at most four arguments.
void ovl_enter(u32 d) {
    overlay_entry(mem_u32(d + 0), mem_u32(d + 4), mem_u32(d + 8), mem_u32(d + 12));
}

}  // namespace

// N64 0x8002585C: builds the ladder's models (called at match start, nm_match.cpp; arena_props_build skips object 6
// for this). In order:
//  - model 25 (scenery_object of 0x80085510, files 0x80052C7C, palettes 0x80052C84, 4 parts; 11475-11478 with
//    palettes 11563 / 11565) into 0x80084E54;
//  - object 6's node 0x80084B58: node_init kind 3 at the origin, its child (+4) = node 7;
//  - node 7 (0x80084C34): node_init kind 3 at (0, 0, 126), model 25 bound, on the draw list, matrix (+28) =
//    rotate(0, 0, 0) x itself (mtx_mul_obj), record hidden (flag 0x80) and record f32 +36 = 20.0; its next sibling
//    (+8) = node 8, its parent = node 6;
//  - node 8 (0x80084D10): the same with rotate(0, 0, 180) (the second half turned round), record hidden, +36 = 20.0;
//  - the hinge stopped and unfolded (0x80089034 = 0, 0x80089037 = 0), node 8's next = 0 and parent = node 6;
//  - object 6's model record (0x800A9FB8): +0 = 0, +2 / +3 = -1, +0x10..+0x1C = 0, +4..+0xC = 0.0, +1 (probe count)
//    = u8 0x80052909; its debris pick 0x8008826E = 0;
//  - the ladder-match prop: scenery_object(0x80088FF8, files 0x80052CAC, palettes 0x80052CB0, 1 part; file 3,
//    palette 4) into 0x8008902C, node 0x80088F18 kind 3 at the origin with it bound, on the draw list, record f32
//    +36 = 70.0 and hidden (objects_draw shows it in ladder matches).
void weapon_models_build() {
    mem_w32(A_MODEL25_DL, scenery_object(A_MODEL25_PARTS, 0x80052C7C, 0x80052C84, 4));
    node_init(A_NODE6, 3, 0.0f, 0.0f, 0.0f);
    mem_w32(A_NODE6 + 4, A_NODE7);

    f32 rot[16], m[16], out[16];
    mtx_rotate_joint(rot, 0.0f, 0.0f, 0.0f);
    node_init(A_NODE7, 3, 0.0f, 0.0f, 126.0f);
    node_bind_model_ex(A_NODE7, A_MODEL25_PARTS, mem_u32(A_MODEL25_DL), 0);
    draw_list_add_unique(A_NODE7);
    mtx_load(A_NODE7 + 28, m);
    mtx_mul_obj(rot, m, out);  // in place at node +28 in the original
    mtx_store(A_NODE7 + 28, out);
    rec_hide(A_NODE7);
    mem_wf32(mem_u32(A_NODE7 + 20) + 36, 20.0f);
    mem_w32(A_NODE7 + 8, A_NODE8);
    mem_w32(A_NODE7 + 0, A_NODE6);

    mtx_rotate_joint(rot, 0.0f, 0.0f, 180.0f);
    node_init(A_NODE8, 3, 0.0f, 0.0f, 126.0f);
    node_bind_model_ex(A_NODE8, A_MODEL25_PARTS, mem_u32(A_MODEL25_DL), 0);
    draw_list_add_unique(A_NODE8);
    mtx_load(A_NODE8 + 28, m);
    mtx_mul_obj(rot, m, out);
    mtx_store(A_NODE8 + 28, out);
    rec_hide(A_NODE8);
    mem_wf32(mem_u32(A_NODE8 + 20) + 36, 20.0f);

    const u8 probes = mem_u8(0x80052909);
    const u32 r6 = A_OBJ_MODELS + OBJ_MODEL_SIZE * 6;  // 0x800A9FB8
    mem_w16(A_HINGE_FOLD, 0);
    mem_w8(A_HINGE_ON, 0);
    mem_w32(A_NODE8 + 8, 0);
    mem_w32(A_NODE8 + 0, A_NODE6);
    mem_w8(r6 + 0x0, 0);
    mem_w8(r6 + 0x3, 0xFF);
    mem_w8(r6 + 0x2, 0xFF);
    mem_w32(r6 + 0x1C, 0);
    mem_w32(r6 + 0x10, 0);
    mem_w32(r6 + 0x14, 0);
    mem_w32(r6 + 0x18, 0);
    mem_wf32(r6 + 0x4, 0.0f);
    mem_wf32(r6 + 0x8, 0.0f);
    mem_wf32(r6 + 0xC, 0.0f);
    mem_w8(A_OBJ_DEBRIS + 6, 0);
    mem_w8(r6 + 0x1, probes);

    mem_w32(A_LM_DL, scenery_object(A_LM_PARTS, 0x80052CAC, 0x80052CB0, 1));
    node_init(A_LM_NODE, 3, 0.0f, 0.0f, 0.0f);
    node_bind_model_ex(A_LM_NODE, A_LM_PARTS, mem_u32(A_LM_DL), 0);
    draw_list_add_unique(A_LM_NODE);
    mem_wf32(mem_u32(A_LM_NODE + 20) + 36, 70.0f);
    rec_hide(A_LM_NODE);
}

// N64 0x80025B4C: frees what weapon_models_build loaded (match end, nm_match.cpp): model 25 (0x80085510, 4 parts,
// slot 0x80084E54) and the ladder-match prop (0x80088FF8, 1 part, slot 0x8008902C), each slot zeroed after.
void weapon_models_free() {
    scenery_object_free(A_MODEL25_PARTS, mem_u32(A_MODEL25_DL), 4);
    mem_w32(A_MODEL25_DL, 0);
    scenery_object_free(A_LM_PARTS, mem_u32(A_LM_DL), 1);
    mem_w32(A_LM_DL, 0);
}

// N64 0x80025BA8: rebuilds the weapon-off mask 0x8009FDEA (weapon_type_allowed) from the options: for i = 0..30
// the overlay's 0x800D9AB0(5, i, 0) gives 2 (entry skipped, no bit), 0 (the next bit set: that weapon switched off)
// or anything else (the next bit left clear). Bits count only the entries that are not 2.
void weapon_off_mask_build() {
    s32 bit = 0;
    mem_w16(A_WEAPON_OFF, 0);
    for (s32 i = 0; i < 31; i++) {
        const u32 r = ovl_800D9AB0(5, (s16)i, 0) & 0xFF;
        if (r == 2)
            continue;
        if (r == 0)
            mem_w16(A_WEAPON_OFF, (u16)(mem_u16(A_WEAPON_OFF) | (1u << (bit & 31))));
        bit++;
    }
}

// N64 0x80025C98: hangs q node `q` (0x80088278 + 220 q, model 22) from wrestler `slot`'s model node 3, with the
// mesh for the slot's body class and the texture for `kind`; slot -1 (or kind 9 and up) hides it. What it shows is
// not known: a per-body-class mesh with 9 texture variants on body node 3 fits a title belt (a guess).
//  - hide: record flag 0x80 set, node parent (+0) = 0, 0x8008826F[2q] = -1;
//  - show: flag cleared, record f32 +36 = -12.0, parent = 0x80091F54 + 6160 slot (the slot's model node 3); then the
//    q mesh / texture are rebuilt: mesh_free, tex_file_free, gfx_pool_reset, mesh_load(file 0x80052D00[body class]),
//    tex_file_load(0x80052CEC[kind] + 1, 0x80052CEC[kind]), vtx_ring_draw(ring q, node, mesh, tex);
//    0x8008826F[2q] = slot, 0x80088270[2q] = 3 (objects_draw copies that model node's draw byte each frame).
void body_prop_set(s16 q, s16 slot, u16 kind) {
    const u32 node = A_Q_NODES + NODE_SIZE * (u32)(s32)q;
    if (kind >= 9)
        slot = -1;
    if (slot == -1) {
        rec_hide(node);
        mem_w32(node + 0, 0);
        mem_w8(A_Q_SLOT + 2 * (u32)(s32)q, 0xFF);
        return;
    }
    rec_show(node);
    mem_w32(node + 0, A_MODEL_NODES + 3 * NODE_SIZE + MODEL_STRIDE * (u32)(s32)slot);  // 0x80091F54 + 6160 slot
    mem_wf32(mem_u32(node + 20) + 36, -12.0f);
    const s16 cls = model_body_class(slot);
    const u16 mesh_file = mem_u16(A_Q_MESH_FILE + 2 * (u32)(s32)cls);
    const u16 pal_file = mem_u16(A_Q_TEX_FILE + 2 * (u32)(s32)(s16)kind);
    const u32 mesh = A_Q_MESHES + 16 * (u32)(s32)q;
    mesh_free(mesh);
    const u32 tex = A_Q_TEXES + 20 * (u32)(s32)q;
    tex_file_free(tex);
    const u32 pool = A_Q_POOLS + 16 * (u32)(s32)q;
    gfx_pool_reset(pool);
    mesh_load(mesh, pool, (u16)(s16)mesh_file);
    tex_file_load(tex, (u16)(s16)(pal_file + 1), (u16)(s16)pal_file);
    vtx_ring_draw(A_Q_RINGS + 36 * (u32)(s32)q, node, mesh, tex);
    mem_w8(A_Q_SLOT + 2 * (u32)(s32)q, (u8)slot);
    mem_w8(A_Q_NODEIX + 2 * (u32)(s32)q, 3);
}

// N64 0x80025EA4: shows (v != -1: record flag 0x80 cleared) or hides (v -1: flag set) billboard node `slot`
// (0x80088748 + 220 slot) when v differs from 0x80088F11[2 slot], then stores v there.
void anim_quad_show(s16 slot, s16 v) {
    const u32 st = A_R_SHOWN + 2 * (u32)(s32)slot;
    if (v == mem_s8(st))
        return;
    const u32 node = A_R_NODES + NODE_SIZE * (u32)(s32)slot;
    if (v == -1)
        rec_hide(node);
    else
        rec_show(node);
    mem_w8(st, (u8)v);
}

// N64 0x80025F40: the objects' part of each draw (nm_match.cpp, after the tick). The camera eye is fetched first
// (camera_eye_get); note the original keeps it in the same stack words it later uses for an object's position, so
// after an unheld object (below) the eye is that object's origin for the rest of the loop.
//  1. Objects 0-6 whose model record (0x800A9C70 + 140 i) is posed (+3, the type, not -1), node 0x80084630 + 220 i:
//     - type under 31: matrix (+28) = rotate_joint(+0x10, +0x14, +0x18 in 4096ths, x 0.087890625 in double) x
//       rotate_y(+0x1C); type 31 and up (a move's effect sprite): object_fx_draw(i), then the matrix lined up with
//       the vector eye -> origin (func_80034B50, angle 0);
//     - translation = the record's place (+4 / +8 / +0xC); object 6 runs ladder_hinge_update while 0x80089037 is
//       set; node_tree_update;
//     - if still posed (+3 re-read: object_fx_draw can end it) and +1 probes: probe p = node world (+92) x the s8
//       offsets 0x80052914 / 0x800529E4 / 0x80052AB4 [8 type + p] into +0x2C + 12 p; then the origin into +0x20;
//     - the node's draw byte (+24): held (+2, the holder, >= 0): the holder's model node 17 byte (0x80092B74 +
//       6160 holder). Loose: 4 in a non-ring arena (0x800A8968 >= 10) or when high (y >= 90) inside |x|, |z| < 230;
//       else the quadrant q (2 when x + z < 0, | 1 when x - z < 0): when high and camera_distance_lod(x, z),
//       barrier_side_get(q) ? 2 : 1, else the low byte of barrier_side_get(q). Object 6 copies it to nodes 7 and 8.
//  2. The four q nodes (body_prop_set) with a slot: draw byte = the slot's model node (0x80088270) byte, then
//     node_tree_update.
//  3. The four billboard nodes, eye fetched again: anim_quad_show(slot, 0 while anim_slot_anim(slot) is 17414, else
//     -1); shown ones take the slot's draw byte (0x80091DB4 + 6160 slot, model node 1), list 0x80088AD0 or +512 by
//     bit 1 of the frame count (node_set_vtx_dl, 4 vertices at 0x80088ED0), the matrix lined up with eye -> joint 1's
//     point (models[slot].joint[0].pt_a_world, x un-mirrored) and placed there; node_tree_update; count + 1.
//  4. In a ladder match (g_match_type 0x100000) the prop node 0x80088F18: with the ring scenery shown
//     (arena_scenery_shown) matrix = scale(1.25, 1, 1.25) placed at object 3's (x, 90, z) and shown, else hidden;
//     node_tree_update.
void objects_draw() {
    f32 ex, ey, ez;  // sp 160 / 164 / 168
    camera_eye_get(&ex, &ey, &ez);
    const f64 k = 0.087890625;  // 0x80055E58: 360 / 4096

    for (u32 i = 0; i < 7; i++) {
        const u32 r = A_OBJ_MODELS + OBJ_MODEL_SIZE * i;
        const u32 node = A_OBJ_NODES + NODE_SIZE * i;
        s32 type = mem_s8(r + 3);
        if (type == -1)
            continue;
        f32 m[16];
        if (type < 31) {
            f32 rot[16], yaw[16];
            mtx_rotate_joint(rot, (f32)((f64)mem_s32(r + 0x10) * k), (f32)((f64)mem_s32(r + 0x14) * k),
                             (f32)((f64)mem_s32(r + 0x18) * k));
            mtx_rotate_y(yaw, (f32)((f64)mem_s32(r + 0x1C) * k));
            mtx_mul(rot, yaw, m);
        } else {
            object_fx_draw((s16)i);
            func_80034B50(m, 0.0f, mem_f32(r + 4) - ex, mem_f32(r + 8) - ey, mem_f32(r + 0xC) - ez);
        }
        mtx_set_translation(m, mem_f32(r + 4), mem_f32(r + 8), mem_f32(r + 0xC));
        mtx_store(node + 28, m);  // both callees fill all 16 words of node +28 in the original
        if (i == 6 && mem_u8(A_HINGE_ON) != 0)
            ladder_hinge_update();
        node_tree_update(node);

        f32 world[16];
        if (mem_s8(r + 3) != -1 && mem_s8(r + 1) != 0) {
            mtx_load(node + 92, world);
            u32 p = 0;
            do {
                const u32 t = 8u * (u32)(s32)mem_s8(r + 3) + p;
                const u32 out = r + 0x2C + 12 * p;
                f32 x, y, z;
                mtx_mul_point(world, (f32)(s32)mem_s8(A_PROBE_X + t), (f32)(s32)mem_s8(A_PROBE_Y + t),
                              (f32)(s32)mem_s8(A_PROBE_Z + t), &x, &y, &z);
                mem_wf32(out + 0, x);
                mem_wf32(out + 4, y);
                mem_wf32(out + 8, z);
                p++;
            } while (p < (u32)(s32)mem_s8(r + 1));  // sltu against the sign-extended count
        }
        mtx_load(node + 92, world);
        {
            f32 x, y, z;
            mtx_mul_point(world, 0.0f, 0.0f, 0.0f, &x, &y, &z);
            mem_wf32(r + 0x20, x);
            mem_wf32(r + 0x24, y);
            mem_wf32(r + 0x28, z);
        }

        const s32 holder = mem_s8(r + 2);
        if (holder >= 0) {
            // 0x80092B74 = model nodes + 17 * 220 + 24: the holder's node 17 (the hand) draw byte.
            mem_w8(node + 24, mem_u8(A_MODEL_NODES + 17 * NODE_SIZE + 24 + MODEL_STRIDE * (u32)holder));
        } else {
            // The original stores the origin over the eye's stack words (sp 160 / 164 / 168).
            ex = mem_f32(r + 0x20);
            ey = mem_f32(r + 0x24);
            ez = mem_f32(r + 0x28);
            u8 v;
            bool four = false;
            if (mem_s16(A_ARENA_MAIN) >= 10) {
                four = true;
            } else if (90.0 <= (f64)ey) {  // 0x80055E60
                if (absf_b(ex) < 230.0f && absf_b(ez) < 230.0f)
                    four = true;
            }
            if (four) {
                v = 4;
            } else {
                s16 q = 0;
                if ((f64)(ex + ez) < 0.0)
                    q = 2;
                if ((f64)(ex - ez) < 0.0)
                    q = (s16)(q | 1);
                if (90.0 <= (f64)ey && (s16)camera_distance_lod(ex, ez) != 0)  // 0x80055E68
                    v = (barrier_side_get(q) != 0) ? 2 : 1;
                else
                    v = (u8)barrier_side_get(q);
            }
            mem_w8(node + 24, v);
        }
        if (i == 6) {
            mem_w8(node + 244, mem_u8(node + 24));  // node 7 +24
            mem_w8(node + 464, mem_u8(node + 24));  // node 8 +24
        }
    }

    for (u32 i = 0; i < 4; i++) {
        const s32 slot = mem_s8(A_Q_SLOT + 2 * i);
        if (slot == -1)
            continue;
        const u32 node = A_Q_NODES + NODE_SIZE * i;
        const s32 nix = mem_s8(A_Q_NODEIX + 2 * i);
        mem_w8(node + 24, mem_u8(A_MODEL_NODES + 24 + NODE_SIZE * (u32)nix + MODEL_STRIDE * (u32)slot));  // 0x80091CD8
        node_tree_update(node);
    }

    camera_eye_get(&ex, &ey, &ez);
    for (u32 i = 0; i < 4; i++) {
        const s16 slot = (s16)i;
        anim_quad_show(slot, (anim_slot_anim(slot) == 17414) ? 0 : -1);
        if (mem_s8(A_R_SHOWN + 2 * i) == -1)
            continue;
        const u32 node = A_R_NODES + NODE_SIZE * i;
        // 0x80091DB4 = model nodes + 220 + 24: the slot's model node 1 draw byte.
        mem_w8(node + 24, mem_u8(A_MODEL_NODES + NODE_SIZE + 24 + MODEL_STRIDE * i));
        node_set_vtx_dl(node, A_R_VTX, A_R_DL + (((u32)mem_u8(A_R_COUNT + 2 * i) << 8) & 0x200), 4);
        const u32 jp = A_JOINT1_PTA + JOINT_STRIDE * i;
        f32 m[16];
        func_80034B50(m, 0.0f, -mem_f32(jp + 0) - ex, mem_f32(jp + 4) - ey, mem_f32(jp + 8) - ez);
        mtx_set_translation(m, -mem_f32(jp + 0), mem_f32(jp + 4), mem_f32(jp + 8));
        mtx_store(node + 28, m);
        node_tree_update(node);
        mem_w8(A_R_COUNT + 2 * i, (u8)(mem_u8(A_R_COUNT + 2 * i) + 1));
    }

    if ((g_match_type & 0x100000) != 0) {
        if ((s16)arena_scenery_shown() != 0) {
            f32 m[16];
            mtx_scale(m, 1.25f, 1.0f, 1.25f);
            const u32 r3 = A_OBJ_MODELS + OBJ_MODEL_SIZE * 3;  // object_models + 0x1A8 / + 0x1B0
            mtx_set_translation(m, mem_f32(r3 + 4), 90.0f, mem_f32(r3 + 0xC));
            mtx_store(A_LM_NODE + 28, m);
            rec_show(A_LM_NODE);
        } else {
            rec_hide(A_LM_NODE);
        }
        node_tree_update(A_LM_NODE);
    }
}

// N64 0x800266D0: a bit stream over `size` bytes at `buf`, at bit 0 of byte 0.
void bitstream_init(BitStream *bs, u32 buf, u8 size) {
    bs->buf = buf;
    bs->size = size;
    bs->byte = 0;
    bs->bit = 0;
}

// N64 0x800266E4: ORs the low `n` bits of `value` in at the stream's position, least significant bit first (the
// target bits are assumed clear), and advances. -1 (nothing written) when the (bit + n + 7) / 8 bytes touched would
// pass `size`. Returns (size - byte) * 8 + 8 - bit after the write (also for n 0, which writes nothing).
s32 bitstream_write(BitStream *bs, u32 value, s32 n) {
    if (n != 0) {
        const u32 bit = bs->bit;
        const u32 byte = bs->byte;
        const u32 nbytes = (bit + (u32)n + 7) >> 3;
        if ((u32)bs->size < byte + nbytes)
            return -1;
        u32 v = value << (bit & 31);
        u32 p = bs->buf + byte;
        for (u32 i = 0; i < nbytes; i++) {
            mem_w8(p, (u8)(mem_u8(p) | v));
            v >>= 8;
            p++;
        }
        bs->byte = (u16)(bs->byte + ((bs->bit + (u32)n) >> 3));
        bs->bit = (u8)((bs->bit + (u32)n) & 7);
    }
    return (s32)(((u32)bs->size - (u32)bs->byte) * 8 + 8 - (u32)bs->bit);
}

// N64 0x80026798: reads `n` bits least significant first and advances (no bounds check); 0 for n 0. The bytes are
// gathered little-endian into a word with the MIPS shift semantics (shift amounts mod 32, so a fifth byte ORs into
// the bottom), shifted down by the bit position and masked to n bits (~(-1 << n), so n 32 masks to 0).
u32 bitstream_read(BitStream *bs, s32 n) {
    u32 acc = 0;
    if (n == 0)
        return acc;
    u32 p = bs->buf + bs->byte;
    const u32 nbytes = ((u32)bs->bit + (u32)n + 7) >> 3;
    for (u32 i = 0; i < nbytes; i++) {
        acc |= (u32)mem_u8(p) << ((i * 8) & 31);
        p++;
    }
    const u32 bit = bs->bit;
    const u32 mask = ~(0xFFFFFFFFu << ((u32)n & 31));
    acc = (acc >> (bit & 31)) & mask;
    bs->bit = (u8)((bit + (u32)n) & 7);
    bs->byte = (u16)(bs->byte + ((bit + (u32)n) >> 3));
    return acc;
}

// N64 0x80026830: creates the game thread (OSThread 0x80089040, id 6, entry game_thread 0x80026888 with `arg`, stack
// 0x8008D1F0, priority 8) and starts it (from boot_main, nm_main_boot).
void game_thread_start(u32 arg) {
    osCreateThread(A_THREAD, 6, A_GAME_THREAD, arg, A_THREAD_STACK, 8);
    osStartThread(A_THREAD);
}

// N64 0x80026888: the game thread. Sets up graphics (gfx_thread_init), audio, the pads and the file table, clears the
// flags 0x800A10B0 and the context 0x80097FD8, then loops for ever over the overlays (descriptors at 0x80052DA0,
// 9 words: the overlay_load arguments; each overlay_entry runs the code at 0x800D9960 until it returns):
//  - overlay_load(base, ROM 0x57310 at 0x800D9960);
//  - flags bit 0x1 clear: context 3, load and enter 0x80052DC4 (ROM 0x81210 at 0x80106760);
//  - flags bit 0x8 clear: context 0, load and enter 0x80052DE8 (ROM 0xAE390 at 0x80106760);
//  - flags bit 0x40 set: context 2, load and enter 0x80052E30 (ROM 0xFD250 at 0x80106760);
//  - flags bit 0x2 clear: context 1, audio_voices_set(3, 0), gfx_sync_reset, dma_chunk_set(1), load and enter
//    0x80052E0C (ROM 0x144BE0 at 0x800D9960, over the base).
// Which context is the match is not settled here (nm_main_object_models has 3; the match overlay's code, 0x80140694 etc., lies
// in 0x80052DE8's text range 0x80106760-0x80147EE0).
void game_thread(u32 arg) {
    (void)arg;
    gfx_thread_init();  // the original passes a0 = 480; gfx_thread_init does not read it
    audio_init();
    pads_init();
    file_table_init();
    mem_w32(A_GAME_FLAGS, 0);
    mem_w8(A_CONTEXT, 0);
    for (;;) {
        ovl_load(A_OVL_BASE);
        if ((mem_u32(A_GAME_FLAGS) & 0x1) == 0) {
            mem_w8(A_CONTEXT, 3);
            ovl_load(A_OVL_CTX3);
            ovl_enter(A_OVL_CTX3);
        }
        if ((mem_u32(A_GAME_FLAGS) & 0x8) == 0) {
            mem_w8(A_CONTEXT, 0);
            ovl_load(A_OVL_CTX0);
            ovl_enter(A_OVL_CTX0);
        }
        if ((mem_u32(A_GAME_FLAGS) & 0x40) != 0) {
            mem_w8(A_CONTEXT, 2);
            ovl_load(A_OVL_CTX2);
            ovl_enter(A_OVL_CTX2);
        }
        if ((mem_u32(A_GAME_FLAGS) & 0x2) != 0)
            continue;
        mem_w8(A_CONTEXT, 1);
        audio_voices_set(3, 0);
        gfx_sync_reset();
        dma_chunk_set(1);
        ovl_load(A_OVL_CTX1);
        ovl_enter(A_OVL_CTX1);
    }
}

// N64 0x80026BB4: game_thread's register restore and return (ra, s0-s4, sp + 64), left after its endless loop with
// no way in; IDA split it off as a function. Nothing to do.
void game_thread_epilogue() {}

}  // namespace nm
