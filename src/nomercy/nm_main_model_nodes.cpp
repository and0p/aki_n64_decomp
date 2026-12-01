// Main segment 0x80015388-0x80016928: a wrestler's 20 limb-shadow nodes (0x80071DA0 + 4400 x slot, part records
// 0x80070D60 + 1040 x slot), the per-slot model loading steps, and the render nodes and part textures built from a
// slot's 624-byte model record (0x800A8980 + 624 x slot; see wrestler_models.md).
// Static port from the asm, not yet run against a recording; nothing calls these yet.
#include "nm_main_model_nodes.h"
#include <cstring>
#include "nm_libultra.h"
#include "nm_main_anim_setup.h"
#include "nm_main_appearance.h"
#include "nm_main_attires.h"
#include "nm_main_boot.h"
#include "nm_main_cam_material.h"
#include "nm_main_gfx_audio.h"
#include "nm_main_hands_sfx.h"
#include "nm_main_mesh_tex.h"
#include "nm_main_model_tex.h"
#include "nm_main_models.h"
#include "nm_main_music.h"
#include "nm_main_textures.h"

namespace nm {

namespace {

enum : u32 {
    A_GFX_BUSY = 0x80047EB0,        // u16 (nm_match.cpp's A_GFX_BUSY, nm_hud_bars.cpp's A_SFX_HOLD)
    A_PART_TEX = 0x80048020,        // s8[25]: >= 0 for the part slots 1-24 whose texture model_load_parts loads (not 21)
    A_SHADOW_KIND = 0x8004804C,     // u8[20]: how limb shadow i finds its far end: 0 none, 1-4 (limb_shadows_place)
    A_SHADOW_NEXT = 0x80048060,     // u8[20]: node i's next sibling is node i + this; [0] is the root's first child
    A_SHADOW_WIDTH = 0x80048074,    // u8[20]: the shadow's width and minimum length (x 1/64)
    A_SHADOW_LEN = 0x80048088,      // f32[20]: length factor per node (1.87, 2.1 on 6 and 13, 1.45 on 7 and 14, ...)
    A_HAND_PARTS = 0x800484E0,      // s8[4]: 17, 18, 9, 10, the parts copied to 0x80076BC0
    A_RAD_TO_DEG = 0x80055C80,      // f64 57.29577951308232
    A_INV_64 = 0x80055C88,          // f64 0.015625
    A_NODE_POOL = 0x80070D20,       // 16 bytes a slot, passed to node_setup_part as the part's +48
    A_MODEL_COSTUME = 0x80070D12,   // s16[4]: each slot's costume (wrestler_model_set_costume)
    A_SHADOWS_BUILT = 0x80076260,   // u8[4]: 1 once models_init has built the slot's limb shadows
    A_ROSTER_NAME = 0x80076264,     // s16[4]: roster_name_id
    A_ROSTER_BANK = 0x8007626C,     // u8[4]: roster_name_bank
    A_MODEL_NAME = 0x80076270,      // s16[4]: each slot's model name (wrestler_model_set_costume)
    A_LOAD_STEP = 0x80076278,       // s8[4]: each slot's model loading step, < 0 loaded (wrestler_model_visible)
    A_HAND_RECS = 0x80076BC0,       // 4 x 16 bytes a slot: copies of parts 17, 18, 9, 10 (+2, +3 bytes, +4 word)
    A_FACE_BUFS = 0x80076CF8,       // u32[4][2]: per slot two 2056-byte face textures (+0 stamped, +4 plain)
    A_MODEL_NODES = 0x80091CC0,     // g_model_nodes: 28 nodes x 220 bytes = 6160 a slot
    A_MODEL_CONTEXT = 0x80097FD8,   // u8: 3 in the match (the face buffers, part 20's override); 1 / 2 elsewhere
    A_PARTS = 0x800A4050,           // part records (52 bytes): 28 a slot, 1456 bytes
    A_800A8970 = 0x800A8970,        // u8: zeroed before profile_byte1 in loading step 1 (meaning unknown)
};
enum : u32 { NODE_SIZE = 220, PART_SIZE = 52, SLOT_NODES = 6160, SLOT_PARTS = 1456 };
// Render-node offsets: +0 parent, +4 first child, +8 next sibling, +20 the display record, +24 flags (0x80 hidden),
// +28 the local matrix. Display-record offsets written here: +16 and +36 (f32; +36 50 on the shadows, -20 on the
// extra parts, -5 / -7 / 7 / -15 on some body parts: a depth / draw offset is a guess), +44 / +46 s16, +48 / +52.
enum : u32 { ND_PARENT = 0, ND_CHILD = 4, ND_NEXT = 8, ND_REC = 20, ND_FLAGS = 24, ND_LOCAL = 28 };
// Part-record offsets: +2 / +3 bytes, +20 the mesh word, +32 the texture, +36 the palette.
enum : u32 { PT_TEX = 32, PT_PAL = 36 };

// The wrestlers' render nodes (0x80091CC0) are host ModelNode records (nm_state.h); other nodes are RAM. The
// ModelNode bytes +12..+27 are not typed and stay big-endian.
ModelNode *host_node(u32 a) {
    if (a < A_MODEL_NODES || a >= A_MODEL_NODES + 4 * SLOT_NODES)
        return nullptr;
    u32 i = (a - A_MODEL_NODES) / NODE_SIZE;
    return &g_model_nodes[i / 28][i % 28];
}

u8 nd_r8(u32 node, u32 off) {
    if (ModelNode *n = host_node(node))
        return n->_unk0c[off - 12];
    return mem_u8(node + off);
}

void nd_w8(u32 node, u32 off, u8 v) {
    if (ModelNode *n = host_node(node))
        n->_unk0c[off - 12] = v;
    else
        mem_w8(node + off, v);
}

u32 nd_r32(u32 node, u32 off) {
    if (ModelNode *n = host_node(node)) {
        if (off == ND_PARENT) return n->parent;
        if (off == ND_CHILD) return n->child;
        if (off == ND_NEXT) return n->next;
        const u8 *p = n->_unk0c + (off - 12);
        return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3];
    }
    return mem_u32(node + off);
}

void nd_w32(u32 node, u32 off, u32 v) {
    if (ModelNode *n = host_node(node)) {
        if (off == ND_PARENT) n->parent = v;
        else if (off == ND_CHILD) n->child = v;
        else if (off == ND_NEXT) n->next = v;
        else {
            u8 *p = n->_unk0c + (off - 12);
            p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v;
        }
    } else {
        mem_w32(node + off, v);
    }
}

// Writes a node's local matrix (+28).
void nd_wlocal(u32 node, const f32 *m) {
    if (ModelNode *n = host_node(node)) {
        std::memcpy(n->local, m, sizeof(n->local));
    } else {
        for (s32 i = 0; i < 16; i++)
            mem_wf32(node + ND_LOCAL + 4u * (u32)i, m[i]);
    }
}

// A float at byte `off` of joint record `rec` (1-22) of a slot's model block (g_models). The bytes +0x30..+0x47
// are untyped (big-endian); the rest are host floats.
enum : u32 { J_U30 = 0x30, J_U38 = 0x38, J_PTA_X = 0x48, J_PTA_Y = 0x4C, J_PTA_Z = 0x50, J_PTAW_X = 0x54,
             J_PTAW_Y = 0x58, J_PTAW_Z = 0x5C, J_PTBW_X = 0x6C, J_PTBW_Z = 0x74 };
f32 jf(s32 slot, s32 rec, u32 off) {
    const u8 *p = (const u8 *)&g_models[slot].joint[rec - 1] + off;
    f32 f;
    if (off >= 0x30 && off < 0x48) {
        u32 v = (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3];
        std::memcpy(&f, &v, 4);
    } else {
        std::memcpy(&f, p, 4);
    }
    return f;
}

}  // namespace

