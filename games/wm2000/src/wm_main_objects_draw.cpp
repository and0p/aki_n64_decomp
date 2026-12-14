// wm_main_objects_draw.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_objects_draw.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x80021978: the objects' part of each draw. The camera eye is fetched first (camera_eye_get); the original
// keeps it in the same stack words it later uses for a loose object's lighting point, so after a loose object the
// "eye" is that point for the rest of the first loop.
// - Objects 0-3 whose model record (A_OBJ_MODELS + 92 i) has a type (+3 not -1), render node 0x8007D4D0 + 220 i:
//   type under 21: matrix (node +28) = rotate_joint(+0x10, +0x14, +0x18 in 4096ths, x 0.087890625 in double) x
//   rotate_y(+0x1C); type 21 and up: object_fx_draw(i), then the matrix lined up with eye -> place
//   (func_8002FCC0, angle 0). Then translation = the place (+4 / +8 / +0xC) and node_tree_update.
// - The origin (node world matrix +92 times 0) into +0x20 / +0x24 / +0x28; then, if still typed (+3 re-read:
//   object_fx_draw can end it) and +1 probes, probe p = world x (0x80047CC8[n + p], 0, 0x80047CD0[n + p])
//   (n = the probe count +1) into +0x2C + 12 p.
// - The node's draw byte (+24): held (+2 >= 0): the holder's hand node byte (0x80089314 + 5500 holder). Loose:
//   from the point last written (the origin, or the last probe point when there are probes): 4 when |x|, |z| <
//   224, or when high (y >= 90) and |x|, |z| < 230; else the quadrant q (2 when x + z < 0, | 1 when x - z < 0):
//   when high and point_in_ring_area(x, z), barrier_side_get(q) ? 2 : 1, else the low byte of
//   barrier_side_get(q).
// - The four nodes at 0x8007F9C0 with a slot (s8 at 0x8007F9A4 + 2 i): draw byte = that slot's model node
//   (s8 at 0x8007F9A5 + 2 i) byte, then node_tree_update.
// - The four billboard nodes (0x80080020 + 220 i), eye fetched again: shown (s8 0x800807E1 + 2 i = 0, hide bit
//   cleared) while anim_slot_anim(i) is 10208, else hidden (-1, bit set); shown ones take the slot's model node 1
//   draw byte, the vertices 0x800807A0 and list 0x800803A0 (+512 by bit 1 of the count byte 0x800807E0 + 2 i),
//   the matrix lined up with eye -> joint 1's point (x un-mirrored) and placed there; node_tree_update;
//   count + 1.
// No Mercy: objects_draw (0x80025F40). Different:
// - 4 objects of 92-byte records (No Mercy 7 of 140); the sprite threshold is type 21 (No Mercy 31); no ladder
//   hinge on object 6 and no copy of its draw byte to nodes 7 and 8.
// - The origin is worked out before the probes, and the probes are indexed by the probe count, not by the type
//   (8 x type + p in No Mercy), with y = 0 and only two tables.
// - The loose lighting point is read through the last output pointer: the last probe point when the object has
//   probes (No Mercy reads the origin).
// - No arena test: an unconditional |x|, |z| < 224 box gives 4 first.
// - The prop / weapon nodes and the billboard show / hide and list set-up are inlined (No Mercy's body_prop_set,
//   anim_quad_show and node_set_vtx_dl); the billboard test is anim 10208 (No Mercy 17414).
// - No ladder-match prize node.
void objects_draw() {
    f32 ex, ey, ez;  // sp 160 / 164 / 168
    camera_eye_get(&ex, &ey, &ez);
    const f64 k = 0.087890625;  // 0x8004AE98: 360 / 4096

    for (u32 i = 0; i < 4; i++) {
        const u32 r = A_OBJ_MODELS + 92u * i;   // the object's model record
        const u32 node = 0x8007D4D0 + 220u * i;  // the object's render node (No Mercy A_OBJ_NODES)
        s32 type = mem_s8(r + 3);
        if (type == -1)
            continue;
        f32 m[16];  // node +28 (both builders fill all 16 words of it in the original)
        if (type < 21) {
            f32 rot[16], yaw[16];  // sp 96 / sp 32
            mtx_rotate_joint(rot, (f32)((f64)mem_s32(r + 0x10) * k), (f32)((f64)mem_s32(r + 0x14) * k),
                             (f32)((f64)mem_s32(r + 0x18) * k));
            mtx_rotate_y(yaw, (f32)((f64)mem_s32(r + 0x1C) * k));
            mtx_mul(rot, yaw, m);
        } else {
            object_fx_draw((s16)i);
            func_8002FCC0(m, 0.0f, mem_f32(r + 4) - ex, mem_f32(r + 8) - ey, mem_f32(r + 0xC) - ez);
        }
        mtx_set_translation(m, mem_f32(r + 4), mem_f32(r + 8), mem_f32(r + 0xC));
        objects_draw_mtx_store(node + 28, m);
        node_tree_update(node);

        // The origin into +0x20 (the original passes the record words as the out-pointers).
        u32 point = r + 0x20;  // s0: the last point written
        {
            f32 x, y, z;
            mtx_mul_point(node + 92, 0.0f, 0.0f, 0.0f, &x, &y, &z);
            mem_wf32(point + 0, x);
            mem_wf32(point + 4, y);
            mem_wf32(point + 8, z);
        }
        if (mem_s8(r + 3) != -1 && mem_s8(r + 1) != 0) {
            u32 p = 0;
            u32 out = r + 0x2C;
            do {
                point = out;
                const u32 t = (u32)(s32)mem_s8(r + 1) + p;  // ? indexed by the probe count, not the type
                f32 x, y, z;
                mtx_mul_point(node + 92, (f32)(s32)mem_s8(0x80047CC8 + t), 0.0f, (f32)(s32)mem_s8(0x80047CD0 + t),
                              &x, &y, &z);
                mem_wf32(point + 0, x);
                mem_wf32(point + 4, y);
                mem_wf32(point + 8, z);
                p++;
                out = point + 12;
            } while (p < (u32)(s32)mem_s8(r + 1));  // sltu against the sign-extended count
        }

        const s32 holder = mem_s8(r + 2);
        if (holder >= 0) {
            // 0x80089314 = A_MODEL_NODES + 17 * 220 + 24: the holder's node 17 (the hand) draw byte.
            mem_w8(node + 24, mem_u8(0x80089314 + 5500u * (u32)holder));
            continue;
        }
        // ? the original reads the lighting point through s0, the last pointer written: the origin, or the last
        // probe point when the object has probes. It stores it over the eye's stack words (sp 160 / 164 / 168).
        ex = mem_f32(point + 0);
        ey = mem_f32(point + 4);
        ez = mem_f32(point + 8);
        u8 v;
        bool four = false;
        if (absf_b(ex) < 224.0f && absf_b(ez) < 224.0f) {
            four = true;
        } else if (90.0 <= (f64)ey) {  // 0x8004AEA0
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
            if (90.0 <= (f64)ey && (s16)point_in_ring_area(ex, ez) != 0)  // 0x8004AEA8
                v = (barrier_side_get(q) != 0) ? 2 : 1;
            else
                v = (u8)barrier_side_get(q);
        }
        mem_w8(node + 24, v);
    }

    // The four prop / weapon nodes (No Mercy's body_prop_set nodes): the slot's model node draw byte.
    for (u32 i = 0; i < 4; i++) {
        const s32 slot = mem_s8(0x8007F9A4 + 2u * i);  // the slot carrying it, -1 none
        if (slot == -1)
            continue;
        const u32 node = 0x8007F9C0 + 220u * i;
        const s32 nix = mem_s8(0x8007F9A5 + 2u * i);  // which node of the slot's tree
        mem_w8(node + 24, mem_u8(A_MODEL_NODES + 24 + 5500u * (u32)slot + 220u * (u32)nix));  // 0x80088478
        node_tree_update(node);
    }

    camera_eye_get(&ex, &ey, &ez);
    for (u32 i = 0; i < 4; i++) {
        const u32 node = 0x80080020 + 220u * i;  // the slot's billboard node
        const u32 shown = 0x800807E1 + 2u * i;   // s8: 0 shown, -1 hidden
        const u32 count = 0x800807E0 + 2u * i;   // u8: frames drawn
        // No Mercy's anim_quad_show, inlined.
        if (anim_slot_anim((s16)i) == 10208) {
            if (mem_s8(shown) != 0) {
                u32 rec = mem_u32(node + 20);
                mem_w32(rec, mem_u32(rec) & ~0x80u);  // shown
                mem_w8(shown, 0);
            }
        } else if (mem_s8(shown) != -1) {
            u32 rec = mem_u32(node + 20);
            mem_w32(rec, mem_u32(rec) | 0x80u);  // hidden
            mem_w8(shown, (u8)-1);
        }
        if (mem_s8(shown) == -1)
            continue;
        // 0x80088554 = A_MODEL_NODES + 220 + 24: the slot's model node 1 draw byte.
        mem_w8(node + 24, mem_u8(0x80088554 + 5500u * i));
        u32 dl = 0x800803A0 + (((u32)mem_u8(count) << 8) & 0x200);  // one of two 512-byte lists
        mem_w8(node + 26, 0);
        mem_w32(node + 12, 0x800807A0);  // the 4 vertices
        node_attach_display(node, 4);
        u32 rec = mem_u32(node + 20);
        mem_w16(rec + 44, 4);
        mem_w32(rec + 0, 1);
        mem_w16(rec + 46, 0);
        mem_w32(rec + 48, 0x800807A0);
        mem_w32(rec + 52, dl);
        const u32 jp = A_MODELS + 0xD0 + 2480u * i;  // joint 1's point (0x800975C0: x, y, z)
        f32 m[16];  // node +28
        f32 dy = mem_f32(jp + 4) - ey;
        f32 dx = -mem_f32(jp + 0) - ex;
        f32 dz = mem_f32(jp + 8) - ez;
        func_8002FCC0(m, 0.0f, dx, dy, dz);
        mtx_set_translation(m, -mem_f32(jp + 0), mem_f32(jp + 4), mem_f32(jp + 8));
        objects_draw_mtx_store(node + 28, m);
        node_tree_update(node);
        mem_w8(count, (u8)(mem_u8(count) + 1));
    }
}

// N64 0x80022120: a bit stream over `size` bytes at `buf`, at bit 0 of byte 0.
// No Mercy: bitstream_init (0x800266D0). No difference found.
void bitstream_init(BitStream *bs, u32 buf, u8 size) {
    bs->buf = buf;
    bs->size = size;
    bs->byte = 0;
    bs->bit = 0;
}

// N64 0x800221E8: reads `n` bits least significant first and advances (no bounds check); 0 for n 0. The bytes are
// gathered little-endian into a word with the MIPS shift semantics (shift amounts mod 32), shifted down by the bit
// position and masked to n bits (~(-1 << n), so n 32 masks to 0).
// No Mercy: bitstream_read (0x80026798). No difference found.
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

}  // namespace wm2000
