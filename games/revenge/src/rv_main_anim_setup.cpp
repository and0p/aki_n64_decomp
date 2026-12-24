// rv_main_anim_setup.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_anim_setup.cpp;
// checked against the machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x800079D8: converts one channel of a 16-entry RGBA5551 palette at `tlut` in place into IA16 texels.
// channel 0 takes red (entry >> 8), 1 green (entry >> 3), anything else blue (entry << 2), each masked to 0xF8
// (c). A zero c gives 0; otherwise intensity (high byte) c + 7 and alpha (low byte)
// 255 - ((255 - c)^2 & 0xFFFF) / 256.
// No Mercy: tlut_channel_to_ia16 (0x80010800). No difference found.
void tlut_channel_to_ia16(u32 tlut, u8 channel) {
    for (u32 i = 0; i < 16; i++, tlut += 2) {
        u32 e = mem_u16(tlut);
        u32 v;
        if (channel == 1)
            v = e >> 3;
        else if (channel == 0)
            v = e >> 8;
        else
            v = e << 2;
        u32 c = v & 0xF8;
        u32 inten = c;
        u32 alpha = c;
        if (c != 0) {
            inten = c + 7;
            u32 d = 255 - c;
            alpha = 255 - (((d * d) & 0xFFFF) >> 8);
        }
        mem_w16(tlut, (u16)(alpha | inten << 8));
    }
}

// N64 0x80007A74: (re)allocates a display-list pool (16 bytes): +0 the Vtx buffer (16-byte entries), +4 u16 its
// capacity, +6 u16 used; +8 the Gfx buffer (8-byte commands), +12 u16 capacity, +14 u16 used. Frees any old
// buffer, zeroes the used counts and sets the capacities to n_vtx / n_cmd.
// No Mercy: gfx_pool_alloc (0x8001089C). The freed pointers are not zeroed before the new ones are stored
// (No Mercy's decomp zeroes them; no effect on the result).
void gfx_pool_alloc(u32 pool, u16 n_vtx, u16 n_cmd) {
    if (mem_u32(pool) != 0)
        heap_free(mem_u32(pool));
    mem_w16(pool + 6, 0);
    mem_w16(pool + 4, n_vtx);
    mem_w32(pool, heap_alloc((u32)n_vtx << 4));
    if (mem_u32(pool + 8) != 0)
        heap_free(mem_u32(pool + 8));
    mem_w16(pool + 14, 0);
    mem_w16(pool + 12, n_cmd);
    mem_w32(pool + 8, heap_alloc((u32)n_cmd << 3));
}

// N64 0x80007B08: frees both buffers of a display-list pool (no null check) and zeroes the record.
// No Mercy: gfx_pool_free (0x80010938). No difference found.
void gfx_pool_free(u32 pool) {
    u32 p = mem_u32(pool);
    mem_w16(pool + 6, 0);
    mem_w16(pool + 4, 0);
    heap_free(p);
    p = mem_u32(pool + 8);
    mem_w32(pool, 0);
    mem_w16(pool + 14, 0);
    mem_w16(pool + 12, 0);
    heap_free(p);
    mem_w32(pool + 8, 0);
}

// N64 0x8000801C: (x, y, z, 1) x M with row vectors, x and z of the result only. M is a 4x4 f32 matrix in RDRAM
// (the only caller, limb_shadows_place, passes a node's +92 matrix); the results go to the caller's locals.
// No Mercy: mtx_mul_point_xz (0x800111F4). No difference found in the code; the matrix is taken as an N64
// address here (it lives in the image), where No Mercy's decomp takes a host pointer.
void mtx_mul_point_xz(u32 m, f32 x, f32 y, f32 z, f32 *ox, f32 *oz) {
    f32 a = mem_f32(m + 0) * x;
    f32 b = mem_f32(m + 16) * y;
    f32 c = mem_f32(m + 32) * z;
    a = a + b;
    a = a + c;
    *ox = a + mem_f32(m + 48);
    a = mem_f32(m + 8) * x;
    b = mem_f32(m + 24) * y;
    c = mem_f32(m + 40) * z;
    a = a + b;
    a = a + c;
    *oz = a + mem_f32(m + 56);
}

// N64 0x800085E4: the camera code of a slot's current animation (0 none; camera_update and camera_frame_pair pick
// the shot by it): the high nibble of byte 0 of the slot's animation record (36-byte records at A_ANIM_RECORDS,
// numbered from 3641 = 0xE39).
// No Mercy: anim_slot_event (0x80011AE8). No frame test: No Mercy returns byte 14 once the posed frame reaches
// byte 13; Revenge always returns byte 0 >> 4. Slot records are 252 bytes (the animation id s16 at
// 0x800706AC + 252 x slot).
u32 anim_slot_event(s16 slot) {
    s32 anim = mem_s16(0x800706ACu + 252u * (u32)(s32)slot);  // the slot's current animation id
    u32 r = mem_u32(A_ANIM_RECORDS) + 36u * (u32)anim - 0x20004u;  // - 36 x 3641
    return mem_u8(r) >> 4;
}

