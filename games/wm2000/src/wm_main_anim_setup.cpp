// wm_main_anim_setup.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_anim_setup.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x8000FEAC: converts one channel of a 16-entry RGBA5551 palette at `tlut` in place into IA16 texels. channel
// 0 takes red (entry >> 8), 1 green (entry >> 3), anything else blue (entry << 2), each masked to 0xF8 (c). A zero
// c gives 0; otherwise intensity (high byte) c + 7 and alpha (low byte) 255 - ((255 - c)^2 & 0xFFFF) / 256.
// No Mercy: tlut_channel_to_ia16 (0x80010800). No difference found.
void tlut_channel_to_ia16(u32 tlut, u8 channel) {
    for (u32 i = 0; i < 16; i++, tlut += 2) {
        u32 entry = mem_u16(tlut);
        u32 shifted;
        if (channel == 1)
            shifted = entry >> 3;
        else if (channel == 0)
            shifted = entry >> 8;
        else
            shifted = entry << 2;
        u32 c = shifted & 0xF8;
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

// N64 0x8000FF48: (re)allocates a display-list pool (16 bytes in RDRAM): +0 the Vtx buffer (16-byte entries), +4 u16
// its capacity, +6 u16 used; +8 the Gfx buffer (8-byte commands), +12 u16 capacity, +14 u16 used. Frees any old
// buffer, zeroes the used counts, sets the capacities to n_vtx / n_cmd and allocates both buffers.
// No Mercy: gfx_pool_alloc (0x8001089C). The old buffer pointers are not cleared between the free and the new
// heap_alloc (No Mercy's decomp writes 0 there); the end state is the same.
void gfx_pool_alloc(u32 pool, u16 n_vtx, u16 n_cmd) {
    if (mem_u32(pool) != 0)
        heap_free(mem_u32(pool));  // heap free
    mem_w16(pool + 6, 0);
    mem_w16(pool + 4, n_vtx);
    mem_w32(pool, heap_alloc((u32)n_vtx << 4));
    if (mem_u32(pool + 8) != 0)
        heap_free(mem_u32(pool + 8));  // heap free
    mem_w16(pool + 14, 0);
    mem_w16(pool + 12, n_cmd);
    mem_w32(pool + 8, heap_alloc((u32)n_cmd << 3));
}

// N64 0x8000FFDC: frees both buffers of a display-list pool (no null check) and zeroes the record.
// No Mercy: gfx_pool_free (0x80010938). No difference found.
void gfx_pool_free(u32 pool) {
    u32 buf = mem_u32(pool);
    mem_w16(pool + 6, 0);
    mem_w16(pool + 4, 0);
    heap_free(buf);  // heap free
    buf = mem_u32(pool + 8);
    mem_w32(pool, 0);
    mem_w16(pool + 14, 0);
    mem_w16(pool + 12, 0);
    heap_free(buf);  // heap free
    mem_w32(pool + 8, 0);
}

// N64 0x80010024: takes n Vtx (16 bytes each) from a pool: the next free entry, or 0 when that passes the capacity
// (the used count is advanced either way, 16-bit). No pool (0): a fresh heap_alloc of n * 16 bytes.
// No Mercy: gfx_pool_take_vtx (0x80010980). No difference found.
u32 gfx_pool_take_vtx(u32 pool, u16 n) {
    if (pool == 0)
        return heap_alloc((u32)n << 4);
    u32 used = mem_u16(pool + 6);
    u32 entry = mem_u32(pool) + (used << 4);
    u16 now = (u16)(used + n);
    mem_w16(pool + 6, now);
    return mem_u16(pool + 4) >= now ? entry : 0;
}

// N64 0x8001008C: the same for n Gfx commands (8 bytes each), from the pool's second buffer (+8 / +12 / +14).
// No Mercy: gfx_pool_take_cmds (0x800109E8). No difference found.
u32 gfx_pool_take_cmds(u32 pool, u16 n) {
    if (pool == 0)
        return heap_alloc((u32)n << 3);
    u32 used = mem_u16(pool + 14);
    u32 entry = mem_u32(pool + 8) + (used << 3);
    u16 now = (u16)(used + n);
    mem_w16(pool + 14, now);
    return mem_u16(pool + 12) >= now ? entry : 0;
}

// N64 0x800100F4: loads up to three vertex morph targets of slot `slot` for `mesh` (RDRAM address). A first call
// after morph_buffers_free clears the 3 x 4 buffer pointers (0x8005B0E0 / 0x8005B0F0 / 0x8005B100) and the freed
// flag (0x800413A8). Negative slot: returns 0. Each non-zero file: a 1024-byte buffer (allocated once), the packed
// vertex file read into the staging buffer 0x8005AAE0, and if its count (byte 1 & 0x7F) equals the mesh's u8 count
// (+2) it is decoded into the buffer (mesh_verts_build); a mismatch returns -1 at once. Otherwise returns the last
// file's count.
// No Mercy: mesh_morph_load (0x80010A50). Three files (a fifth, stack argument and a third buffer row 0x8005B100)
// instead of two; the clear covers 3 rows; the mesh count at +2 is read unsigned (lbu); it returns a value (0, -1, or
// the last count).
// - clear the pointers if the buffers were freed
// - slot < 0: return 0
// - file_a into row 0, file_b into row 1, file_c into row 2, each checked against the mesh's count
s32 mesh_morph_load(s16 slot, u32 mesh, u16 file_a, u16 file_b, u16 file_c) {
    if (mem_u32(0x800413A8) != 0) {  // morph buffers freed (No Mercy A_MORPH_FREED)
        for (u32 row = 0; row < 3; row++)
            for (u32 i = 0; i < 4; i++)
                mem_w32(0x8005B0E0 + 16 * row + 4 * i, 0);  // u32[3][4] morph buffers (No Mercy A_MORPH_BASE)
        mem_w32(0x800413A8, 0);
    }
    if (slot < 0)
        return 0;
    u32 count = 0;  // the original returns s2 & 0xFF; with all three files 0, s2 is never set here and holds the
                    // caller's s2. Unreached: anim_system_init (the only all-0 caller) passes slot -1, and no
                    // caller uses the result
    u32 info_a[4];  // file_read's info out (sp+16); unused
    u32 info_bc[4]; // file_read's info out for file_b and file_c (sp+32); unused
    if (file_a != 0) {
        u32 buf = 0x8005B0E0 + 4 * (u32)(s32)slot;  // row 0: target A
        if (mem_u32(buf) == 0)
            mem_w32(buf, heap_alloc(1024));
        file_read(info_a, file_a, 0x8005AAE0);  // staging buffer (No Mercy A_VTX_STAGING)
        count = mem_u8(0x8005AAE1) & 0x7F;
        if (count != mem_u8(mesh + 2))
            return -1;
        mesh_verts_build(mem_u32(buf), 0x8005AAE0);
    }
    if (file_b != 0) {
        u32 buf = 0x8005B0F0 + 4 * (u32)(s32)slot;  // row 1: target B
        if (mem_u32(buf) == 0)
            mem_w32(buf, heap_alloc(1024));
        file_read(info_bc, file_b, 0x8005AAE0);
        count = mem_u8(0x8005AAE1) & 0x7F;
        if (count != mem_u8(mesh + 2))
            return -1;
        mesh_verts_build(mem_u32(buf), 0x8005AAE0);
    }
    if (file_c != 0) {
        u32 buf = 0x8005B100 + 4 * (u32)(s32)slot;  // row 2: a third target (not read by mesh_morph_lerp)
        if (mem_u32(buf) == 0)
            mem_w32(buf, heap_alloc(1024));
        file_read(info_bc, file_c, 0x8005AAE0);
        count = mem_u8(0x8005AAE1) & 0x7F;
        if (count != mem_u8(mesh + 2))
            return -1;
        mesh_verts_build(mem_u32(buf), 0x8005AAE0);
    }
    return (s32)(count & 0xFF);
}

// N64 0x80010308: frees the 3 x 4 morph buffers (0x8005B0E0, rows of 16 bytes) and sets the freed flag 0x800413A8;
// nothing when already freed.
// No Mercy: morph_buffers_free (0x80010BD8). Three rows instead of two.
void morph_buffers_free() {
    if (mem_u32(0x800413A8) != 0)  // morph buffers freed
        return;
    for (u32 row = 0; row < 3; row++) {
        for (s16 i = 0; i < 4; i++) {
            u32 ptr = 0x8005B0E0 + 16 * row + 4 * (u32)(s32)i;  // u32[3][4] morph buffers
            if (mem_u32(ptr) != 0) {
                heap_free(mem_u32(ptr));  // heap free
                mem_w32(ptr, 0);
            }
        }
    }
    mem_w32(0x800413A8, 1);
}

// N64 0x800103B4: writes the mesh's vertex positions (Vtx array at mesh +20, count s8 at +2) as A + (B - A) * t of
// slot's first two morph targets (rows 0x8005B0E0 / 0x8005B0F0), truncated to s16 (x, y, z only). Nothing while the
// buffers are freed.
// No Mercy: mesh_morph_lerp (0x80010C84). No difference found.
void mesh_morph_lerp(s16 slot, u32 mesh, f32 t) {
    if (mem_u32(0x800413A8) != 0)  // morph buffers freed
        return;
    u32 out = mem_u32(mesh + 20);
    u32 a = mem_u32(0x8005B0E0 + 4 * (u32)(s32)slot);  // target A
    u32 b = mem_u32(0x8005B0F0 + 4 * (u32)(s32)slot);  // target B
    if (mem_s8(mesh + 2) == 0)
        return;
    u32 i = 0;
    do {
        for (u32 k = 0; k < 3; k++) {
            s32 va = mem_s16(a + 2 * k);
            s32 vb = mem_s16(b + 2 * k);
            f32 d = (f32)(vb - va) * t;
            f32 r = (f32)va + d;
            mem_w16(out + 2 * k, (u16)(s32)r);  // trunc.w.s
        }
        out += 16;
        a += 16;
        i++;
        b += 16;
    } while (i < (u32)(s32)mem_s8(mesh + 2));
}

// N64 0x800108E4: (x, y, z, 1) x M with row vectors (M a 4 x 4 f32 matrix in RDRAM), x and z of the result only.
// No Mercy: mtx_mul_point_xz (0x800111F4). No difference found (the matrix is taken as an N64 address, as this
// decomp's mtx_mul_point does).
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

// N64 0x80010960: sets slot's model build byte (0x8005B468[slot], the part-fit row) from body type `type` through the
// u8 table 0x800414CC.
// No Mercy: model_build_set (0x80011528). No difference found.
void model_build_set(s16 slot, s8 type) {
    // u8 table 0x800414CC (No Mercy A_BUILD_BY_TYPE) -> s8[4] 0x8005B468 (No Mercy A_BUILD)
    mem_w8(0x8005B468 + (u32)(s32)slot, mem_u8(0x800414CC + (u32)(s32)type));
}

// N64 0x8001098C: the centre and bounds of a render node's vertices (node in RDRAM: s8 count at +27, Vtx array at
// +12; positions s16 at +0 / +2 / +4 of each 16-byte Vtx), in 64-bit integers. center = sums / count (1 / count in
// double, rounded to f32 once; the count as unsigned). x and y keep true max / min; the z bounds are compared
// against the y ones (a slip in the original): max.z takes a vertex z greater than the running max.y, min.z one
// below the running min.y, starting from vertex 0's z. A count of 0 writes nothing.
// No Mercy: vtx_bounds (0x80011554). No difference found (the node is taken as an N64 address here).
void vtx_bounds(u32 node, Vec3 *center, Vec3 *max, Vec3 *min) {
    s32 n = mem_s8(node + 27);
    u32 v = mem_u32(node + 12);
    int64_t sx = 0, sy = 0, sz = 0;
    if (n == 0)
        return;
    int64_t min_x = mem_s16(v), min_y = mem_s16(v + 2), min_z = mem_s16(v + 4);
    int64_t max_x = min_x, max_y = min_y, max_z = min_z;
    u32 p = v;
    do {
        int64_t x = mem_s16(p), y = mem_s16(p + 2), z = mem_s16(p + 4);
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
    f64 cnt = (f64)n;
    if (n < 0)
        cnt = cnt + 4294967296.0;
    f32 inv = (f32)(1.0 / cnt);
    center->x = (f32)sx * inv;  // __ll_to_f (0x80038740), then mul.s
    center->y = (f32)sy * inv;
    center->z = (f32)sz * inv;
    max->x = (f32)max_x;
    max->y = (f32)max_y;
    max->z = (f32)max_z;
    min->x = (f32)min_x;
    min->y = (f32)min_y;
    min->z = (f32)min_z;
}

// N64 0x80010D94: the animation the slot's stream is playing (the s16 at +4 of the slot's 192-byte animation stream
// record at 0x8005B120, -1 none).
// No Mercy: anim_slot_anim (0x8001195C). No difference found (the streams are read from RDRAM here; No Mercy keeps
// them in the host array g_anim_streams).
s16 anim_slot_anim(s16 slot) {
    return mem_s16(0x8005B120 + 192 * (u32)(s32)slot + 4);  // AnimStream[4] (No Mercy g_anim_streams), .anim
}

// N64 0x80010F08: the current animation event of a slot's stream: the high nibble of byte 0 of the stream's
// animation's 36-byte record (file 1077's records at 0x8005B424, the first animation number 5641).
// No Mercy: anim_slot_event (0x80011AE8). No frame test here: No Mercy returns byte 14 once the stream's frame has
// reached a non-zero byte 13; this game always returns byte 0 >> 4.
u32 anim_slot_event(s16 slot) {
    // stream anim (s16) at 0x8005B124 + 192 x slot
    s32 anim = mem_s16(0x8005B124 + 192u * (u32)(s32)slot);
    // 0x8005B424: the animation records file (No Mercy A_ANIM_RECORDS); 0xFFFCE6BC = -36 x 5641
    u32 rec = mem_u32(0x8005B424) + 36u * (u32)anim + 0xFFFCE6BCu;
    return (u32)mem_u8(rec) >> 4;
}

// N64 0x800110C0: match set-up of the animation streams (0x8005B120 + 192 x slot).
// No Mercy: anim_system_init (0x80011D64). The records load is inline here (file 1077, No Mercy's 703 through
// anim_records_load); after the streams it also calls osCartRomInit (handle kept at 0x8005B11C) and finishes
// with mesh_morph_load(-1, 0, 0, 0, 0), which No Mercy's does not.
// - File 1077's size (file_lookup), a heap buffer that size at 0x8005B424, the file read into it.
// - Per slot: two 128-byte keyframe buffers (+8, +0xC), first (+0) = 1, same_anim (+1) = 0, anim (+4) = frame (+6)
//   = -1, the two one-deep DMA queues (+0x58 with its message at +0xB8, +0x70 with +0xBC), cur_buf (+2) =
//   dma_pending (+3) = 0, limbs 1-7 of the limb-rope tables to -1 / 0 (limb 0 not touched), build byte
//   0x8005B468[slot] = 0 (No Mercy sets 1).
// - osCartRomInit's handle to 0x8005B11C, animation sounds on, A_HUD_HIDDEN = 0, then mesh_morph_load with slot
//   -1 (only clears the morph pointer tables when they were freed).
void anim_system_init() {
    u32 info[4];  // file_lookup's record (sp+24)
    file_lookup(info, 1077);
    u32 records = heap_alloc(info[2]);
    mem_w32(0x8005B424, records);  // animation records (No Mercy A_ANIM_RECORDS)
    u32 info2[4];  // file_read's record (sp+40)
    file_read(info2, 1077, records);

    for (u32 i = 0; i < 4; i++) {
        u32 st = 0x8005B120 + 192u * i;  // the stream record
        u32 mq = st + 0x58;              // first DMA queue (0x8005B178); its message at st + 0xB8
        u32 msgs = st + 0xB8;
        mem_w32(st + 0x8, heap_alloc(128));  // buf[0]
        mem_w32(st + 0xC, heap_alloc(128));  // buf[1]
        mem_w8(st + 0x0, 1);       // first
        mem_w8(st + 0x1, 0);       // same_anim
        mem_w16(st + 0x4, 0xFFFF); // anim = -1
        mem_w16(st + 0x6, 0xFFFF); // frame = -1
        osCreateMesgQueue(mq, msgs, 1);
        osCreateMesgQueue(mq + 24, msgs + 4, 1);
        mem_w8(st + 0x2, 0);       // cur_buf
        mem_w8(st + 0x3, 0);       // dma_pending
        for (u32 k = 1; k < 8; k++) {
            mem_w8(A_LIMB_ROPE + 8u * i + k, 0xFF);
            mem_w8(A_LIMB_ROPE_SIDE + 8u * i + k, 0);
        }
        mem_w8(0x8005B468 + i, 0);  // model build byte (No Mercy A_BUILD; this game clears it)
    }

    mem_w32(0x8005B11C, osCartRomInit());  // the cartridge PI handle
    mem_w16(A_ANIM_SOUND_ON, 1);
    mem_w8(A_HUD_HIDDEN, 0);
    mesh_morph_load(-1, 0, 0, 0, 0);
}

// N64 0x8001128C: tears down anim_system_init: frees file 1077's animation records, then per slot both 128-byte
// keyframe buffers (each pointer cleared), then the morph buffers.
// No Mercy: anim_system_free (0x80011EE0). No wait on a pending keyframe DMA here (No Mercy receives on the queue
// when dma_pending is set); the records are freed inline and first, not after the slots.
void anim_system_free() {
    heap_free(mem_u32(0x8005B424));  // heap free
    mem_w32(0x8005B424, 0);
    for (u32 i = 0; i < 4; i++) {
        u32 st = 0x8005B120 + 192u * i;
        heap_free(mem_u32(st + 0x8));
        mem_w32(st + 0x8, 0);
        heap_free(mem_u32(st + 0xC));
        mem_w32(st + 0xC, 0);
    }
    morph_buffers_free();
}

// N64 0x80011434: sets the stream's scale matrix (0x8005B138 + 192 x slot, the root of the model's render tree)
// to the slot's size scale on all three axes.
// No Mercy: model_scale_apply (0x800120DC). No difference found.
// The matrix lives in RDRAM; mtx_scale (0x800336E0, guScaleF) runs on a host copy that is written back.
void model_scale_apply(s16 slot) {
    f32 s = model_size_scale(slot);
    u32 m_addr = 0x8005B138 + 192u * (u32)(s32)slot;
    f32 m[16];
    for (u32 j = 0; j < 16; j++)
        m[j] = mem_f32(m_addr + 4 * j);
    mtx_scale(m, s, s, s);
    for (u32 j = 0; j < 16; j++)
        mem_wf32(m_addr + 4 * j, m[j]);
}

// N64 0x80013C00: the slot's model scale from its size (s16 at 0x8006E278 + 2 x slot, 0-255): 0.98 + size x
// 0.08 / 255 (0.98 to 1.06), in double with the product rounded to f32 before the add.
// No Mercy: model_size_scale (0x80013F00). Same code; the constants differ (No Mercy 0.97 + size x 0.12 / 255).
f32 model_size_scale(s16 slot) {
    s32 size = mem_s16(0x8006E278 + 2u * (u32)(s32)slot);  // model size by slot (No Mercy A_MODEL_SIZE)
    f32 a = (f32)((f64)size * 0.00031372549019607844);    // 0x8004AD20 (0.08 / 255)
    return (f32)((f64)a + 0.98);                           // 0x8004AD28
}

// N64 0x80011310: after the model's render tree is built, the bounds of each part's mesh: for j = 1..19, vtx_bounds
// of render node j (A_MODEL_NODES + 5500 x slot + 220 x j) into the model block's (A_MODELS + 2480 x slot) record at
// +124 x j: +72 the centre, +48 the max, +60 the min; then +96 = (centre.x, max.y, centre.z), the top of the part
// above its centre. vtx_bounds stores nothing for a 0-vertex node, so the temporaries are seeded from RDRAM and copied
// back (it takes host Vec3 pointers; the block is in RDRAM).
// No Mercy: model_part_bounds (0x80011FB8). Joints 1-19, none skipped (No Mercy 1-22 without 20 and 21); the blocks
// and nodes are in RDRAM here.
void model_part_bounds(s16 slot) {
    for (u32 j = 1; j < 20; j++) {
        u32 node = A_MODEL_NODES + 5500u * (u32)(s32)slot + 220u * j;
        u32 r = A_MODELS + 2480u * (u32)(s32)slot + 124u * j;
        Vec3 ctr = {mem_f32(r + 72), mem_f32(r + 76), mem_f32(r + 80)};
        Vec3 mx = {mem_f32(r + 48), mem_f32(r + 52), mem_f32(r + 56)};
        Vec3 mn = {mem_f32(r + 60), mem_f32(r + 64), mem_f32(r + 68)};
        vtx_bounds(node, &ctr, &mx, &mn);
        mem_wf32(r + 72, ctr.x);
        mem_wf32(r + 76, ctr.y);
        mem_wf32(r + 80, ctr.z);
        mem_wf32(r + 48, mx.x);
        mem_wf32(r + 52, mx.y);
        mem_wf32(r + 56, mx.z);
        mem_wf32(r + 60, mn.x);
        mem_wf32(r + 64, mn.y);
        mem_wf32(r + 68, mn.z);
        f32 x = mem_f32(r + 72);
        f32 y = mem_f32(r + 52);
        f32 z = mem_f32(r + 80);
        mem_wf32(r + 96, x);
        mem_wf32(r + 100, y);
        mem_wf32(r + 104, z);
    }
}

// N64 0x8000FFD0: empties a display-list pool (gfx_pool_alloc's 16-byte record): both used counts (+6, +14) to 0.
// No Mercy: gfx_pool_reset (0x8001092C). No difference found.
void gfx_pool_reset(u32 pool) {
    mem_w16(pool + 6, 0);
    mem_w16(pool + 14, 0);
}

// N64 0x8001108C: the address of animation `anim`'s event pairs: byte +20 of its 36-byte record in the animation
// record file (*0x8005B424, the first animation 5641; 0xFFFCE6BC = -36 x 5641).
// No Mercy: anim_events_ptr (0x80011D30).
u32 anim_record_events(s16 anim) {
    const u32 rec_off = (u32)((s32)anim * 36) + 0xFFFCE6BCu;
    return mem_u32(0x8005B424) + rec_off + 20;  // 0x8005B424: animation records file (No Mercy A_ANIM_RECORDS)
}
}  // namespace wm2000