// N64 0x80015388: sets up a slot's 20 limb-shadow nodes (`nodes`, 220 bytes each; models_init passes 0x80071DA0 +
// 4400 x slot) and their part records (`parts`, 52 bytes each; 0x80070D60 + 1040 x slot). A guess that these are
// shadows: one flat quad per limb, translucent (alpha 176), placed on the floor by limb_shadows_place.
//  - node 0 is the root (kind 4 at the origin); its first child is node 0x80048060[0] (2);
//  - nodes 1-19: node_sprite_init, then for A_SHADOW_KIND[i] == 0 hidden (+24 = 0x80); else mesh file 4332 with
//    texture 4333 / palette 4340 (shared), next sibling node i + 0x80048060[i], a primitive-alpha display list
//    (alpha 176) and 50.0 into the display record's +36;
//  - node 19's next sibling cleared (+4188).
void limb_shadows_init(u32 nodes, u32 parts) {
    node_sprite_init(nodes, parts, 4, 0.0f, 0.0f, 0.0f);
    mem_w32(nodes + ND_CHILD, nodes + NODE_SIZE * mem_u8(A_SHADOW_NEXT));
    u32 node = nodes + NODE_SIZE;
    u32 part = parts + PART_SIZE;
    for (u32 i = 1; i < 20; i++, node += NODE_SIZE, part += PART_SIZE) {
        node_sprite_init(node, part, 4, 0.0f, 0.0f, 0.0f);
        if (mem_u8(A_SHADOW_KIND + i) == 0) {
            mem_w8(node + ND_FLAGS, 0x80);
            continue;
        }
        node_setup_part(node, part, 0, 4332, 0, 0, node + NODE_SIZE * mem_u8(A_SHADOW_NEXT + i));
        texture_load_bind_shared(part, 4333, 4340);
        material_dl_build_prim(part, 176);
        mem_wf32(mem_u32(node + ND_REC) + 36, 50.0f);
    }
    mem_w32(nodes + 19 * NODE_SIZE + ND_NEXT, 0);  // +4188
}

