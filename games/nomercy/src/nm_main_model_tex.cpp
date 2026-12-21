// Main segment 0x80019D88-0x8001B320: stamping a wrestler model's texture layers into its part textures
// (model_build_textures, the blood / class marks of texture_stamp_by_class), the fixed and 23-byte packed appearances,
// and small arena / crowd helpers (ring bounce, crowd nodes, the backstage-or-ring split of arena_build).
// Nothing calls these yet.
#include "nm_main_model_tex.h"
#include "nm_libultra.h"
#include "nm_main_appearance.h"
#include "nm_main_arena.h"
#include "nm_main_arena_fx.h"
#include "nm_main_backstage.h"
#include "nm_main_objects_draw.h"
#include "nm_main_ropes.h"
#include "nm_main_textures.h"

namespace nm {

namespace {

enum : u32 {
    A_MODEL_BUF = 0x800A4050,      // per-slot model buffer, 1456 bytes a slot; 52-byte texture slots (+52 * part)
    A_MODEL_REC = 0x800A8980,      // 624-byte model records (appearance_build), one a slot
    A_MARK_CLASS = 0x800A9458,     // u8[slot]: the mark class model_build_textures re-stamps under record flag 0x20
                                   // (blood_stamp_apply writes 7, texture_stamp_by_class 0x8009FF78[obj])
    A_OBJ_CLASS = 0x8009FF78,      // u8[obj]: an object's mark class (zero in the ROM image: filled at run time)
    A_PAL_KEYS = 0x80077120,       // 42 bytes a slot: +0..+10 layer_palette_keys result bytes, +12..+41 u16 keys
    A_PAL_KEYS_SINK = 0x800771C8,  // u16s: where the alternative-head keys go when the head wear's keys are taken
    A_RECIPES = 0x8004FDF8,        // 8-step layer recipes, 8 bytes each (record +599 & 0x7F)
    A_MATCH_NO_BLOOD = 0x801594D8, // s32 A_AREA_RELOADING: 1 while the match is reloaded for an area change (no new marks)
    A_HAIR_LISTS = 0x8004918C,     // u32[hair style]: the hair layer lists
    A_LIGHT_TINTED = 0x80047EB2,   // u16: 1 once light0_color_set ran (two-cycle combiners)
    A_BOUNCE_TABLE = 0x80050890,   // f32[3]: -2, -4, -8 (ring bounce depth by sound id / 2)
    A_BOUNCE_TARGET = 0x8007D780,  // f32: the ring bounce's target offset
    A_BOUNCE_CUR = 0x8007D784,     // f32: its current offset (sub_8001BDDC translates by it)
    A_BOUNCE_VEL = 0x8007D788,     // f32: its step
    A_CROWD_MODE = 0x8007D78C,     // u8: 1 = announce_table_break pending, 0 after announce_table_reset, 2 = crowd_nodes_hide
    A_CROWD_B = 0x8007D78D,        // u8: announce_table_break sets 0
    A_CROWD_ARG = 0x8007D78E,      // u8: announce_table_break's argument
    A_CROWD_D = 0x8007D78F,        // u8: announce_table_break sets 2
    A_WOBBLE_TIMER = 0x8007D794,   // s16: frames of cage shake left (A_CAGE_SHAKE in nm_main_arena.cpp)
    A_ARENA_RING = 0x8007D796,     // u8: 1 = a ring arena was built (ring_build, 0x8001B548)
    A_ARENA_BACKSTAGE = 0x8007D797,// u8: 1 = a backstage area was built
    A_BACKSTAGE_VEC = 0x80050690,  // f32[4] per backstage area (arena - 10), 16 bytes each
    A_CROWD_NODES = 0x8007AC40,    // 4 render nodes of 220 bytes (announce_table_reset / crowd_nodes_hide)
    A_CROWD_POS = 0x800500B8,      // f32[4][3]: their positions
    A_CROWD_GROUPS = 0x8007B098,   // node flag bytes (+24 of a 220-byte node), 3 a group, 660 bytes a group
};

// Render node: +24 flags (0x80 hidden), +28 the translation matrix.
enum : u32 { NODE_SIZE = 220, NODE_FLAGS = 24, NODE_MTX = 28 };

// Model record (624 bytes, wrestler_models.md) layer lists and bytes used here.
enum : u32 {
    R_OUTFIT_LO = 224,    // byte 3 layers (lower outfit), band 64
    R_OUTFIT_UP = 292,    // byte 6 layers (upper outfit), band 96
    R_HEADWEAR = 336,     // byte 9 layers (head wear), band 224
    R_ARMWEAR = 404,      // byte 30 layers, band 192
    R_UPARM_A = 428,      // byte 33 layers, band 160
    R_UPARM_B = 436,      // byte 36 layers, band 160
    R_KNEE_A = 444,       // byte 42 layers, band 160
    R_KNEE_B = 452,       // byte 45 layers, band 160
    R_BOOTS = 460,        // byte 48 layers, band 128
    R_FOREARM = 476,      // byte 39 layers, band 128
    R_TATTOO = 480,       // byte 51 layers, band 32
    R_HAIR = 536,         // byte 18 hair layers, band 128
    R_B27 = 556,          // byte 27 layers, band 160
    R_ALT_HEAD = 576,     // alternative head layers, band 32
    R_BEARD_TEX = 588,    // s16 facial hair texture
    R_BEARD_PAL = 590,    // s16 facial hair palette
    R_DETAIL_TEX = 592,   // s16 face detail texture
    R_DETAIL_PAL = 594,   // s16 face detail palette
    R_FLAGS = 596,        // u8: 0x10 male, 0x20 marks stamped, 0x40 alternative head
    R_TONE = 597,         // u8 skin tone
    R_HAIR_COLOUR = 598,  // s8
    R_RECIPE = 599,       // u8: recipe (& 0x7F), 0x80 head wear before hair
    R_DETAIL_ROW = 620,   // s8 face detail row shift
    R_B27_ROW = 621,      // s8 byte 27 row shift
};

// Slot lists (0-ended bytes of part slots) in main data.
enum : u32 {
    L_BASE = 0x8004FD28,      // the 20 base-body slots
    L_OUTFIT_LO = 0x8004FD50,
    L_OUTFIT_UP = 0x8004FD70,
    L_HEADWEAR = 0x8004FD7C,
    L_ALT_HEAD = 0x8004FD90,
    L_TATTOO = 0x8004FD94,
    L_ARMWEAR = 0x8004FDAC,
    L_UPARM_A = 0x8004FDB4,
    L_UPARM_B = 0x8004FDB8,
    L_FOREARM_B = 0x8004FDBC,
    L_FOREARM_A = 0x8004FDC0,
    L_KNEE_A = 0x8004FDC4,
    L_KNEE_B = 0x8004FDC8,
    L_BOOTS = 0x8004FDD0,
    L_HAIR = 0x8004FDD8,
    L_B27 = 0x8004FDE0,
};

// Texture slots within the 1456-byte model buffer (52 bytes each): part 3 the chest, part 20 the face.
enum : u32 { TEX_CHEST = 3 * 52, TEX_FACE = 20 * 52 };

inline void gfx(u32 at, u32 w0, u32 w1) {
    mem_w32(at, w0);
    mem_w32(at + 4, w1);
}

// The mark textures: file 26 on the face and 27 on the chest, palettes (pal_face, pal_chest) by class. Shared by
// model_build_textures and texture_stamp_by_class (each inlines it in the original).
inline void mark_palettes(u32 cls, u16 &pal_face, u16 &pal_chest, bool seven_is_case) {
    // 0x80055CD0 (model_build_textures, 8 cases) / 0x80055CF0 (texture_stamp_by_class, 7 cases): class 0-5 ->
    // (14, 15) .. (24, 25); 6 -> (12, 13); 7 / out of range -> (10, 11) in model_build_textures, (12, 13) in
    // texture_stamp_by_class.
    if (cls < 6) {
        pal_face = (u16)(14 + 2 * cls);
        pal_chest = (u16)(15 + 2 * cls);
    } else if (cls == 6 || !seven_is_case) {
        pal_face = 12;
        pal_chest = 13;
    } else {
        pal_face = 10;
        pal_chest = 11;
    }
}

}  // namespace

// N64 0x80019D88: stamps a slot's texture layers into its part textures and records each list's recolour keys.
// `rec` is the slot's 624-byte model record (0x800A8980 + 624 * slot); textures are the slot's 52-byte texture slots
// in 0x800A4050 + 1456 * slot. Order:
//  1. the face detail (+592 texture, +594 palette, when +592 > 0) on the face (slot 20) at band 96, 32 colours,
//     shifted by +620 rows; the tattoos (+480, slots 0x8004FD94, skin tone +597).
//  2. 8 recipe steps from 0x8004FDF8 + 8 * (+599 & 0x7F) (jump table 0x80055CB0; a step >= 8 does nothing):
//     0 lower outfit (+224, band 64), 1 upper outfit (+292, 96), 2 forearm item (+476 on 0x8004FDC0 then on
//     0x8004FDBC, 128), 3 boots (+460, 128), 4 byte 27 (+556, 160, shifted +621 rows), 5 upper-arm items (+428 then
//     +436, 160), 6 knee pads (+444 then +452, 160), 7 arm wear (+404, 192).
//  3. with record flag 0x20 the marks: texture 26 on the face and 27 on the chest at band 192, palettes by the class
//     0x800A9458[slot] (7, from blood_stamp_apply, gives (10, 11): the blood).
//  4. +599 bit 0x80: head wear (+336, band 224), facial hair (+588 / +590, band 128 on the face), hair (+536);
//     else facial hair, hair, then head wear.
//  5. flag 0x40: the alternative head (+576, band 32).
//  6. layer_palette_keys on the lists into the per-slot key table 0x80077120 + 42 * slot (bytes +0..+10, u16 keys
//     from +12): n = 2 for lower outfit, upper outfit, boots, head wear (on the base slot list 0x8004FD28) and, without
//     flag 0x40, the alternative head ORed into the head wear byte (keys to the sink 0x800771C8 when the head wear's
//     first key word is set); n = 1 for arm wear, knee pads, forearm, upper arms and, with flag 0x40, the alternative
//     head.
void model_build_textures(s16 slot, u32 rec) {
    u32 buf = A_MODEL_BUF + 1456u * (u32)(s32)slot;  // s6
    if (mem_s16(rec + R_DETAIL_TEX) > 0)
        texture_stamp_layer(buf + TEX_FACE, (u16)mem_s16(rec + R_DETAIL_TEX), (u16)mem_s16(rec + R_DETAIL_PAL), 96, 32,
                            mem_s8(rec + R_DETAIL_ROW), 0);
    tattoo_layers_stamp(slot, rec + R_TATTOO, L_TATTOO, mem_u8(rec + R_TONE));
    for (u32 i = 0; i < 8; i++) {
        u32 step = mem_u8(A_RECIPES + ((u32)(mem_u8(rec + R_RECIPE) & 0x7F) << 3) + i);
        switch (step) {
        case 0:
            layers_stamp(slot, rec + R_OUTFIT_LO, L_OUTFIT_LO, 64, 0);
            break;
        case 1:
            layers_stamp(slot, rec + R_OUTFIT_UP, L_OUTFIT_UP, 96, 0);
            break;
        case 2:  // the forearm item's one list drawn on both forearms
            layers_stamp(slot, rec + R_FOREARM, L_FOREARM_A, 128, 0);
            layers_stamp(slot, rec + R_FOREARM, L_FOREARM_B, 128, 0);
            break;
        case 3:
            layers_stamp(slot, rec + R_BOOTS, L_BOOTS, 128, 0);
            break;
        case 4:
            layers_stamp(slot, rec + R_B27, L_B27, 160, mem_s8(rec + R_B27_ROW));
            break;
        case 5:
            layers_stamp(slot, rec + R_UPARM_A, L_UPARM_A, 160, 0);
            layers_stamp(slot, rec + R_UPARM_B, L_UPARM_B, 160, 0);
            break;
        case 6:
            layers_stamp(slot, rec + R_KNEE_A, L_KNEE_A, 160, 0);
            layers_stamp(slot, rec + R_KNEE_B, L_KNEE_B, 160, 0);
            break;
        case 7:
            layers_stamp(slot, rec + R_ARMWEAR, L_ARMWEAR, 192, 0);
            break;
        default:
            break;
        }
    }
    if (mem_u8(rec + R_FLAGS) & 0x20) {
        u16 pf, pc;
        mark_palettes(mem_u8(A_MARK_CLASS + (u32)(s32)slot), pf, pc, true);
        u32 off = 1456u * (u32)(s32)slot;
        texture_stamp_layer(off + A_MODEL_BUF + TEX_FACE, 26, pf, 192, 32, 0, 0);   // 0x800A4460
        texture_stamp_layer(off + A_MODEL_BUF + TEX_CHEST, 27, pc, 192, 32, 0, 0);  // 0x800A40EC
    }
    if (mem_u8(rec + R_RECIPE) & 0x80) {
        layers_stamp(slot, rec + R_HEADWEAR, L_HEADWEAR, 224, 0);
        if (mem_s16(rec + R_BEARD_TEX) > 0)
            texture_stamp_layer(buf + TEX_FACE, (u16)mem_s16(rec + R_BEARD_TEX), (u16)mem_s16(rec + R_BEARD_PAL), 128,
                                32, 0, 0);
        hair_layers_stamp(slot, rec + R_HAIR, L_HAIR, mem_s8(rec + R_HAIR_COLOUR));
    } else {
        if (mem_s16(rec + R_BEARD_TEX) > 0)
            texture_stamp_layer(buf + TEX_FACE, (u16)mem_s16(rec + R_BEARD_TEX), (u16)mem_s16(rec + R_BEARD_PAL), 128,
                                32, 0, 0);
        hair_layers_stamp(slot, rec + R_HAIR, L_HAIR, mem_s8(rec + R_HAIR_COLOUR));
        layers_stamp(slot, rec + R_HEADWEAR, L_HEADWEAR, 224, 0);
    }
    if (mem_u8(rec + R_FLAGS) & 0x40)
        layers_stamp(slot, rec + R_ALT_HEAD, L_ALT_HEAD, 32, 0);

    u32 k = A_PAL_KEYS + 42u * (u32)(s32)slot;
    mem_w8(k + 0, layer_palette_keys(slot, rec + R_OUTFIT_LO, L_OUTFIT_LO, k + 12, 2));  // keys 0x8007712C
    mem_w8(k + 1, layer_palette_keys(slot, rec + R_OUTFIT_UP, L_OUTFIT_UP, k + 16, 2));  // 0x80077130
    mem_w8(k + 3, layer_palette_keys(slot, rec + R_BOOTS, L_BOOTS, k + 24, 2));          // 0x80077138
    mem_w8(k + 2, layer_palette_keys(slot, rec + R_HEADWEAR, L_BASE, k + 20, 2));        // 0x80077134
    if (!(mem_u8(rec + R_FLAGS) & 0x40)) {
        u32 keys = mem_u16(k + 20) != 0 ? A_PAL_KEYS_SINK : k + 20;
        u8 r = layer_palette_keys(slot, rec + R_ALT_HEAD, L_ALT_HEAD, keys, 2);
        mem_w8(k + 2, (u8)(mem_u8(k + 2) | r));
    }
    mem_w8(k + 4, layer_palette_keys(slot, rec + R_ARMWEAR, L_ARMWEAR, k + 28, 1));    // 0x8007713C
    mem_w8(k + 8, layer_palette_keys(slot, rec + R_KNEE_A, L_KNEE_A, k + 36, 1));      // 0x80077144
    mem_w8(k + 9, layer_palette_keys(slot, rec + R_KNEE_B, L_KNEE_B, k + 38, 1));      // 0x80077146
    mem_w8(k + 7, layer_palette_keys(slot, rec + R_FOREARM, L_FOREARM_B, k + 34, 1));  // 0x80077142
    mem_w8(k + 5, layer_palette_keys(slot, rec + R_UPARM_A, L_UPARM_A, k + 30, 1));    // 0x8007713E
    mem_w8(k + 6, layer_palette_keys(slot, rec + R_UPARM_B, L_UPARM_B, k + 32, 1));    // 0x80077140
    if (mem_u8(rec + R_FLAGS) & 0x40)
        mem_w8(k + 10, layer_palette_keys(slot, rec + R_ALT_HEAD, L_ALT_HEAD, k + 40, 1));  // 0x80077148
}

// N64 0x8001A4A4: a fixed 63-byte appearance for a non-wrestler kind `a3` (name and bank unused): zeroed (mem_zero,
// on the caller's stack copy), then
//  1: body 0, outfit 18, face 86, hair colour 4, hair 1, facial hair 1, forearm 1, boots 1, byte 60 = 84;
//  2: body 6, outfit 18, upper 78, head 8, face 73, hair 23 / colour 1, facial hair 60, boots 1, byte 60 = 85;
//  3: body 2, skin tone 3, outfit 127, byte 27 = 13, arm wear 6 / colour 3, boots 21, byte 60 = 82.
// Other kinds (0 and below, 4 and up) stay all zero. Which kind is the referee is not settled here.
void appearance_fixed(s16 name, s16 bank, u8 *appearance, s32 a3) {
    (void)name;
    (void)bank;
    for (s32 i = 0; i < 63; i++)  // mem_zero(appearance, 63)
        appearance[i] = 0;
    u8 *a = appearance;
    if (a3 == 1) {
        a[3] = 18;
        a[15] = 86;
        a[19] = 4;
        a[0] = 0;
        a[39] = 1;
        a[48] = 1;
        a[18] = 1;
        a[21] = 1;
        a[60] = 84;
    } else if (a3 < 2) {
        return;
    } else if (a3 == 2) {
        a[0] = 6;
        a[3] = 18;
        a[6] = 78;
        a[12] = 8;
        a[15] = 73;
        a[18] = 23;
        a[21] = 60;
        a[48] = 1;
        a[19] = 1;
        a[60] = 85;
    } else if (a3 == 3) {
        a[0] = 2;
        a[3] = 127;
        a[30] = 6;
        a[48] = 21;
        a[27] = 13;
        a[1] = 3;
        a[31] = 3;
        a[60] = 82;
    }
}

// N64 0x8001A5C4: copies a slot's 42-byte recolour-key record (0x80077120 + 42 * slot, model_build_textures) to dst:
// an inlined struct copy (16-byte blocks, unaligned lwl / lwr when either side is not word-aligned, then 8 bytes and
// a halfword).
void palette_keys_copy(s16 slot, u32 dst) {
    u32 src = A_PAL_KEYS + 42u * (u32)(s32)slot;
    for (u32 i = 0; i < 42; i++)
        mem_w8(dst + i, mem_u8(src + i));
}

// N64 0x8001A7B0: stamps the mark of object class 0x8009FF78[obj] on a slot's model (the overlay's
// move_texture_stamp, through host_texture_stamp), unless the match is being reloaded for an area change (0x801594D8):
// texture 26 on the face and 27 on the chest at band 192 with palettes (14, 15) .. (24, 25) for classes 0-5, (12, 13)
// otherwise (jump table 0x80055CF0); then the record's flag 0x20 and the class into 0x800A9458[slot] so
// model_build_textures redoes it.
void texture_stamp_by_class(s16 slot, s16 obj) {
    if (mem_s32(A_MATCH_NO_BLOOD) != 0)
        return;
    u16 pf, pc;
    mark_palettes(mem_u8(A_OBJ_CLASS + (u32)(s32)obj), pf, pc, false);
    u32 off = 1456u * (u32)(s32)slot;
    texture_stamp_layer(off + A_MODEL_BUF + TEX_FACE, 26, pf, 192, 32, 0, 0);
    texture_stamp_layer(off + A_MODEL_BUF + TEX_CHEST, 27, pc, 192, 32, 0, 0);
    u32 f = A_MODEL_REC + R_FLAGS + 624u * (u32)(s32)slot;  // 0x800A8BD4
    mem_w8(f, (u8)(mem_u8(f) | 0x20));
    mem_w8(A_MARK_CLASS + (u32)(s32)slot, mem_u8(A_OBJ_CLASS + (u32)(s32)obj));
}

// N64 0x8001A948: 1 when the slot's model record has no male flag (0x10 of +596), else 0 (sfx_play_slot: voice
// picks).
s32 slot_is_female(s16 slot) {
    return (mem_u8(A_MODEL_REC + R_FLAGS + 624u * (u32)(s32)slot) & 0x10) == 0 ? 1 : 0;
}

// N64 0x8001A97C: 64 when hair style `hair`'s layer list (0x8004918C[hair]) has 0 in its s16 at +8, else 0;
// appearance_build accepts facial hair (byte 21) only below this, so some hair styles allow none.
s32 facial_hair_limit(s8 hair) {
    u32 list = mem_u32(A_HAIR_LISTS + (u32)((s32)hair << 2));
    return (mem_s16(list + 8) == 0 ? 1 : 0) << 6;
}

namespace {

// The 38 appearance bytes kept in the 23-byte packed form, with their bit widths (183 bits of 184), in stream order.
const u8 kPackField[38][2] = {
    {0, 5},  {1, 3},  {3, 7},  {4, 5},  {5, 5},  {6, 7},  {7, 5},  {8, 5},  {9, 5},  {10, 5},
    {11, 5}, {12, 4}, {15, 7}, {18, 5}, {19, 3}, {21, 6}, {24, 5}, {27, 5}, {30, 3}, {31, 5},
    {33, 3}, {34, 5}, {36, 3}, {37, 5}, {39, 3}, {40, 5}, {42, 4}, {43, 5}, {45, 4}, {46, 5},
    {48, 6}, {49, 5}, {50, 5}, {51, 5}, {54, 3}, {55, 5}, {57, 5}, {60, 7},
};

}  // namespace

// N64 0x8001A9A0: packs a 63-byte appearance into 23 bytes (bitstream, LSB first): the packed buffer is zeroed, then
// 38 bytes are written with the widths of kPackField (the original is 38 unrolled calls; each byte is read signed,
// lb). Bytes 2, 13, 14, 16, 17, 20, 22, 23, 25, 26, 28, 29, 32, 35, 38, 41, 44, 47, 52, 53, 56, 58, 59, 61, 62 are
// not kept.
void appearance_pack(const u8 *appearance, u32 packed) {
    BitStream bs;
    bitstream_init(&bs, packed, 23);
    mem_zero(packed, 23);
    for (s32 i = 0; i < 38; i++)
        bitstream_write(&bs, (u32)(s32)(s8)appearance[kPackField[i][0]], kPackField[i][1]);
}

// N64 0x8001AC44: unpacks 23 bytes into the 63-byte appearance (the 38 fields of appearance_pack, same widths and
// order); the bytes not kept are left as they were (the main-segment callers pass an unzeroed stack copy).
void appearance_unpack(u32 packed, u8 *appearance) {
    BitStream bs;
    bitstream_init(&bs, packed, 23);
    for (s32 i = 0; i < 38; i++)
        appearance[kPackField[i][0]] = (u8)bitstream_read(&bs, kPackField[i][1]);
}

// N64 0x8001AEE0: writes 3 display-list commands at dl (arena scenery set-up, ring_build / sub_8001C62C): render
// mode 0x00504240, then by the light tint flag 0x80047EB2 a one-cycle combiner or a two-cycle one, and the cycle type.
void scenery_modes_dl(u32 dl) {
    gfx(dl, 0xE200001C, 0x00504240);  // G_SETOTHERMODE_L render mode 0x00504240
    u32 c = dl + 8;
    if (mem_u16(A_LIGHT_TINTED) == 0) {
        gfx(c, 0xFCFFC3FF, 0xFF84FE7F);  // G_SETCOMBINE (one cycle)
        gfx(c + 8, 0xE3000A01, 0x00000000);  // G_SETOTHERMODE_H cycle type: G_CYC_1CYCLE
    } else {
        gfx(c, 0xFCFFC2A3, 0xF00CFE3F);  // G_SETCOMBINE (two cycles: the light tint)
        gfx(c + 8, 0xE3000A01, 0x00100000);  // G_SETOTHERMODE_H cycle type: G_CYC_2CYCLE
    }
}

// N64 0x8001AF80: for each of a mesh's vertices (count s8 +2, 16-byte vertices at +20): snaps its y (s16 +2) to one
// of five tiers above `base` by where it lies (>= 531: base + 540, >= 421: + 430, >= 311: + 320, >= 191: + 200, else
// + 90) and sets its alpha (+15) to `alpha`. Called with (255, 0) by ring_build (0x8001B548). A guess: the tiers of the stands.
void mesh_vtx_tiers(u32 mesh, u8 alpha, s32 base) {
    if (mem_s8(mesh + 2) <= 0)
        return;
    u32 v = mem_u32(mesh + 20);
    s32 i = 0;
    do {
        s16 y = mem_s16(v + 2);
        s32 ny;
        if (y >= 531)
            ny = base + 540;
        else if (y >= 421)
            ny = base + 430;
        else if (y >= 311)
            ny = base + 320;
        else if (y >= 191)
            ny = base + 200;
        else
            ny = base + 90;
        mem_w16(v + 2, (u16)ny);
        i++;
        mem_w8(v + 15, alpha);
        v += 16;
    } while ((s32)(s8)i < (s32)mem_s8(mesh + 2));
}

// N64 0x8001B018: starts the ring bounce for impact sound `id` (0-5, sfx_play_slot): target = 0x80050890[id >> 1]
// (-2, -4, -8), current = target * 0.5, step = (target - current) / 3 (sub_8001BDDC moves it).
void ring_bounce_start(u16 id) {
    u32 e = A_BOUNCE_TABLE + ((u32)(id >> 1) << 2);
    f32 t = mem_f32(e);
    mem_wf32(A_BOUNCE_TARGET, t);
    f32 cur = (f32)((f64)mem_f32(e) * 0.5);
    f32 d = t - cur;
    mem_wf32(A_BOUNCE_CUR, cur);
    mem_wf32(A_BOUNCE_VEL, (f32)((f64)d * 0.3333333333333333));
}

// N64 0x8001B080: sets the cage-shake timer 0x8007D794 (sfx_play_slot sets 20 for sounds 38 / 39); with a cage
// built, ring_tick (0x8001BDDC) counts it down, moving the 7 cage-wall nodes to y -2 / +2 by bit 1 of the count.
void wobble_timer_set(s16 frames) {
    mem_w16(A_WOBBLE_TIMER, (u16)frames);
}

// N64 0x8001B08C: starts the announce table's break animation: 0x8007D78C (state) = 1, +1 (frame) = 0, +2 (slow) = v,
// +3 (wait) = 2.
void announce_table_break(u8 v) {
    mem_w8(A_CROWD_MODE, 1);
    mem_w8(A_CROWD_B, 0);
    mem_w8(A_CROWD_ARG, v);
    mem_w8(A_CROWD_D, 2);
}

// N64 0x8001B0B8: places the announce table's 4 pieces (0x8007AC40, 220 bytes each) at their positions (0x800500B8:
// (-120, 0, -605), (0, 0, -545), (120, 0, -605), (0, 0, -605)), shows them (clears 0x80 of +24), then 0x8007D78C = 0.
void announce_table_reset() {
    for (u32 i = 0; i < 4; i++) {
        u32 p = A_CROWD_POS + 12 * i;
        u32 node = A_CROWD_NODES + NODE_SIZE * i;
        mtx_translate(node + NODE_MTX, mem_f32(p), mem_f32(p + 4), mem_f32(p + 8));
        mem_w8(node + NODE_FLAGS, (u8)(mem_u8(node + NODE_FLAGS) & 0x7F));
    }
    mem_w8(A_CROWD_MODE, 0);
}

// N64 0x8001B158: hides the announce table's 4 pieces (sets 0x80 of +24) and sets 0x8007D78C = 2.
void crowd_nodes_hide() {
    for (u32 i = 0; i < 4; i++) {
        u32 f = A_CROWD_NODES + NODE_FLAGS + NODE_SIZE * i;
        mem_w8(f, (u8)(mem_u8(f) | 0x80));
    }
    mem_w8(A_CROWD_MODE, 2);
}

// N64 0x8001B190: clears the hidden bit (0x80) of group `group`'s 3 nodes (flag bytes 0x8007B098 + 660 * group, 220
// apart): it shows that set of ring steps. Its neighbour 0x8001B1D8 (crowd_group_show, nm_ladder.cpp) sets the bit:
// that one hides them, despite its name.
void table_group_show(s32 group) {
    u32 f = A_CROWD_GROUPS + 660u * (u32)group;
    for (u32 i = 0; i < 3; i++) {
        mem_w8(f, (u8)(mem_u8(f) & 0x7F));
        f += NODE_SIZE;
    }
}

// N64 0x8001B220: builds the arena: clears both kind bytes (0x8007D796 / 0x8007D797), ropes_build, then for arenas
// 10 and up except 30 (the backstage areas) 0x8007D797 = 1, arena_scenery_show(0) (0x8001E7A4), the arena into
// 0x800A8968 and backstage_build(arena - 10, 1.0, the area's 4 floats at 0x80050690 + 16 * (arena - 10), 0x8001F2D8);
// else 0x8007D796 = 1 and ring_build(arena) (0x8001B548; the ring arenas, 30 included).
void arena_build(s32 arena) {
    s16 a = (s16)arena;
    mem_w8(A_ARENA_RING, 0);
    mem_w8(A_ARENA_BACKSTAGE, 0);
    ropes_build(a);
    if (a >= arena_id::FirstBackstage && a != arena_id::ReducedRing) {
        mem_w8(A_ARENA_BACKSTAGE, 1);
        arena_scenery_show(0);
        s16 idx = (s16)(arena - 10);
        u32 e = A_BACKSTAGE_VEC + (u32)((s32)idx << 4);
        f32 v[4];
        v[0] = mem_f32(e);
        v[1] = mem_f32(e + 4);
        v[2] = mem_f32(e + 8);
        v[3] = mem_f32(e + 12);
        mem_w16(A_ARENA_ID, (u16)arena);
        backstage_build(idx, 1.0f, v);
    } else {
        mem_w8(A_ARENA_RING, 1);
        ring_build(a);
    }
}

}  // namespace nm