// N64 0x800080A0: the centre and bounds of a render node's vertices (s8 count at +27, Vtx array at +12; positions
// s16 at +0 / +2 / +4 of each 16-byte Vtx), in 64-bit integers; `center`, `max`, `min` are Vec3s in RDRAM. centre =
// (f32)(sum / count) with an s64 divide (the count as unsigned 32-bit). x and y keep true max / min; the z bounds are
// compared against the y ones (a slip in the original): max.z takes a vertex z greater than the running max.y, min.z
// one below the running min.y, starting from vertex 0's z. A count of 0 writes nothing.
// No Mercy: vtx_bounds (0x80011554). The centre is an s64 divide then one conversion (No Mercy converts the sum and
// multiplies by (f32)(1.0 / count)). Takes RDRAM addresses for the node and the three outputs.
void vtx_bounds(u32 node, u32 center, u32 max, u32 min) {
    s32 n = mem_s8(node + 27);
    u32 v = mem_u32(node + 12);
    s64 sx = 0, sy = 0, sz = 0;
    if (n == 0)
        return;
    s64 min_x = mem_s16(v), min_y = mem_s16(v + 2), min_z = mem_s16(v + 4);
    s64 max_x = min_x, max_y = min_y, max_z = min_z;
    u32 p = v;
    do {
        s64 x = mem_s16(p), y = mem_s16(p + 2), z = mem_s16(p + 4);
        sx += x;
        sy += y;
        sz += z;
        if (max_x < x)
            max_x = x;
        if (x < min_x)
            min_x = x;
        if (max_y < y)
            max_y = y;
        if (y < min_y)
            min_y = y;
        if (max_y < z)  // sic: against max_y
            max_z = z;
        if (z < min_y)  // sic: against min_y
            min_z = z;
        p += 16;
    } while (p < v + ((u32)n << 4));
    s64 d = (s64)(u32)n;  // __ll_div's divisor: high word 0, low word the sign-extended count
    mem_wf32(center + 0, (f32)(sx / d));  // __ll_div, then __ll_to_f
    mem_wf32(center + 4, (f32)(sy / d));
    mem_wf32(center + 8, (f32)(sz / d));
    mem_wf32(max + 0, (f32)max_x);
    mem_wf32(max + 4, (f32)max_y);
    mem_wf32(max + 8, (f32)max_z);
    mem_wf32(min + 0, (f32)min_x);
    mem_wf32(min + 4, (f32)min_y);
    mem_wf32(min + 8, (f32)min_z);
}

// N64 0x80008B5C: after a slot's model tree is built, the bounds of each part's mesh: for joints 1-22 except 20,
// vtx_bounds of render node j (A_MODEL_NODES + 5060 * slot + 220 * j) into joint record j (A_MODELS + 2852 * slot +
// 124 * j): centre at +72, max at +48, min at +60; then +96 = (centre.x, max.y, centre.z), the top of the part above
// its centre. A 0-vertex node leaves +48..+83 as they were, and +96..+104 are set from those old values.
// No Mercy: model_part_bounds (0x80011FB8). Only joint 20 is skipped (No Mercy skips 20 and 21). Joint records are
// indexed by j itself (No Mercy j - 1), with centre +72 / max +48 / min +60 / top +96; everything is in RDRAM.
void model_part_bounds(s16 slot) {
    for (u32 j = 1; j < 23; j++) {
        if (j == 20)
            continue;
        u32 node = A_MODEL_NODES + 5060u * (u32)(s32)slot + 220u * j;
        u32 jt = A_MODELS + 2852u * (u32)(s32)slot + 124u * j;
        vtx_bounds(node, jt + 72, jt + 48, jt + 60);
        f32 x = mem_f32(jt + 72);  // centre.x
        f32 y = mem_f32(jt + 52);  // max.y
        f32 z = mem_f32(jt + 80);  // centre.z
        mem_wf32(jt + 96, x);
        mem_wf32(jt + 100, y);
        mem_wf32(jt + 104, z);
    }
}

// N64 0x80007AFC: empties a display-list pool (both used counts to 0).
// No Mercy: gfx_pool_reset (0x8001092C). No difference found.
void gfx_pool_reset(u32 pool) {
    mem_w16(pool + 6, 0);
    mem_w16(pool + 14, 0);
}