// N64 0x800154E0: frees the 20 limb-shadow nodes (0-19): each part's shared texture and palette, then the node and
// its part (wrestler_model_free passes the same blocks as models_init).
void limb_shadows_free(u32 nodes, u32 parts) {
    for (u32 i = 0; i < 20; i++, nodes += NODE_SIZE, parts += PART_SIZE) {
        texture_release_shared(parts);
        node_buffers_free(nodes, parts);
    }
}

// N64 0x80015540: places a slot's limb shadows for this frame (wrestler_model_update(slot, y_a, y_b) passes its two
// floats). For node i = 1-19, joint record i of g_models[slot]:
//  - hidden (+24 |= 0x80) when A_SHADOW_KIND[i] is 0 or the slot's shadows are not built (0x80076260);
//  - the limb's far end (x, z), by kind: 2 joint i's pt_b_world; 4 joint 3's pt_b_world; 1 / 3 a point of joint i
//    (1: (+0x30, pt_a.y, pt_a.z), 3: (pt_a.x, pt_a.y, +0x38)) through model node i's world matrix, x negated;
//  - from pt_a_world (x, z): the angle atan2(dz, dx) in degrees and the length sqrt(dx^2 + dz^2) x A_SHADOW_LEN[i],
//    truncated to a byte, at least A_SHADOW_WIDTH[i];
//  - the height: context 1: y_a, or y_b when camera_distance_lod is 0 and arena_area_lookup finds no floor (0.0);
//    context 2: y_a when camera_distance_lod is non-zero, else y_b; otherwise y_b, or y_a when camera_distance_lod
//    is non-zero and pt_a_world.y >= y_a - 20;
//  - the node copies model node i's +24 flags, and its matrix = scale (length / 64, 1, width / 64) x rotate-y
//    (angle), translated to (-pt_a_world.x, height, pt_a_world.z).
void limb_shadows_place(u32 nodes, s16 slot, f32 y_a, f32 y_b) {
    u32 sh = nodes + NODE_SIZE;                                            // s3
    u32 mn = A_MODEL_NODES + SLOT_NODES * (u32)slot + NODE_SIZE;           // s4: model node i
    // sp152 / sp156: the far end (x, z), overwritten with dx / dz at 0x80015714 / 0x8001571C. A kind outside 1-4
    // skips straight to 0x800156EC and reuses those leftovers (the last placed node's dx / dz; uninitialised on the
    // first, modelled as 0). None occurs: A_SHADOW_KIND holds only 0, 2, 3, 4.
    f32 px = 0.0f, pz = 0.0f;
    for (u32 i = 1; i < 20; i++, mn += NODE_SIZE) {
        u8 kind = mem_u8(A_SHADOW_KIND + i);
        if (kind == 0 || mem_u8(A_SHADOWS_BUILT + (u32)slot) == 0) {
            mem_w8(sh + ND_FLAGS, mem_u8(sh + ND_FLAGS) | 0x80);
            sh += NODE_SIZE;
            continue;
        }
        s32 r = (s32)i;
        if (kind == 2) {
            px = jf(slot, r, J_PTBW_X);
            pz = jf(slot, r, J_PTBW_Z);
        } else if (kind == 4) {
            px = jf(slot, 3, J_PTBW_X);
            pz = jf(slot, 3, J_PTBW_Z);
        } else if (kind == 1 || kind == 3) {
            f32 x, y, z;
            if (kind == 3) {
                x = jf(slot, r, J_PTA_X);
                y = jf(slot, r, J_PTA_Y);
                z = jf(slot, r, J_U38);
            } else {
                x = jf(slot, r, J_U30);
                y = jf(slot, r, J_PTA_Y);
                z = jf(slot, r, J_PTA_Z);
            }
            mtx_mul_point_xz(host_node(mn)->world, x, y, z, &px, &pz);
            px = -px;
        }
        f32 dz = pz - jf(slot, r, J_PTAW_Z);
        f32 dx = px - jf(slot, r, J_PTAW_X);
        pz = dz;  // swc1 f12, 156(sp)
        px = dx;  // swc1 f14, 152(sp) (atan2f's delay slot)
        f32 ang = atan2f_n64(dz, dx);
        f32 sq = dx * dx;
        f32 sum = sq + dz * dz;
        f32 deg = (f32)((f64)ang * mem_f64(A_RAD_TO_DEG));
        f32 len = sqrtf_n64(sum) * mem_f32(A_SHADOW_LEN + 4 * i);
        u32 lenw = (u32)len;  // trunc.w.s with the 2^31 adjustment: a C cast to u32
        u8 width = mem_u8(A_SHADOW_WIDTH + i);
        if ((u8)lenw < width)
            lenw = width;

        f32 y;
        u8 ctx = mem_u8(A_MODEL_CONTEXT);
        if (ctx == 1) {
            y = y_a;
            if ((camera_distance_lod(jf(slot, r, J_PTAW_X), jf(slot, r, J_PTAW_Z)) & 0xFFFF) == 0) {
                if (arena_area_lookup(jf(slot, r, J_PTAW_X), jf(slot, r, J_PTAW_Z), nullptr) == 0.0f)
                    y = y_b;
            }
        } else if (ctx == 2) {
            y = y_b;
            if ((camera_distance_lod(jf(slot, r, J_PTAW_X), jf(slot, r, J_PTAW_Z)) & 0xFFFF) != 0)
                y = y_a;
        } else {
            y = y_b;
            if ((camera_distance_lod(jf(slot, r, J_PTAW_X), jf(slot, r, J_PTAW_Z)) & 0xFFFF) != 0) {
                if (y_a - 20.0f <= jf(slot, r, J_PTAW_Y))
                    y = y_a;
            }
        }

        mem_w8(sh + ND_FLAGS, nd_r8(mn, ND_FLAGS));
        f32 sx = (f32)((f64)(f32)(s32)(u8)lenw * mem_f64(A_INV_64));
        f32 sz = (f32)((f64)(f32)(s32)mem_u8(A_SHADOW_WIDTH + i) * mem_f64(A_INV_64));
        f32 sc[16], rot[16], m[16];
        mtx_scale(sc, sx, 1.0f, sz);
        mtx_rotate_y(rot, deg);
        mtx_mul(sc, rot, m);  // into the node's +28 in the original
        mtx_set_translation(m, -jf(slot, r, J_PTAW_X), y, jf(slot, r, J_PTAW_Z));
        nd_wlocal(sh, m);
        sh += NODE_SIZE;
    }
}

