// ovl_a 0x800E58E0-0x800E6AB8 (the code shared by the menus and modes): the Controller Pak save of the 18 created
// wrestlers, the Transfer Pak (Game Boy save) signature check, the menus' four preview models (the record block at
// *0x80106128: animation, floor height, light, title belt) and the title holders table 0x800A3EB0. Static port from
// the disassembly (ovl_tool.py --overlay c), not yet run against a recording; nothing calls it.
#include "nm_ovla_11.h"
#include "nm_libultra.h"
#include "nm_main_attires.h"
#include "nm_main_boot.h"
#include "nm_main_models.h"
#include "nm_main_objects_draw.h"
#include "nm_main_save.h"
#include "nm_main_scene.h"
#include "nm_strings.h"

namespace nm {

namespace {

enum : u32 {
    // ovl_a data / bss
    A_CPAK_RESULT = 0x80104BC8,   // s32: the last Controller Pak result (0 = ok)
    A_CPAK_BUF = 0x80104BD0,      // u32: the 8960-byte Controller Pak image of the created wrestlers (layout below)
    A_GB_BUF = 0x80104BD4,        // u32: the Transfer Pak buffer (1088 bytes read from Game Boy SRAM 0xA000)
    A_GB_SIG = 0x801032D4,        // char[32]: "WWF WRESTLEMANIA THE ROCK" padded with spaces
    A_EDIT_BUF = 0x800F6134,      // u32: the packed stock wrestlers: 276-byte records of wrestlers 1-83 at
                                  //      +276 (i - 1), their 220-byte blocks at +9200 + 220 (i - 1)
    A_PREVIEW = 0x80106128,       // u32: the four preview model records (792 bytes each, heap)
    A_PREVIEW_AUX = 0x800F6354,   // s32[4]: one word per preview slot, -1 after preview_models_init (use unknown)
    A_ANIM_DEFAULT = 0x800F6250,  // s16[8] each: the stance animations by index 1-6, one table per body flag:
    A_ANIM_F10 = 0x800F6260,      //   default, record flag 0x10, 0x20, 0x40, 0x80, 0x100, 0x200
    A_ANIM_F20 = 0x800F6270,
    A_ANIM_F40 = 0x800F6280,
    A_ANIM_F80 = 0x800F6290,
    A_ANIM_F100 = 0x800F62A0,
    A_ANIM_F200 = 0x800F62B0,
    A_POSE_IDLE = 0x800F62C0,     // u16[]: an idle animation per pose class (anim_pose_class)
    A_SCREEN = 0x801056E0,        // s32: picks the shadow height in preview_model_update (-3 / -4 / -6 / other)
    A_LIGHT_DIR = 0x8010649C,     // f32[3]: the light position handed to light_set
    A_LIGHT_SCALE = 0x801056E8,   // u8: the light scale byte handed to light_set
    A_LIGHT_AMB = 0x80106680,     // u8: the ambient byte handed to light_set
    A_TITLE_DEFAULTS = 0x800F6370,  // u16[7][2]: the default holders' roster words per title
    // main segment
    A_NODES = 0x80091CC0,         // g_model_nodes: 28 nodes x 220 bytes = 6160 a slot
    A_CONTEXT = 0x80097FD8,       // u8: the game's context; 3 in a match
    A_SLOT_TITLE = 0x80091CB5,    // s8[4]: per slot, a title index or -1 (a guess from its use here)
    A_SLOT_ROSTER = 0x800A9984,   // u16[4]: per slot, a roster word
    A_SLOT_ATTIRE = 0x80097EB8,   // u8[4]: per slot, an attire
    A_TITLE_SEL = 0x800AA084,     // s32: a title index (the title at stake? a guess)
    A_TITLES = 0x800A3EB0,        // the title holders: 7 records of 52 bytes; +2 / +3 holder wrestler indexes
                                  // (+3 only for title 1, the tag titles), +4 / +5 their attires
};

// The Controller Pak image *A_CPAK_BUF (8960 bytes written; 8932 used):
//   +276 i (i = 0-17, wrestler 84 + i): four 68-byte packed attires, then their checksum at +272
//   +4968 + 220 i: the wrestler's 216-byte block, then its checksum at +216
//   +8928: the checksum of the 8928 bytes before it

constexpr u32 CPAK_REC = 276;
constexpr u32 CPAK_BLOCKS = 4968;
constexpr u32 CPAK_BLOCK = 220;
constexpr u32 CPAK_DATA = 8928;

// A preview model record (792 bytes, four at *A_PREVIEW):
enum : u32 {
    E_FLAGS = 0,        // u32: body flags; 0x10-0x200 pick the stance table (preview_anim_resolve)
    E_ANIMS = 4,        // u16[292]: animation ids by index (0 = use the stance animation 1)
    E_ANIM_226 = 456,   // u16: entry 226; request -8 plays this id + 1
    E_POS = 596,        // f32[3]: x, y, z (model_animate's record)
    E_FACING = 608,     // s32: the facing (4096 to a turn), held to 0-4095 each update
    E_ROSTER = 612,     // s16: the roster word shown (-1 none)
    E_614 = 614,        // s16 x 3: -1 at init (unknown)
    E_618 = 618,        // s16: bit 0x8000 = use this record's own light (E_LIGHT_*)
    E_ATTIRE = 620,     // s16: the attire shown
    E_622 = 622,        // s16: -1 at init (unknown)
    E_APP = 624,        // u8[63]: the appearance being edited (21 triples)
    E_APP_SAVED = 687,  // u8[63]: the appearance as it was (restored by preview_appearance_revert)
    E_750 = 750,        // s16: compared with +752 by preview_appearance_changed
    E_752 = 752,
    E_ANIM_REQ = 754,   // s16: the animation requested (preview_anim_resolve's codes)
    E_ANIM = 756,       // s16: the animation playing
    E_FRAME = 758,      // s16: its frame (advanced each update)
    E_FRAME_SHOWN = 760,  // s16: the same frame (preview_model_frame)
    E_FRAMES = 762,     // s16: the frame count of E_ANIM
    E_764 = 764,        // s16: 0 at init (unknown)
    E_766 = 766,        // s16: -1 at init (unknown)
    E_768 = 768,        // s16: 0 at init (its low byte is E_MODE)
    E_MODE = 769,       // s8: model_animate's mode
    E_POSE_ANIM = 770,  // s16: request -9 plays the idle of this animation's pose class
    E_772 = 772,        // s16: 0 at init (unknown)
    E_DRAW = 776,       // s32: 128 = not drawn, 4 = drawn with a floor shadow, else drawn (init 128)
    E_NODE_MODE = 778,  // u16: the draw mode byte given to the slot's nodes each update
    E_LIGHT_DIRTY = 780,  // s16: nonzero = relight the model this update
    E_LIGHT_SCALE = 784,  // u8: own light scale byte
    E_LIGHT_AMB = 785,  // u8: own ambient byte
    E_LIGHT_X = 786,    // s16 x 3: own light position
    E_LIGHT_Y = 788,
    E_LIGHT_Z = 790,
    E_SIZE = 792,
};

inline u32 preview_entry(s32 slot) { return mem_u32(A_PREVIEW) + E_SIZE * (u32)slot; }

}  // namespace

// N64 0x800E58E0: saves the 18 created wrestlers (indexes 84-101) to the Controller Pak on `channel`. For each:
// its four attires packed (ovla_800E299C) into 68-byte records at *0x80104BD0 + 276 i, its 216-byte block
// (wrestler_blocks_ptr, ovla_800E2AC0) at +4968 + 220 i, and a checksum (ovla_800E4B30) after each of the two;
// then a checksum of the whole 8928 bytes at +8928. With the pads locked (ovla_800E4BA4 / ovla_800E4BC8): opens
// the game's file (ovla_800E4E6C) and, when that succeeds, writes the image (ovla_800E547C). Returns the result
// (0x80104BC8; 0 = saved).
s32 cpak_save_created(s32 channel) {
    u32 rec = mem_u32(A_CPAK_BUF);
    u32 blk = rec + CPAK_BLOCKS;
    for (s32 i = 0; i < 18; i++) {
        s32 wrestler = i + 84;
        for (s32 j = 0; j < 4; j++) {
            u32 att = attire_ptr(wrestler, j);
            ovla_800E299C(mem_u32(A_CPAK_BUF) + CPAK_REC * (u32)i + 68u * (u32)j, att);
        }
        u32 blocks = wrestler_blocks_ptr(wrestler);
        ovla_800E2AC0(mem_u32(A_CPAK_BUF) + CPAK_BLOCKS + CPAK_BLOCK * (u32)i, blocks);
        ovla_800E4B30(rec + 272, rec, 272);
        ovla_800E4B30(blk + 216, blk, 216);
        rec += CPAK_REC;
        blk += CPAK_BLOCK;
    }
    u32 buf = mem_u32(A_CPAK_BUF);
    ovla_800E4B30(buf + CPAK_DATA, buf, (s32)CPAK_DATA);
    ovla_800E4BA4();
    s32 r = ovla_800E4E6C(channel);
    mem_w32(A_CPAK_RESULT, (u32)r);
    if (r == 0)
        mem_w32(A_CPAK_RESULT, (u32)ovla_800E547C());
    ovla_800E4BC8();
    return mem_s32(A_CPAK_RESULT);
}

// N64 0x800E5A44: moves stock wrestler 83's packed data into `roster`'s slot: the 276-byte packed attires
// (*0x800F6134 + 22632, wrestler 83's record) over wrestler index i's (+276 (i - 1)), the 220-byte block (+27240)
// over i's (+9200 + 220 (i - 1)); then clears the first 18 bytes of 83's record (the packed 20-character name),
// unpacks all the stock wrestlers again (ovla_800E347C) and repacks / saves `roster` (ovla_800E31C4). What makes
// slot 83 the source is not known.
void edit_slot83_move_to(s32 roster) {
    s32 i = roster_wrestler_index(roster);
    u32 p = mem_u32(A_EDIT_BUF);
    mem_copy(p + 22632, p + (u32)(276 * i - 276), 276);
    p = mem_u32(A_EDIT_BUF);
    mem_copy(p + 27240, p + (u32)(220 * i + 8980), 220);
    mem_zero(mem_u32(A_EDIT_BUF) + 22632, 18);
    ovla_800E347C();
    ovla_800E31C4(roster);
}

// N64 0x800E5AF8: the Transfer Pak buffer (*0x80104BD4).
u32 gbpak_buffer_get() { return mem_u32(A_GB_BUF); }

// N64 0x800E5B04: reads 1088 bytes of the Game Boy cartridge's SRAM (0xA000) on channel 0 into the Transfer Pak
// buffer and checks that it starts with the 32 bytes at 0x801032D4 ("WWF WRESTLEMANIA THE ROCK" and spaces).
// Returns gbpak_read's error, else 4 when the signature differs, else 0.
s32 gbpak_save_check() {
    u8 sig[32];
    for (u32 k = 0; k < 32; k++)
        sig[k] = mem_u8(A_GB_SIG + k);
    s32 r = gbpak_read(0, mem_u32(A_GB_BUF), 0xA000, 1088);
    if (r == 0) {
        u32 b = mem_u32(A_GB_BUF);
        for (u32 k = 0; k < 32; k++)
            if (sig[k] != mem_u8(b + k))
                r = 4;
    }
    return r;
}

// N64 0x800E5BF4: writes the 32 bytes after the signature (buffer +32) back to Game Boy SRAM 0xA020 on channel 0;
// returns gbpak_write's result.
s32 gbpak_save_write_back() { return gbpak_write(0, mem_u32(A_GB_BUF) + 32, 0xA020, 32); }

// N64 0x800E5C30: allocates the four 792-byte preview model records (3168 bytes, *0x80106128) and resets each:
// appearance 0xFF bytes with byte 60 = 0, copied to the saved appearance; roster / attire and the other s16 fields
// -1, the animation fields 0, not drawn (128), position 0, facing 2048; 0x800F6354[slot] = -1. The allocation is
// not checked.
void preview_models_init() {
    u32 e = heap_alloc(3168);
    mem_w32(A_PREVIEW, e);
    for (s32 i = 0; i < 4; i++, e += E_SIZE) {
        for (u32 k = 0; k < 63; k++)
            mem_w8(e + E_APP + k, 0xFF);
        mem_w8(e + 684, 0);  // appearance byte 60 (triple 20, byte 0)
        mem_copy(e + E_APP, e + E_APP_SAVED, 63);
        mem_w16(e + 616, 0xFFFF);
        mem_w16(e + E_614, 0xFFFF);
        mem_w16(e + E_ROSTER, 0xFFFF);
        mem_w16(e + E_622, 0xFFFF);
        mem_w16(e + E_ATTIRE, 0xFFFF);
        mem_w16(e + E_618, 0xFFFF);
        mem_w16(e + E_766, 0xFFFF);
        mem_w16(e + E_768, 0);
        mem_w16(e + E_772, 0);
        mem_w16(e + E_FRAME_SHOWN, 0);
        mem_w16(e + E_FRAME, 0);
        mem_w16(e + E_ANIM, 0);
        mem_w16(e + E_ANIM_REQ, 0);
        mem_w16(e + E_764, 0);
        mem_w32(e + E_DRAW, 128);
        mem_wf32(e + E_POS + 8, 0.0f);
        mem_wf32(e + E_POS + 4, 0.0f);
        mem_wf32(e + E_POS, 0.0f);
        mem_w32(e + E_FACING, 2048);
        mem_w32(A_PREVIEW_AUX + 4u * (u32)i, 0xFFFFFFFFu);
    }
}

// N64 0x800E5D50: frees the preview model records (heap_free(*0x80106128)).
void preview_models_free() { heap_free(mem_u32(A_PREVIEW)); }

// N64 0x800E5D74: sets pos.y (pos = x, y, z f32 at `pos`) to the floor height at (x, z): 90 inside the ring
// (|x|, |z| < 300, checked first); else with flags 0x4000 (an entrance ramp): 200 from z >= 1800 (the stage),
// (z - 550) * 0.16 on the ramp (|x| < 160, 550 < z < 1800); else with 0x2000 (a flat walkway): 90 for |x| < 160,
// 300 <= z < 1800. 0 everywhere else. (Ring, ramp and stage are read from the numbers, a guess.)
void arena_floor_height(u32 pos, s32 flags) {
    f32 x = mem_f32(pos);
    mem_w32(pos + 4, 0);
    if (-300.0f < x && x < 300.0f) {
        f32 z = mem_f32(pos + 8);
        if (-300.0f < z && z < 300.0f) {
            mem_wf32(pos + 4, 90.0f);
            return;
        }
    }
    if (flags & 0x4000) {
        f32 z = mem_f32(pos + 8);
        if (1800.0f <= z) {
            mem_wf32(pos + 4, 200.0f);
            return;
        }
        f32 x2 = mem_f32(pos);
        if (-160.0f < x2 && x2 < 160.0f && 550.0f < z && z < 1800.0f)
            mem_wf32(pos + 4, (f32)((f64)(z - 550.0f) * 0.16));  // 0x80103300 = 0.16 (double)
        return;
    }
    if (flags & 0x2000) {
        f32 x2 = mem_f32(pos);
        if (-160.0f < x2 && x2 < 160.0f) {
            f32 z = mem_f32(pos + 8);
            if (300.0f <= z && z < 1800.0f)
                mem_wf32(pos + 4, 90.0f);
        }
    }
}

// N64 0x800E5F3C: the frame a preview slot shows (+760).
s16 preview_model_frame(s32 slot) { return mem_s16(preview_entry(slot) + E_FRAME_SHOWN); }

// N64 0x800E5F64: a point to look at: with bit 4 of `who`, preview slot (who & 3)'s position raised 140; else model
// `who`'s joint record 1 world point (g_models[who].joint[0].pt_a_world) raised 50. Written to out (x, y, z f32),
// y first.
void preview_point_get(s32 who, u32 out) {
    if (who & 4) {
        u32 e = preview_entry(who & 3);
        mem_wf32(out + 4, mem_f32(e + E_POS + 4) + 140.0f);
        mem_wf32(out, mem_f32(e + E_POS));
        mem_wf32(out + 8, mem_f32(e + E_POS + 8));
        return;
    }
    const Vec3 &p = g_models[who].joint[0].pt_a_world;  // 0x800A1200 + 2852 who
    mem_wf32(out + 4, p.y + 50.0f);
    mem_wf32(out, p.x);
    mem_wf32(out + 8, p.z);
}

// N64 0x800E6020: out.x / out.z = model `slot`'s joint record 1 world point (x, z); then by `mode`: > 0 out.y = the
// floor height there with no flags (arena_floor_height: 90 in the ring, else 0), < 0 out.y = 90, 0 leaves out.y.
void preview_model_ground_point(s32 slot, u32 out, s32 mode) {
    const Vec3 &p = g_models[slot].joint[0].pt_a_world;  // 0x800A11AC + 2852 slot, +84 / +92
    mem_wf32(out, p.x);
    mem_wf32(out + 8, p.z);
    if (mode > 0)
        arena_floor_height(out, 0);
    else if (mode < 0)
        mem_wf32(out + 4, 90.0f);
}

// N64 0x800E609C: the animation id for a preview request `anim` on record `entry`:
//  - -9: the idle of the pose class of +770's animation (0x800F62C0[anim_pose_class(+770)], u16);
//  - -8: +456 (the id table's entry 226) + 1;
//  - -1..-6: stance animation -anim from the table picked by the record's flag word (first of 0x10, 0x20, 0x40,
//    0x80, 0x100, 0x200: 0x800F6260 + 16 k; none: 0x800F6250), s16; -7 and below: 11742;
//  - 0-291: the record's u16 table +4 [anim]; 0 there means request -1 (stance 1) instead;
//  - 292 and up: itself when an animation id (11737-19458), else 11742.
// (Stance 1 is 11737-11743 by table; stance 2 11752-11788; 3-5 11742 / 11743; 6 11770 / 11788. None tagged.
// The pose class idles 0x800F62C0 [0..15]: 11742, 11737, 12171 crouching ready, 12562 dazed shaking the head,
// 12556 dazed after being lifted, 11905 front grapple, 11909 rear grapple squat, 12056, 12057, 12092 squatting on
// the corner, 12076 held upside down, 12933, 11839 x 4; the table's length is not known.)
s32 preview_anim_resolve(u32 entry, s32 anim) {
    for (;;) {
        if (anim == -9) {
            s32 cls = anim_pose_class(mem_s16(entry + E_POSE_ANIM));
            return mem_u16(A_POSE_IDLE + (u32)((s32)(s16)cls * 2));
        }
        if (anim == -8)
            return (s32)mem_u16(entry + E_ANIM_226) + 1;
        if (anim < 0) {
            anim = -anim;
            if (anim >= 7)
                return 11742;
            u32 f = mem_u32(entry + E_FLAGS);
            u32 t;
            if (f & 0x10)
                t = A_ANIM_F10;
            else if (f & 0x20)
                t = A_ANIM_F20;
            else if (f & 0x40)
                t = A_ANIM_F40;
            else if (f & 0x80)
                t = A_ANIM_F80;
            else if (f & 0x100)
                t = A_ANIM_F100;
            else if (f & 0x200)
                t = A_ANIM_F200;
            else
                t = A_ANIM_DEFAULT;
            return mem_s16(t + 2u * (u32)anim);
        }
        if (anim < 292) {
            u16 v = mem_u16(entry + E_ANIMS + 2u * (u32)anim);
            if (v != 0)
                return v;
            anim = -1;
            continue;
        }
        if ((u32)(anim - 11737) >= 7722u)
            return 11742;
        return anim;
    }
}

// N64 0x800E61FC: sets preview slot `slot`'s own light (all four slots when slot < 0): scale byte level_a (+784),
// ambient byte level_b (+785), position (x, y, z) as s16 (+786 / +788 / +790). Does not mark it dirty (+780).
void preview_light_params_set(s32 slot, s32 x, s32 y, s32 z, s32 level_a, s32 level_b) {
    s32 end = slot + 1;
    if (slot < 0) {
        slot = 0;
        end = 4;
    }
    u32 e = preview_entry(slot);
    for (s32 i = slot; i < end; i++, e += E_SIZE) {
        mem_w8(e + E_LIGHT_SCALE, (u8)level_a);
        mem_w8(e + E_LIGHT_AMB, (u8)level_b);
        mem_w16(e + E_LIGHT_X, (u16)x);
        mem_w16(e + E_LIGHT_Y, (u16)y);
        mem_w16(e + E_LIGHT_Z, (u16)z);
    }
}

// N64 0x800E6274: the per-frame update of preview model `slot`:
//  1. facing &= 0xFFF; the slot's node draw mode = +778 (wrestler_nodes_mode_set). Stops here when not drawn
//     (+776 == 128).
//  2. resolves the request +754 (preview_anim_resolve) into +756, its frame count into +762; a frame past the end
//     restarts at 0 (+758 / +760); model_animate(slot, +756, +758, the record's position / facing, no lean,
//     mode +769, no tilt), the position written back.
//  3. the secondary nodes (wrestler_model_update): with +776 == 4, wrestler_shadow_place and heights (90, y when
//     z > 550 else 0); otherwise by 0x801056E0: -4 / -3 both 0, -6 both y, else both -1000 (out of sight).
//  4. frame + 1 into +758 / +760.
//  5. when +780 is set: the light. Without +618 bit 0x8000: position (250, 1000, -1000), scale 255, ambient 128
//     (cosf / sinf of (angle & 0xFF) * 0.024543671875 are computed first and not used); with it the record's own
//     (+786.. as floats, +784, +785). Into 0x8010649C / 0x801056E8 / 0x80106680, then light_set on the slot's render
//     nodes; +780 = 0.
void preview_model_update(s32 slot, s32 angle) {
    u32 e = preview_entry(slot);
    s16 s = (s16)slot;
    u16 node_mode = mem_u16(e + E_NODE_MODE);
    mem_w32(e + E_FACING, mem_u32(e + E_FACING) & 0xFFF);
    wrestler_nodes_mode_set(s, (u8)node_mode);
    if (mem_s32(e + E_DRAW) == 128)
        return;
    s32 anim = preview_anim_resolve(e, mem_s16(e + E_ANIM_REQ));
    mem_w16(e + E_ANIM, (u16)anim);
    s32 frames = anim_frame_count((s16)anim);
    mem_w16(e + E_FRAMES, (u16)frames);
    if ((s16)frames < mem_s16(e + E_FRAME)) {
        mem_w16(e + E_FRAME, 0);
        mem_w16(e + E_FRAME_SHOWN, 0);
    }
    // The original passes the record (x, y, z, facing) at +596; the port's model_animate takes them apart.
    Vec3 pos = {mem_f32(e + E_POS), mem_f32(e + E_POS + 4), mem_f32(e + E_POS + 8)};
    model_animate(s, mem_s16(e + E_ANIM), mem_s16(e + E_FRAME), &pos, mem_s32(e + E_FACING), nullptr,
                  mem_s8(e + E_MODE), 0, 0);
    mem_wf32(e + E_POS, pos.x);
    mem_wf32(e + E_POS + 4, pos.y);
    mem_wf32(e + E_POS + 8, pos.z);
    if (mem_s32(e + E_DRAW) == 4) {
        wrestler_shadow_place(s);
        if (550.0f < mem_f32(e + E_POS + 8))  // 0x44098000
            wrestler_model_update(s, 90.0f, mem_f32(e + E_POS + 4));
        else
            wrestler_model_update(s, 90.0f, 0.0f);
    } else {
        s32 screen = mem_s32(A_SCREEN);
        f32 h;
        if ((u32)(screen + 4) < 2u)
            h = 0.0f;
        else if (screen == -6)
            h = mem_f32(e + E_POS + 4);
        else
            h = -1000.0f;
        wrestler_model_update(s, h, h);
    }
    u16 f = (u16)(mem_u16(e + E_FRAME) + 1);
    mem_w16(e + E_FRAME, f);
    mem_w16(e + E_FRAME_SHOWN, f);
    if (mem_s16(e + E_LIGHT_DIRTY) == 0)
        return;
    u8 amb;
    if ((mem_s16(e + E_618) & 0x8000) == 0) {
        f32 a = (f32)((f64)(s32)(angle & 0xFF) * 0.024543671875);  // 0x80103308 (double)
        (void)cosf_n64(a);
        (void)sinf_n64(a);
        ovla_800E2784(A_LIGHT_DIR, 250.0f, 1000.0f, -1000.0f);
        mem_w8(A_LIGHT_SCALE, 255);
        amb = 128;
    } else {
        ovla_800E2784(A_LIGHT_DIR, (f32)mem_s16(e + E_LIGHT_X), (f32)mem_s16(e + E_LIGHT_Y),
                      (f32)mem_s16(e + E_LIGHT_Z));
        mem_w8(A_LIGHT_SCALE, mem_u8(e + E_LIGHT_SCALE));
        amb = mem_u8(e + E_LIGHT_AMB);
    }
    mem_w8(A_LIGHT_AMB, amb);
    light_set(A_NODES + 6160u * (u32)slot, A_LIGHT_DIR, mem_u8(A_LIGHT_SCALE), mem_u8(A_LIGHT_AMB));
    mem_w16(e + E_LIGHT_DIRTY, 0);
}

// N64 0x800E6540: nonzero when record `entry`'s appearance differs from its saved copy: the bytes of triples 0-19
// (triple 20 is not compared) and +752 against +750. With with_byte9 == 0, appearance byte 9 (triple 3, byte 0)
// counts as changed when nonzero instead of when it differs.
s32 preview_appearance_changed(u32 entry, s32 with_byte9) {
    u32 saved = entry + E_APP_SAVED;
    u32 cur = entry + E_APP;
    s32 n = 0;
    s32 no9 = with_byte9 == 0;
    for (s32 t = 0; t < 20; t++, saved += 3, cur += 3) {
        if (no9 && t == 3)
            n += mem_s8(cur) != 0;
        else
            n += mem_s8(saved) != mem_s8(cur);
        for (u32 k = 0; k < 2; k++)
            n += mem_s8(saved + 1 + k) != mem_s8(cur + 1 + k);
    }
    n += mem_s16(entry + E_752) != mem_s16(entry + E_750);
    return n != 0;
}

// N64 0x800E65E8: restores record `entry`'s appearance (all 21 triples) from its saved copy; with with_byte9 == 0
// appearance byte 9 (triple 3, byte 0) is cleared instead. +752 is not restored.
void preview_appearance_revert(u32 entry, s32 with_byte9) {
    u32 saved = entry + E_APP_SAVED;
    u32 cur = entry + E_APP;
    s32 no9 = with_byte9 == 0;
    for (s32 t = 0; t < 21; t++, saved += 3, cur += 3) {
        if (no9 && t == 3)
            mem_w8(cur, 0);
        else
            mem_w8(cur, mem_u8(saved));
        for (u32 k = 0; k < 2; k++)
            mem_w8(cur + 1 + k, mem_u8(saved + 1 + k));
    }
}

// N64 0x800E665C: sets title `title`'s holders (0x800A3EB0 + 52 title): +2 / +3 the wrestler indexes of roster
// words roster_a / roster_b, +4 / +5 their attires; then ovla_800E37D4 (packs the table into the save buffer).
void title_holder_set(s32 title, u16 roster_a, u8 attire_a, u16 roster_b, u8 attire_b) {
    u32 rec = A_TITLES + 52u * (u32)title;
    s32 a = roster_wrestler_index(roster_a);
    mem_w8(rec + 2, (u8)a);
    s32 b = roster_wrestler_index(roster_b);
    mem_w8(rec + 3, (u8)b);
    mem_w8(rec + 4, attire_a);
    mem_w8(rec + 5, attire_b);
    ovla_800E37D4();
}

// N64 0x800E66E4: reloads the title holders (ovla_800E3664) and gives each of the 7 titles its default holders
// (0x800F6370[title]: (257, 0), (1028, 1029), (513, 0), (516, 0), (1286, 0), (514, 0), (1794, 0), attires 0) when:
// vacant_only set, the title has no holder (+2 == 0); vacant_only clear, a holder's attire text (string_get_a of
// its roster word and attire) is empty: holder a, and for title 1 (the tag titles) holder b as well.
void title_holders_check(s32 vacant_only) {
    ovla_800E3664();
    for (s32 i = 0; i < 7; i++) {
        u32 rec = A_TITLES + 52u * (u32)i;
        if (vacant_only) {
            if (mem_u8(rec + 2) != 0)
                continue;
        } else {
            s32 reset = 0;
            s32 word_a = wrestler_roster_word(mem_u8(rec + 2));
            s32 word_b = wrestler_roster_word(mem_u8(rec + 3));
            u8 att_a = mem_u8(rec + 4);
            u8 att_b = mem_u8(rec + 5);
            if (i == 1) {
                if (func_8003D7C0(string_get_a(word_a, att_a)) == 0)
                    reset = 1;
                else if (func_8003D7C0(string_get_a(word_b, att_b)) == 0)
                    reset = 1;
            } else if (func_8003D7C0(string_get_a(word_a, att_a)) == 0) {
                reset = 1;
            }
            if (!reset)
                continue;
        }
        title_holder_set(i, mem_u16(A_TITLE_DEFAULTS + 4u * (u32)i), 0, mem_u16(A_TITLE_DEFAULTS + 4u * (u32)i + 2),
                         0);
    }
}

// N64 0x800E6824: in a match (context 0x80097FD8 == 3) only: shows or hides the belt (body_prop_set q node `slot`
// on wrestler `slot`) for preview record `slot`. The kind starts as 0x800AA084; the first of slots 0-3 with
// 0x80091CB5[k] != -1 whose roster word 0x800A9984[k] and attire 0x80097EB8[k] match the record's (+612 / +620)
// gives 0x80091CB5[k] and shows it; a slot with a title byte that does not match makes it -1 (hidden). Otherwise
// it shows when the record is a holder of title 0x800AA084 (0x800A3EB0 + 52 t: holder a, and for t == 1 holder b
// too). Kind 0 becomes 7 for roster word 2 and 8 when roster_block_lookup(roster, 41) is set (a guess: alternate
// belts). Hidden = kind -1.
void preview_belt_update(s32 slot) {
    u32 e = preview_entry(slot);
    s16 s = (s16)slot;
    if (mem_u8(A_CONTEXT) != 3)
        return;
    s32 kind = mem_s32(A_TITLE_SEL);  // s1
    s32 shown = 0;
    for (s32 k = 0; k < 4; k++) {
        s32 t = mem_s8(A_SLOT_TITLE + (u32)k);
        if (t == -1)
            continue;
        s32 roster = mem_u16(A_SLOT_ROSTER + 2u * (u32)k);
        kind = -1;
        if (roster != mem_s16(e + E_ROSTER))
            continue;
        if ((s32)mem_u8(A_SLOT_ATTIRE + (u32)k) == mem_s16(e + E_ATTIRE)) {
            kind = t;
            shown = 1;
            break;
        }
    }
    if (kind == -1) {
        body_prop_set(s, s, (u16)-1);
        return;
    }
    u32 rec_a = A_TITLES + 52u * (u32)mem_s32(A_TITLE_SEL);
    if (wrestler_roster_word(mem_u8(rec_a + 2)) == mem_s16(e + E_ROSTER) &&
        (s32)mem_u8(A_TITLES + 52u * (u32)mem_s32(A_TITLE_SEL) + 4) == mem_s16(e + E_ATTIRE)) {
        shown = 1;
    } else if (kind == 1) {
        u32 rec_b = A_TITLES + 52u * (u32)mem_s32(A_TITLE_SEL);
        if (wrestler_roster_word(mem_u8(rec_b + 3)) == mem_s16(e + E_ROSTER) &&
            (s32)mem_u8(A_TITLES + 52u * (u32)mem_s32(A_TITLE_SEL) + 5) == mem_s16(e + E_ATTIRE))
            shown = 1;
    }
    if (!shown) {
        body_prop_set(s, s, (u16)-1);
        return;
    }
    if (kind == 0) {
        s32 roster = mem_s16(e + E_ROSTER);
        if (roster == 2)
            kind = 7;
        else if (roster_block_lookup(roster, 41) != 0)
            kind = 8;
    }
    body_prop_set(s, s, (u16)(s16)kind);
}

}  // namespace nm
