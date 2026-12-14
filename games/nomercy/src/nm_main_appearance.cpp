// Main-segment wrestler appearance code (0x80018A3C-0x80019D88): appearance_build expands a 63-byte appearance into
// the 624-byte model record, and the texture-layer helpers model_build_textures uses (band recolouring from the
// colour ramps, the layer palette key scan, and the layer / hair / tattoo stampers). See wrestler_models.md.
// Static decomp from the asm, not yet run against a recording; nothing calls these yet.
#include "nm_main_appearance.h"
#include "nm_libultra.h"
#include "nm_main_boot.h"
#include "nm_main_gfx_audio.h"
#include "nm_main_model_tex.h"
#include "nm_main_music.h"
#include "nm_main_textures.h"

namespace nm {

namespace {

enum : u32 {
    A_KEEP_FLAG20 = 0x800A8970,  // u8: nonzero keeps the record's flag 0x20 across appearance_build
    A_FLAG80_ON = 0x80091CB4,    // u8: with 0x8004FF90[head wear], sets record flag 0x80
    A_MATCH_MODE = 0x80097FD8,   // u8: == 3 sets the face override (+600) from 0x8004FE8C
    A_BODY_BUILD = 0x80048A48,        // s16[body type]: build (0-5 male, 6+ female)
    A_BASE_MESHES = 0x80048A78,  // u32[build]: 20 base meshes
    A_BASE_TEXIDX = 0x80048AA4,  // s16[body type]: index into A_BASE_TEXTURES
    A_BASE_TEXTURES = 0x80048AD4,  // u32[]: 20 base palette files (texture = palette + 1)
    A_HAIR_PALETTE = 0x8004912C,   // u16[hair colour]: hair / facial hair palette file
    A_HEADS_MALE = 0x8004913C,     // u32[byte 12] -> u32[byte 18] -> {u16 head mesh, u16 face mesh}
    A_HEADS_FEMALE = 0x80049148,   // as above, rows start at style 22 (the -88 byte offset)
    A_HAIR_LAYERS = 0x8004918C,    // u32[byte 18]: hair layer list
    A_FACIAL_HAIR = 0x800490AC,    // u16[byte 21]: facial hair texture
    A_LOWER_MESHES = 0x8004CF64,   // u32[lower kind] -> u32[build]: lower-outfit meshes
    A_LOWER_KIND = 0x8004CF98,     // u8[byte 3]: lower-outfit kind
    A_LOWER_LAYERS = 0x8004D018,   // u32[byte 3]: lower-outfit layer list (+35 u8: appearance_item_parts kind)
    A_UPARM_LAYERS = 0x8004D234,   // u32[byte 33 / 36]: upper-arm item layer list
    A_FACE_TEX = 0x8004D254,       // u16[byte 15]: face palette file (texture = + 1)
    A_FACE_ROW = 0x8004D354,       // u8[byte 15]: face row base for the face detail shift (+620)
    A_FACE_ROW27 = 0x8004D3CC,     // u8[byte 15]: face row base for byte 27's shift (+621)
    A_ARM_BUILD = 0x8004D4DC,      // s8[build]: arm-wear mesh column
    A_ARM_MESHES = 0x8004D4E8,     // u32[byte 30] -> u32[column]: arm-wear meshes
    A_ARM_LAYERS = 0x8004D508,     // u32[byte 30]: arm-wear layer list
    A_DETAIL_FILE = 0x8004D528,    // u16[byte 24]: face detail palette file (+594 adds the skin-tone step)
    A_DETAIL_ROW = 0x8004D568,     // u8[byte 24]: face detail row, subtracted from A_FACE_ROW
    A_UPPER_MESHES = 0x8004EB60,   // u32[upper kind] -> u32[build]: upper-outfit meshes
    A_UPPER_KIND = 0x8004EB98,     // u8[byte 6]: upper-outfit kind
    A_UPPER_LAYERS = 0x8004EC18,   // u32[byte 6]: upper-outfit layer list (+23 u8: appearance_item_parts kind)
    A_KNEE_LAYERS = 0x8004EE4C,    // u32[byte 42 / 45]: knee pad layer list
    A_B27_LAYERS = 0x8004EF84,     // u32[byte 27]: byte 27's layer list
    A_B27_ROW = 0x8004F004,        // s8[byte 27]: row, subtracted from A_FACE_ROW27 when >= 0
    A_BOOT_BUILD = 0x8004F26C,     // s8[build]: boot mesh column
    A_BOOT_MESHES = 0x8004F278,    // u32[boot kind] -> u32[column]
    A_BOOT_KIND = 0x8004F288,      // u8[byte 48]: boot kind (0 = no meshes)
    A_BOOT_LAYERS = 0x8004F2C8,    // u32[byte 48]: boot layer list
    A_HEAD_MESHES = 0x8004F824,    // u32[head wear kind] -> u32[build]
    A_HEAD_KIND = 0x8004F85C,      // s16[byte 9]: head wear mesh kind
    A_HEAD_LAYERS = 0x8004F89C,    // u32[byte 9]: head wear layer list (+34 s16 alt head + 65, +35 u8 colours kind)
    A_TATTOO_FILES = 0x8004FC48,   // u32[byte 51]: tattoo list (nonzero -> appearance_tattoos)
    A_FOREARM_LAYERS = 0x8004FCDC,  // u32[byte 39]: forearm item layer list
    A_SLOT_DEPTH = 0x8004FCFC,      // s8[part slot]: the slot texture's depth (8 = CI8; 0 none, 4 for slot 21)
    A_SLOTS_LOWER = 0x8004FD40,     // slot lists (0-ended bytes) ...
    A_SLOTS_LOWER_L = 0x8004FD50,
    A_SLOTS_UPPER = 0x8004FD64,
    A_SLOTS_UPPER_L = 0x8004FD70,
    A_SLOTS_HEAD = 0x8004FD7C,
    A_SLOTS_ARM = 0x8004FDA4,
    A_SLOTS_ARM_L = 0x8004FDAC,
    A_SLOTS_UPARM_R = 0x8004FDB4,
    A_SLOTS_UPARM_L = 0x8004FDB8,
    A_SLOTS_FOREARM = 0x8004FDBC,
    A_SLOTS_KNEE_R = 0x8004FDC4,
    A_SLOTS_KNEE_L = 0x8004FDC8,
    A_SLOTS_BOOT = 0x8004FDCC,
    A_SLOTS_BOOT_L = 0x8004FDD0,
    A_SLOTS_HAIR = 0x8004FDD8,
    A_SLOTS_B27 = 0x8004FDE0,
    A_RECIPE_UPPER = 0x8004FE58,  // u8[upper kind]: recipe row
    A_RECIPE_LOWER = 0x8004FE68,  // u8[lower kind]: recipe column
    A_RECIPE = 0x8004FE78,        // u8[6 * row + column]: layer recipe -> +599
    A_FACE_MODE3 = 0x8004FE8C,    // u16[byte 15]: face override (+600) in mode 3
    A_ONE_PIECE = 0x8004FFAA,       // u8[lower item]: nonzero = a female build with lower item >= 70 needs no upper
    A_FLAG80_HEAD = 0x8004FF90,     // u8[head wear]: record flag 0x80 (with A_FLAG80_ON)
    A_HEAD_FIRST = 0x8004FFB0,      // u8[head wear]: recipe | 0x80 (head wear stamped before hair)
    A_ALT_HEAD_HEAD = 0x8004FFD0,   // u8[head wear]: record flag 0x40 (byte 54 picks an alternative head)
    A_RAMP_MASK = 0x8005002C,       // u16[2]: band key masks (0x07C1 colour 1, 0x003F colour 2)
    A_RAMP_SHIFT = 0x80050030,      // u8[2]: their shifts (6, 1)
    A_RAMP_PENDING = 0x80050034,    // u32: nonzero until the ramps (file 4341) are loaded (1 in the image)
    A_RAMPS = 0x80076D20,           // u16[32 colours][16 shades] RGBA5551: archive file 4341
    A_MODEL_BUF = 0x800A4050,       // per-slot model buffer, 1456 bytes a slot: 28 texture slots of 52 bytes
};

// Model record offsets (624 bytes; part slot k at +8k: u16 mesh, u16 texture, u16 palette, colour bytes).
enum : u32 {
    REC_SIZE = 624, REC_FLAGS = 596, REC_TONE = 597, REC_HAIR_COLOUR = 598, REC_RECIPE = 599, REC_FACE_MODE3 = 600,
    REC_PAL_WORDS = 602, REC_FACE_SHIFT = 620, REC_B27_SHIFT = 621, REC_FACIAL_TEX = 588, REC_FACIAL_PAL = 590,
    REC_DETAIL_FILE = 592, REC_DETAIL_PAL = 594,
};

constexpr u32 MODEL_BUF_SIZE = 1456, TEX_SLOT_SIZE = 52, TEX_SLOT_PAL = 36;

// The byte a lb / lbu reads from the stack copy, sign-extended (lb) as the original indexes its tables.
inline s32 sb(const u8 *app, int i) { return (s8)app[i]; }

}  // namespace

// N64 0x80018A3C: expands the 63-byte appearance `appearance` (21 triplets of item, colour 1, colour 2; see
// wrestler_models.md) into the 624-byte model record `rec` (0x800A8980 + 624 * slot):
//  - keeps flag 0x20 of +596 when 0x800A8970 is set, zeroes the record, copies the appearance to the stack;
//  - +597 skin tone (byte 1) and +598 hair colour (byte 19), 0 when 8 or more; clears the three palette words +602;
//  - lower outfit item = byte 3 (0 when >= 128), upper = byte 6 (0 when >= 125); a female build (>= 6) with no
//    upper item gets item 78 unless lower item >= 70 and 0x8004FFAA[lower] is set (a guess:
//    a one-piece); head wear = byte 9 (0 when >= 32): 0x8004FFD0 sets flag 0x40 (alternative head), head wear 12
//    clears the upper item, 0x8004FF90 and 0x80091CB4 set flag 0x80;
//  - hair layers (byte 18 < 32), the base body (appearance_body), neck mesh 5375 / texture 8042, head texture 8044
//    (female 8046) with skin palette 8043 (8045);
//  - head and face meshes from byte 12 / 18 (or appearance_alt_head(byte 54 - 1) when flag 0x40 and byte 54 is
//    1-9), the face texture (byte 15 < 127);
//  - items: lower outfit (meshes, layers, colours), upper outfit, arm wear (byte 30 == 7 sets flag 0x08), head
//    wear (meshes, layers, colours; its layer list's s16 +34 >= 72 -> appearance_alt_head(+34 - 65); head wear 28,
//    30, 31 put row 0's face mesh in slot 20: style 0 male, style 22 female), upper-arm items, tattoos (appearance_tattoos), forearm item, knee
//    pads, boots;
//  - face detail (byte 24 1-31: +592 file, +594 file + skin-tone step 1 / 2 / 3, +620 row shift), byte 27's layers
//    and row shift (+621), facial hair (byte 21 below facial_hair_limit(byte 18): +588 / +590);
//  - flag 0x10 for a male build, +600 face override in mode 3 (0x80097FD8), +599 the layer recipe (| 0x80 when
//    0x8004FFB0[head wear]: head wear before hair).
void appearance_build(const u8 *appearance, u32 rec) {
    // 0x80018A3C: flag 0x20 survives only when 0x800A8970 is set.
    u8 keep = 0;
    if (mem_u8(A_KEEP_FLAG20) != 0) keep = mem_u8(rec + REC_FLAGS) & 0x20;
    mem_zero(rec, REC_SIZE);
    mem_w8(rec + REC_FLAGS, keep);
    // mem_copy(appearance, sp+16, 63): the stack copy every callee below gets pointers into.
    u8 app[64] = {};
    for (int i = 0; i < 63; ++i) app[i] = appearance[i];

    u8 tone = app[1];
    mem_w8(rec + REC_TONE, tone);
    if (tone >= 8) mem_w8(rec + REC_TONE, 0);
    u8 hcol = app[19];
    mem_w8(rec + REC_HAIR_COLOUR, hcol);
    if (hcol >= 8) mem_w8(rec + REC_HAIR_COLOUR, 0);
    for (u32 i = 0; i < 3; ++i) mem_w16(rec + REC_PAL_WORDS + 2 * i, 0);

    // 0x80018AF4: the lower (byte 3) and upper (byte 6) items, sign-extended then clamped unsigned (negative -> 0).
    s32 lower = sb(app, 3);
    lower = ((u32)lower < 128) ? lower : 0;  // s4
    s32 upper = sb(app, 6);
    upper = ((u32)upper < 125) ? upper : 0;  // s1
    const s16 build = mem_s16(A_BODY_BUILD + 2 * sb(app, 0));  // s6
    if (build >= 6 && (s16)upper == 0) {
        // Female build with no upper item: item 78 unless the lower item is >= 70 and flagged.
        const s32 lo = (s16)lower;
        if (lo < 70)
            upper = 78;
        else if (mem_u8(A_ONE_PIECE + lo) == 0)
            upper = 78;
    }
    // 0x80018B84: head wear (byte 9).
    s32 head = sb(app, 9);
    head = ((u32)head < 32) ? head : 0;  // fp
    const s32 h16 = (s16)head;
    if (mem_u8(A_ALT_HEAD_HEAD + h16) != 0) mem_w8(rec + REC_FLAGS, mem_u8(rec + REC_FLAGS) | 0x40);
    if (h16 == 12) upper = 0;  // head wear 12 drops the upper item
    if (mem_u8(A_FLAG80_HEAD + h16) != 0 && mem_u8(A_FLAG80_ON) != 0)
        mem_w8(rec + REC_FLAGS, mem_u8(rec + REC_FLAGS) | 0x80);

    // 0x80018C00: hair layers on head, face, chest, back.
    if (app[18] < 32)
        appearance_layers(app + 18, rec + 536, mem_u32(A_HAIR_LAYERS + 4 * sb(app, 18)), A_SLOTS_HAIR);

    // 0x80018C34: base body meshes and textures.
    appearance_body(app, rec, mem_u32(A_BASE_MESHES + 4 * build),
                  mem_u32(A_BASE_TEXTURES + 4 * mem_s16(A_BASE_TEXIDX + 2 * sb(app, 0))));
    mem_w16(rec + 32, 5375);  // slot 4 (neck) mesh
    mem_w16(rec + 34, 8042);  // neck texture
    mem_w16(rec + 36, (build < 6) ? 8043 : 8045);  // neck palette: the skin
    if (build < 6) {
        mem_w16(rec + 44, 8043);  // head palette
        mem_w16(rec + 42, 8044);  // head texture
    } else {
        mem_w16(rec + 44, 8045);
        mem_w16(rec + 42, 8046);
    }

    // 0x80018CD4: head (slot 5) and face (slot 20) meshes.
    const u8 alt = app[54];
    bool alt_done = false;
    if ((u32)(alt - 1) < 9 && (mem_u8(rec + REC_FLAGS) & 0x40)) {
        appearance_alt_head(rec, app, build, (s16)((s8)alt - 1));
        alt_done = true;
    }
    if (!alt_done) {
        if (build < 6) {
            mem_w16(rec + 40, mem_u16(mem_u32(mem_u32(A_HEADS_MALE + 4 * sb(app, 12)) + 4 * sb(app, 18))));
            mem_w16(rec + 160, mem_u16(mem_u32(mem_u32(A_HEADS_MALE + 4 * sb(app, 12)) + 4 * sb(app, 18)) + 2));
        } else {
            mem_w16(rec + 40, mem_u16(mem_u32(mem_u32(A_HEADS_FEMALE + 4 * sb(app, 12)) + 4 * sb(app, 18) - 88)));
            mem_w16(rec + 160,
                    mem_u16(mem_u32(mem_u32(A_HEADS_FEMALE + 4 * sb(app, 12)) + 4 * sb(app, 18) - 88) + 2));
        }
        mem_w16(rec + 168, 0);  // slot 21 (extra head piece): no mesh, texture, palette
        mem_w16(rec + 172, 0);
        mem_w16(rec + 170, 0);
    }

    // 0x80018DF8: face texture / palette (slot 20).
    if (app[15] < 127) {
        mem_w16(rec + 162, (u16)(mem_u16(A_FACE_TEX + 2 * sb(app, 15)) + 1));
        mem_w16(rec + 164, mem_u16(A_FACE_TEX + 2 * sb(app, 15)));
    }

    // 0x80018E38: lower outfit (byte 3; item 0 is plain trunks).
    const s32 lo = (s16)lower;
    const u16 lower_kind = mem_u8(A_LOWER_KIND + lo);  // sp+86
    const s32 b16 = build;                              // s7
    appearance_meshes(rec, mem_u32(mem_u32(A_LOWER_MESHES + 4 * lower_kind) + 4 * b16), A_SLOTS_LOWER);
    appearance_layers(app + 3, rec + 224, mem_u32(A_LOWER_LAYERS + 4 * lo), A_SLOTS_LOWER_L);
    const u8 build_b = (u8)build;
    appearance_item_parts(rec, app + 4, build_b, mem_u8(mem_u32(A_LOWER_LAYERS + 4 * lo) + 35));

    // 0x80018EC8: upper outfit (byte 6, or the defaults above). The kind is read even for item 0.
    const s32 up = (s16)upper;
    const u16 upper_kind = mem_u8(A_UPPER_KIND + up);  // sp+94
    if (up != 0) {
        appearance_meshes(rec, mem_u32(mem_u32(A_UPPER_MESHES + 4 * upper_kind) + 4 * b16), A_SLOTS_UPPER);
        appearance_layers(app + 6, rec + 292, mem_u32(A_UPPER_LAYERS + 4 * up), A_SLOTS_UPPER_L);
        appearance_item_parts(rec, app + 7, build_b, mem_u8(mem_u32(A_UPPER_LAYERS + 4 * up) + 23));
    }

    // 0x80018F4C: arm wear (byte 30, 1-7); item 7 sets flag 0x08.
    if ((u32)(app[30] - 1) < 7) {
        const s32 col = mem_s8(A_ARM_BUILD + b16);
        appearance_meshes(rec, mem_u32(mem_u32(A_ARM_MESHES + 4 * sb(app, 30)) + 4 * col), A_SLOTS_ARM);
        appearance_layers(app + 30, rec + 404, mem_u32(A_ARM_LAYERS + 4 * sb(app, 30)), A_SLOTS_ARM_L);
        if (sb(app, 30) == 7) mem_w8(rec + REC_FLAGS, mem_u8(rec + REC_FLAGS) | 0x08);
    }

    // 0x80018FE0: head wear (byte 9): meshes and layers on 0x8004FD7C (incl. slot 21), colours.
    const s32 hw = (s16)head;  // s4
    if (hw != 0) {
        const s32 bs = build;  // s5
        appearance_meshes(rec, mem_u32(mem_u32(A_HEAD_MESHES + 4 * mem_s16(A_HEAD_KIND + 2 * hw)) + 4 * bs),
                          A_SLOTS_HEAD);
        appearance_layers(app + 9, rec + 336, mem_u32(A_HEAD_LAYERS + 4 * hw), A_SLOTS_HEAD);
        appearance_item_parts(rec, app + 10, build_b, mem_u8(mem_u32(A_HEAD_LAYERS + 4 * hw) + 35));
        const s16 alt_ix = mem_s16(mem_u32(A_HEAD_LAYERS + 4 * hw) + 34);
        if (alt_ix >= 72) appearance_alt_head(rec, app, (s16)bs, (s16)(alt_ix - 65));
        if (hw == 28 || hw == 30 || hw == 31) {
            // The face mesh (slot 20) of the first row of the head shape's table: style 0 for a male build, style 22
            // for a female one (0x80049148 read without the normal path's -88 bias, 0x80018DB4).
            const u32 rows = (bs < 6) ? mem_u32(A_HEADS_MALE + 4 * sb(app, 12)) : mem_u32(A_HEADS_FEMALE + 4 * sb(app, 12));
            mem_w16(rec + 160, mem_u16(mem_u32(rows) + 2));
        }
    }

    // 0x80019108: upper-arm items (bytes 33 / 36, 1-7).
    if ((u32)(app[33] - 1) < 7)
        appearance_layers(app + 33, rec + 428, mem_u32(A_UPARM_LAYERS + 4 * sb(app, 33)), A_SLOTS_UPARM_R);
    if ((u32)(app[36] - 1) < 7)
        appearance_layers(app + 36, rec + 436, mem_u32(A_UPARM_LAYERS + 4 * sb(app, 36)), A_SLOTS_UPARM_L);
    // 0x80019178: tattoos / body paint (byte 51, 1-29) when the item has a list.
    if ((u32)(app[51] - 1) < 29 && mem_u32(A_TATTOO_FILES + 4 * sb(app, 51)) != 0) appearance_tattoos(rec, app);
    // 0x800191AC: forearm item (byte 39, 1-7), knee pads (bytes 42 / 45, 1-15).
    if ((u32)(app[39] - 1) < 7)
        appearance_layers(app + 39, rec + 476, mem_u32(A_FOREARM_LAYERS + 4 * sb(app, 39)), A_SLOTS_FOREARM);
    if ((u32)(app[42] - 1) < 15)
        appearance_layers(app + 42, rec + 444, mem_u32(A_KNEE_LAYERS + 4 * sb(app, 42)), A_SLOTS_KNEE_R);
    if ((u32)(app[45] - 1) < 15)
        appearance_layers(app + 45, rec + 452, mem_u32(A_KNEE_LAYERS + 4 * sb(app, 45)), A_SLOTS_KNEE_L);
    // 0x80019254: boots (byte 48 < 64): meshes when the boot kind is nonzero, then layers.
    if (app[48] < 64) {
        const u8 kind = mem_u8(A_BOOT_KIND + sb(app, 48));
        if (kind != 0) {
            const s32 col = mem_s8(A_BOOT_BUILD + (s32)build);
            appearance_meshes(rec, mem_u32(mem_u32(A_BOOT_MESHES + 4 * kind) + 4 * col), A_SLOTS_BOOT);
        }
        appearance_layers(app + 48, rec + 460, mem_u32(A_BOOT_LAYERS + 4 * sb(app, 48)), A_SLOTS_BOOT_L);
    }

    // 0x800192E0: face detail (byte 24, 1-31): file, palette = file + skin-tone step (1 tones 0-3, 2 4-5, 3 6-7),
    // and the row shift face row - detail row.
    if ((u32)(app[24] - 1) < 31) {
        const s32 t = mem_s8(rec + REC_TONE);
        u16 step;
        if (t < 4)
            step = 1;
        else
            step = (t < 6) ? 2 : 3;  // (-(!(t < 6)) & 3) | 2
        mem_w16(rec + REC_DETAIL_FILE, mem_u16(A_DETAIL_FILE + 2 * sb(app, 24)));
        mem_w16(rec + REC_DETAIL_PAL, (u16)(mem_u16(A_DETAIL_FILE + 2 * sb(app, 24)) + step));
        const s32 face = sb(app, 15);
        if (face < 118) {
            const s32 det = sb(app, 24);
            if (det < 32) mem_w8(rec + REC_FACE_SHIFT, (u8)(mem_u8(A_FACE_ROW + face) - mem_u8(A_DETAIL_ROW + det)));
        }
    } else {
        mem_w16(rec + REC_DETAIL_FILE, 0);
    }

    // 0x80019390: byte 27 (1-31): layers on head, face, chest and its row shift.
    if ((u32)(app[27] - 1) < 31) {
        appearance_layers(app + 27, rec + 556, mem_u32(A_B27_LAYERS + 4 * sb(app, 27)), A_SLOTS_B27);
        const s32 face = sb(app, 15);
        if (face < 118) {
            const s32 it = sb(app, 27);
            if (it < 32) {
                const s32 row = mem_s8(A_B27_ROW + it);
                if (row >= 0) mem_w8(rec + REC_B27_SHIFT, (u8)(mem_u8(A_FACE_ROW27 + face) - row));
            }
        }
    }

    // 0x80019410: facial hair (byte 21), only below the hair style's limit (64, or 0 when the style has a face
    // layer); texture from 0x800490AC, palette = the hair colour's.
    const s32 facial = sb(app, 21);
    if (facial >= 0) {
        if (facial < facial_hair_limit((s8)app[18])) {
            const u16 tex = mem_u16(A_FACIAL_HAIR + 2 * sb(app, 21));
            const s32 hc = mem_s8(rec + REC_HAIR_COLOUR);
            mem_w16(rec + REC_FACIAL_TEX, tex);
            mem_w16(rec + REC_FACIAL_PAL, mem_u16(A_HAIR_PALETTE + 2 * hc));
        }
    }

    // 0x80019468: flag 0x10 = male build.
    if (build < 6)
        mem_w8(rec + REC_FLAGS, mem_u8(rec + REC_FLAGS) | 0x10);
    else
        mem_w8(rec + REC_FLAGS, mem_u8(rec + REC_FLAGS) & 0xEF);
    if (mem_u8(A_MATCH_MODE) == 3)
        mem_w16(rec + REC_FACE_MODE3, mem_u16(A_FACE_MODE3 + 2 * sb(app, 15)));
    else
        mem_w16(rec + REC_FACE_MODE3, 0);

    // 0x800194BC: the layer recipe from the upper and lower outfit kinds.
    const u8 recipe = mem_u8(A_RECIPE + 6 * mem_u8(A_RECIPE_UPPER + upper_kind) + mem_u8(A_RECIPE_LOWER + lower_kind));
    mem_w8(rec + REC_RECIPE, recipe);
    if (mem_u8(A_HEAD_FIRST + (s16)head) != 0) mem_w8(rec + REC_RECIPE, (u8)(recipe | 0x80));
}

// N64 0x80019550: recolours band `band` (16 colours) of part slot `part`'s palette (model buffer 0x800A4050 +
// 1456 * slot + 52 * part, +36 the palette) with the layer entry's two colours (`layer` +2 / +3, s8). Loads the
// ramps (archive file 4341, 32 colours x 16 shades) into 0x80076D20 first when 0x80050034 is set, and clears it.
// For colour i (0, 1) > 0: each band entry whose key (entry + 16) is >= 2 and lies only in mask i (0x07C1 / 0x003F)
// becomes ramp shade 15 - (((key & mask) >> shift) >> 1) of colour i (shift 6 / 1), or 0x0001 (near-black, alpha
// set) when colour i >= 32.
// Two entry points share the body: the N64-address one (layers_stamp: the entry is in the model record) and the
// host-pointer one (model_load_parts, nm_main_model_nodes.cpp: its colours sit in a stack buffer, sp+32, of which only +2 / +3
// are read). The colour bytes are read at the same points as the asm's lb 2(a1) / lb 2(t5) (after the ramp load).
namespace {
s8 band_colour(u32 layer, const u8 *host, u32 i) {
    return host ? (s8)host[2 + i] : mem_s8(layer + 2 + i);
}

void band_recolour_core(s16 slot, u32 layer, const u8 *host, s16 part, u8 band) {
    const u32 pal = mem_u32(A_MODEL_BUF + TEX_SLOT_PAL + MODEL_BUF_SIZE * (s32)slot + TEX_SLOT_SIZE * (s32)part);
    if (mem_u32(A_RAMP_PENDING) != 0) {
        u32 info[4];
        file_read(info, 4341, A_RAMPS);
        mem_w32(A_RAMP_PENDING, 0);
    }
    // a1 = layer, advanced one byte per colour (both the blezl delay slot and 0x800196C0 add 1): colour i = +2 + i.
    for (u32 i = 0; i < 2; ++i) {
        if (band_colour(layer, host, i) <= 0) continue;  // colour 0 (or negative) leaves the band alone
        const u16 mask = mem_u16(A_RAMP_MASK + 2 * i);
        u32 t0 = band;
        const s32 end = (s32)(band & 0xFF) + 16;
        do {
            const u32 at = pal + 2 * (t0 & 0xFF);
            const u16 key = mem_u16(at + 32);
            if ((key & (u16)~mask) == 0 && key >= 2) {
                const s32 colour = band_colour(layer, host, i);
                if (colour < 32) {
                    const u32 v = (u32)((s32)(mask & key) >> mem_u8(A_RAMP_SHIFT + i));
                    const u32 shade = 15 - (v >> 1);
                    mem_w16(at, mem_u16(A_RAMPS + 2 * ((u32)(colour << 4) + shade)));
                } else {
                    mem_w16(at, 1);
                }
            }
            ++t0;
        } while ((s32)(t0 & 0xFF) < end);
    }
}
}  // namespace

void band_recolour(s16 slot, u32 layer, s16 part, u8 band) { band_recolour_core(slot, layer, nullptr, part, band); }

void band_recolour(s16 slot, const u8 *cols, s16 part, s32 band) {
    band_recolour_core(slot, 0, cols, part, (u8)band);  // a3 is only used through andi 0xFF / t0 & 0xFF
}

// N64 0x800196F0: scans a layer palette (`pal`, a loaded 32-colour palette file: colours 0-15, keys 16-31; `band`
// is 0 from the only caller) for the colour that each recolour channel would replace. For channel i (masks
// 0x07C1 / 0x003F, shifts 6 / 1), over the keys >= 2 that lie only in mask i (each sets bit i of the return):
//  - shifted value < 16: the largest key seen so far (keys[i], kept across calls) wins, colours[i] = its colour;
//  - otherwise the smallest shifted value (from 255) wins into a local candidate;
// then, if keys[i] is still 0, colours[i] = the local candidate's colour (0 when none).
u8 layer_palette_scan(u32 pal, u32 band, u16 *colours, u16 *keys) {
    u32 seen = 0;  // a0
    u16 best_v[2], best_c[2];  // sp+0 / sp+8
    for (u32 i = 0; i < 2; ++i) {
        best_v[i] = 255;
        best_c[i] = 0;
        // (sp+28 holds 1: the loop below always runs.)
        const u16 mask = mem_u16(A_RAMP_MASK + 2 * i);
        const u32 bit = 1u << i;
        u32 t3 = band + 16;
        const s32 end = (s32)(t3 & 0xFF) + 16;
        do {
            const u32 at = pal + 2 * (t3 & 0xFF);
            const u16 key = mem_u16(at);
            if ((key & (u16)~mask) == 0 && key >= 2) {
                const u32 v = (u32)((s32)(mask & key) >> mem_u8(A_RAMP_SHIFT + i));
                const u16 v16 = (u16)v;
                seen |= bit;
                if (v16 < 16) {
                    if (keys[i] < key) {
                        keys[i] = key;
                        colours[i] = mem_u16(at - 32);
                    }
                } else if (v16 < best_v[i]) {
                    best_v[i] = (u16)v;
                    best_c[i] = mem_u16(at - 32);
                }
            }
            ++t3;
        } while ((s32)(t3 & 0xFF) < end);
        if (keys[i] == 0) colours[i] = best_c[i];
    }
    return (u8)seen;
}

// N64 0x80019890: for each part slot in the 0-ended byte list `parts` with a texture (0x8004FCFC[slot] != 0) and a
// nonzero layer file in `list` (4-byte entries, u16 file first), loads the layer's palette file into a heap buffer
// and runs layer_palette_scan over it (keys and colours shared across the list), then copies `count` colour words
// to `out` (model_build_textures: count 2 into 0x8007712C + 42 * slot + 4 * k for the lower / upper outfits, boots
// and head wear, count 1 into +28..+40 for the single-colour items; li s4, 2 at 0x8001A208, li s4, 1 at
// 0x8001A350). Returns the OR of the scans'
// channel bits. `slot` is not read.
u8 layer_palette_keys(s16 slot, u32 list, u32 parts, u32 out, u32 count) {
    (void)slot;
    u32 look[4];        // sp+16: file_lookup record (look[2] = size)
    u16 keys[2] = {};   // sp+32
    u16 cols[2] = {};   // sp+40
    u32 info[4];        // sp+48: file_read record
    u32 seen = 0;       // s3
    u32 e = list, p = parts;
    while (mem_s8(p) != 0) {
        const s16 file = mem_s16(e);
        if (file != 0 && mem_s8(A_SLOT_DEPTH + mem_s8(p)) != 0) {
            file_lookup(look, (u16)file);
            const u32 buf = heap_alloc(look[2]);
            file_read(info, mem_u16(e), buf);
            seen |= layer_palette_scan(buf, 0, cols, keys);
            heap_free(buf);
        }
        ++p;
        e += 4;
    }
    for (u32 i = 0; i < count; ++i) {
        // Callers pass 1 or 2; a larger count would read past sp+42 into the frame (sp+44.., then the file_read
        // record at sp+48).
        if (i >= 2) NM_UNDECOMPILED("layer_palette_keys count > 2 reads the stack frame");
        mem_w16(out + 2 * i, (i < 2) ? cols[i] : 0);
    }
    return (u8)seen;
}

// N64 0x800199CC: stamps a layer list into slot `slot`'s textures: for each part slot in the 0-ended byte list
// `parts` that is CI8 (0x8004FCFC == 8) with a nonzero layer file in `list` (4-byte entries: u16 palette file,
// texture = file + 1, colours at +2 / +3), texture_stamp_layer(texture slot, file + 1, file, band, 32, yoff, 0)
// with yoff = `face_yoff` for the face (part 20) and 0 elsewhere, then band_recolour with the entry's colours.
void layers_stamp(s16 slot, u32 list, u32 parts, u8 band, s8 face_yoff) {
    u32 e = list, p = parts;
    const u32 base = MODEL_BUF_SIZE * (s32)slot;  // s3
    while (mem_s8(p) != 0) {
        const s16 file = mem_s16(e);
        if (file != 0) {
            const s32 part = mem_s8(p);
            if (mem_s8(A_SLOT_DEPTH + part) == 8) {
                const u32 tex = A_MODEL_BUF + base + TEX_SLOT_SIZE * part;
                if (part == 20)
                    texture_stamp_layer(tex, (u16)(s16)(file + 1), (u16)file, band, 32, face_yoff, 0);
                else
                    texture_stamp_layer(tex, (u16)(s16)(file + 1), (u16)file, band, 32, 0, 0);
                band_recolour(slot, e, (s16)mem_s8(p), band);
            }
        }
        ++p;
        e += 4;
    }
}

// N64 0x80019B38: hair version of layers_stamp: for each CI8 part slot with a nonzero file in `list`,
// texture_stamp_layer(texture slot, file, hair palette 0x8004912C[colour], band 128, 32, 0, 0), then band_recolour
// band 128.
void hair_layers_stamp(s16 slot, u32 list, u32 parts, s32 colour) {
    u32 e = list, p = parts;
    const u32 base = MODEL_BUF_SIZE * (s32)slot;
    const u32 pal_at = A_HAIR_PALETTE + (u32)colour * 2;  // s3 (a3 not sign-extended)
    while (mem_s8(p) != 0) {
        const s16 file = mem_s16(e);
        if (file != 0) {
            const s32 part = mem_s8(p);
            if (mem_s8(A_SLOT_DEPTH + part) == 8) {
                texture_stamp_layer(A_MODEL_BUF + base + TEX_SLOT_SIZE * part, (u16)file, (u16)mem_s16(pal_at), 128,
                                    32, 0, 0);
                band_recolour(slot, e, (s16)mem_s8(p), 128);
            }
        }
        ++p;
        e += 4;
    }
}

// N64 0x80019C54: tattoo version of layers_stamp (band 32): texture = the file, palette = file + skin-tone step
// (1 for tones 0-3, 2 for 4-5, 3 for 6 and up), then band_recolour band 32.
void tattoo_layers_stamp(s16 slot, u32 list, u32 parts, u8 tone) {
    u32 e = list, p = parts;
    if (mem_s8(p) == 0) return;
    const u32 t = tone;
    const s32 hi = (t < 6) ? 2 : 3;  // (-(!(t < 6)) & 3) | 2
    const u32 base = MODEL_BUF_SIZE * (s32)slot;
    do {
        const s32 step = (t < 4) ? 1 : hi;
        const s16 file = mem_s16(e);
        if (file != 0) {
            const s32 part = mem_s8(p);
            if (mem_s8(A_SLOT_DEPTH + part) == 8) {
                texture_stamp_layer(A_MODEL_BUF + base + TEX_SLOT_SIZE * part, (u16)file, (u16)(s16)(file + step),
                                    32, 32, 0, 0);
                band_recolour(slot, e, (s16)mem_s8(p), 32);
            }
        }
        ++p;
        e += 4;
    } while (mem_s8(p) != 0);
}

}  // namespace nm