// N64 0x80015B68: one step of each slot's model loading, run while the slot's step (0x80076278 + slot) is >= 0.
// Misnamed: it draws nothing. Each active slot first syncs with the graphics thread (gfx_sync_none), then:
//  0: copies the model name (0x80076270) to roster_name_id (0x80076264) and the costume's low byte (0x80070D12) to
//     roster_name_bank (0x8007626C);
//  1: builds the 63-byte appearance on the stack (appearance_unpack of profile_appearance(name, costume) for
//     name > 0, else appearance_fixed(name, costume, ., 0)), clears its byte 9 (the head wear), zeroes 0x800A8970 and
//     calls wrestler_model_build(slot, appearance, (s16)profile_byte1(name, costume));
//  2 / 3: model_load_parts_slot(slot, 0) / (slot, 1) (the part textures, then the extra parts and the face);
//  then the step advances; any other step becomes -1 (loaded).
void wrestler_models_draw() {
    for (s32 slot = 0; slot < 4; slot++) {
        u32 step = A_LOAD_STEP + (u32)slot;
        if (mem_s8(step) < 0)
            continue;
        gfx_sync_none();
        u8 next;
        switch (mem_s8(step)) {
        case 0:
            mem_w16(A_ROSTER_NAME + 2u * (u32)slot, mem_u16(A_MODEL_NAME + 2u * (u32)slot));
            mem_w8(A_ROSTER_BANK + (u32)slot, (u8)mem_u16(A_MODEL_COSTUME + 2u * (u32)slot));
            next = (u8)(mem_u8(step) + 1);
            break;
        case 1: {
            u8 app[64];  // sp+16: the 63-byte appearance
            s16 name = mem_s16(A_MODEL_NAME + 2u * (u32)slot);
            if (name > 0)
                appearance_unpack(profile_appearance(name, mem_s16(A_MODEL_COSTUME + 2u * (u32)slot)), app);
            else
                appearance_fixed(name, mem_s16(A_MODEL_COSTUME + 2u * (u32)slot), app, 0);
            app[9] = 0;
            mem_w8(A_800A8970, 0);
            s32 b = profile_byte1(mem_s16(A_MODEL_NAME + 2u * (u32)slot), mem_s16(A_MODEL_COSTUME + 2u * (u32)slot));
            wrestler_model_build(slot, app, (s16)b);
            next = (u8)(mem_u8(step) + 1);
            break;
        }
        case 2:
            model_load_parts_slot(slot, 0);
            next = (u8)(mem_u8(step) + 1);
            break;
        case 3:
            model_load_parts_slot(slot, 1);
            next = (u8)(mem_u8(step) + 1);
            break;
        default:
            next = 0xFF;
            break;
        }
        mem_w8(step, next);
    }
}

