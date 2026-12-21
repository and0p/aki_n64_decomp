// Main segment 0x80013FD4-0x80015384: setting up, building and freeing a wrestler's model (wrestler_model_load,
// wrestler_model_build, wrestler_model_free), the stock bodies' face morph, the render nodes' draw-mode bytes (+24:
// 0x80 hidden, else a side / camera pick per node) and point_in_ring_area.
#include "nm_funcs.h"
#include "nm_main_models.h"
#include "nm_main_anim_setup.h"
#include "nm_main_appearance.h"
#include "nm_main_arena_fx.h"
#include "nm_main_attires.h"
#include "nm_main_boot.h"
#include "nm_main_cam_material.h"
#include "nm_main_mesh_tex.h"
#include "nm_main_model_nodes.h"
#include "nm_main_model_tex.h"
#include "nm_main_ropes.h"
#include "nm_main_textures.h"

namespace nm {

namespace {

enum : u32 {
    A_MODELS_FIRST = 0x800484F0,   // u16: nonzero until the first wrestler_model_load clears the per-slot tables
    A_STOCK_BODY15 = 0x8004803C,   // u8[2]: appearance byte 15 of the two stock bodies (5, 8)
    A_STOCK_PARTS = 0x80048040,    // 6 bytes per stock body: u16 +0 (7811 / 7817), s16 +2 (5171 / 5177), u16 +4 (5172 / 5178)
    A_SHADOW_COPY = 0x8004804C,    // u8[20]: nonzero for the secondary nodes 1-19 that copy the model node's mode byte
    A_BODY_TYPES = 0x80048A48,     // 2 bytes per appearance byte 0: u16 (to 0x80070D0A), its low byte the build type
    A_LOD_FAR_GAME = 0x80055C40,   // f64 280.0: point_in_ring_area's limit in context 3
    A_LOD_FAR = 0x80055C48,        // f64 280.0: the same limit in other contexts
    A_CAGE_Y = 0x80055C50,         // f64 90.0
    A_CAGE_Z = 0x80055C58,         // f64 270.0
    A_CAGE_X = 0x80055C60,         // f64 280.0
    A_CAGE_ZNEG = 0x80055C68,      // f64 -270.0
    A_NODE_Y1 = 0x80055C70,        // f64 90.0
    A_NODE_Y2 = 0x80055C78,        // f64 90.0
    A_PAIRS = 0x80070D20,          // 16 bytes per slot: two heap buffers (gfx_pool_alloc / gfx_pool_free)
    A_BODY_TYPE_WORD = 0x80070D0A, // u16 per slot: A_BODY_TYPES[byte 0]
    A_COSTUME = 0x80070D12,        // s16 per slot: the costume (bank) wrestler_model_set_costume compares
    A_SECOND_PARTS = 0x80070D60,   // 1040 bytes per slot: 20 part records of 52 for the secondary nodes
    A_SECOND_NODES = 0x80071DA0,   // 4400 bytes per slot: 20 secondary render nodes of 220 (N64 RAM, not host)
    A_DRAW_FLAG = 0x80076260,      // u8 per slot: 1 once wrestler_model_load has run (model_draw_flag_set / _clear)
    A_NAME_ID = 0x80076264,        // s16 per slot: roster name id (roster_name_id)
    A_NAME_BANK = 0x8007626C,      // u8 per slot: roster name bank (roster_name_bank)
    A_NAME_ID2 = 0x80076270,       // s16 per slot: the name wrestler_model_set_costume compares
    A_MORPH_T = 0x80076CC0,        // f32 per slot: the face morph's position, 0-1
    A_MORPH_RATE = 0x80076CD0,     // f32 per slot: added to A_MORPH_T per step
    A_MORPH_FRAMES = 0x80076CE0,   // u16 per slot: frames between steps
    A_MORPH_WAIT = 0x80076CE8,     // u16 per slot: frames left to the next step
    A_FACE_SCALED = 0x80076CF0,    // u8 per slot: 1 while node 20 is scaled to 0.025 (a stock body)
    A_FACE_BUFS = 0x80076CF8,      // u32[2] per slot: heap buffers (model_load_parts' two 2056-byte copies)
    A_CONTEXT = 0x80097FD8,        // u8: the game's context (game_thread): 1 in a match (ovl_e), 3 in ovl_b (story, entrances), 0 / 2 ovl_c / ovl_d
    A_APP_BYTE_FLAG = 0x80091CB4,  // u8: 0 while wrestler_model_load builds in context 2, else 1
    A_PARTS = 0x800A4050,          // 1456 bytes per slot: 28 part records of 52 (part 20, the face, at +0x410)
    A_SLOT_10D9 = 0x800A10D9,      // u8 per slot: cleared by the first wrestler_model_load (unknown)
    A_SPIRIT_COPY = 0x800A84F0,    // u8 per slot: the spirit shown (nm_hud_panels.cpp), 50 at the start
    A_BLOOD_OFF = 0x800A8970,      // u8: 1 while reloading for an area change: appearance_build then keeps the blood / mark flag 0x20
    A_RECORDS = 0x800A8980,        // the 624-byte model records, one per slot
    A_BLOOD_SETTING = 0x801594D8,  // s32: A_AREA_RELOADING, 1 only while the match is reloaded for an area change
};
enum : u32 {
    NODE_SIZE = 220, NODES_PER_SLOT = 28, SLOT_NODES = 6160, PART_SIZE = 52, SLOT_PARTS = 1456,
    REC_SIZE = 624, SECOND_NODES = 4400, SECOND_PARTS = 1040,
    REC_FLAGS = 0x254,   // u8: 0x02 a stock body, 0x04 its face morph running, 0x10 male, 0x20 blood marks
    REC_SKIN = 0x255,    // s8: skin tone
    REC_PART_A0 = 0xA0, REC_PART_A2 = 0xA2, REC_PART_A4 = 0xA4,  // u16: the face slot's mesh / texture ids
};

inline u32 rec_addr(s32 slot) { return A_RECORDS + REC_SIZE * (u32)slot; }
inline u32 node_addr(s32 slot, s32 k) { return A_MODEL_NODES + SLOT_NODES * (u32)slot + NODE_SIZE * (u32)k; }
// The host node for an N64 node address in 0x80091CC0 + 6160 x slot (slots 0-3).
inline ModelNode *node_at(u32 addr) {
    u32 i = (addr - A_MODEL_NODES) / NODE_SIZE;
    return &g_model_nodes[i / NODES_PER_SLOT][i % NODES_PER_SLOT];
}
// Node byte +24: the draw mode (node_init's "kind"; 0x80 hidden; 0-3, 4, 5 as node_draw_mode_pick picks).
inline u8 &node_mode(u32 addr) { return node_at(addr)->_unk0c[12]; }

}  // namespace

// N64 0x80013FD4: texture_load_bind with its two arguments narrowed to s16 (a wrapper).
void texture_load_bind_s16(u32 sprite, s32 a1, s32 a2) {
    texture_load_bind(sprite, (s16)a1, (s16)a2);
}

// N64 0x80013FFC: starts the stock body's face morph (only with record flag 0x02): sets flag 0x04, the rate
// (A_MORPH_RATE), the step interval (A_MORPH_FRAMES and the countdown A_MORPH_WAIT, both `frames`), and the start
// position: 0 for a positive rate (morphing toward 1), else 1.0. wrestler_model_update runs it.
void model_morph_start(s32 slot, f32 rate, s32 frames) {
    s32 s = (s16)slot;
    u32 flags = rec_addr(s) + REC_FLAGS;
    u8 f = mem_u8(flags);
    if (!(f & 0x02))
        return;
    mem_w8(flags, (u8)(f | 0x04));
    u32 r = A_MORPH_RATE + 4u * (u32)s;
    mem_wf32(r, rate);
    mem_w16(A_MORPH_FRAMES + 2u * (u32)s, (u16)frames);
    mem_w16(A_MORPH_WAIT + 2u * (u32)s, (u16)frames);
    if (0.0f < mem_f32(r))  // c.lt.s 0, rate (reloaded)
        mem_wf32(A_MORPH_T + 4u * (u32)s, 0.0f);
    else
        mem_wf32(A_MORPH_T + 4u * (u32)s, 1.0f);
}

// N64 0x800140B4: sets up wrestler `slot`'s model for roster `name` / `bank` (the costume).
// - The first call (u16 A_MODELS_FIRST nonzero, cleared here) resets every slot i 0-3: name id / name ids -1, bank
//   255, A_MODEL_LOAD_STEP 0xFF, 0x800A10D9 0, the spirit copy 50, the pair record's buffer words 0, the costume 0. The
//   original also clears A_FACE_BUFS and A_FACE_SCALED there, but indexed by `slot`, not i: the word
//   A_FACE_BUFS + 8 x slot + 4 x i (each twice: the inner loop's store does not advance) and byte
//   A_FACE_SCALED[slot], four times. Kept as written.
// - Records the name and bank; inits the slot's 28 render nodes (node_sprite_init kind 4 at the origin with part
//   record k, node_attach_display vertex count 0); allocates the pair buffers (900, 1300); sets the costume.
// - The 63-byte appearance on the stack: profile_appearance + appearance_unpack for a roster name > 0, else
//   appearance_fixed with kind 0 (all 63 bytes zero). In context 2 it forces bytes 54 = 1, 9 = 23, 6 = 12 and clears
//   A_APP_BYTE_FLAG; otherwise byte 9 = 0 and A_APP_BYTE_FLAG = 1.
// - 0x800A8970 = 1 during an area-change reload (A_AREA_RELOADING), so appearance_build keeps the mark flag, else 0;
//   wrestler_model_build with profile_byte1; A_APP_BYTE_FLAG = 1.
// - Frees the slot's two A_FACE_BUFS buffers, loads the parts (model_load_parts 0 and 1), inits the 20 secondary
//   nodes (limb_shadows_init) and sets A_DRAW_FLAG.
void wrestler_model_load(s32 slot, s32 name, s32 bank) {
    u8 app[64];  // sp+24: the 63-byte appearance (sp+24..sp+86)
    if (mem_u16(A_MODELS_FIRST) != 0) {
        mem_w16(A_MODELS_FIRST, 0);
        s32 t2 = (s16)slot;
        for (u32 i = 0; i < 4; i++) {
            mem_w16(A_NAME_ID + 2u * i, 0xFFFF);
            mem_w8(A_NAME_BANK + i, 255);
            mem_w16(A_NAME_ID2 + 2u * i, 0xFFFF);
            mem_w8(A_MODEL_LOAD_STEP + i, (u8)model_load::Loaded);
            mem_w8(A_SLOT_10D9 + i, 0);
            mem_w8(A_SPIRIT_COPY + i, 50);
            mem_w32(A_PAIRS + 16u * i, 0);
            mem_w32(A_PAIRS + 8 + 16u * i, 0);
            mem_w16(A_COSTUME + 2u * i, 0);
            for (u32 j = 0; j < 2; j++)  // the same word both times (a1 is not advanced)
                mem_w32(A_FACE_BUFS + 8u * (u32)t2 + 4u * i, 0);
            mem_w8(A_FACE_SCALED + (u32)t2, 0);
        }
    }
    s32 s = (s16)slot;
    u32 part = A_PARTS + SLOT_PARTS * (u32)s;
    u32 node = A_MODEL_NODES + SLOT_NODES * (u32)s;
    mem_w16(A_NAME_ID + 2u * (u32)s, (u16)name);
    mem_w16(A_NAME_ID2 + 2u * (u32)s, (u16)name);
    mem_w8(A_NAME_BANK + (u32)s, (u8)bank);
    for (u32 k = 0; k < NODES_PER_SLOT; k++) {
        node_sprite_init(node, part, 4, 0.0f, 0.0f, 0.0f);
        node_attach_display(node, 0);
        part += PART_SIZE;
        node += NODE_SIZE;
    }
    gfx_pool_alloc(A_PAIRS + 16u * (u32)s, 900, 1300);
    mem_w16(A_COSTUME + 2u * (u32)s, (u16)bank);
    if ((s16)name > 0)
        appearance_unpack(profile_appearance((s16)name, (s16)bank), app);
    else
        appearance_fixed((s16)name, (s16)bank, app, 0);
    if (mem_u8(A_CONTEXT) == 2) {
        app[54] = 1;
        app[9] = 23;
        app[6] = 12;
        mem_w8(A_APP_BYTE_FLAG, 0);
    } else {
        app[9] = 0;
        mem_w8(A_APP_BYTE_FLAG, 1);
    }
    if (mem_u32(A_BLOOD_SETTING) != 0)
        mem_w8(A_BLOOD_OFF, 1);
    else
        mem_w8(A_BLOOD_OFF, 0);
    s32 pb = profile_byte1((s16)name, (s16)bank);
    wrestler_model_build(s, app, (s16)pb);
    mem_w8(A_APP_BYTE_FLAG, 1);
    for (u32 i = 0; i < 2; i++) {
        u32 p = A_FACE_BUFS + 8u * (u32)s + 4u * i;
        if (mem_u32(p) != 0) {
            heap_free(mem_u32(p));
            mem_w32(p, 0);
        }
    }
    u32 rec = rec_addr(s);
    model_load_parts(rec, (s16)s, 0);
    model_load_parts(rec, (s16)s, 1);
    limb_shadows_init(A_SECOND_NODES + SECOND_NODES * (u32)s, A_SECOND_PARTS + SECOND_PARTS * (u32)s);
    mem_w8(A_DRAW_FLAG + (u32)s, 1);
}

// N64 0x80014494: the per-frame update of a wrestler's 20 secondary nodes (limb_shadows_place with the two floats, then
// node_tree_update on them), and in context 3 (story and entrances) the stock body's face morph while record flag 0x04
// is set: the countdown A_MORPH_WAIT runs down to 0, then the position steps by the rate and clamps at 1 (rate > 0) or
// 0 (otherwise; ending the morph: flag 0x04 cleared), the countdown restarts from A_MORPH_FRAMES, and
// mesh_morph_lerp rewrites the face part's vertices at the new position (also on the step that ends it).
void wrestler_model_update(s32 slot, f32 a1, f32 a2) {
    s32 s = (s16)slot;
    u32 nodes = A_SECOND_NODES + SECOND_NODES * (u32)s;
    limb_shadows_place(nodes, (s16)s, a1, a2);
    node_tree_update(nodes);
    if (mem_u8(A_CONTEXT) != 3)
        return;
    u32 flags = rec_addr(s) + REC_FLAGS;
    if (!(mem_u8(flags) & 0x04))
        return;
    u32 wait = A_MORPH_WAIT + 2u * (u32)s;
    u16 w = mem_u16(wait);
    if (w != 0) {
        mem_w16(wait, (u16)(w - 1));
        return;
    }
    u32 tp = A_MORPH_T + 4u * (u32)s;
    u32 rp = A_MORPH_RATE + 4u * (u32)s;
    f32 t = mem_f32(tp) + mem_f32(rp);
    mem_wf32(tp, t);
    bool done = false;
    if (0.0f < mem_f32(rp)) {  // c.lt.s 0, rate
        if (1.0f <= t) {       // c.le.s 1.0, t
            mem_wf32(tp, 1.0f);
            done = true;
        }
    } else if (t <= 0.0f) {    // c.le.s t, 0
        mem_wf32(tp, 0.0f);
        done = true;
    }
    if (done)
        mem_w8(flags, (u8)(mem_u8(flags) & 0xFB));
    s16 s2 = (s16)slot;
    f32 tt = mem_f32(A_MORPH_T + 4u * (u32)s2);
    u16 frames = mem_u16(A_MORPH_FRAMES + 2u * (u32)s2);
    mem_w16(A_MORPH_WAIT + 2u * (u32)s2, frames);
    // a3 = frames is also passed; mesh_morph_lerp does not read it.
    mesh_morph_lerp(s2, A_PARTS + 20 * PART_SIZE + SLOT_PARTS * (u32)s2, tt);
}

// N64 0x80014678: frees wrestler `slot`'s model: name id / name id 2 -1 and bank 255, each of the 28 render nodes
// with its part record (node_buffers_free), the 20 secondary nodes (limb_shadows_free), the pair buffers (gfx_pool_free)
// and the two A_FACE_BUFS buffers.
void wrestler_model_free(s32 slot) {
    s32 s = (s16)slot;
    u32 part = A_PARTS + SLOT_PARTS * (u32)s;
    u32 node = A_MODEL_NODES + SLOT_NODES * (u32)s;
    mem_w16(A_NAME_ID + 2u * (u32)s, 0xFFFF);
    mem_w8(A_NAME_BANK + (u32)s, 255);
    mem_w16(A_NAME_ID2 + 2u * (u32)s, 0xFFFF);
    for (u32 k = 0; k < NODES_PER_SLOT; k++) {
        node_buffers_free(node, part);
        part += PART_SIZE;
        node += NODE_SIZE;
    }
    limb_shadows_free(A_SECOND_NODES + SECOND_NODES * (u32)s, A_SECOND_PARTS + SECOND_PARTS * (u32)s);
    gfx_pool_free(A_PAIRS + 16u * (u32)s);
    for (u32 i = 0; i < 2; i++) {
        u32 p = A_FACE_BUFS + 8u * (u32)s + 4u * i;
        if (mem_u32(p) != 0) {
            heap_free(mem_u32(p));
            mem_w32(p, 0);
        }
    }
}

// N64 0x800147DC: 1 when the point (x, z) is within 280 of the centre on both axes (|x|, |z| < 280, double
// compares) and the arena is a ring one: under 10, or in context 3 (story and entrances) the flag
// arena_scenery_shown ((0x800785C8 >> 7) ^ 1) is set, or in any other context (a match included) the arena is 30. Else
// 0. Callers test the low 16 bits.
s32 point_in_ring_area(f32 x, f32 z) {
    if (mem_u8(A_CONTEXT) == 3) {
        f64 lim = mem_f64(A_LOD_FAR_GAME);
        if (!((f64)absf_b(x) < lim))
            return 0;
        if (!((f64)absf_b(z) < lim))
            return 0;
        if (mem_s16(A_ARENA_ID) < arena_id::FirstBackstage)
            return 1;
        if ((arena_scenery_shown() & 0xFFFF) != 0)  // sll 16 / bne
            return 1;
        return 0;
    }
    f64 lim = mem_f64(A_LOD_FAR);
    if (!((f64)absf_b(x) < lim))
        return 0;
    if (!((f64)absf_b(z) < lim))
        return 0;
    s16 arena = mem_s16(A_ARENA_ID);
    if (arena < arena_id::FirstBackstage || arena == arena_id::ReducedRing)
        return 1;
    return 0;
}

// N64 0x800148F0: builds wrestler `slot`'s model from the 63-byte appearance `app` (nothing for none):
// - gfx_pool_reset on the pair record, appearance_build into the 624-byte record.
// - In context 3 (story and entrances, not a match), detects the two stock bodies: appearance byte 15 equal to
//   A_STOCK_BODY15[i] (5, 8) and the rest of the pattern: body 0 bytes 9, 10, 11 = 0, skin tone (+0x255) 0, 12 = 1, 18
//   = 8, 19 = 5, 21 = 5, 24 = 3, 27 = 54 = 55 = 0; body 1 byte 9 = 17, 10, 11 = 0, skin 3, 12 = 5, 18 = 8, 19 = byte
//   12, 21 = byte 18, 24 = 12, 27 = 54 = 55 = 0. A match sets record flag 0x02. With flag 0x02 (now or
//   already) the face slot's ids +0xA0 / +0xA4 / +0xA2 come from A_STOCK_PARTS[i] (+4, +0, +0 + 1), i the last
//   body whose byte 15 matched (0 if none).
// - model_nodes_build, model_part_bounds, model_size_set (profile_byte), the build type from A_BODY_TYPES[byte 0]
//   (model_build_set) and its word into A_BODY_TYPE_WORD.
// - In context 3: a stock body loads its face morph sets (mesh_morph_load with A_STOCK_PARTS[i] +2 / +4), scales
//   node 20 (the face) to 0.025, writes the face vertices at position 0 and sets A_FACE_SCALED; any other body
//   with A_FACE_SCALED set has it cleared and node 20 scaled back to 1.0.
void wrestler_model_build(s32 slot, u8 *app, s32 profile_byte) {
    s32 s3 = 0;  // the stock body index
    if (app == nullptr)
        return;
    s32 s = (s16)slot;
    gfx_pool_reset(A_PAIRS + 16u * (u32)s);
    u32 rec = rec_addr(s);
    appearance_build(app, rec);
    if (mem_u8(A_CONTEXT) == 3) {
        for (s32 i = 0; i < 2; i++) {  // a3 counts the tries: one increment on every path, so i = 0, 1
            if ((s32)(s8)app[15] != (s32)mem_u8(A_STOCK_BODY15 + (u32)i))
                continue;
            s3 = i;
            bool match;
            if (i == 0) {
                match = (s8)app[9] == 0 && (s8)app[10] == 0 && (s8)app[11] == 0 && mem_s8(rec + REC_SKIN) == 0 &&
                        (s8)app[12] == 1 && (s8)app[18] == 8 && (s8)app[19] == 5 && (s8)app[21] == 5 &&
                        (s8)app[24] == 3 && (s8)app[27] == 0 && (s8)app[54] == 0 && (s8)app[55] == 0;  // beq 0x80014A48
            } else {
                match = (s8)app[9] == 17 && (s8)app[10] == 0 && (s8)app[11] == 0 && mem_s8(rec + REC_SKIN) == 3 &&
                        (s8)app[12] == 5 && (s8)app[18] == 8 && (s8)app[19] == (s8)app[12] &&
                        (s8)app[21] == (s8)app[18] && (s8)app[24] == 12 && (s8)app[27] == 0 && (s8)app[54] == 0 &&
                        (s8)app[55] == 0;  // beq 0x80014AEC
            }
            if (match) {
                mem_w8(rec + REC_FLAGS, (u8)(mem_u8(rec + REC_FLAGS) | 0x02));
                break;
            }
        }
        if (mem_u8(rec + REC_FLAGS) & 0x02) {
            u32 t = A_STOCK_PARTS + 6u * (u32)s3;
            mem_w16(rec + REC_PART_A0, mem_u16(t + 4));
            mem_w16(rec + REC_PART_A4, mem_u16(t + 0));
            mem_w16(rec + REC_PART_A2, (u16)(mem_u16(t + 0) + 1));
        }
    }
    model_nodes_build(rec, (s16)s);
    model_part_bounds((s16)s);
    model_size_set((s16)s, (s16)profile_byte);
    model_build_set((s16)s, mem_s8(A_BODY_TYPES + 1 + 2u * (u32)(s32)(s8)app[0]));
    mem_w16(A_BODY_TYPE_WORD + 2u * (u32)s, mem_u16(A_BODY_TYPES + 2u * (u32)(s32)(s8)app[0]));
    if (mem_u8(A_CONTEXT) != 3)
        return;
    f32 *face = node_at(node_addr(s, 20))->local;  // 0x80092E0C + 6160 x slot: node 20's local matrix
    if (mem_u8(rec + REC_FLAGS) & 0x02) {
        u32 t = A_STOCK_PARTS + 6u * (u32)s3;
        u32 fpart = A_PARTS + 20 * PART_SIZE + SLOT_PARTS * (u32)s;  // 0x800A4460: part record 20 (the face)
        mesh_morph_load((s16)s, fpart, mem_s16(t + 2), mem_s16(t + 4));
        mtx_scale(face, 0.025f, 0.025f, 0.025f);  // 0x3CCCCCCD
        // a3 is whatever mtx_scale left; mesh_morph_lerp does not read it.
        mesh_morph_lerp((s16)s, fpart, 0.0f);  // a2 = 0
        mem_w8(A_FACE_SCALED + (u32)s, 1);
    } else if (mem_u8(A_FACE_SCALED + (u32)s) == 1) {
        mem_w8(A_FACE_SCALED + (u32)s, 0);
        mtx_scale(face, 1.0f, 1.0f, 1.0f);
    }
}

// N64 0x80014D7C: model_load_parts(record of `slot`, slot, which) with the arguments narrowed to s16.
void model_load_parts_slot(s32 slot, s32 which) {
    s32 s = (s16)slot;
    model_load_parts(rec_addr(s), (s16)s, (s16)which);
}

// N64 0x80014DC8: node_light_set on each of the slot's 28 render nodes with (u8)v: node byte +26 = v | 0x80 when
// v < 4 (meaning of +26 unknown).
void model_nodes_set_b26(s32 slot, s32 v) {
    s32 s = (s16)slot;
    u32 node = A_MODEL_NODES;
    for (u32 k = 0; k < NODES_PER_SLOT; k++) {
        node_light_set(SLOT_NODES * (u32)s + node, (u8)v);
        node += NODE_SIZE;
    }
}

// N64 0x80014E44: sets the draw mode byte (+24) of the slot's render nodes 1-27 to `mode` (wrestler_model_visible
// passes node 1's own byte with bit 0x80 set to hide, cleared to show); node 20 (the face) is forced to 0x80 when it
// has no parent, node 4 always. Then the secondary nodes 1-19 copy their model node's byte where
// A_SHADOW_COPY[k] is nonzero, else get 0x80.
void wrestler_nodes_mode_set(s32 slot, u8 mode) {
    s32 s = (s16)slot;
    for (s32 k = 1; k < 28; k++)
        node_mode(node_addr(s, k)) = mode;
    if (node_at(node_addr(s, 20))->parent == 0)  // 0x80092DF0
        node_mode(node_addr(s, 20)) = 128;
    node_mode(node_addr(s, 4)) = 128;  // 0x80092048
    for (s32 k = 1; k < 20; k++) {
        u32 second = A_SECOND_NODES + SECOND_NODES * (u32)s + NODE_SIZE * (u32)k + 24;  // 0x80071DB8
        if (mem_u8(A_SHADOW_COPY + (u32)k) != 0)
            mem_w8(second, node_mode(node_addr(s, k)));
        else
            mem_w8(second, 128);
    }
}

// N64 0x80014F5C: picks the draw mode byte of each of the slot's render nodes from where its joint is (unless
// node 1 is hidden, 0x80). In a cage match (g_match_type 0x10000) with joint 1's point at height >= 90 and
// beyond |z| 270 or |x| 280 (double compares; z, x of pt_a_world), nodes 1-19 all get 5 when z < -270, else 0.
// Otherwise node k (1-19) is placed by node_draw_mode_pick at joint k's pt_a_world with x negated (the model is
// x-mirrored). Then the nodes without a joint copy: 4 = 0x80 (hidden), 22 / 23 / 24 = nodes 1 / 2 / 3 (the torso's
// other halves), 20 / 21 = node 5 (the face and head piece follow the head), and 25-27 their parent's byte.
void wrestler_node_modes_pick(s32 slot) {
    s32 s = (s16)slot;
    u32 base = node_addr(s, 0);  // s3
    if (node_mode(base + 1 * NODE_SIZE) & 0x80)
        return;
    bool placed = false;
    if (g_match_type & match_type::Cage) {
        ModelJoint *j0 = &g_models[s].joint[0];
        if (mem_f64(A_CAGE_Y) <= (f64)j0->pt_a_world.y) {
            if (mem_f64(A_CAGE_Z) < (f64)absf_b(j0->pt_a_world.z) ||
                mem_f64(A_CAGE_X) < (f64)absf_b(j0->pt_a_world.x)) {
                u8 m = ((f64)j0->pt_a_world.z < mem_f64(A_CAGE_ZNEG)) ? 5 : 0;
                for (s32 k = 1; k < 20; k++)
                    node_mode(base + NODE_SIZE * (u32)k) = m;
                placed = true;
            }
        }
    }
    if (!placed) {
        s32 s2 = (s16)slot;
        for (s32 k = 1; k < 20; k++) {
            ModelJoint *j = &g_models[s2].joint[k - 1];  // 0x800A1184 + 2852 x slot + 124 x k
            node_draw_mode_pick(base + NODE_SIZE * (u32)k, -j->pt_a_world.x, j->pt_a_world.y, j->pt_a_world.z);
        }
    }
    u8 m1 = node_mode(base + 1 * NODE_SIZE);
    u8 m2 = node_mode(base + 2 * NODE_SIZE);
    u8 m3 = node_mode(base + 3 * NODE_SIZE);
    u8 m5a = node_mode(base + 5 * NODE_SIZE);
    u8 m5b = node_mode(base + 5 * NODE_SIZE);
    node_mode(base + 4 * NODE_SIZE) = 128;
    node_mode(base + 22 * NODE_SIZE) = m1;
    node_mode(base + 23 * NODE_SIZE) = m2;
    node_mode(base + 24 * NODE_SIZE) = m3;
    node_mode(base + 20 * NODE_SIZE) = m5a;
    node_mode(base + 21 * NODE_SIZE) = m5b;
    for (u32 t = 0; t < 3; t++) {
        u32 n = base + NODE_SIZE * (25 + t);
        u32 parent = node_at(n)->parent;  // +5500
        if (parent != 0) {
            // lbu 24(parent): wherever the parent word points. Through the host node when it is one of the
            // slots' render nodes, else the RAM image (model_nodes_build's parent choices are not decompiled yet).
            u8 v = (parent >= A_MODEL_NODES && parent < A_MODEL_NODES + 4 * SLOT_NODES) ? node_mode(parent)
                                                                           : mem_u8(parent + 24);
            node_mode(n) = v;
        }
    }
}

// N64 0x800151A0: picks a node's draw mode byte (+24) from its point (x, y, z): 4 outside a ring arena (the arena
// 10 or more and not 30), inside the ring (|x|, |z| < 224), or at height >= 90 within 230. Otherwise the quadrant
// q = (x + z < 0 ? 2 : 0) | (x - z < 0 ? 1 : 0) (double compares) is looked up in the run-time word table
// 0x80084620 (barrier_side_get); at height >= 90 with point_in_ring_area(x, z) set the byte is 2 for a nonzero entry,
// else 1. Which walls / barrier sides the modes select is not known from this code.
void node_draw_mode_pick(u32 node, f32 x, f32 y, f32 z) {
    s16 arena = mem_s16(A_ARENA_ID);
    u32 mode;
    if (!(arena < arena_id::FirstBackstage) && arena != arena_id::ReducedRing) {
        mode = 4;
    } else {
        f32 lim = 224.0f;
        if (absf_b(x) < lim && absf_b(z) < lim) {
            mode = 4;
            goto store;
        }
        if (mem_f64(A_NODE_Y1) <= (f64)y) {
            lim = 230.0f;
            if (absf_b(x) < lim && absf_b(z) < lim) {
                mode = 4;
                goto store;
            }
        }
        {
            s32 q = ((f64)(x + z) < 0.0) ? 2 : 0;
            s32 b = ((f64)(x - z) < 0.0) ? 1 : 0;
            q |= b;
            if (mem_f64(A_NODE_Y2) <= (f64)y && (point_in_ring_area(x, z) & 0xFFFF) != 0)
                mode = (barrier_side_get(q) != 0) ? 2 : 1;
            else
                mode = barrier_side_get(q);
        }
    }
store:
    node_mode(node) = (u8)mode;
}

// N64 0x80015364: A_DRAW_FLAG[slot] = 1 (the slot is not narrowed).
void model_draw_flag_set(s32 slot) {
    mem_w8(A_DRAW_FLAG + (u32)slot, 1);
}

// N64 0x80015378: A_DRAW_FLAG[slot] = 0.
void model_draw_flag_clear(s32 slot) {
    mem_w8(A_DRAW_FLAG + (u32)slot, 0);
}

}  // namespace nm
