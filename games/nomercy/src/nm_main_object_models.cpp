// Main segment 0x80023E9C-0x8002585C: the object models, built and freed with the match's or the menus' scene (the 29
// scenery meshes of the object model table, the objects' render nodes and model records, the effect sprite's 26
// textures and its quad, the four title belts' rings / meshes / textures / nodes and the billboard
// nodes), and the ladder's hinge.
#include "nm_main_object_models.h"
#include "nm_libultra.h"
#include "nm_main_anim_setup.h"
#include "nm_main_boot.h"
#include "nm_main_mesh_tex.h"
#include "nm_main_object_fx.h"
#include "nm_main_texdl.h"

namespace nm {

namespace {

enum : u32 {
    A_CONTEXT = 0x80097FD8,       // u8: the game's context; 1 in a match, 3 in ovl_b (story, entrances), 0 / 2 with ovl_c / ovl_d
    A_OBJ_NODES = 0x80084630,     // the objects' render nodes, 220 bytes each (7 objects; nodes 7 and 8 follow)
    A_MODEL_DL = 0x80084DF0,      // u32[30]: object model k's display list (scenery_object); 0x80052D24[k] holds
                                  // model k's 52-byte part table (k 25, 0x80085510, is not built here)
    A_FX_VTX = 0x80088158,        // the effect sprite's quad: 4 Vtx (nm_main_object_fx: object_fx_draw)
    A_FX_TEX = 0x80088198,        // 26 texture pairs {u32 image, u32 palette} for the effect sprite's frames
    A_FX_STATE = 0x80085D20,      // u8 per object, 1544 apart: the effect's next buffer (nm_main_object_fx FX_BUF)
    A_OBJ_DEBRIS = 0x80088268,    // s8 per object: the debris model pick (nm_object.cpp)
    A_Q_NODES = 0x80088278,       // 4 render nodes (220 bytes) drawing model 22 (0x80085408)
    A_Q_NODE_B = 0x8008826F,      // s8, 2 apart, one per A_Q_NODES node: the slot wearing it, -1 none (body_prop_set)
    A_RINGS = 0x800885E8,         // 4 vertex rings (36 bytes, vtx_ring_init)
    A_MESHES = 0x80088678,        // 4 meshes (16 bytes, mesh_load of file 28)
    A_TEXES = 0x800886B8,         // 4 textures (20 bytes, tex_file_load of files 40 / 39)
    A_POOLS = 0x80088708,         // 4 display-list pools (16 bytes, 36 Vtx / 22 commands) the meshes come from
    A_R_NODES = 0x80088748,       // 4 render nodes (220 bytes) drawing the small quad below
    A_R_TEX = 0x80088AB8,         // 2 texture pairs (8 bytes): files 4329 / 4328 and 4331 / 4330
    A_R_DL = 0x80088AD0,          // 2 display lists (512 bytes each) drawing them on the quad
    A_R_VTX = 0x80088ED0,         // the small quad: 4 Vtx
    A_R_NODE_B = 0x80088F11,      // s8, 2 apart, one per A_R_NODES node: 0 shown, -1 hidden (anim_quad_show)
    A_HINGE_ANGLE = 0x80089030,   // f32: the ladder's hinge angle in degrees (0 folded - 9.5 open)
    A_HINGE_FOLD = 0x80089034,    // u16: nonzero folds the hinge (towards 0), else it opens (towards 9.5)
    A_HINGE_FRAMES = 0x80089036,  // u8: frames left of the move
    A_HINGE_ON = 0x80089037,      // u8: the hinge is moving (objects_draw calls ladder_hinge_update for object 6)
};

// Object model records (A_OBJ_MODELS 0x800A9C70, 140 bytes; layout in nm_object.cpp).
enum : u32 { OBJ_MODEL_SIZE = 140 };

// One scenery_object call: the part table, the s16 mesh file ids, the u16 palette ids, the part count, and the
// display-list slot the result goes to (A_MODEL_DL + 4 * model).
struct SceneryLoad {
    u32 parts, files, palettes;
    s16 count;
    u32 slot;
};

constexpr u32 dl_slot(u32 model) { return A_MODEL_DL + 4 * model; }

// Models 0-10 and 21 have two mesh sets: with player 2 holding Start in context 1 the second set (each file
// table 4 bytes on) is loaded. File ids (ROM): normal 0x2CB3-0x2CC0 and 0x2CCC, alternative 0x2CD7-0x2CE4 and
// 0x2CE6; palettes are shared.
const SceneryLoad k_models_normal[12] = {
    {0x80084E78, 0x80052B84, 0x80052B8C, 2, dl_slot(0)},  {0x80084EE0, 0x80052B90, 0x80052B98, 2, dl_slot(1)},
    {0x80084F48, 0x80052B9C, 0x80052BA4, 1, dl_slot(2)},  {0x80084F80, 0x80052BA8, 0x80052BB0, 2, dl_slot(3)},
    {0x80084FE8, 0x80052BB4, 0x80052BBC, 1, dl_slot(4)},  {0x80085020, 0x80052BC0, 0x80052BC8, 1, dl_slot(5)},
    {0x80085058, 0x80052BCC, 0x80052BD4, 1, dl_slot(6)},  {0x80085090, 0x80052BD8, 0x80052BE0, 1, dl_slot(7)},
    {0x800850C8, 0x80052BE4, 0x80052BEC, 1, dl_slot(8)},  {0x80085100, 0x80052BF0, 0x80052BF8, 1, dl_slot(9)},
    {0x80085138, 0x80052BFC, 0x80052C04, 1, dl_slot(10)}, {0x80085398, 0x80052C58, 0x80052C60, 1, dl_slot(21)},
};
const SceneryLoad k_models_alt[12] = {
    {0x80084E78, 0x80052B88, 0x80052B8C, 2, dl_slot(0)},  {0x80084EE0, 0x80052B94, 0x80052B98, 2, dl_slot(1)},
    {0x80084F48, 0x80052BA0, 0x80052BA4, 1, dl_slot(2)},  {0x80084F80, 0x80052BAC, 0x80052BB0, 2, dl_slot(3)},
    {0x80084FE8, 0x80052BB8, 0x80052BBC, 1, dl_slot(4)},  {0x80085020, 0x80052BC4, 0x80052BC8, 1, dl_slot(5)},
    {0x80085058, 0x80052BD0, 0x80052BD4, 1, dl_slot(6)},  {0x80085090, 0x80052BDC, 0x80052BE0, 1, dl_slot(7)},
    {0x800850C8, 0x80052BE8, 0x80052BEC, 1, dl_slot(8)},  {0x80085100, 0x80052BF4, 0x80052BF8, 1, dl_slot(9)},
    {0x80085138, 0x80052C00, 0x80052C04, 1, dl_slot(10)}, {0x80085398, 0x80052C5C, 0x80052C60, 1, dl_slot(21)},
};
// Then always, in this order.
const SceneryLoad k_models_common[13] = {
    {0x80085170, 0x80052C08, 0x80052C0C, 1, dl_slot(11)}, {0x800851A8, 0x80052C10, 0x80052C14, 2, dl_slot(12)},
    {0x80085210, 0x80052C18, 0x80052C1C, 1, dl_slot(13)}, {0x80085280, 0x80052C28, 0x80052C2C, 1, dl_slot(15)},
    {0x800852B8, 0x80052C30, 0x80052C34, 1, dl_slot(16)}, {0x800852F0, 0x80052C38, 0x80052C3C, 1, dl_slot(17)},
    {0x80085328, 0x80052C40, 0x80052C44, 1, dl_slot(18)}, {0x800853D0, 0x80052C48, 0x80052C4C, 1, dl_slot(19)},
    {0x80085360, 0x80052C50, 0x80052C54, 1, dl_slot(20)}, {0x80085248, 0x80052C20, 0x80052C24, 1, dl_slot(14)},
    {0x80085408, 0x80052C64, 0x80052C68, 1, dl_slot(22)}, {0x800854A8, 0x80052C74, 0x80052C78, 2, dl_slot(24)},
    {0x80085440, 0x80052C6C, 0x80052C70, 2, dl_slot(23)},
};
// Then in contexts 2 and 3 (not in a match, which is context 1).
const SceneryLoad k_models_ctx23[4] = {
    {0x800855E0, 0x80052C8C, 0x80052C90, 1, dl_slot(26)}, {0x80085618, 0x80052C94, 0x80052C98, 2, dl_slot(27)},
    {0x80085680, 0x80052C9C, 0x80052CA0, 1, dl_slot(28)}, {0x800856B8, 0x80052CA4, 0x80052CA8, 2, dl_slot(29)},
};

void load_models(const SceneryLoad *t, u32 n) {
    for (u32 i = 0; i < n; i++)
        mem_w32(t[i].slot, scenery_object(t[i].parts, t[i].files, t[i].palettes, t[i].count));
}

// One scenery_object_free call (arena_props_free): part table, display-list slot (read, then zeroed), count.
struct SceneryFree {
    u32 parts, slot;
    s16 count;
};
const SceneryFree k_free_main[25] = {
    {0x80084E78, dl_slot(0), 2},  {0x80084EE0, dl_slot(1), 2},  {0x80084F48, dl_slot(2), 1},
    {0x80084F80, dl_slot(3), 2},  {0x80084FE8, dl_slot(4), 1},  {0x80085020, dl_slot(5), 1},
    {0x80085058, dl_slot(6), 1},  {0x80085090, dl_slot(7), 1},  {0x800850C8, dl_slot(8), 1},
    {0x80085100, dl_slot(9), 1},  {0x80085138, dl_slot(10), 1}, {0x80085210, dl_slot(13), 1},
    {0x80085170, dl_slot(11), 1}, {0x800851A8, dl_slot(12), 2}, {0x80085248, dl_slot(14), 1},
    {0x80085280, dl_slot(15), 1}, {0x800852B8, dl_slot(16), 1}, {0x800852F0, dl_slot(17), 1},
    {0x80085328, dl_slot(18), 1}, {0x800853D0, dl_slot(19), 1}, {0x80085360, dl_slot(20), 1},
    {0x80085398, dl_slot(21), 1}, {0x80085408, dl_slot(22), 1}, {0x80085440, dl_slot(23), 2},
    {0x800854A8, dl_slot(24), 2},
};
const SceneryFree k_free_ctx23[4] = {
    {0x800855E0, dl_slot(26), 1}, {0x80085618, dl_slot(27), 2},
    {0x80085680, dl_slot(28), 1}, {0x800856B8, dl_slot(29), 2},
};

void free_models(const SceneryFree *t, u32 n) {
    for (u32 i = 0; i < n; i++) {
        scenery_object_free(t[i].parts, mem_u32(t[i].slot), t[i].count);
        mem_w32(t[i].slot, 0);
    }
}

// Sets the display record's flag 0x80 (record word +0) of a node just added to the draw list.
inline void node_rec_flag80(u32 node) {
    const u32 rec = mem_u32(node + 20);
    mem_w32(rec, mem_u32(rec) | 0x80);
}

}  // namespace

// N64 0x80023E9C: builds the object models (called by match_setup and, outside the match, ovla_scene_build). In order:
//  - the scenery meshes (scenery_object; display lists to 0x80084DF0[model]): models 0-10 and 21, from the
//    alternative mesh files when player 2 holds Start (g_pads[1].held 0x1000) in context 1 (0x80097FD8); then
//    models 11-20, 22-24; in contexts 2 / 3 also models 26-29;
//  - the effect sprite's quad at 0x80088158: 80 x 80 (x, y -40..40), s 16..1007, t 1008..15 (10.5: a 32 x 32
//    texture), colour (0, 0, 0, 255);
//  - its 26 frames into 0x80088198 (tex_pair_load): texture files 4271 + i with palettes 4258 + i for i < 12,
//    palette 4270 for the rest; each palette is turned into IA16 from its green channel (tlut_channel_to_ia16 1);
//  - objects 0-6: render nodes 0x80084630 + 220 i (except object 6, the ladder slot, whose node is built elsewhere)
//    drawing model 0 (kind 3 at the origin, added to the draw list, record flag 0x80); each object's model record
//    cleared (+0 0, +2 / +3 -1, +4..+0xC and +0x10..+0x18 and +0x20..+0x28 0), its effect state 0x80085D20 + 1544 i
//    and its debris pick 0x80088268 + i zeroed. (The node limit is 30 in context 3 and 6 otherwise; with object 6
//    skipped both give objects 0-5.)
//  - four vertex rings 0x800885E8; four pools 0x80088708 (36 Vtx / 22 commands) and from each a mesh 0x80088678 of
//    file 28; four textures 0x800886B8 (files 40 / 39);
//  - four nodes 0x80088278 drawing model 22 (record flag 0x80), each with s8 0x8008826F + 2 i = -1;
//  - a 56 x 52 quad at 0x80088ED0 (x -28..28, y -26..26, s / t 7..487: 16 x 16), two texture pairs at 0x80088AB8
//    (files 4329 / 4328, 4331 / 4330) and their display lists at 0x80088AD0 / 0x80088CD0 drawing it;
//  - four nodes 0x80088748 drawing that quad with the first list (record flag 0x80, record f32 +36 = -2000.0),
//    each with s8 0x80088F11 + 2 i = -1.
// The rings, pools, meshes, textures and model-22 nodes are body_prop_set's (title belts); the last four nodes are
// anim_quad_show's billboards, one per slot (nm_main_objects_draw.cpp).
void arena_props_build() {
    // 0x80023ED4: beq on held & 0x1000, then context == 1 (the li v0, 1 in the delay slot is the compare value).
    if ((g_pads[1].held & 0x1000) != 0 && mem_u8(A_CONTEXT) == 1)
        load_models(k_models_alt, 12);
    else
        load_models(k_models_normal, 12);
    load_models(k_models_common, 13);
    // 0x800244A4: (context - 2) < 2, unsigned.
    if ((u32)(mem_u8(A_CONTEXT) - 2) < 2)
        load_models(k_models_ctx23, 4);

    // The effect sprite's quad.
    vtx_set_xy(A_FX_VTX + 0, -40, -40, 16, 1008, 0, 0, 0, 255);
    vtx_set_xy(A_FX_VTX + 16, 40, -40, 1007, 1008, 0, 0, 0, 255);
    vtx_set_xy(A_FX_VTX + 32, -40, 40, 16, 15, 0, 0, 0, 255);
    vtx_set_xy(A_FX_VTX + 48, 40, 40, 1007, 15, 0, 0, 0, 255);

    // Its 26 frames (file ids built as (0x10AF0000 + i << 16) >> 16, arithmetic).
    for (u32 i = 0; i < 26; i++) {
        const s16 file = (s16)(0x10AF + i);
        const s16 pal = (i < 12) ? (s16)(0x10A2 + i) : (s16)4270;
        tex_pair_load(A_FX_TEX + 8 * i, file, pal);
        tlut_channel_to_ia16(mem_u32(A_FX_TEX + 8 * i + 4), 1);
    }

    // The objects' nodes and records. 0x800246AC: limit = ((context == 3) ? 0x1E : 0) | 6.
    const u32 limit = ((mem_u8(A_CONTEXT) == 3) ? 0x1Eu : 0u) | 6u;
    for (u32 i = 0; i < 7; i++) {
        if (i < limit && i != 6) {
            const u32 node = A_OBJ_NODES + 220 * i;
            node_init(node, 3, 0.0f, 0.0f, 0.0f);
            node_bind_model_ex(node, 0x80084E78, mem_u32(A_MODEL_DL), 0);
            draw_list_add_unique(node);
            node_rec_flag80(node);
        }
        const u32 m = A_OBJ_MODELS + OBJ_MODEL_SIZE * i;
        mem_w8(m + 0x0, 0);
        mem_w8(m + 0x3, 0xFF);
        mem_w8(m + 0x2, 0xFF);
        mem_w32(m + 0x10, 0);
        mem_w32(m + 0x14, 0);
        mem_w32(m + 0x18, 0);
        mem_w32(m + 0x4, 0);
        mem_w32(m + 0x8, 0);
        mem_w32(m + 0xC, 0);
        mem_w32(m + 0x20, 0);
        mem_w32(m + 0x24, 0);
        mem_w32(m + 0x28, 0);
        mem_w8(A_FX_STATE + 1544 * i, 0);
        mem_w8(A_OBJ_DEBRIS + i, 0);
    }

    for (u32 i = 0; i < 4; i++)
        vtx_ring_init(A_RINGS + 36 * i);
    for (u32 i = 0; i < 4; i++) {
        gfx_pool_alloc(A_POOLS + 16 * i, 36, 22);
        mesh_load(A_MESHES + 16 * i, A_POOLS + 16 * i, 28);
    }
    for (u32 i = 0; i < 4; i++)
        tex_file_load(A_TEXES + 20 * i, 40, 39);

    for (u32 i = 0; i < 4; i++) {
        const u32 node = A_Q_NODES + 220 * i;
        node_init(node, 3, 0.0f, 0.0f, 0.0f);
        node_bind_model_ex(node, 0x80085408, mem_u32(dl_slot(22)), 0);
        draw_list_add_unique(node);
        node_rec_flag80(node);
        mem_w8(A_Q_NODE_B + 2 * i, 0xFF);
    }

    // The small quad.
    vtx_set_xy(A_R_VTX + 0, -28, -26, 7, 487, 0, 0, 0, 255);
    vtx_set_xy(A_R_VTX + 16, 28, -26, 487, 487, 0, 0, 0, 255);
    vtx_set_xy(A_R_VTX + 32, -28, 26, 7, 7, 0, 0, 0, 255);
    vtx_set_xy(A_R_VTX + 48, 28, 26, 487, 7, 0, 0, 0, 255);
    tex_pair_load(A_R_TEX, 4329, 4328);
    tex_pair_load(A_R_TEX + 8, 4331, 4330);
    dl_textured_quad(A_R_TEX, A_R_DL, A_R_VTX);
    dl_textured_quad(A_R_TEX + 8, A_R_DL + 512, A_R_VTX);

    for (u32 i = 0; i < 4; i++) {
        const u32 node = A_R_NODES + 220 * i;
        node_init(node, 3, 0.0f, 0.0f, 0.0f);
        node_set_vtx_dl(node, A_R_VTX, A_R_DL, 4);
        draw_list_add_unique(node);
        node_rec_flag80(node);
        mem_wf32(mem_u32(node + 20) + 36, -2000.0f);  // 0xC4FA0000
        mem_w8(A_R_NODE_B + 2 * i, 0xFF);
    }
}

// N64 0x80024AE4: frees what arena_props_build built (called by match_free and ovla_scene_free): the scenery models
// 0-24
// (scenery_object_free, each display-list slot zeroed after; order 0-10, 13, 11, 12, 14-24), models 26-29 in
// contexts 2 / 3 (0x80097FD8), the 26 effect textures 0x80088198 (ptr_pair_free), the four vertex rings
// (vtx_ring_free), the four meshes with their pools (mesh_free, gfx_pool_free), the four textures (tex_file_free) and
// the two texture pairs at 0x80088AB8. The render nodes are left alone.
void arena_props_free() {
    free_models(k_free_main, 25);
    if ((u32)(mem_u8(A_CONTEXT) - 2) < 2)
        free_models(k_free_ctx23, 4);
    for (u32 i = 0; i < 26; i++)
        ptr_pair_free(A_FX_TEX + 8 * i);
    for (u32 i = 0; i < 4; i++)
        vtx_ring_free(A_RINGS + 36 * i);
    for (u32 i = 0; i < 4; i++) {
        mesh_free(A_MESHES + 16 * i);
        gfx_pool_free(A_POOLS + 16 * i);
    }
    for (u32 i = 0; i < 4; i++)
        tex_file_free(A_TEXES + 20 * i);
    ptr_pair_free(A_R_TEX);
    ptr_pair_free(A_R_TEX + 8);
}

// N64 0x800256D8: one frame of the ladder's hinge (objects_draw calls it for object 6 while 0x80089037 is set;
// ladder_camera 0x80025674 starts it). The angle 0x80089030 moves by 1 / frames-left of the way to its target:
// folding (0x80089034 nonzero) angle -= angle / n, else angle += (9.5 - angle) / n (n = u8 0x80089036, as a float).
// Nodes 7 and 8 (0x80084C34, 0x80084D10: right after the 7 object nodes) get their matrices (+28) as
// rotate(angle, 0, 0) x translate(0, 0, 126) and rotate(-angle, 0, 180) x translate(0, 0, 126): two halves
// swinging apart about a hinge 126 up, the second turned round (the step ladder's legs, a guess from the callers).
// Then n -= 1; at 0 the hinge stops (0x80089037 = 0).
void ladder_hinge_update() {
    f32 a = mem_f32(A_HINGE_ANGLE);
    if (mem_u16(A_HINGE_FOLD) != 0) {
        const f32 n = (f32)(s32)mem_u8(A_HINGE_FRAMES);
        mem_wf32(A_HINGE_ANGLE, a - a / n);
    } else {
        const f32 n = (f32)(s32)mem_u8(A_HINGE_FRAMES);
        mem_wf32(A_HINGE_ANGLE, a + (9.5f - a) / n);
    }

    f32 rot[16], tr[16], out[16];
    // Node 7: the original builds the translation in place at node +28 and multiplies into it (mtx_mul_obj goes
    // through a temporary, so the aliasing is harmless); the result is the same 16 words.
    const u32 n7 = A_OBJ_NODES + 220 * 7;  // 0x80084C34
    mtx_rotate_joint(rot, mem_f32(A_HINGE_ANGLE), 0.0f, 0.0f);
    mtx_translate(tr, 0.0f, 0.0f, 126.0f);
    mtx_mul_obj(rot, tr, out);
    for (u32 k = 0; k < 16; k++)
        mem_wf32(n7 + 28 + 4 * k, out[k]);

    const u32 n8 = A_OBJ_NODES + 220 * 8;  // 0x80084D10
    mtx_rotate_joint(rot, -mem_f32(A_HINGE_ANGLE), 0.0f, 180.0f);
    mtx_translate(tr, 0.0f, 0.0f, 126.0f);
    mtx_mul_obj(rot, tr, out);
    for (u32 k = 0; k < 16; k++)
        mem_wf32(n8 + 28 + 4 * k, out[k]);

    const u8 left = (u8)(mem_u8(A_HINGE_FRAMES) - 1);
    mem_w8(A_HINGE_FRAMES, left);
    if (left == 0)
        mem_w8(A_HINGE_ON, 0);
}

}  // namespace nm