// N64 0x80007B50: takes n Vtx (16 bytes each) from a pool (+0 buffer, +4 u16 capacity, +6 u16 used): the next free
// entry, or 0 when that passes the capacity (the used count is advanced either way, 16-bit).
// No Mercy: gfx_pool_take_vtx (0x80010980). No null-pool case (No Mercy heap_allocs n * 16 bytes for pool 0).
u32 gfx_pool_take_vtx(u32 pool, u16 n) {
    u32 used = mem_u16(pool + 6);
    u32 p = mem_u32(pool) + (used << 4);
    u16 now = (u16)(used + n);
    mem_w16(pool + 6, now);
    return mem_u16(pool + 4) >= now ? p : 0;
}

// N64 0x80007B84: the same for n Gfx commands (8 bytes each), from the pool's second buffer (+8 buffer, +12 u16
// capacity, +14 u16 used).
// No Mercy: gfx_pool_take_cmds (0x800109E8). No null-pool case (No Mercy heap_allocs n * 8 bytes for pool 0).
u32 gfx_pool_take_cmds(u32 pool, u16 n) {
    u32 used = mem_u16(pool + 14);
    u32 p = mem_u32(pool + 8) + (used << 3);
    u16 now = (u16)(used + n);
    mem_w16(pool + 14, now);
    return mem_u16(pool + 12) >= now ? p : 0;
}

// N64 0x80008574: animation `anim`'s frame count: the second s16 of its 4-byte entry in the table at 0x8006A2B0,
// which starts at animation 3641 (so 0x800669CC + 4 x anim; the id is not checked).
// No Mercy: anim_frame_count (0x80011A54).
s16 anim_frame_count(s16 anim) {
    return mem_s16(0x800669CEu + (u32)((s32)anim * 4));  // + 2 of its pair (0x8006A2B0 is animation 3641's)
}

// N64 0x800087DC: animation `anim`'s frame-event list, bytes 20-35 of its 36-byte record (A_ANIM_RECORDS; the
// first animation id is 3641 here).
// No Mercy: anim_events_ptr (0x80011D30). First animation id 3641 (No Mercy 11737).
u32 anim_events_ptr(s16 anim) {
    return mem_u32(A_ANIM_RECORDS) + 36 * (u32)(s32)anim - 36 * 3641u + 20;
}

// N64 0x80008AF0: frees the animation records (A_ANIM_RECORDS, then 0) and the four stream data buffers at
// 0x800485A0 (one u32 per slot), then stores 0 at 0x800485B0.
// No Mercy: anim_system_free (0x80011EE0). No keyframe-DMA wait, no morph buffers; the four buffers are freed
// without being cleared.
void anim_system_free() {
    heap_free(mem_u32(A_ANIM_RECORDS));
    mem_w32(A_ANIM_RECORDS, 0);
    u32 i = 0;
    do {
        heap_free(mem_u32(0x800485A0 + 4 * i));  // per-slot stream data (rv_model.cpp)
        i++;
    } while (i < 4);
    // ? the store comes after the loop with i = 4, so it clears 0x800485B0 (one past the four slots), not each
    // slot: looks like `buf[i] = 0` placed outside the loop in the source. Kept literally.
    mem_w32(0x800485A0 + 4 * i, 0);
}

// N64 0x80008C94: sets wrestler `slot`'s stream matrix (the 252-byte animation stream record at
// 0x800706A8 + 252 x slot, +0x1C) to a uniform scale by the roster entry's size (model_size_scale).
// No Mercy: model_scale_apply (0x800120DC).
void model_scale_apply(s16 slot) {
    f32 scale = model_size_scale(slot);
    f32 m[16];
    // The original builds the matrix in place at 0x800706C4 + 252 x slot; guScaleF writes all 16 words, so the
    // host temporary is copied out whole.
    mtx_scale(m, scale, scale, scale);  // guScaleF (No Mercy's mtx_scale)
    const u32 dst = 0x800706C4u + 252u * (u32)(s32)slot;  // the stream record's +0x1C matrix
    for (u32 k = 0; k < 16; k++)
        mem_wf32(dst + 4 * k, m[k]);
}

// N64 0x8000B370: wrestler `slot`'s model scale: the roster word 0x8006A2A4[slot] (bank in bits 8-12, index in
// bits 0-4) picks the u16 0x80031998[bank][index - 1], whose bits 12-14 index the f32 table 0x800318C0.
// No Mercy: model_size_scale (0x80013F00). Medium confidence.
f32 model_size_scale(s16 slot) {
    u32 name = mem_u16(0x8006A2A4u + 2u * (u32)(s32)slot);  // the slot's roster word
    u32 kinds = mem_u32(0x80031998u + ((name >> 6) & 0x7C));
    u32 entry = (u32)(s32)mem_s16(kinds + (((name & 0x1F) - 1) << 1));
    return mem_f32(0x800318C0u + ((entry & 0x7000) >> 10));
}
}  // namespace revenge