// N64 0x80015D2C: 0x80047EB0 (u16) = 1 when (u16)a0 is 0, else 0.
void main_80015D2C(s32 a0) {
    if ((a0 & 0xFFFF) == 0)
        mem_w16(A_GFX_BUSY, 1);
    else
        mem_w16(A_GFX_BUSY, 0);
}

// N64 0x80015D54: empties a render node's part: hidden (+24 = 0x80), no parent; when it has a display record
// (+20), that record's +48, +44, +46 and +52 (set by node_setup_part) are cleared.
void node_part_clear(u32 node) {
    u32 rec = nd_r32(node, ND_REC);
    nd_w8(node, ND_FLAGS, 0x80);
    nd_w32(node, ND_PARENT, 0);
    if (rec) {
        mem_w32(nd_r32(node, ND_REC) + 48, 0);
        mem_w16(nd_r32(node, ND_REC) + 44, 0);
        mem_w16(nd_r32(node, ND_REC) + 46, 0);
        mem_w32(nd_r32(node, ND_REC) + 52, 0);
    }
}

// N64 0x80015D8C: builds a slot's render nodes (g_model_nodes[slot], 0x80091CC0 + 6160 x slot) from its model record
// `rec` (mesh u16 at +8 x part) with the part records at 0x800A4050 + 1456 x slot; pool = 0x80070D20 + 16 x slot:
//  - node 0's first child is node 1; parts 1-19 with a mesh: parent node 0, next sibling node i + 1 (node 19 none);
//  - parts 22-24 (the other torso halves): the flags of node 1-3, parent node 1-3, which takes them as first child;
//  - part 20 (face, +160) under node 5 (head) and part 21 (+168, the extra head piece) under node 20, each copying its
//    parent's flags; a missing one is cleared (node_part_clear) and its parent's child zeroed;
//  - nodes 25-27 cleared; then each extra-part id at +602 / +604 / +606 (skipped when 0, or when +596 has 0x80 and
//    the id's extra index (part_code_field(id, 3)) is 0): mesh +200 + 8 x index on node 25 + index, inserted as first
//    child of node part_code_field(id, 0); seamed to nodes (id, 1) / (id, 2) when either is non-zero; record +36 = -20;
//  - the seams: 2 / 23 (3, 1), 6 (7, 8), 13 (14, 15), 11 (12, 9), 16 (19, 17), 1 (14, -), 22 (14, 7), 5 (3, -),
//    3 (5, -) as (first group, second group);
//  - the nudges: display record +16 -= 5 on nodes 12 and 19 (the upper arms); +36 = -5 on 20, 7, 14, 26; 0 on 5;
//    -15 on 21; -7 on 6, 13, 27; 7 on 8, 15;
//  - for parts 17, 18, 9, 10 (0x800484E0): its +2 / +3 bytes and +20 word into 0x80076BC0 + 64 x slot + 16 x k.
void model_nodes_build(u32 rec, s16 slot) {
    u32 nodes = A_MODEL_NODES + SLOT_NODES * (u32)(s32)slot;
    u32 parts = A_PARTS + SLOT_PARTS * (u32)(s32)slot;
    u32 pool = A_NODE_POOL + 16u * (u32)(s32)slot;
    auto N = [nodes](s32 k) { return nodes + NODE_SIZE * (u32)k; };
    auto P = [parts](s32 k) { return parts + PART_SIZE * (u32)k; };

    nd_w32(N(0), ND_CHILD, N(1));
    for (s32 i = 1; i < 20; i++) {
        s16 mesh = mem_s16(rec + 8u * (u32)i);
        if (mesh != 0)
            node_setup_part(N(i), P(i), pool, mesh, N(0), 0, N(i + 1));
    }
    nd_w32(N(19), ND_NEXT, 0);  // +4188
    for (s32 k = 22; k < 25; k++) {
        u32 parent = N(k - 21);
        nd_w8(N(k), ND_FLAGS, nd_r8(parent, ND_FLAGS));
        node_setup_part(N(k), P(k), pool, mem_s16(rec + 8u * (u32)k), parent, 0, 0);
        nd_w32(parent, ND_CHILD, N(k));
    }
    if (mem_s16(rec + 160) != 0) {
        nd_w8(N(20), ND_FLAGS, nd_r8(N(5), ND_FLAGS));
        node_setup_part(N(20), P(20), pool, mem_s16(rec + 160), N(5), 0, 0);
        nd_w32(N(5), ND_CHILD, N(20));
    } else {
        node_part_clear(N(20));
        nd_w32(N(5), ND_CHILD, 0);
    }
    if (mem_s16(rec + 168) != 0) {
        nd_w8(N(21), ND_FLAGS, nd_r8(N(20), ND_FLAGS));
        node_setup_part(N(21), P(21), pool, mem_s16(rec + 168), N(20), 0, 0);
        nd_w32(N(20), ND_CHILD, N(21));
    } else {
        node_part_clear(N(21));
        nd_w32(N(20), ND_CHILD, 0);
    }
    for (s32 k = 0; k < 3; k++)
        node_part_clear(N(25 + k));

    for (u32 k = 0; k < 3; k++) {
        s16 id = mem_s16(rec + 602 + 2 * k);
        if (id == 0)
            continue;
        s32 x = part_code_field(id, 3);
        s32 par = part_code_field(id, 0);
        if ((mem_u8(rec + 596) & 0x80) && (x & 0xFFFF) == 0)
            continue;
        s32 xi = (s16)x;
        u32 node = N(25 + xi);
        u32 part = P(25 + xi);
        u32 parent = N((s16)par);
        node_setup_part(node, part, pool, mem_s16(rec + 200 + 8u * (u32)xi), parent, 0, 0);
        nd_w32(node, ND_NEXT, nd_r32(parent, ND_CHILD));
        nd_w32(parent, ND_CHILD, node);
        if ((part_code_field(id, 1) & 0xFFFF) != 0 || (part_code_field(id, 2) & 0xFFFF) != 0) {
            u32 nb = N((s16)part_code_field(id, 1));
            u32 na = N((s16)part_code_field(id, 2));
            mesh_split_seam(node, part, nb, na);
        }
        mem_wf32(nd_r32(N(25 + xi), ND_REC) + 36, -20.0f);
    }

    mesh_split_seam(N(2), P(2), N(1), N(3));
    mesh_split_seam(N(23), P(23), N(1), N(3));
    mesh_split_seam(N(6), P(6), N(8), N(7));
    mesh_split_seam(N(13), P(13), N(15), N(14));
    mesh_split_seam(N(11), P(11), N(9), N(12));
    mesh_split_seam(N(16), P(16), N(17), N(19));
    mesh_split_seam(N(1), P(1), 0, N(14));
    mesh_split_seam(N(22), P(22), N(7), N(14));
    mesh_split_seam(N(5), P(5), 0, N(3));
    mesh_split_seam(N(3), P(3), 0, N(5));

    u32 r = nd_r32(N(12), ND_REC);
    mem_wf32(r + 16, mem_f32(r + 16) - 5.0f);
    r = nd_r32(N(19), ND_REC);
    mem_wf32(r + 16, mem_f32(r + 16) - 5.0f);
    mem_wf32(nd_r32(N(20), ND_REC) + 36, -5.0f);
    mem_w32(nd_r32(N(5), ND_REC) + 36, 0);
    mem_wf32(nd_r32(N(21), ND_REC) + 36, -15.0f);
    mem_wf32(nd_r32(N(7), ND_REC) + 36, -5.0f);
    mem_wf32(nd_r32(N(14), ND_REC) + 36, -5.0f);
    mem_wf32(nd_r32(N(6), ND_REC) + 36, -7.0f);
    mem_wf32(nd_r32(N(13), ND_REC) + 36, -7.0f);
    mem_wf32(nd_r32(N(8), ND_REC) + 36, 7.0f);
    mem_wf32(nd_r32(N(15), ND_REC) + 36, 7.0f);
    mem_wf32(nd_r32(N(26), ND_REC) + 36, -5.0f);
    mem_wf32(nd_r32(N(27), ND_REC) + 36, -7.0f);

    u32 dst = A_HAND_RECS + 64u * (u32)(s32)slot;
    for (u32 k = 0; k < 4; k++, dst += 16) {
        u32 src = P(mem_s8(A_HAND_PARTS + k));
        mem_w8(dst + 2, mem_u8(src + 2));
        mem_w8(dst + 3, mem_u8(src + 3));
        mem_w32(dst + 4, mem_u32(src + 20));
    }
}

