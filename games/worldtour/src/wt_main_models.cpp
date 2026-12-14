// wt_main_models.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_models.cpp; checked against the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x8000C854: loads wrestler model slot `slot` for roster entry `roster_entry`, costume `costume` and the
// variant `unused` (each clamped to 0 when out of range).
// No Mercy: wrestler_model_load (0x800140B4). A different function body: no appearance, blood or face buffers;
// World Tour inits each part record with node_sprite_init and builds the model from the roster tables here.
// - The first call (s32 0x80032B70 nonzero, cleared here) resets slots 0-3: roster, costume and variant -1,
//   byte 0x800574E0[k] 0, the 23 words at 0x800574E8 + 92 k and the three s16 at 0x800574B8 + 6 k zeroed.
// - Clamps costume to the roster entry's costume count (costume_count) and the variant to costume_variant_count's count
//   (always 0 in this build, so the variant is always 0); records the three.
// - model_load_nop (empty) with the three byte arguments; node_sprite_init on the slot's 23 nodes and part records
//   (type 4 at the origin); model_build_nodes, model_load_textures 0 and 1, model_part_bounds, model_scale_apply,
//   slot_voices_init; limb_shadows_init on the slot's secondary nodes (0x800524B0) and parts (0x80051650).
void wrestler_model_load(s16 slot, s16 roster_entry, s16 costume, s16 unused, s8 a4, s8 a5, s8 a6) {
    if (mem_s32(0x80032B70) != 0) {  // first call
        mem_w32(0x80032B70, 0);
        for (u32 k = 0; k < 4; k++) {
            mem_w16(A_MODEL_ROSTER + 2 * k, 0xFFFF);
            mem_w16(A_MODEL_COSTUME + 2 * k, 0xFFFF);
            mem_w16(0x800574D8 + 2 * k, 0xFFFF);  // s16[4] variant per slot
            mem_w8(0x800574E0 + k, 0);             // u8[4]
            for (u32 j = 0; j < 23; j++)
                mem_w32(0x800574E8 + 92 * k + 4 * j, 0);  // u32[4][23]
            for (u32 j = 0; j < 3; j++)
                mem_w16(0x800574B8 + 6 * k + 2 * j, 0);   // s16[4][3]
        }
    }
    if (!(costume < costume_count(roster_entry)))
        costume = 0;
    if (!(unused < costume_variant_count(roster_entry)))
        unused = 0;
    s32 s = slot;
    mem_w16(A_MODEL_ROSTER + 2 * (u32)s, (u16)roster_entry);
    mem_w16(A_MODEL_COSTUME + 2 * (u32)s, (u16)costume);
    mem_w16(0x800574D8 + 2 * (u32)s, (u16)unused);
    model_load_nop(slot, a4, a5, a6);
    u32 node = A_MODEL_NODES + 5060u * (u32)s;
    u32 part = A_MESH_PARTS + 920u * (u32)s;
    for (u32 k = 0; k < 23; k++) {
        node_sprite_init(node, part, 4, 0.0f, 0.0f, 0.0f);
        node += 220;
        part += 40;
    }
    model_build_nodes(slot);
    model_load_textures(slot, 0);
    model_load_textures(slot, 1);
    model_part_bounds(slot);
    model_scale_apply(slot);
    slot_voices_init(slot);
    limb_shadows_init(0x800524B0 + 5060u * (u32)s, 0x80051650 + 920u * (u32)s);  // secondary nodes / parts
}

// N64 0x8000CB8C: frees wrestler `slot`'s model: roster, costume and the s16 at 0x800574D8 set to -1, the slot's 23
// heap buffers (0x800574E8 + 92 x slot) freed and cleared, the render nodes (model_nodes_free), the three pool records
// (slot_voices_free) and the 20 limb-shadow nodes (limb_shadows_free).
// No Mercy: wrestler_model_free (0x80014678). Here: no name bank byte; a loop of 23 heap buffers freed by pointer
// (No Mercy frees 2 face buffers last); the node loop and the pool free are calls of their own (model_nodes_free,
// slot_voices_free) made after the buffers; the limb shadows are freed last.
void wrestler_model_free(s16 slot) {
    s32 s = slot;
    mem_w16(A_MODEL_ROSTER + 2u * (u32)s, 0xFFFF);
    mem_w16(A_MODEL_COSTUME + 2u * (u32)s, 0xFFFF);
    mem_w16(0x800574D8u + 2u * (u32)s, 0xFFFF);  // s16[4] right after g_model_costume
    u32 buf = 0x800574E8u + 92u * (u32)s;        // u32[4][23]: the slot's heap buffers
    for (u32 k = 0; k < 23; k++, buf += 4) {
        if (mem_u32(buf) != 0) {
            heap_free(mem_u32(buf));
            mem_w32(buf, 0);
        }
    }
    model_nodes_free((s16)s);
    slot_voices_free((s16)s);
    // the slot's limb-shadow nodes (0x800524B0, 5060 bytes a slot) and their parts (0x80051650, 920 bytes a slot)
    limb_shadows_free(0x800524B0u + 5060u * (u32)s, 0x80051650u + 920u * (u32)s);
}

}  // namespace wt