// N64 0x80016464: loads a slot's part textures from its model record `rec` into the part records (0x800A4050 +
// 1456 x slot). Called twice by models_init and as loading steps 2 / 3 (model_load_parts_slot):
//  which 0: for parts 1-24 with A_PART_TEX[i] >= 0 (all but 21): texture +8i+2, palette +8i+4 (part 20 in context 3
//    with +600 set: texture +600); then with a skin tone (+597 > 0) the palette's first 32 bytes are replaced by the
//    tone's (palette + 32 x tone), except for part 20 when +596 has 0x02 (the stock body);
//  which != 0: extra parts 25-27 (+200 + 8k: texture +2, palette +4, colours +6 / +7) recoloured with band 0;
//    part 21 from +400 (head wear's slot-21 layer, colours +402 / +403) or +576 (the alternative head, +578 / +579):
//    texture file + 1, palette file, recoloured; model_build_textures and hand_skin_copy; the slot's two face
//    buffers (0x80076CF8) freed. With +596 & 0x02 part 20 is reloaded from +162 / +164 and that is all. In context 3
//    with +600 set: two 2056-byte buffers; the plain face texture is saved into +4, the palette into a 512-byte heap
//    copy; the face is reloaded (+162 / +164) and stamped: face detail (+592 / +594, band 96, row shift +620), byte 27
//    (+560, band 160, shift +621), facial hair (+588 / +590, band 128) or else +552 with palette 7857 (band 128), the
//    head wear's face layer (+396, band 224), +584 (band 32); the stamped texture is saved into +0 and the palette
//    restored. Animation events 173 / 174 later copy these buffers back into the face (animation_data.md).
void model_load_parts(u32 rec, s16 slot, s16 which) {
    u32 parts = A_PARTS + SLOT_PARTS * (u32)(s32)slot;
    if (which == 0) {
        u32 part = parts + PART_SIZE;  // s2
        for (s32 i = 1; i < 25; i++, part += PART_SIZE) {
            if (mem_s8(A_PART_TEX + (u32)i) < 0)
                continue;
            // The original also passes the slot (a3) and the part number i (16(sp)); texture_load_bind_s16 ignores them.
            if (i == 20 && mem_u16(rec + 600) != 0 && mem_u8(A_MODEL_CONTEXT) == 3)
                texture_load_bind_s16(parts + 20 * PART_SIZE, mem_s16(rec + 600), mem_s16(rec + 164));
            else
                texture_load_bind_s16(part, mem_s16(rec + 8u * (u32)i + 2), mem_s16(rec + 8u * (u32)i + 4));
            s8 tone = mem_s8(rec + 597);
            if (tone <= 0)
                continue;
            if (i == 20 && (mem_u8(rec + 596) & 0x02))
                continue;
            u32 pal = mem_u32(part + PT_PAL);
            mem_copy(pal + ((u32)(s32)tone << 5), pal, 32);
        }
        return;
    }

    u8 cols[4] = {0, 0, 0, 0};  // sp+32: only +2 / +3 are written; band_recolour's host-buffer entry (nm_main_appearance.cpp) reads them as s8
    for (u32 k = 0; k < 3; k++) {
        u32 e = rec + 8 * k;
        if (mem_s16(e + 202) != 0) {
            cols[2] = mem_u8(e + 206);
            cols[3] = mem_u8(e + 207);
            texture_load_bind(parts + 1300 + PART_SIZE * k, mem_s16(e + 202), mem_s16(e + 204));
            band_recolour(slot, cols, (s16)(25 + k), 0);
        }
    }
    s16 f = mem_s16(rec + 400);
    if (f != 0) {
        cols[2] = mem_u8(rec + 402);
        cols[3] = mem_u8(rec + 403);
    } else {
        f = mem_s16(rec + 576);
        if (f != 0) {
            cols[2] = mem_u8(rec + 578);
            cols[3] = mem_u8(rec + 579);
        } else {
            f = 0;
        }
    }
    if (f != 0) {
        texture_load_bind(parts + 21 * PART_SIZE, (s16)(f + 1), f);
        band_recolour(slot, cols, 21, 0);
    }
    model_build_textures(slot, rec);
    hand_skin_copy(slot);
    u32 bufs = A_FACE_BUFS + 8u * (u32)(s32)slot;
    for (u32 k = 0; k < 2; k++) {
        u32 p = mem_u32(bufs + 4 * k);
        if (p != 0) {
            heap_free(p);
            mem_w32(bufs + 4 * k, 0);
        }
    }
    u32 face = parts + 20 * PART_SIZE;  // +1040
    if (mem_u8(rec + 596) & 0x02) {
        // The original also passes the slot and 20; ignored.
        texture_load_bind_s16(face, mem_s16(rec + 162), mem_s16(rec + 164));
        return;
    }
    if (mem_u16(rec + 600) == 0 || mem_u8(A_MODEL_CONTEXT) != 3)
        return;
    for (u32 k = 0; k < 2; k++)
        mem_w32(bufs + 4 * k, heap_alloc(2056));
    mem_copy(mem_u32(face + PT_TEX), mem_u32(bufs + 4), 2056);
    u32 save = heap_alloc(512);
    mem_copy(mem_u32(face + PT_PAL), save, 512);
    texture_load_bind(face, mem_s16(rec + 162), mem_s16(rec + 164));
    s16 a = mem_s16(rec + 592);
    if (a > 0)
        texture_stamp_layer(face, (u16)a, (u16)mem_s16(rec + 594), 96, 32, mem_s8(rec + 620), 0);
    s16 b = mem_s16(rec + 560);
    if (b != 0)
        texture_stamp_layer(face, (u16)(s16)(b + 1), (u16)b, 160, 32, mem_s8(rec + 621), 0);
    s16 c = mem_s16(rec + 588);
    if (c > 0) {
        texture_stamp_layer(face, (u16)c, (u16)mem_s16(rec + 590), 128, 32, 0, 0);
    } else {
        c = mem_s16(rec + 552);
        if (c != 0)
            texture_stamp_layer(face, (u16)c, 7857, 128, 32, 0, 0);
    }
    s16 d = mem_s16(rec + 396);
    if (d != 0)
        texture_stamp_layer(face, (u16)(s16)(d + 1), (u16)d, 224, 32, 0, 0);
    s16 g = mem_s16(rec + 584);
    if (g != 0)
        texture_stamp_layer(face, (u16)(s16)(g + 1), (u16)g, 32, 32, 0, 0);
    mem_copy(mem_u32(face + PT_TEX), mem_u32(bufs), 2056);
    mem_copy(save, mem_u32(face + PT_PAL), 512);
    heap_free(save);
}

}  // namespace nm
